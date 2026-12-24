// The drop folders: DropFolders. A folder in the root of the Pi's card, such as X16, holds files for the card
// image of the same name, X16.IMG. They go into the image when the Pi starts, before the X16 runs.
//
// FatFs reads the Pi's card, and it also reads and writes an image on that card, through CImage.
//
// A file goes into the image as DROP.TMP, is read back, and then gets its name. Only then is it deleted from
// the folder. When the power goes, the file is still in the folder, and the next start copies it again.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <circle/device.h>
#include <circle/devicenameservice.h>
#include <circle/logger.h>
#include <fatfs/ff.h>
#include <fatfs/diskio.h>
#include "kernel.h"

// FatFs looks for its drive NVME: under this device name. The kernel has no driver for a real one.
#define IMAGE_DEVICE "nvme1"
#define IMAGE_DRIVE "NVME:"
#define CARD_DRIVE "SD:"
#define TEMPORARY IMAGE_DRIVE "/DROP.TMP"
#define IMAGE_EXTENSION ".IMG"

#define SECTOR 512
#define CHUNK 65536		// The bytes that one read or write takes, a multiple of SECTOR.
#define PATH_SIZE 512
#define MORE_RUNS 256		// How many a list of runs grows by.
#define MAX_SHOWN 5		// The files that stay in one folder and get a line of their own.

// FatFs takes an image with fewer clusters for FAT16, and does not mount it.
#define LEAST_SIZE (65526ULL * SECTOR)

static const char from[] = "drop";

static char source[PATH_SIZE];	// The file or folder at hand, as in SD:/X16/DEMOS/HELLO.PRG.
static char target[PATH_SIZE];	// Its place in the image, as in NVME:/DEMOS/HELLO.PRG.
static FILINFO entry;		// What next_entry found last.
static FATFS drive;		// The image.
static u8 *data;		// CHUNK bytes each.
static u8 *data_back;
static unsigned copied;		// The files of this folder that are in the image now,
static unsigned left;		// and those that stay in the folder.

// Sectors of the image that follow each other on the Pi's card too.
struct run
{
	u32 image;		// The first one in the image,
	LBA_t card;		// and its place on the Pi's card.
	u32 count;
};

// An image file on the Pi's card as a block device of Circle.
//
// It reads and writes the sectors of the file by itself. With f_lseek, each step back in the image starts at
// the file's first cluster again, and reads the file table of the Pi's card up to the place.
class CImage : public CDevice
{
public:
	~CImage(void)
	{
		free(m_runs);
		f_close(&m_file);
	}

	// Call it once, before any other call. Returns false when the file cannot be opened to write.
	bool Open(const char *path)
	{
		return f_open(&m_file, path, FA_READ | FA_WRITE) == FR_OK && FindRuns();
	}

	// Trap: FatFs does not look at what Seek returns, so Read and Write find a wrong place by themselves.
	u64 Seek(u64 offset) override { return m_offset = offset; }
	u64 GetSize(void) const override { return f_size(&m_file); }

	// Both take whole sectors, and return count, or -1 when they cannot do all of it.
	int Read(void *buffer, size_t count) override { return Transfer(false, (u8 *)buffer, count); }
	int Write(const void *buffer, size_t count) override { return Transfer(true, (u8 *)buffer, count); }

private:
	// Fills m_runs. Returns false when it cannot.
	bool FindRuns(void)
	{
		FATFS *fs = m_file.obj.fs;
		// Trap: f_lseek past the end of a file that is open for writing makes the file longer.
		u32 sectors = GetSize() / SECTOR;
		for (u32 at = 0; at < sectors; at += fs->csize) {
			// One sector on, m_file.clust is the cluster that holds the sector at.
			if (f_lseek(&m_file, (FSIZE_t)(at + 1) * SECTOR) != FR_OK)
				return false;
			LBA_t card = fs->database + (LBA_t)(m_file.clust - 2) * fs->csize;
			u32 count = sectors - at < fs->csize ? sectors - at : fs->csize;
			if (m_run_count) {
				struct run *last = m_runs + m_run_count - 1;
				if (last->card + last->count == card) {
					last->count += count;
					continue;
				}
			}
			if (m_run_count % MORE_RUNS == 0) {
				void *more = realloc(m_runs, (m_run_count + MORE_RUNS) * sizeof *m_runs);
				if (!more)
					return false;
				m_runs = (struct run *)more;
			}
			m_runs[m_run_count++] = { at, card, count };
		}
		return true;
	}

