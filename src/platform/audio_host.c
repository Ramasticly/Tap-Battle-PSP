/* audio_host.c - PC: sem dispositivo de audio. O mixer e puxado a mao pelos testes
 * (audio_mix), ou por audio_host_dump para gravar um WAV. */
#ifndef __PSP__
#include "audio.h"
#include <stdio.h>

bool audio_mixer_init(void);
void audio_mixer_shutdown(void);

bool audio_init(void) { return audio_mixer_init(); }
void audio_shutdown(void) { audio_mixer_shutdown(); }

/* Mistura 'frames' quadros e grava num WAV estereo de 44.100 Hz. */
bool audio_host_dump(const char *path, int frames) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    uint32_t bytes = (uint32_t)frames * 4;
    uint8_t h[44] = { 'R','I','F','F', 0,0,0,0, 'W','A','V','E', 'f','m','t',' ', 16,0,0,0, 1,0, 2,0,
                      0x44,0xAC,0,0, 0x10,0xB1,0x02,0, 4,0, 16,0, 'd','a','t','a', 0,0,0,0 };
    uint32_t riff = bytes + 36;
    for (int i = 0; i < 4; i++) { h[4 + i] = (uint8_t)(riff >> (8 * i)); h[40 + i] = (uint8_t)(bytes >> (8 * i)); }
    fwrite(h, 1, 44, f);
    int16_t buf[1024 * 2];
    while (frames > 0) {
        int n = frames > 1024 ? 1024 : frames;
        audio_mix(buf, n);
        fwrite(buf, 4, (size_t)n, f);   /* little-endian no PC */
        frames -= n;
    }
    fclose(f);
    return true;
}
#endif
