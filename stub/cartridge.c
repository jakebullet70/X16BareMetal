// Stands in for x16-emulator's cartridge.c. This build loads no cartridge.
// CART stays NULL, so memory.c reads open bus from ROM banks 32 to 255.
// cartridge_load fails, so main.c prints "Cannot open" and exits.

#include "cartridge.h"

uint8_t *CART = NULL;

bool
cartridge_load(const char *cartridge_file, bool randomize)
{
	return false;
}

void
cartridge_unload()
{
}

void
cartridge_new()
{
}

bool
cartridge_define_bank_range(uint8_t start_bank, uint8_t end_bank, uint8_t bank_type)
{
	return false;
}

bool
cartridge_import_files(char **bin_files, int num_files, uint8_t start_bank, uint8_t bank_type, uint8_t fill_value)
{
	return false;
}

bool
cartridge_save_nvram()
{
	return false;
}

uint8_t
cartridge_read(uint16_t address, uint8_t bank)
{
	return 0;
}

void
cartridge_write(uint16_t address, uint8_t bank, uint8_t value)
{
}
