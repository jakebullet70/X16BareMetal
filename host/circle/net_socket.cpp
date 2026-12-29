// The Pi's sockets for the network card: core/net_socket.h over Circle's CSocket, for TCP over IPv4.
//
// The card calls the functions of net_socket.h on core 0, some of them after each X16 instruction. Core 3 does
// the work, in NetSocketsPoll, because Circle's scheduler runs there. Two rings in each net_socket carry the
// data between the cores. A dial waits for seconds, so it runs in a task of its own.
//
// TLS, SSH, UDP, downloads, calls from outside and serial ports are left out: net_socket_open returns false for
// them, and the card answers ERROR.
//
// Trap: Circle acknowledges all that arrives and does not shrink its TCP window. What the X16 has not read yet
// waits in the Pi's memory, without a limit.
//
// Trap: a CSocket knows its connection by a number only. Circle deletes a dead connection and gives its number to
// the next one. Call drop_dead right before each call that starts a connection.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <circle/net/dnsclient.h>
#include <circle/net/error.h>
#include <circle/net/in.h>
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/spinlock.h>
#include <circle/synchronize.h>
#include <circle/timer.h>
#include "kernel.h"
#include "zone.h"

extern "C" {
#include "../../core/net_socket.h"
}

#define QUEUE_SIZE 16384	// The bytes in a ring, a power of 2.
#define SEGMENT 1460		// The most bytes that go to Circle in one call.
#define GATHER 5000		// How long fewer bytes than that wait for more, in microseconds.
#define DIAL_TIME 10000000	// How long the card waits for a dial, in microseconds.
#define MAX_SOCKETS 10		// The card's: one for ATD, eight for ATC and one for its second port.

// A dial that nobody waits for any more goes on for up to 190 s. Circle stops the Pi when a task is one too many for
// its MAX_TASKS, 20. The network has 8 without the dials.
#define MAX_DIALS 8

// rx_in, rx_out, tx_in and tx_out count bytes and only grow. The place in a ring is the count modulo QUEUE_SIZE.
//
// Both cores change state, established and refused, and both hold lock for it. generation grows with each open and
// disconnect. Core 3 drops the result of any work that it started for an older one.
struct net_socket
{
	// Core 0 writes these.
	uint32_t rx_out, tx_in, generation;
	bool used;

	uint32_t state, established, refused;

	// Core 3 writes these.
	uint32_t rx_in, tx_out;

	// For lock's holder.
	CSpinLock lock{TASK_LEVEL};
	bool request;			// The card wants a dial that core 3 has not taken yet.
	char host[256];
	uint16_t port;

	// For core 3 only.
	uint32_t seen;			// The generation that core 3 works for.
	bool dialing;
	unsigned dial_start;		// When the dial started, in microseconds.
	unsigned sent;			// When the last bytes went to Circle, in microseconds.
	CSocket *line;			// The connection, or 0.

	uint8_t rx[QUEUE_SIZE], tx[QUEUE_SIZE];
};

static net_socket *sockets[MAX_SOCKETS];	// Core 0 fills it. An entry stays for good.

// For core 3 only.
static unsigned dials;		// The tasks that dial.
static bool polling;		// NetSocketsPoll is at work. It can wait in CSocket::Send while other tasks run.

static uint32_t
load(const uint32_t *value)
{
	return __atomic_load_n(value, __ATOMIC_ACQUIRE);
}

static void
store(uint32_t *value, uint32_t next)
{
	__atomic_store_n(value, next, __ATOMIC_RELEASE);
}

// Core 3's half.

// Gives the card the end of a dial or of a connection, unless the card has gone on to something else.
static void
tell(net_socket *n, int state, bool refused)
{
	n->lock.Acquire();
	if (n->generation == n->seen) {
		if (state == NET_CONNECTED)
			store(&n->established, 1);
		store(&n->refused, refused);
		store(&n->state, state);
	}
	n->lock.Release();
}

// Ends a connection that is dead or that the other side has closed.
static void
finish(net_socket *n)
{
	delete n->line;
	n->line = 0;
	store(&n->tx_out, load(&n->tx_in));
	tell(n, NET_CLOSED, false);
}

static void
drop_dead(void)
{
	while (polling)
		CScheduler::Get()->Yield();
	for (net_socket *n : sockets) {
		if (n && n->line && !n->line->GetStatus().bConnected)
			finish(n);
	}
}

class CDial : public CTask
{
public:
	CDial(CNetSubSystem *net, net_socket *n, const char *host, uint16_t port)
		: m_net(net), m_socket(n), m_generation(n->seen), m_port(port)
	{
		strcpy(m_host, host);
		dials++;
	}

