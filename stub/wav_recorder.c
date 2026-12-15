// Stands in for x16-emulator's wav_recorder.c. This build records no WAV file.
// The state register at $9FB6 reads 0, RECORD_WAV_PAUSE, and ignores writes.

#include "wav_recorder.h"

void
wav_recorder_shutdown()
{
}

void
wav_recorder_process(const int16_t *samples, const int num_samples)
{
}

void
wav_recorder_set(wav_recorder_command_t command)
{
}

uint8_t
wav_recorder_get_state()
{
	return RECORD_WAV_PAUSE;
}

void
wav_recorder_set_path(const char *path)
{
}
