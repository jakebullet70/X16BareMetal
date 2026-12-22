// The Pi kernel. It starts Circle's devices, logs to the screen and the serial port, mounts the
// card's first FAT partition as SD:, and runs the core. The core's stdout and stderr go to the
// screen and the serial port. From the core's first frame, the X16's picture holds the screen, and
// the log and the core's output go to the serial port only.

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
#include <circle/screen.h>
#include <circle/serial.h>
#include <circle/timer.h>
#include <circle/usb/usbhcidevice.h>
#include <SDCard/emmc.h>
#include <fatfs/ff.h>

// Writes to two devices. The logger writes each line through it to the screen and the serial
// port. Write returns the second device's count.
class CLogTee : public CDevice
{
public:
	CLogTee(CDevice *first, CDevice *second) : m_first(first), m_second(second) {}
	int Write(const void *buffer, size_t count) override;

	// Stops writing to the first device.
	void DropFirst(void) { m_first = 0; }

private:
	CDevice *m_first;
	CDevice *m_second;
};

// Gives host_frame, in video.cpp, the screen device to draw on and the tee that writes the log to
// it. The first frame takes the screen from the tee. Call it before the core runs.
void VideoAttach(CScreenDevice *screen, CLogTee *log);

// Writes one line of text in the black above the frame, in place of the last. Does nothing before
// the first frame or when the line does not fit.
void VideoStatus(const char *text);

// The usage of the modifier in bit 0 of a boot report's modifier byte. Bit n is this plus n.
#define USAGE_MODIFIERS 0xE0

// Returns the X16 key number for a USB HID usage code, or 0 for a key the X16 lacks. In keymap.cpp.
int KeyNumber(u8 usage);

// Gives host_poll, in input.cpp, the USB controller, built with plug-and-play on. Call it after
// the controller starts and before the core runs. Without it, host_poll delivers no keys.
void InputAttach(CUSBHCIDevice *usb);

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
};

#endif