	void Run(void) override
	{
		CSocket *line = new CSocket(m_net, IPPROTO_TCP);
		CDNSClient names(m_net);
		CIPAddress address;
		int result = -NET_ERROR_DESTINATION_UNREACHABLE;
		drop_dead();
		if (names.Resolve(m_host, &address) && wanted()) {
			drop_dead();
			result = line->Connect(address, m_port);
		}
		if (wanted()) {
			m_socket->dialing = false;
			if (result == 0) {
				m_socket->line = line;
				line = 0;
				tell(m_socket, NET_CONNECTED, false);
			} else {
				tell(m_socket, NET_FAILED, result == -NET_ERROR_CONNECTION_REFUSED);
			}
		}
		delete line;
		dials--;
	}

private:
	// Returns false when the card has hung up, dialed again or waited for DIAL_TIME.
	bool wanted(void) const
	{
		return m_socket->dialing && m_socket->seen == m_generation;
	}

	CNetSubSystem *m_net;
	net_socket *m_socket;
	uint32_t m_generation;
	char m_host[256];
	uint16_t m_port;
};

// Gives Circle what waits in tx. Circle copies it.
static void
send_waiting(net_socket *n)
{
	uint32_t end = load(&n->tx_in);
	while (n->tx_out != end) {
		uint32_t place = n->tx_out % QUEUE_SIZE;
		uint32_t count = end - n->tx_out;
		if (count > QUEUE_SIZE - place)
			count = QUEUE_SIZE - place;
		if (count > SEGMENT)
			count = SEGMENT;
		if (n->line->Send(n->tx + place, count, MSG_DONTWAIT) < 0)
			return;
		store(&n->tx_out, n->tx_out + count);
	}
}

// Does what the card asked for since the last call: hangs up, dials, or both. Bytes that the card wrote before it
// hung up still go out.
static void
follow(CNetSubSystem *net, net_socket *n)
{
	unsigned now = CTimer::GetClockTicks();
	if (load(&n->generation) == n->seen) {
		if (n->dialing && now - n->dial_start >= DIAL_TIME) {
			n->dialing = false;
			tell(n, NET_FAILED, false);
		}
		return;
	}

	if (n->line) {
		send_waiting(n);
		delete n->line;
		n->line = 0;
	}
	n->dialing = false;
	store(&n->tx_out, load(&n->tx_in));

	char host[sizeof n->host];
	n->lock.Acquire();
	n->seen = n->generation;
	bool request = n->request;
	n->request = false;
	uint16_t port = n->port;
	strcpy(host, n->host);
	n->lock.Release();

	if (request && dials < MAX_DIALS) {
		n->dialing = true;
		n->dial_start = now;
		new CDial(net, n, host, port);
	} else if (request) {
		tell(n, NET_FAILED, false);
	}
}

// Puts what has arrived in rx, unless the card has hung up.
static void
take(net_socket *n, const uint8_t *data, unsigned count)
{
	n->lock.Acquire();
	if (n->generation == n->seen) {
		uint32_t place = n->rx_in % QUEUE_SIZE;
		uint32_t first = QUEUE_SIZE - place;
		if (first > count)
			first = count;
		memcpy(n->rx + place, data, first);
		memcpy(n->rx, data + first, count - first);
		store(&n->rx_in, n->rx_in + count);
	}
	n->lock.Release();
}

// Moves data in both directions, at most one packet from Circle in a call.
static void
transfer(net_socket *n)
{
	static uint8_t buffer[FRAME_BUFFER_SIZE];

	CSocket::TStatus status = n->line->GetStatus();
	int got = status.bConnected ? 0 : -1;
	// Receive drops the rest of a packet that is larger than the space it gets.
	if (!got && QUEUE_SIZE - (n->rx_in - load(&n->rx_out)) >= sizeof buffer)
		got = n->line->Receive(buffer, sizeof buffer, MSG_DONTWAIT);
	if (got < 0) {
		finish(n);
		return;
	}
	if (got > 0)
		take(n, buffer, got);

	// The X16 writes a byte at a time. Each call to Send makes a packet of its own.
	uint32_t waiting = load(&n->tx_in) - n->tx_out;
	unsigned now = CTimer::GetClockTicks();
	if (waiting && status.bTxReady && (waiting >= SEGMENT || now - n->sent >= GATHER)) {
		n->sent = now;
		send_waiting(n);
	}
}

