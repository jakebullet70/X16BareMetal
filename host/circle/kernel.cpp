// The Pi kernel: Circle's devices, the log, the card, the ROM and the core.

#include <stdio.h>
#include <stdlib.h>
#include <circle_glue.h>
#include <circle/bcmpropertytags.h>
#include <circle/startup.h>
#include "kernel.h"

#define DRIVE "SD:"

// The firmware call that says that the Pi is about to restart. Circle has no name for it.
#define PROPTAG_NOTIFY_REBOOT 0x00030048

static const char from[] = "x16bm";

// core/main.c's main, renamed by the makefile.
extern "C" int x16_main(int argc, char **argv);

// core/main.c. The X16 reads it from $9FBD.
extern "C" uint8_t keymap;

int
CLogTee::Write(const void *buffer, size_t count)
{
	m_lock.Acquire();
	if (m_first)
		m_first->Write(buffer, count);
	m_lock.Release();
	return m_second->Write(buffer, count);
}

void
CLogTee::DropFirst(void)
{
	m_lock.Acquire();
	m_first = 0;
	m_lock.Release();
}

CKernel::CKernel(void)
	: m_throttle(CPUSpeedMaximum),
	  m_screen(m_options.GetWidth(), m_options.GetHeight()),
	  m_tee(&m_screen, &m_serial),
	  m_timer(&m_interrupt),
	  m_logger(m_options.GetLogLevel(), &m_timer),
	  m_usb(&m_interrupt, &m_timer, TRUE),	// TRUE is plug-and-play.
	  m_emmc(&m_interrupt, &m_timer, &m_led),
	  m_console(&m_serial, &m_tee)
{
}

bool
CKernel::Initialize(void)
{
	// A failure before the logger starts shows nothing.
	if (!m_screen.Initialize() || !m_serial.Initialize(115200) || !m_logger.Initialize(&m_tee))
		return false;

	const char *failed = 0;
	if (!m_interrupt.Initialize())
		failed = "the interrupt system";
	else if (!m_timer.Initialize())
		failed = "the timer";
	else if (!m_emmc.Initialize())
		failed = "the SD card";
	else if (!m_console.Initialize())
		failed = "the console";
	else
		CGlueStdioInit(m_console);
	if (failed) {
		m_logger.Write(from, LogError, "Cannot start %s", failed);
		return false;
	}

	// The X16 runs without a keyboard, so a failure here does not stop the kernel.
	if (m_usb.Initialize())
		InputAttach(&m_usb);
	else
		m_logger.Write(from, LogError, "Cannot start USB");

	// Last, so that core 0 has made its firmware calls.
	if (!m_cores.Initialize()) {
		m_logger.Write(from, LogError, "Cannot start the other CPU cores");
		return false;
	}
	return true;
}

void
RestartPi(void)
{
	// Core 1 shows the last picture in this time, and then makes no more firmware calls.
	CTimer::SimpleMsDelay(100);
	// The firmware answers without a value, so GetTag returns false.
	CBcmPropertyTags tags;
	TPropertyTagSimple notify;
	notify.nValue = 0;
	tags.GetTag(PROPTAG_NOTIFY_REBOOT, &notify, sizeof notify);
	CTimer::SimpleMsDelay(100);
	reboot();
}

// Runs from exit, which the core calls when the X16 powers off. The core has closed the X16's
// card by then. Core 1 still runs and draws the line. The Pi has no power switch of its own, so it
// waits here for the power to go or for Shift+Ctrl+Escape.
static void
finish(void)
{
	ClockSave();
	CLogger::Get()->Write(from, LogNotice, "Safe to turn off the Pi");
	VideoStatus("Safe to turn off the Pi. Shift+Ctrl+Escape restarts it.");
	InputWaitRestart();
	RestartPi();
}

void
CKernel::Run(void)
{
	m_logger.Write(from, LogNotice, "X16BareMetal, built " __DATE__ " " __TIME__);
	m_logger.Write(from, LogNotice, "CPU clock %u MHz, maximum %u MHz", m_throttle.GetClockRate() / 1000000,
		m_throttle.GetMaxClockRate() / 1000000);

	if (f_mount(&m_fs, DRIVE, 1) != FR_OK) {
		m_logger.Write(from, LogError, "Cannot mount %s", DRIVE);
		return;
	}
	m_logger.Write(from, LogNotice, "Mounted %s", DRIVE);

	// newlib's fopen reaches the card through FatFs. It takes a path with no drive on SD:.
	SettingsLoad();
	ClockLoad();
	DropFolders();
	char *rom = BootMenu(&m_screen, SettingRom());
	FILE *f = fopen(rom, "rb");
	if (!f) {
		m_logger.Write(from, LogError, "Cannot open %s", rom);
		return;
	}
	static char buffer[4096];
	size_t total = 0;
	size_t n;
	while ((n = fread(buffer, 1, sizeof buffer, f)) > 0)
		total += n;
	fclose(f);
	m_logger.Write(from, LogNotice, "Read %s: %u bytes", rom, (unsigned)total);
	if (SettingNetwork())
		NetworkStart(&m_screen);

	// The core logs its speed through host_title every 5 s.
#ifdef X16BM_NO_YM
	m_logger.Write(from, LogNotice, "This build leaves out the YM2151");
#endif
	VideoAttach(&m_screen, &m_tee);
	TitleRom(rom);
	static char name[] = "x16bm";
	// The core reads its 64 bytes of NVRAM from this file, and writes the file after a frame in
	// which the X16 changed them.
	static char nvram_option[] = "-nvram";
	static char nvram[] = "NVRAM.BIN";
	static char rom_option[] = "-rom";
	static char card_option[] = "-sdcard";
	char *card = SettingCard(rom);
	m_logger.Write(from, LogNotice, "The X16's card is %s", card);
	// host_audio_open, in audio.cpp, gets this option's value.
	static char sound_option[] = "-sound";
	// The length of the sound queue, in buffers of 256 samples. The sound comes out half a queue late.
	static char buffers_option[] = "-abufs";
	static char buffers[] = "16";
	static char speed_option[] = "-mhz";
	char *speed = SettingSpeed();
	m_logger.Write(from, LogNotice, "The X16 runs at %s MHz", speed);
	keymap = SettingKeyboard();
	// The network card, core/netcard.c, at $9FE0.
	static char network_option[] = "-serialcard";
	char *argv[] = { name, rom_option, rom, card_option, card, sound_option, SettingSound(),
		buffers_option, buffers, speed_option, speed, nvram_option, nvram,
		SettingNetwork() ? network_option : 0, 0 };
	int argc = sizeof argv / sizeof *argv - 1;
	if (!SettingNetwork())
		argc--;
	atexit(finish);
	int status = x16_main(argc, argv);
	m_logger.Write(from, LogNotice, "The core returned %d", status);
	// The core has closed the X16's card by now.
	if (InputRestart()) {
		ClockSave();
		m_logger.Write(from, LogNotice, "Restarting the Pi");
		RestartPi();
	}
	exit(status);
}
