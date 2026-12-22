// The Pi kernel. It starts Circle's devices, logs to the screen and the serial port, mounts the
// card's first FAT partition as SD:, and runs the core. The core's stdout and stderr go to the
// screen and the serial port.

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
#include <SDCard/emmc.h>
#include <fatfs/ff.h>

// Writes to two devices. The logger writes each line through it to the screen and the serial
// port.
class CLogTee : public CDevice
{
public:
	CLogTee(CDevice *first, CDevice *second) : m_first(first), m_second(second) {}
	int Write(const void *buffer, size_t count) override;

private:
	CDevice *m_first;
	CDevice *m_second;
};

class CKernel
{
public:
	CKernel(void);

	// Starts the devices in Circle's order. Returns false when one fails.
	bool Initialize(void);

	// Mounts the card, reads the ROM and runs the core with the speed limit off.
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
	CEMMCDevice m_emmc;
	FATFS m_fs;
	CConsole m_console;
};

#endif
