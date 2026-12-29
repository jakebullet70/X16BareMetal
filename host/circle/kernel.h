// The Pi kernel. It starts Circle's devices, logs to the screen and the serial port, mounts the
// card's first FAT partition as SD:, and runs the core. The core's stdout and stderr go to the
// screen and the serial port. When the core opens the sound, the screen turns black for the X16's
// picture. From then on the log and the core's output go to the serial port only.

//
// Core 0 runs the X16 and takes every interrupt. Core 1 runs VideoRun. With X16BM_DRAW, core 2 runs
// DrawRun. With network=on in x16bm.txt, core 3 runs the network in NetworkRun. The other cores sleep.
//
// Trap: Circle fills the one buffer for its firmware property calls before it takes the lock, so
// two cores must not make those calls at the same time. From the X16's first frame until the core
// ends, only core 1 makes them. They include CCPUThrottle's calls and most of CBcmFrameBuffer's.
// Starting the network makes some too, on core 3, while core 0 waits in NetworkStart.

#ifndef KERNEL_H
#define KERNEL_H

#include <circle/actled.h>
#include <circle/cputhrottle.h>
#include <circle/device.h>
#include <circle/devicenameservice.h>
#include <circle/exceptionhandler.h>
#include <circle/input/console.h>
#include <circle/interrupt.h>
#include <circle/koptions.h>
#include <circle/logger.h>
#include <circle/memory.h>
#include <circle/multicore.h>
#include <circle/screen.h>
#include <circle/serial.h>
#include <circle/spinlock.h>
#include <circle/timer.h>
#include <circle/usb/usbhcidevice.h>
#include <SDCard/emmc.h>
#include <fatfs/ff.h>

// Writes to two devices. The logger writes each line through it to the screen and the serial
// port. Write returns the second device's count. Any core can call it.
class CLogTee : public CDevice
{
public:
	CLogTee(CDevice *first, CDevice *second) : m_first(first), m_second(second) {}
	int Write(const void *buffer, size_t count) override;

	// Stops writing to the first device. When it returns, no core writes to that device.
	void DropFirst(void);

private:
	CSpinLock m_lock;	// Guards m_first and the writing to it.
	CDevice *m_first;
	CDevice *m_second;
};

// Gives host_frame, in video.cpp, the screen device to draw on and the tee that writes the log to
// it. host_draw_start takes the screen from the tee. Call it before the core runs.
void VideoAttach(CScreenDevice *screen, CLogTee *log);

// Has core 1 write one line of text in the black above the frame, in place of the last. Does
// nothing before host_draw_start or when the line does not fit. Call it on core 0.
void VideoStatus(const char *text);

// Tells host_title, in log.cpp, which ROM file the X16 boots. Call it before the core runs.
void TitleRom(const char *rom);

// Shows the frames that host_frame draws. Runs on core 1 and never returns.
void VideoRun(void);

#ifdef X16BM_DRAW
// Draws VERA's lines and calls host_frame, through the core's video_draw. Runs on core 2 and never
// returns.
void DrawRun(void);
#endif

#ifdef X16BM_TIMING
// The time spent in host_delay, in microseconds, since the last status line. In clock.cpp.
extern uint64_t delay_sum;

// Returns the microseconds that host_part added to a part since the last call, from any core. In
// clock.cpp.
uint64_t PartTake(int part);

// How many times the sound queue ran dry since the X16 started. In audio.cpp.
extern volatile unsigned audio_gaps;
#endif

// The usage of the modifier in bit 0 of a boot report's modifier byte. Bit n is this plus n.
#define USAGE_MODIFIERS 0xE0

// Returns the X16 key number for a USB HID usage code, or 0 for a key the X16 lacks. In keymap.cpp.
int KeyNumber(u8 usage);

// Gives host_poll, in input.cpp, the USB controller, built with plug-and-play on. Call it after
// the controller starts and before the core runs. Without it, host_poll delivers no keys.
void InputAttach(CUSBHCIDevice *usb);

// Returns the USB HID usage of a key that went down since the last call, or 0. The core does not get
// that key. Call it after InputAttach and before the core runs.
u8 InputUsage(void);

// Returns true when Shift+Ctrl+Escape or the X16's hard reboot ended the core. The Pi then restarts.
bool InputRestart(void);

// Returns when Shift+Ctrl+Escape goes down, also when the X16 turned that key off. Call it on core 0, after
// the core has ended.
void InputWaitRestart(void);

// Tells the firmware that the Pi is about to restart, and restarts it, in kernel.cpp. Call it on core 0,
// before the core runs or after it has ended.
void RestartPi(void) NORETURN;

// Give the USB gamepads to the core, in joystick.cpp. Call PadsFind after a USB device comes or goes.
// Call PadsSend from host_poll.
void PadsFind(void);
void PadsSend(void);

// Reads x16bm.txt, in settings.cpp. Call it with the card mounted.
void SettingsLoad(void);

