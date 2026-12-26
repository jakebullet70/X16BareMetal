// The Pi's sockets for the network card: core/net_socket.h. They are not written yet; step 3 of docs/NETWORK.md is
// to write them over Circle's CSocket. net_socket_create fails, so netcard_enable does, and the Pi has no card.

#include <string.h>

extern "C" {
#include "../../core/net_socket.h"

net_socket *
net_socket_create(void)
{
	return nullptr;
}

void
net_socket_destroy(net_socket *)
{
}

bool
net_socket_connect(net_socket *, const char *, const char *)
{
	return false;
}

bool
net_socket_open(net_socket *, const char *, const char *, int, const char *, const char *)
{
	return false;
}

void
net_socket_serial_config(net_socket *, unsigned, unsigned, unsigned)
{
}

unsigned
net_socket_modem_lines(net_socket *)
{
	return 0;
}

void
net_socket_disconnect(net_socket *)
{
}

void
net_socket_local_address(char address[16])
{
	strcpy(address, "127.0.0.1");
}

int
net_socket_state(net_socket *)
{
	return NET_IDLE;
}

bool
net_socket_refused(net_socket *)
{
	return false;
}

bool
net_socket_established(net_socket *)
{
	return false;
}

size_t
net_socket_available(net_socket *)
{
	return 0;
}

size_t
net_socket_space(net_socket *)
{
	return 0;
}

size_t
net_socket_pending(net_socket *)
{
	return 0;
}

int
net_socket_read(net_socket *)
{
	return -1;
}

bool
net_socket_write(net_socket *, unsigned char)
{
	return false;
}

unsigned char *
net_socket_download(net_socket *, size_t *length)
{
	*length = 0;
	return nullptr;
}
}
