// The X16's card images as drives of the Pi: DropFolders. It mounts X16.IMG and logs its free space.
// docs/DROP.md has the plan for the folders whose files go into an image.
//
// FatFs reads the Pi's card, and it also reads an image on that card, through CImage. A read of the image is
// then a read of a file inside FatFs. FatFs has a lock for each drive, so the two do not wait for each other.

#include <circle/device.h>
#include <circle/devicenameservice.h>
#include <circle/logger.h>
#include <fatfs/ff.h>
#include "kernel.h"

// FatFs looks for its drive NVME: under this device name. The kernel has no driver for a real one.
#define IMAGE_DEVICE "nvme1"
#define IMAGE_DRIVE "NVME:"

#define IMAGE_NAME "X16.IMG"
#define SECTORS_PER_MB 2048

static const char from[] = "drop";

// An image file on the Pi's card as a block device of Circle.
class CImage : public CDevice
{
public:
	~CImage(void) { f_close(&m_file); }

	// Opens the image to read it. Call it once, before any other call.
	FRESULT Open(const char *path) { return f_open(&m_file, path, FA_READ); }

	// Trap: FatFs does not look at what Seek returns, so Read finds a wrong place by itself.
	u64 Seek(u64 offset) override { return m_offset = offset; }
	u64 GetSize(void) const override { return f_size(&m_file); }

	// Returns count, or -1 when it cannot read all of it.
	int Read(void *buffer, size_t count) override
	{
		UINT done;
		if (m_offset + count > GetSize() || f_lseek(&m_file, m_offset) != FR_OK ||
		    f_read(&m_file, buffer, count, &done) != FR_OK || done != count)
			return -1;
		m_offset += count;
		return count;
	}

private:
	FIL m_file = {};
	u64 m_offset = 0;
};

void
DropFolders(void)
{
	CLogger *log = CLogger::Get();
	CImage image;
	FRESULT result = image.Open(IMAGE_NAME);
	if (result == FR_NO_FILE)
		return;

	CDeviceNameService::Get()->AddDevice(IMAGE_DEVICE, &image, TRUE);
	FATFS drive;
	FATFS *mounted;
	DWORD clusters;
	if (result == FR_OK)
		result = f_mount(&drive, IMAGE_DRIVE, 1);
	if (result == FR_OK)
		result = f_getfree(IMAGE_DRIVE, &clusters, &mounted);
	if (result == FR_OK)
		log->Write(from, LogNotice, "%s: %u of %u MB free", IMAGE_NAME,
			(unsigned)((u64)clusters * drive.csize / SECTORS_PER_MB),
			(unsigned)((u64)(drive.n_fatent - 2) * drive.csize / SECTORS_PER_MB));
	else
		log->Write(from, LogWarning, "%s: cannot use it, FatFs error %u", IMAGE_NAME, result);
	f_unmount(IMAGE_DRIVE);
	CDeviceNameService::Get()->RemoveDevice(IMAGE_DEVICE, TRUE);
}