// Returns the path of the ROM to boot.
char *SettingRom(void);

// Returns the path of the image file that is the X16's card when it boots rom: the one that rom has of
// its own, or the one for every other ROM.
char *SettingCard(const char *rom);

// Returns the sound output, hdmi or jack.
char *SettingSound(void);

// Returns the speed of the X16's CPU in MHz, a whole number.
char *SettingSpeed(void);

// Returns the place of the keyboard layout in the stock ROM's table, which the ROM reads from $9FBD.
unsigned SettingKeyboard(void);

// Returns true when x16bm.txt has network=on.
bool SettingNetwork(void);

// Moves the files in a folder on the Pi's card, such as X16, into the X16 card image of that name, X16.IMG, in
// drop.cpp. Logs a line for each such folder, and nothing without one that holds files. The dates it writes come
// from Circle's clock. Call it after ClockLoad, before the core opens its card.
void DropFolders(void);

// Lists the ROM files in the card's root on the screen and returns the path of the one picked, in
// bootmenu.cpp. Without a key it returns rom after 10 seconds. With one ROM file it lists nothing, and
// waits 3 seconds for R, which receives files, or Enter. With none it returns rom at once. Call it before
// the core runs.
char *BootMenu(CScreenDevice *screen, char *rom);

// Takes files from the PC over the network and writes them to the card, in receive.cpp. Never returns: it
// ends with a restart of the Pi. Call it with the card mounted, before the core runs.
void ReceiveFiles(CScreenDevice *screen) NORETURN;

// Starts the Pi's own Wi-Fi when wpa_supplicant.conf is on the card, else the Ethernet port, in receive.cpp.
// The network's IsRunning says when the Pi has an address. Returns 0 when it does not start; the screen says
// why. Call it on the core that runs the scheduler, with the card mounted. It makes firmware calls.
class CNetSubSystem;
CNetSubSystem *NetworkOpen(CScreenDevice *screen);

// Has core 3 start the network, in online.cpp, and returns when it has started or failed. The Pi joins the
// network later. Call it once, on core 0, with the card mounted and before the core runs.
void NetworkStart(CScreenDevice *screen);

// Runs the network after NetworkStart. Runs on core 3.
void NetworkRun(void);

// Returns the Pi's IPv4 address with its first number in the lowest byte, or 0 while there is none.
uint32_t NetworkAddress(void);

// Returns the time that the time server gave, brought up to now, in seconds since 1970-01-01 in universal time. 0 while
// there is none. Any core may call it.
uint32_t NetworkTime(void);

// Dials, hangs up and moves data for the X16's network card, in net_socket.cpp. Call it on core 3 again and again.
void NetSocketsPoll(CNetSubSystem *net);

#ifdef X16BM_TIMING
// Writes the network's part of the status line: the Pi's address, or the speed of the data that arrived since the
// last call. Returns false when the network is off. At most 20 characters.
bool NetworkText(char *out, size_t size);
#endif

// Keep the X16's clock in CLOCK.TXT, in datetime.cpp. Call ClockLoad once, with the card mounted, before
// anything writes a file, which gets its date from that clock. host_poll calls ClockPoll, which sets both clocks once
// from NetworkTime, and saves the X16's a second after it was set and every 10 minutes. Call ClockSave last, when the core has ended.
void ClockLoad(void);
void ClockPoll(void);
void ClockSave(void);

// Starts cores 1 to 3. A core whose Run returns sleeps.
class CCores : public CMultiCoreSupport
{
public:
	CCores(void) : CMultiCoreSupport(CMemorySystem::Get()) {}
	void Run(unsigned core) override
	{
		if (core == 1)
			VideoRun();
#ifdef X16BM_DRAW
		if (core == 2)
			DrawRun();
#endif
		if (core == 3)
			NetworkRun();
	}
};

class CKernel
{
public:
	CKernel(void);

	// Starts the devices in Circle's order. Returns false when one fails.
	bool Initialize(void);

	// Mounts the card, reads the ROM and runs the core at the X16's speed.
	void Run(void);

private:
	// The members are built in this order, which Circle requires. Do not reorder them.
	CActLED m_led;
	CKernelOptions m_options;
	CDeviceNameService m_names;
	// Circle leaves the CPU at its lowest clock, 600 MHz on the Pi 3B, unless this asks for more.
	// The kernel does not call Update, so the CPU stays at its maximum until the firmware's own
	// limit throttles it.
	CCPUThrottle m_throttle;
	CScreenDevice m_screen;
	CSerialDevice m_serial;
	CLogTee m_tee;
	CExceptionHandler m_exceptions;
	CInterruptSystem m_interrupt;
	CTimer m_timer;
	CLogger m_logger;
	CUSBHCIDevice m_usb;
	CEMMCDevice m_emmc;
	FATFS m_fs;
	CConsole m_console;
	CCores m_cores;
};

#endif