	// Reads or writes the count bytes at m_offset, one run after the other.
	int Transfer(bool write, u8 *buffer, size_t count)
	{
		BYTE card = m_file.obj.fs->pdrv;
		u32 at = m_offset / SECTOR;
		u32 left = count / SECTOR;
		for (unsigned i = 0; i < m_run_count && left; i++) {
			struct run *run = m_runs + i;
			if (at < run->image || at >= run->image + run->count)
				continue;
			u32 skip = at - run->image;
			u32 sectors = run->count - skip < left ? run->count - skip : left;
			DRESULT result = write ? disk_write(card, buffer, run->card + skip, sectors) :
				disk_read(card, buffer, run->card + skip, sectors);
			if (result != RES_OK)
				return -1;
			at += sectors;
			left -= sectors;
			buffer += (size_t)sectors * SECTOR;
		}
		return left ? -1 : (int)count;
	}

	FIL m_file = {};
	struct run *m_runs = 0;
	unsigned m_run_count = 0;
	u64 m_offset = 0;
};

// Adds a slash and name to path, source or target. Returns false, with path as it was, when that is too long.
static bool
add_name(char *path, const char *name)
{
	size_t length = strlen(path);
	if (length + 1 + strlen(name) >= PATH_SIZE)
		return false;
	path[length] = '/';
	strcpy(path + length + 1, name);
	return true;
}

// Puts the next file or folder of dir in entry. Returns false at the end. It leaves out the files that Windows
// and macOS make by themselves.
static bool
next_entry(DIR *dir)
{
	while (f_readdir(dir, &entry) == FR_OK && entry.fname[0])
		if (entry.fname[0] != '.' && strcasecmp(entry.fname, "Thumbs.db") != 0 &&
		    strcasecmp(entry.fname, "desktop.ini") != 0)
			return true;
	return false;
}

// Returns true when the folder in source holds a file, also in a folder inside it. Changes entry.
static bool
has_files(void)
{
	DIR dir;
	if (f_opendir(&dir, source) != FR_OK)
		return false;
	size_t end = strlen(source);
	bool found = false;
	while (!found && next_entry(&dir)) {
		// move_folder reports a path that is too long.
		found = !(entry.fattrib & AM_DIR) || !add_name(source, entry.fname) || has_files();
		source[end] = 0;
	}
	f_closedir(&dir);
	return found;
}

// Counts name, in the folder source, as one that stays there, and logs why.
static void
stays(const char *name, const char *why)
{
	if (++left <= MAX_SHOWN)
		CLogger::Get()->Write(from, LogWarning, "%s/%s stays there: %s", source + strlen(CARD_DRIVE "/"),
			name, why);
}