void
NetSocketsPoll(CNetSubSystem *net)
{
	polling = true;
	for (net_socket *&entry : sockets) {
		net_socket *n = __atomic_load_n(&entry, __ATOMIC_ACQUIRE);
		if (!n)
			continue;
		follow(net, n);
		if (n->line)
			transfer(n);
	}
	polling = false;
}

// Core 0's half: core/net_socket.h.

// Ends what the socket does now. Call it with lock held.
static void
restart(net_socket *n, int state)
{
	n->request = state == NET_DIALING;
	store(&n->rx_out, load(&n->rx_in));
	store(&n->established, 0);
	store(&n->refused, 0);
	store(&n->state, state);
	store(&n->generation, n->generation + 1);
}

extern "C" {

net_socket *
net_socket_create(void)
{
	for (net_socket *&entry : sockets) {
		if (!entry)
			__atomic_store_n(&entry, new net_socket(), __ATOMIC_RELEASE);
		if (entry && !entry->used) {
			entry->used = true;
			return entry;
		}
	}
	return 0;
}

// Core 3 can still be at work with the socket, so its memory stays for the next net_socket_create.
void
net_socket_destroy(net_socket *n)
{
	if (!n)
		return;
	net_socket_disconnect(n);
	n->used = false;
}

bool
net_socket_connect(net_socket *n, const char *host, const char *port)
{
	return net_socket_open(n, host, port, NET_TCP, 0, 0);
}

// Without a network the state is NET_FAILED at once.
bool
net_socket_open(net_socket *n, const char *host, const char *port, int mode, const char *, const char *)
{
	if (!n || mode != NET_TCP || strlen(host) >= sizeof n->host)
		return false;
	unsigned long number = strtoul(port, 0, 10);
	if (!number || number > 65535)
		return false;
	n->lock.Acquire();
	strcpy(n->host, host);
	n->port = number;
	restart(n, NetworkAddress() ? NET_DIALING : NET_FAILED);
	n->lock.Release();
	return true;
}

// Drops what the X16 has not read yet.
void
net_socket_disconnect(net_socket *n)
{
	if (!n)
		return;
	n->lock.Acquire();
	restart(n, NET_IDLE);
	n->lock.Release();
}

void
net_socket_local_address(char address[16])
{
	uint32_t ip = NetworkAddress();
	if (ip)
		snprintf(address, 16, "%u.%u.%u.%u", (unsigned)(ip & 255), (unsigned)(ip >> 8 & 255),
			(unsigned)(ip >> 16 & 255), (unsigned)(ip >> 24));
	else
		strcpy(address, "127.0.0.1");
}

void
net_socket_time(struct tm *tm, char zone[ZONE_NAME_SIZE])
{
	uint32_t utc = NetworkTime();
	strcpy(zone, "utc");
	time_t local = utc ? ZoneLocal(utc, zone) : 0;
	gmtime_r(&local, tm);
}

int
net_socket_state(net_socket *n)
{
	return n ? load(&n->state) : NET_IDLE;
}

bool
net_socket_refused(net_socket *n)
{
	return n && load(&n->refused);
}

// True from the connection's start until the next open or disconnect, after its end too.
bool
net_socket_established(net_socket *n)
{
	return n && load(&n->established);
}

size_t
net_socket_available(net_socket *n)
{
	return n ? load(&n->rx_in) - n->rx_out : 0;
}

size_t
net_socket_pending(net_socket *n)
{
	return n ? n->tx_in - load(&n->tx_out) : 0;
}

size_t
net_socket_space(net_socket *n)
{
	return n ? QUEUE_SIZE - net_socket_pending(n) : 0;
}

int
net_socket_read(net_socket *n)
{
	if (!net_socket_available(n))
		return -1;
	int value = n->rx[n->rx_out % QUEUE_SIZE];
	store(&n->rx_out, n->rx_out + 1);
	return value;
}

bool
net_socket_write(net_socket *n, unsigned char value)
{
	if (net_socket_state(n) != NET_CONNECTED || !net_socket_space(n))
		return false;
	n->tx[n->tx_in % QUEUE_SIZE] = value;
	store(&n->tx_in, n->tx_in + 1);
	return true;
}

unsigned char *
net_socket_download(net_socket *, size_t *length)
{
	*length = 0;
	return 0;
}

void
net_socket_serial_config(net_socket *, unsigned, unsigned, unsigned)
{
}

// The card's RS-232 port has nothing attached, so each of its lines is off.
unsigned
net_socket_modem_lines(net_socket *)
{
	return 0;
}

}
