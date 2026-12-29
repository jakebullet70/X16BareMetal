// The PC's sockets for the network card: core/net_socket.h over Winsock, with a thread for each socket.
//
// From src/net_socket.c of github.com/oodler577/x16-emulator, branch serial-network, commit 11da01f.
// Copyright (c) 2026 retrodores contributors. License: 2-clause BSD, see core/LICENSE.
//
// It opens TCP connections over IPv4 only, as the Pi does. TLS, SSH, UDP, downloads, calls from outside
// and the PC's own serial ports are left out: net_socket_open returns false for them, and the card
// answers ERROR.

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include "net_socket.h"

#define QUEUE_SIZE 16384
#define DIAL_MS 10000

// lock guards every field but thread. state and tx_count are atomic too, so that the card, which asks for
// them after each X16 instruction, reads them without the lock.
//
// generation changes with each net_socket_open and net_socket_disconnect. The thread drops the result
// of any work that it started in an older one.
struct net_socket {
	SDL_mutex *lock;
	SDL_Thread *thread;
	bool stop, request, established, refused;
	unsigned generation;
	atomic_int state;
	char host[256], port[6];
	unsigned char rx[QUEUE_SIZE], tx[QUEUE_SIZE];
	size_t rx_head, rx_count, tx_head;
	atomic_size_t tx_count;
};

static bool
would_block(void)
{
	int e = WSAGetLastError();
	return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS || e == WSAEALREADY;
}

static bool
cancelled(net_socket *n, unsigned generation)
{
	SDL_LockMutex(n->lock);
	bool result = n->stop || n->generation != generation;
	SDL_UnlockMutex(n->lock);
	return result;
}

// Looks host up and connects to it. Tries its addresses in turn, for DIAL_MS in all. Returns
// INVALID_SOCKET when none answers, with refused set when the last one refused the connection.
static SOCKET
dial(net_socket *n, const char *host, const char *port, unsigned generation, bool *refused)
{
	*refused = false;
	struct addrinfo hints = { 0 }, *addresses = NULL;
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	if (getaddrinfo(host, port, &hints, &addresses)) {
		return INVALID_SOCKET;
	}
	SOCKET connected = INVALID_SOCKET;
	Uint32 deadline = SDL_GetTicks() + DIAL_MS;
	for (struct addrinfo *a = addresses; a && !cancelled(n, generation); a = a->ai_next) {
		SOCKET s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
		if (s == INVALID_SOCKET) {
			continue;
		}
		u_long nonblocking = 1;
		if (ioctlsocket(s, FIONBIO, &nonblocking)) {
			closesocket(s);
			continue;
		}
		*refused = false;
		if (connect(s, a->ai_addr, (int)a->ai_addrlen) == 0) {
			connected = s;
			break;
		}
		if (!would_block()) {
			*refused = WSAGetLastError() == WSAECONNREFUSED;
			closesocket(s);
			continue;
		}
		while (!cancelled(n, generation) && (Sint32)(SDL_GetTicks() - deadline) < 0) {
			fd_set output, errors;
			FD_ZERO(&output);
			FD_ZERO(&errors);
			FD_SET(s, &output);
			FD_SET(s, &errors);
			struct timeval wait = { 0, 50000 };
			int rc = select(0, NULL, &output, &errors, &wait);
			if (rc < 0) {
				break;
			}
			if (rc > 0) {
				int error = 0;
				int length = sizeof(error);
				if (getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&error, &length) == 0) {
					if (error == 0) {
						connected = s;
					} else {
						*refused = error == WSAECONNREFUSED;
					}
				}
				break;
			}
		}
		if (connected != INVALID_SOCKET) {
			break;
		}
		closesocket(s);
	}
	freeaddrinfo(addresses);
	return connected;
}