// Copies the file in source to TEMPORARY. Returns why it failed, or 0.
static const char *
write_file(void)
{
	FIL in, out;
	if (f_open(&in, source, FA_READ) != FR_OK)
		return "it cannot be read";
	if (f_open(&out, TEMPORARY, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) {
		f_close(&in);
		return "the image cannot be written";
	}
	const char *failed = 0;
	UINT got, done;
	do {
		if (f_read(&in, data, CHUNK, &got) != FR_OK)
			failed = "it cannot be read";
		else if (got && (f_write(&out, data, got, &done) != FR_OK || done != got))
			failed = "the image is full or cannot be written";
	} while (!failed && got == CHUNK);
	f_close(&in);
	if (f_close(&out) != FR_OK && !failed)
		failed = "the image cannot be written";
	return failed;
}

// Returns true when TEMPORARY holds the same bytes as the file in source.
static bool
same_file(void)
{
	FIL in, back;
	if (f_open(&in, source, FA_READ) != FR_OK)
		return false;
	if (f_open(&back, TEMPORARY, FA_READ) != FR_OK) {
		f_close(&in);
		return false;
	}
	bool same;
	UINT got, got_back;
	do
		same = f_read(&in, data, CHUNK, &got) == FR_OK &&
			f_read(&back, data_back, CHUNK, &got_back) == FR_OK && got == got_back &&
			memcmp(data, data_back, got) == 0;
	while (same && got == CHUNK);
	f_close(&in);
	f_close(&back);
	return same;
}

// Moves the file in source, which entry describes, to target. Returns why it stays, or 0.
static const char *
move_file(void)
{
	FILINFO old;
	FRESULT found = f_stat(target, &old);
	if (found != FR_OK && found != FR_NO_FILE)
		return "the image does not take that name";
	if (found == FR_OK && (old.fattrib & AM_DIR))
		return "the image has a folder of that name";
	if (found == FR_OK && (old.fattrib & AM_RDO))
		return "the image has a read-only file of that name";

	DWORD clusters;
	FATFS *mounted;
	if (f_getfree(IMAGE_DRIVE, &clusters, &mounted) != FR_OK)
		return "the image cannot be read";
	if (entry.fsize > (u64)clusters * drive.csize * SECTOR)
		return "the image has no room for it";

	const char *failed = write_file();
	if (!failed && !same_file())
		failed = "it does not read back the same";
	if (!failed && (f_utime(TEMPORARY, &entry) != FR_OK || (found == FR_OK && f_unlink(target) != FR_OK) ||
	    f_rename(TEMPORARY, target) != FR_OK))
		failed = "the image cannot be written";
	if (failed) {
		f_unlink(TEMPORARY);
		return failed;
	}

	copied++;
	if (entry.fattrib & AM_RDO)
		f_chmod(source, 0, AM_RDO);
	return f_unlink(source) == FR_OK ? 0 : "it is in the image, but it cannot be deleted here";
}

// Makes the folder target in the image. Returns false when it is not there after that.
static bool
make_folder(void)
{
	FILINFO info;
	return f_mkdir(target) == FR_OK || (f_stat(target, &info) == FR_OK && (info.fattrib & AM_DIR));
}

// Moves the files in the folder source to the folder target, with the folders inside it. A folder without a
// file in it stays where it is.
static void
move_folder(void)
{
	DIR dir;
	if (f_opendir(&dir, source) != FR_OK)
		return;
	size_t source_end = strlen(source);
	size_t target_end = strlen(target);
	while (next_entry(&dir)) {
		const char *name = entry.fname;
		const char *why = 0;
		if (!add_name(source, name) || !add_name(target, name)) {
			why = "the path is too long";
			source[source_end] = 0;
		}
		else if (!(entry.fattrib & AM_DIR))
			why = move_file();
		else if (has_files()) {
			if (make_folder())
				move_folder();
			else
				why = "the image cannot get a folder of that name";
			f_unlink(source);	// Fails when something is left in it.
			// has_files has changed entry. The name is still in source, after the end set below.
			name = source + source_end + 1;
		}
		source[source_end] = target[target_end] = 0;
		if (why)
			stays(name, why);
	}
	f_closedir(&dir);
}

// Mounts image as IMAGE_DRIVE. Returns why it failed, or 0.
static const char *
mount(CImage *image)
{
	FRESULT result = f_mount(&drive, IMAGE_DRIVE, 1);
	if (result == FR_NO_FILESYSTEM && image->GetSize() < LEAST_SIZE)
		return "it is too small for that, an image needs 64 MB";
	if (result != FR_OK)
		return "it is not a card image with FAT32";
	// An image that lost its end mounts too.
	if (((u64)drive.database + (u64)(drive.n_fatent - 2) * drive.csize) * SECTOR > image->GetSize())
		return "a part of it is missing";
	// Trap: the image stores a count of its free clusters, which can be wrong. An impossible count has
	// f_getfree count them.
	drive.free_clst = 0xFFFFFFFF;
	return 0;
}

// Gives the file path on the Pi's card the date of now. CImage writes without f_write, which would do that.
static void
set_date(const char *path)
{
	DWORD now = get_fattime();
	FILINFO info;
	info.fdate = now >> 16;
	info.ftime = now;
	f_utime(path, &info);
}

// Moves the files in the folder source into the image file called name.
static void
fill_image(const char *name)
{
	CLogger *log = CLogger::Get();
	const char *folder = source + strlen(CARD_DRIVE "/");
	log->Write(from, LogNotice, "Copying the folder %s into %s. Leave the Pi on.", folder, name);

	CImage image;
	if (!image.Open(name)) {
		log->Write(from, LogWarning, "%s: it cannot be opened to write", name);
		return;
	}
	CDeviceNameService::Get()->AddDevice(IMAGE_DEVICE, &image, TRUE);
	const char *failed = mount(&image);
	if (failed)
		log->Write(from, LogWarning, "%s: %s", name, failed);
	else {
		data = new u8[CHUNK];
		data_back = new u8[CHUNK];
		copied = left = 0;
		strcpy(target, IMAGE_DRIVE);
		move_folder();
		delete[] data;
		delete[] data_back;
		if (copied)
			set_date(name);

		DWORD clusters = 0;
		FATFS *mounted;
		f_getfree(IMAGE_DRIVE, &clusters, &mounted);
		log->Write(from, LogNotice, "%s: %u file%s copied, %u MB free", name, copied,
			copied == 1 ? "" : "s", (unsigned)((u64)clusters * drive.csize * SECTOR >> 20));
		if (left > MAX_SHOWN)
			log->Write(from, LogWarning, "%s: %u files stay in the folder %s", name, left, folder);
	}
	f_unmount(IMAGE_DRIVE);
	CDeviceNameService::Get()->RemoveDevice(IMAGE_DEVICE, TRUE);
}

void
DropFolders(void)
{
	DIR dir;
	if (f_opendir(&dir, CARD_DRIVE "/") != FR_OK)
		return;
	while (next_entry(&dir)) {
		if (!(entry.fattrib & AM_DIR))
			continue;
		char path[sizeof entry.fname + sizeof IMAGE_EXTENSION];
		snprintf(path, sizeof path, "%s" IMAGE_EXTENSION, entry.fname);
		strcpy(source, CARD_DRIVE);
		add_name(source, entry.fname);
		FILINFO image;
		if (f_stat(path, &image) == FR_OK && !(image.fattrib & AM_DIR) && has_files())
			fill_image(path);
	}
	f_closedir(&dir);
}
