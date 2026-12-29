// The network next to a running X16, with network=on in x16bm.txt. It runs on core 3, which nothing else
// uses, so its waits take no time from the X16. Its interrupts still go to core 0.
//
// Core 0 calls NetworkStart, which has core 3 start the Wi-Fi or the Ethernet port and waits for that. The
// Pi joins the network later, while the X16 runs. A task then asks a time server for the time, once. NetSocketsPoll, in
// net_socket.cpp, moves the data of the X16's network card.
//
// With X16BM_TIMING, it takes connections on TCP port 6503 and drops all that arrives, for the measurement
// with tools/netload.py.
//
// Trap: Circle's scheduler works on one core only. Circle's own calls to Yield from another core come to
// __wrap__ZN10CScheduler5YieldEv below and do nothing: fclose calls Yield on core 0. The makefile's --wrap
// sends them here. Code on core 0 must not call MsSleep, Wait on an event, or use a CSocket.
//
// Trap: Circle's TCP timers run in an interrupt on core 0, next to the tasks on core 3.

#include <stdio.h>
#include <circle/logger.h>
#include <circle/multicore.h>
#include <circle/net/dnsclient.h>
#include <circle/net/in.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/ntpclient.h>
#include <circle/net/socket.h>
#include <circle/sched/scheduler.h>
#include <circle/string.h>
#include <circle/synchronize.h>
#include <circle/timer.h>
#include "kernel.h"

#define NETWORK_CORE 3
#define LOAD_PORT 6503
#define SILENCE 10000000	// How long the PC may be silent, in microseconds.
#define READ_TIME 5000		// How long a failure stays on the screen, in milliseconds.
#define TIME_SERVER "pool.ntp.org"
#define TIME_RETRY 60		// How long to wait after no answer from the time server, in seconds.
#define TIME_FIRST 1767225600	// 2026-01-01. A time server that says less is wrong.

enum State { OFF, STARTING, RUNNING, FAILED };

static const char from[] = "network";

static State state;		// Both cores use it, through get_state and set_state.
static CScreenDevice *screen;

// The core that runs the scheduler: 0 in ReceiveFiles.
static unsigned scheduler_core;

static uint32_t address;	// The Pi's, its first number in the lowest byte. 0 while there is none.
static uint64_t time_start;	// The universal time when GetClockTicks64 was 0, in microseconds. 0 while there is none.

#ifdef X16BM_TIMING
static uint64_t received;	// The bytes that arrived since NetworkText last took them.
#endif

static State
get_state(void)
{
	return __atomic_load_n(&state, __ATOMIC_ACQUIRE);
}

// Changes the state and wakes the core that waits for it.
static void
set_state(State next)
{
	__atomic_store_n(&state, next, __ATOMIC_RELEASE);
	DataSyncBarrier();
	SendEvent();
}

// CScheduler::Yield, for each caller outside Circle's scheduler.cpp.
extern "C" void __real__ZN10CScheduler5YieldEv(CScheduler *scheduler);

extern "C" void
__wrap__ZN10CScheduler5YieldEv(CScheduler *scheduler)
{
	if (CMultiCoreSupport::ThisCore() == scheduler_core)
		__real__ZN10CScheduler5YieldEv(scheduler);
}

void
NetworkStart(CScreenDevice *s)
{
	CLogger::Get()->Write(from, LogNotice, "Starting the network");
	uint64_t start = CTimer::GetClockTicks64();
	screen = s;
	set_state(STARTING);
	while (get_state() == STARTING)
		WaitForEvent();
	if (get_state() == FAILED) {
		CLogger::Get()->Write(from, LogError, "The X16 runs without the network");
		CTimer::SimpleMsDelay(READ_TIME);
		return;
	}
	CLogger::Get()->Write(from, LogNotice, "The network started in %u ms",
		(unsigned)((CTimer::GetClockTicks64() - start) / 1000));
}

uint32_t
NetworkAddress(void)
{
	return __atomic_load_n(&address, __ATOMIC_RELAXED);
}

uint32_t
NetworkTime(void)
{
	uint64_t start = __atomic_load_n(&time_start, __ATOMIC_RELAXED);
	return start ? (start + CTimer::GetClockTicks64()) / 1000000 : 0;
}