// Sends what waits in tx and takes what has arrived into rx. Returns false when the connection has ended.
static bool
transfer(net_socket *n, SOCKET fd, unsigned generation)
{
	unsigned char buffer[QUEUE_SIZE];

	SDL_LockMutex(n->lock);
	if (n->generation != generation) {
		SDL_UnlockMutex(n->lock);
		return true;
	}
	size_t space = QUEUE_SIZE - n->rx_count;
	size_t length = n->tx_count;
	for (size_t i = 0; i < length; i++) {
		buffer[i] = n->tx[(n->tx_head + i) % QUEUE_SIZE];
	}
	SDL_UnlockMutex(n->lock);

	if (length) {
		int rc = send(fd, (char *)buffer, (int)length, 0);
		if (rc == 0 || (rc < 0 && !would_block())) {
			return false;
		}
		if (rc > 0) {
			SDL_LockMutex(n->lock);
			if (n->generation == generation) {
				n->tx_head = (n->tx_head + rc) % QUEUE_SIZE;
				n->tx_count -= rc;
			}
			SDL_UnlockMutex(n->lock);
		}
	}

	if (space) {
		int rc = recv(fd, (char *)buffer, (int)space, 0);
		if (rc == 0 || (rc < 0 && !would_block())) {
			return false;
		}
		if (rc > 0) {
			SDL_LockMutex(n->lock);
			if (n->generation == generation) {
				for (int i = 0; i < rc; i++) {
					n->rx[(n->rx_head + n->rx_count + i) % QUEUE_SIZE] = buffer[i];
				}
				n->rx_count += rc;
			}
			SDL_UnlockMutex(n->lock);
		}
	}
	return true;
}

// The socket's thread. Every call that can wait runs here, the lookup of a name too, and none under the lock.
static int
worker(void *argument)
{
	net_socket *n = argument;
	SOCKET fd = INVALID_SOCKET;
	unsigned generation = 0;
	for (;;) {
		char host[sizeof(n->host)], port[sizeof(n->port)];
		SDL_LockMutex(n->lock);
		bool stop = n->stop, changed = generation != n->generation, request = n->request;
		generation = n->generation;
		if (request) {
			strcpy(host, n->host);
			strcpy(port, n->port);
			n->request = false;
		}
		SDL_UnlockMutex(n->lock);

		if ((changed || stop) && fd != INVALID_SOCKET) {
			closesocket(fd);
			fd = INVALID_SOCKET;
		}
		if (stop) {
			return 0;
		}
		if (request) {
			bool refused;
			fd = dial(n, host, port, generation, &refused);
			SDL_LockMutex(n->lock);
			if (n->generation == generation) {
				n->state = fd == INVALID_SOCKET ? NET_FAILED : NET_CONNECTED;
				n->established = fd != INVALID_SOCKET;
				n->refused = refused;
			}
			SDL_UnlockMutex(n->lock);
			continue;
		}
		if (fd != INVALID_SOCKET && !transfer(n, fd, generation)) {
			closesocket(fd);
			fd = INVALID_SOCKET;
			SDL_LockMutex(n->lock);
			if (n->generation == generation) {
				n->state = NET_CLOSED;
				n->tx_count = 0;
			}
			SDL_UnlockMutex(n->lock);
		}
		SDL_Delay(1);
	}
}

net_socket *
net_socket_create(void)
{
	WSADATA data;
	if (WSAStartup(MAKEWORD(2, 2), &data)) {
		return NULL;
	}
	net_socket *n = calloc(1, sizeof(*n));
	if (n) {
		atomic_init(&n->state, NET_IDLE);
		atomic_init(&n->tx_count, 0);
		n->lock = SDL_CreateMutex();
		if (n->lock) {
			n->thread = SDL_CreateThread(worker, "net_socket", n);
			if (n->thread) {
				return n;
			}
			SDL_DestroyMutex(n->lock);
		}
		free(n);
	}
	WSACleanup();
	return NULL;
}

// Waits for the thread, which can take as long as a lookup of a name.
void
net_socket_destroy(net_socket *n)
{
	if (!n) {
		return;
	}
	SDL_LockMutex(n->lock);
	n->stop = true;
	n->generation++;
	SDL_UnlockMutex(n->lock);
	SDL_WaitThread(n->thread, NULL);
	SDL_DestroyMutex(n->lock);
	free(n);
	WSACleanup();
}

bool
net_socket_connect(net_socket *n, const char *host, const char *port)
{
	return net_socket_open(n, host, port, NET_TCP, NULL, NULL);
}

bool
net_socket_open(net_socket *n, const char *host, const char *port, int mode, const char *user, const char *password)
{
	if (!n || mode != NET_TCP || strlen(host) >= sizeof(n->host) || strlen(port) >= sizeof(n->port)) {
		return false;
	}
	SDL_LockMutex(n->lock);
	n->generation++;
	n->request = true;
	n->state = NET_DIALING;
	n->established = false;
	n->refused = false;
	strcpy(n->host, host);
	strcpy(n->port, port);
	n->rx_head = n->rx_count = n->tx_head = 0;
	n->tx_count = 0;
	SDL_UnlockMutex(n->lock);
	return true;
}

