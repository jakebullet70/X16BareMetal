// The boot menu's choice R: ReceiveFiles. It waits on TCP port 6502 for tools/send.py on the PC and
// writes the files it gets to the card's root. It ends with a restart of the Pi.
//
// A connection carries one request, a line of text that ends in a line feed:
//
//   PUT size crc name   size is decimal, in bytes. crc is zlib's CRC-32 of the file, in hex.
//   RESTART             restarts the Pi.
//
// The answer to PUT is the line SEND. The PC then sends the file's bytes. The last line is OK, or ERROR
// and a reason, which can also come in place of SEND.
//
// The bytes go to RECEIVE.TMP. The file gets its name after it reads back from the card with the right
// CRC. The file it replaces stays on the card, with .bak after its name, over an older one.
//
// Anyone on the network can send a file while ReceiveFiles runs.
//
// It uses the Pi's own Wi-Fi when wpa_supplicant.conf is in the card's root, else the Ethernet port. The
// driver loads the Wi-Fi chip's program from the card's folder firmware. docs/HANDOFF.md names the files. The
// network has to take WPA2, and the .conf file has to name a country that the chip knows.
//
// The network runs as Circle tasks, on core 0. Circle switches tasks only in a call that waits.

#include <stdio.h>
#include <string.h>
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/scheduler.h>
#include <circle/string.h>
#include <circle/sysconfig.h>
#include <wlan/bcm4343.h>
#include <wlan/hostap/wpa_supplicant/wpasupplicant.h>
#include "kernel.h"

#define PORT 6502
#define HOSTNAME "x16bm"
#define ROOT "SD:/"
#define TEMPORARY ROOT "RECEIVE.TMP"
#define BACKUP ".bak"
#define WIFI_CONFIG ROOT "wpa_supplicant.conf"
#define WIFI_FIRMWARE ROOT "firmware/"
#define NAME_SIZE 64
#define CHUNK 65536		// The bytes in one write to the card, whole sectors.
#define TIMEOUT 10000000	// How long the PC may be silent, in microseconds.

#define USAGE_ESCAPE 0x29

// QEMU's build is for a Pi 3 without USE_SDHOST. It reads the card with the controller that the Wi-Fi chip
// is on, so starting the Wi-Fi there would cut off the card.
#if RASPPI >= 4 || defined(USE_SDHOST)
#define HAS_WIFI
#endif

static const char from[] = "receive";

static CScreenDevice *screen;
static bool busy;	// True while a request runs. Escape does nothing then.

// A Receive call can return a whole network frame, so the buffer has room for one after a chunk.
static u8 buffer[CHUNK + FRAME_BUFFER_SIZE];

static void
print(const char *text)
{
	screen->Write(text, strlen(text));
}

// Adds data to a CRC-32 that starts at 0, as zlib's crc32 does.
static u32
crc_add(u32 crc, const u8 *data, size_t count)
{
	crc = ~crc;
	while (count--) {
		crc ^= *data++;
		for (int i = 0; i < 8; i++)
			crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320 : 0);
	}
	return ~crc;
}

// Waits a second, so that the last answer reaches the PC, and restarts the Pi.
static NORETURN void
restart(void)
{
	print("\nRestarting\n");
	CScheduler::Get()->MsSleep(1000);
	RestartPi();
}

// Returns why the card cannot take a file called name, or 0.
static const char *
refused(const char *name)
{
	size_t length = strlen(name);
	if (length == 0 || length >= NAME_SIZE)
		return "the name is too long or empty";
	for (const char *p = name; *p; p++)
		if (*p < ' ' || *p > '~' || strchr("/\\:", *p))
			return "the name has a character that the card does not take";
	CString path;
	path.Format(ROOT "%s", name);
	FILINFO info;
	FRESULT found = f_stat(path, &info);
	if (found == FR_OK && (info.fattrib & AM_DIR))
		return "a folder has that name";
	if (found != FR_OK && found != FR_NO_FILE)
		return "the card does not take that name";
	return 0;
}

