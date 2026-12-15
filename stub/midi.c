// Stands in for x16-emulator's midi.c. This build has no MIDI card and no synth.
// The card's registers read as open bus, $9F, and ignore writes. The card raises no IRQ.
// midi_synth_render fills its buffer with silence; audio.c mixes that buffer.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "midi.h"

bool fs_midi_in_connect = false;

void
midi_init(void)
{
	fprintf(stderr, "No MIDI support.\n");
}

void
midi_load_sf2(uint8_t *filename)
{
}

void
midi_synth_render(int16_t *buf, int len)
{
	memset(buf, 0, len * 2 * sizeof(int16_t));
}

void
midi_serial_init(void)
{
}

void
midi_serial_step(int clocks)
{
}

uint8_t
midi_serial_read(uint8_t reg, bool debugOn)
{
	return 0x9f;
}

void
midi_serial_write(uint8_t reg, uint8_t val)
{
}

bool
midi_serial_irq(void)
{
	return false;
}