// Asks the time server until it answers, then ends.
class CTimeTask : public CTask
{
public:
	CTimeTask(CNetSubSystem *net) : m_net(net) {}

	void Run(void) override
	{
		uint32_t now;
		while ((now = ask()) < TIME_FIRST)
			CScheduler::Get()->Sleep(TIME_RETRY);
		// GetTime sleeps 1 s before it reads the answer.
		__atomic_store_n(&time_start, (now + 1ULL) * 1000000 - CTimer::GetClockTicks64(), __ATOMIC_RELAXED);
		CLogger::Get()->Write(from, LogNotice, "%s gave the time", TIME_SERVER);
	}

private:
	// Returns the time, or 0 without an answer.
	uint32_t ask(void)
	{
		CIPAddress server;
		CDNSClient names(m_net);
		CNTPClient client(m_net);
		return m_net->IsRunning() && names.Resolve(TIME_SERVER, &server) ? client.GetTime(server) : 0;
	}

	CNetSubSystem *m_net;
};

#ifdef X16BM_TIMING
// Takes one connection after the other and drops what arrives.
class CLoad : public CTask
{
public:
	CLoad(CNetSubSystem *net) : m_net(net) {}

	void Run(void) override
	{
		static u8 buffer[FRAME_BUFFER_SIZE];
		CSocket listener(m_net, IPPROTO_TCP);
		if (listener.Bind(LOAD_PORT) < 0 || listener.Listen() < 0) {
			CLogger::Get()->Write(from, LogError, "Cannot listen on port %u", LOAD_PORT);
			return;
		}
		while (1) {
			CIPAddress sender;
			u16 port;
			CSocket *socket = listener.Accept(&sender, &port);
			if (!socket)
				continue;
			socket->SetOptionReceiveTimeout(SILENCE);
			int got;
			while ((got = socket->Receive(buffer, sizeof buffer, 0)) > 0)
				__atomic_fetch_add(&received, got, __ATOMIC_RELAXED);
			delete socket;
		}
	}

private:
	CNetSubSystem *m_net;
};

bool
NetworkText(char *out, size_t size)
{
	static uint64_t last;	// When it last took the bytes.

	State now = get_state();
	if (now == OFF)
		return false;
	uint64_t micros = CTimer::GetClockTicks64();
	uint64_t bytes = __atomic_exchange_n(&received, 0, __ATOMIC_RELAXED);
	uint32_t ip = NetworkAddress();
	if (now == FAILED)
		snprintf(out, size, " net failed");
	else if (!ip)
		snprintf(out, size, " net joining");
	else if (bytes)
		snprintf(out, size, " net %uK/s", (unsigned)(bytes * 1000 / (micros - last)));
	else
		snprintf(out, size, " net %u.%u.%u.%u", ip & 255, ip >> 8 & 255, ip >> 16 & 255, ip >> 24);
	last = micros;
	return true;
}
#endif

// Logs that the network came or went. In the log, that is on the serial port only once the X16 runs.
static void
tell(CNetSubSystem *net, bool up)
{
	if (!up) {
		CLogger::Get()->Write(from, LogNotice, "The network is gone");
	} else {
		CString text;
		net->GetConfig()->GetIPAddress()->Format(&text);
		CLogger::Get()->Write(from, LogNotice, "The Pi has the address %s", (const char *)text);
	}
	uint32_t ip = 0;
	if (up)
		net->GetConfig()->GetIPAddress()->CopyTo((u8 *)&ip);
	__atomic_store_n(&address, ip, __ATOMIC_RELAXED);
}

void
NetworkRun(void)
{
	while (get_state() != STARTING)
		WaitForEvent();
	scheduler_core = NETWORK_CORE;
	new CScheduler;
	CNetSubSystem *net = NetworkOpen(screen);
	set_state(net ? RUNNING : FAILED);
	if (!net)
		return;

	bool up = false;
	bool asking = false;
#ifdef X16BM_TIMING
	bool listening = false;
#endif
	while (1) {
		if (net->IsRunning() != up) {
			up = !up;
			tell(net, up);
			if (up && !asking) {
				asking = true;
				new CTimeTask(net);
			}
#ifdef X16BM_TIMING
			if (up && !listening) {
				listening = true;
				new CLoad(net);
			}
#endif
		}
		NetSocketsPoll(net);
		CScheduler::Get()->Yield();
	}
}