// Writes size bytes from the socket to file. Returns why it failed, or 0.
static const char *
copy(CSocket *socket, FIL *file, unsigned size, const char *name)
{
	CString line;
	unsigned total = 0;
	unsigned fill = 0;
	while (total < size) {
		int got = socket->Receive(buffer + fill, FRAME_BUFFER_SIZE, 0);
		if (got <= 0)
			return "the file did not arrive whole";
		total += got;
		fill += got;
		if (total > size)
			return "more bytes came than the size says";
		if (fill < CHUNK && total < size)
			continue;
		unsigned count = fill < CHUNK ? fill : CHUNK;
		// The last chunk can leave a rest, which goes in a second write.
		do {
			UINT written;
			if (f_write(file, buffer, count, &written) != FR_OK || written != count)
				return "the card is full or cannot be written";
			fill -= count;
			memmove(buffer, buffer + count, fill);
			count = fill;
		} while (total == size && fill);
		line.Format("\r%s: %u%%\x1b[K", name, (unsigned)((u64)total * 100 / size));
		print(line);
	}
	return 0;
}

// Reads RECEIVE.TMP back from the card. Returns true when it has the size and the CRC.
static bool
same(unsigned size, u32 crc)
{
	FIL file;
	if (f_open(&file, TEMPORARY, FA_READ) != FR_OK)
		return false;
	u32 sum = 0;
	unsigned total = 0;
	UINT got;
	FRESULT result;
	while ((result = f_read(&file, buffer, CHUNK, &got)) == FR_OK && got) {
		sum = crc_add(sum, buffer, got);
		total += got;
		// Trap: without this the network stops until the whole file is read. The PC then gets no answer
		// to its last data, and breaks the connection after 19 s.
		CScheduler::Get()->Yield();
	}
	f_close(&file);
	return result == FR_OK && total == size && sum == crc;
}

// Gives RECEIVE.TMP the name, and the file that has it now the name with .bak. Returns false when that
// fails; the old file then keeps its name.
static bool
replace(const char *name)
{
	CString path, backup;
	path.Format(ROOT "%s", name);
	backup.Format(ROOT "%s" BACKUP, name);
	FILINFO info;
	bool old = f_stat(path, &info) == FR_OK;
	if (old) {
		f_unlink(backup);
		if (f_rename(path, backup) != FR_OK)
			return false;
	}
	if (f_rename(TEMPORARY, path) == FR_OK)
		return true;
	if (old)
		f_rename(backup, path);
	return false;
}

static void
answer(CSocket *socket, const char *text)
{
	socket->Send(text, strlen(text), 0);
}