// Drops what has not been sent or read yet.
void
net_socket_disconnect(net_socket *n)
{
	if (!n) {
		return;
	}
	SDL_LockMutex(n->lock);
	n->generation++;
	n->request = false;
	n->state = NET_IDLE;
	n->established = false;
	n->rx_head = n->rx_count = n->tx_head = 0;
	n->tx_count = 0;
	SDL_UnlockMutex(n->lock);
}

// The PC's own clock and time zone. The zone has no name here.
void
net_socket_time(struct tm *tm, char zone[12])
{
	time_t now = time(NULL);
	*tm = *localtime(&now);
	strcpy(zone, "local");
}

// Connecting a UDP socket sends nothing. It picks the route, and with it the local address. 192.0.2.1 is an
// address for documentation, from RFC 5737.
void
net_socket_local_address(char address[16])
{
	strcpy(address, "127.0.0.1");
	WSADATA data;
	if (WSAStartup(MAKEWORD(2, 2), &data)) {
		return;
	}
	SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s != INVALID_SOCKET) {
		struct sockaddr_in peer = { 0 }, local;
		int length = sizeof(local);
		peer.sin_family = AF_INET;
		peer.sin_port = htons(9);
		peer.sin_addr.s_addr = htonl(0xc0000201);
		if (!connect(s, (struct sockaddr *)&peer, sizeof(peer)) &&
		    !getsockname(s, (struct sockaddr *)&local, &length)) {
			unsigned long ip = ntohl(local.sin_addr.s_addr);
			if (ip) {
				snprintf(address, 16, "%lu.%lu.%lu.%lu", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
			}
		}
		closesocket(s);
	}
	WSACleanup();
}

int
net_socket_state(net_socket *n)
{
	return n ? atomic_load_explicit(&n->state, memory_order_relaxed) : NET_IDLE;
}

bool
net_socket_refused(net_socket *n)
{
	if (!n) {
		return false;
	}
	SDL_LockMutex(n->lock);
	bool value = n->refused;
	SDL_UnlockMutex(n->lock);
	return value;
}

// True from the connection's start until the next open or disconnect, after its end too.
bool
net_socket_established(net_socket *n)
{
	if (!n) {
		return false;
	}
	SDL_LockMutex(n->lock);
	bool value = n->established;
	SDL_UnlockMutex(n->lock);
	return value;
}

size_t
net_socket_available(net_socket *n)
{
	if (!n) {
		return 0;
	}
	SDL_LockMutex(n->lock);
	size_t value = n->rx_count;
	SDL_UnlockMutex(n->lock);
	return value;
}

size_t
net_socket_space(net_socket *n)
{
	return n ? QUEUE_SIZE - atomic_load_explicit(&n->tx_count, memory_order_relaxed) : 0;
}

size_t
net_socket_pending(net_socket *n)
{
	return n ? atomic_load_explicit(&n->tx_count, memory_order_relaxed) : 0;
}

int
net_socket_read(net_socket *n)
{
	if (!n) {
		return -1;
	}
	int value = -1;
	SDL_LockMutex(n->lock);
	if (n->rx_count) {
		value = n->rx[n->rx_head];
		n->rx_head = (n->rx_head + 1) % QUEUE_SIZE;
		n->rx_count--;
	}
	SDL_UnlockMutex(n->lock);
	return value;
}

bool
net_socket_write(net_socket *n, unsigned char value)
{
	if (!n) {
		return false;
	}
	SDL_LockMutex(n->lock);
	bool ok = n->state == NET_CONNECTED && n->tx_count < QUEUE_SIZE;
	if (ok) {
		n->tx[(n->tx_head + n->tx_count) % QUEUE_SIZE] = value;
		n->tx_count++;
	}
	SDL_UnlockMutex(n->lock);
	return ok;
}

unsigned char *
net_socket_download(net_socket *n, size_t *length)
{
	(void)n;
	*length = 0;
	return NULL;
}

void
net_socket_serial_config(net_socket *n, unsigned baud, unsigned lcr, unsigned mcr)
{
	(void)n;
	(void)baud;
	(void)lcr;
	(void)mcr;
}

// The card's RS-232 port has nothing attached, so each of its lines is off.
unsigned
net_socket_modem_lines(net_socket *n)
{
	(void)n;
	return 0;
}
