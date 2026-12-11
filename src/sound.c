#include <gb/gb.h>
#include <gb/hardware.h>
#include "sound.h"

/* Soft triangle-ish waveform for channel 3 */
static const uint8_t wave[16] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
                                 0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10};

void sound_init(void) {
    uint8_t i;
    NR52_REG = 0x80;
    NR51_REG = 0xFF;
    NR50_REG = 0x77;
    NR30_REG = 0x00;
    for (i = 0; i < 16u; i++) (&AUD3WAVE[0])[i] = wave[i];
}

/* Start-up chord: three notes with a slow decay.
 * Register value = 2048 - 131072 / freq (channels 1 and 2),
 * 2048 - 65536 / freq (channel 3). */
void sound_chime(void) {
    /* Channel 1: C5 (1797) */
    NR10_REG = 0x00;
    NR11_REG = 0x80;
    NR12_REG = 0xF4;
    NR13_REG = 0x05;
    NR14_REG = 0x87;
    /* Channel 2: G5 (1881) */
    NR21_REG = 0x80;
    NR22_REG = 0xC4;
    NR23_REG = 0x59;
    NR24_REG = 0x87;
    /* Channel 3: E5 (1949), stops after ~1s via length counter */
    NR30_REG = 0x80;
    NR31_REG = 0x00;
    NR32_REG = 0x40;
    NR33_REG = 0x9D;
    NR34_REG = 0xC7;
}

void sound_click(void) {
    NR41_REG = 0x3A;
    NR42_REG = 0x61;
    NR43_REG = 0x22;
    NR44_REG = 0xC0;
}