// Does a PUT request, up to the last answer. Returns why it failed, or 0.
static const char *
put(CSocket *socket, unsigned size, u32 crc, const char *name)
{
	const char *failed = refused(name);
	if (failed)
		return failed;
	FIL file;
	if (f_open(&file, TEMPORARY, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
		return "the card cannot be written";
	answer(socket, "SEND\n");
	failed = copy(socket, &file, size, name);
	if (f_close(&file) != FR_OK && !failed)
		failed = "the card cannot be written";
	if (!failed && !same(size, crc))
		failed = "the file does not read back the same";
	if (!failed && !replace(name))
		failed = "the file cannot get its name";
	if (failed)
		f_unlink(TEMPORARY);
	return failed;
}

// Reads the request's line, without the line feed. Returns false when it does not come.
static bool
read_line(CSocket *socket, char *line, unsigned size)
{
	unsigned length = 0;
	while (length < size) {
		int got = socket->Receive(buffer, FRAME_BUFFER_SIZE, 0);
		if (got <= 0 || length + got > size)
			return false;
		memcpy(line + length, buffer, got);
		length += got;
		if (line[length - 1] == '\n') {
			line[length - 1] = 0;
			return true;
		}
	}
	return false;
}

// Does the request on a new connection.
static void
serve(CSocket *socket)
{
	socket->SetOptionReceiveTimeout(TIMEOUT);
	socket->SetOptionSendTimeout(TIMEOUT);
	char line[NAME_SIZE + 64];
	if (!read_line(socket, line, sizeof line))
		return;
	if (strcmp(line, "RESTART") == 0) {
		answer(socket, "OK\n");
		restart();
	}

	unsigned size, crc;
	int start = 0;
	CString text;
	if (sscanf(line, "PUT %u %x %n", &size, &crc, &start) != 2 || !start) {
		answer(socket, "ERROR unknown request\n");
		return;
	}
	const char *name = line + start;
	const char *failed = put(socket, size, crc, name);
	if (failed) {
		text.Format("ERROR %s\n", failed);
		answer(socket, text);
		text.Format("\r%s: %s\x1b[K\n", name, failed);
	} else {
		answer(socket, "OK\n");
		text.Format("\r%s: %u bytes, saved\x1b[K\n", name, size);
	}
	print(text);
}

// Takes one connection after the other.
class CReceiver : public CTask
{
public:
	CReceiver(CNetSubSystem *net) : m_net(net) {}

	void Run(void) override
	{
		CSocket listener(m_net, IPPROTO_TCP);
		if (listener.Bind(PORT) < 0 || listener.Listen() < 0) {
			CLogger::Get()->Write(from, LogError, "Cannot listen on port %u", PORT);
			return;
		}
		while (1) {
			CIPAddress address;
			u16 port;
			CSocket *socket = listener.Accept(&address, &port);
			if (!socket)
				continue;
			busy = true;
			serve(socket);
			delete socket;
			busy = false;
		}
	}

private:
	CNetSubSystem *m_net;
};

#ifdef HAS_WIFI
// Reads the country code in wpa_supplicant.conf, two capital letters. Returns false when there is none, or
// only the XX of the empty form.
static bool
read_country(char code[3])
{
	code[0] = 0;
	FILE *f = fopen(WIFI_CONFIG, "r");
	if (!f)
		return false;
	char line[256];
	while (fgets(line, sizeof line, f))
		sscanf(line, " country=%2[A-Z]", code);
	fclose(f);
	return strlen(code) == 2 && strcmp(code, "XX") != 0;
}

// Starts the Wi-Fi chip. Returns false when it does not start; the screen says why.
static bool
start_wifi(void)
{
	char country[3];
	if (!read_country(country)) {
		print("\nThe Wi-Fi settings have no country code. On the PC, open wpa_supplicant.conf\n"
			"on the card and write your country's two capital letters, as in country=GB\n");
		return false;
	}
	print("Starting the Wi-Fi\n");
	CBcm4343Device *wifi = new CBcm4343Device(WIFI_FIRMWARE);
	if (!wifi->Initialize()) {
		CLogger::Get()->Write(from, LogError, "Cannot start the Wi-Fi with the files in %s",
			WIFI_FIRMWARE);
		return false;
	}
	// Trap: the supplicant sets the country too, but when the chip refuses it, the supplicant never joins
	// and does not say so.
	if (!wifi->Control("country %s", country)) {
		CString line;
		line.Format("\nThe Pi's Wi-Fi chip does not know the country code %s.\n"
			"On the PC, open wpa_supplicant.conf on the card and use a nearby country's code.\n",
			country);
		print(line);
		return false;
	}
	return true;
}
#endif

// Starts the network. IsRunning says when it has an address. Returns 0 when it does not start; the screen
// says why.
static CNetSubSystem *
start_network(void)
{
	TNetDeviceType type = NetDeviceTypeEthernet;
#ifdef HAS_WIFI
	FILINFO info;
	if (f_stat(WIFI_CONFIG, &info) == FR_OK) {
		type = NetDeviceTypeWLAN;
		if (!start_wifi())
			return 0;
	}
#endif
	CNetSubSystem *net = new CNetSubSystem(0, 0, 0, 0, HOSTNAME, type);
	if (!net->Initialize(FALSE)) {
		CLogger::Get()->Write(from, LogError, "Cannot start the network");
		return 0;
	}
#ifdef HAS_WIFI
	// It joins the network in a task of its own, and joins again when the network goes away.
	if (type == NetDeviceTypeWLAN) {
		CWPASupplicant *supplicant = new CWPASupplicant(WIFI_CONFIG);
		supplicant->Initialize();
	}
#endif
	return net;
}

void
ReceiveFiles(CScreenDevice *s)
{
	screen = s;
	print("\n\nReceive files. Escape restarts the Pi.\n\n");
	// The files get their dates from this clock.
	ClockLoad();
	new CScheduler;
	CNetSubSystem *net = start_network();
	if (net)
		print("Waiting for the network\n");

	bool ready = false;
	while (1) {
		if (net && !ready && net->IsRunning()) {
			ready = true;
			CString address, line;
			net->GetConfig()->GetIPAddress()->Format(&address);
			line.Format("\nReady. On the PC:  SEND %s FILE\n\n", (const char *)address);
			print(line);
			new CReceiver(net);
		}
		if (InputUsage() == USAGE_ESCAPE && !busy)
			restart();
		CScheduler::Get()->Yield();
	}
}
