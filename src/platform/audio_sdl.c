/* audio_sdl.c - PC jogavel: saida de audio do SDL3 alimentada pelo mesmo mixer do PSP (audio_mix.c),
 * 44100 Hz estereo 16 bits. O SDL chama o callback na thread de audio dele. */
#ifdef TB_SDL
#include "audio.h"
#include <SDL3/SDL.h>
#include <stdio.h>

bool audio_mixer_init(void);
void audio_mixer_shutdown(void);

static SDL_AudioStream *g_stream;

static void SDLCALL feed(void *ud, SDL_AudioStream *st, int additional, int total) {
    (void)ud; (void)total;
    int16_t buf[1024 * 2];
    int frames = additional / 4;
    while (frames > 0) {
        int n = frames > 1024 ? 1024 : frames;
        audio_mix(buf, n);
        SDL_PutAudioStreamData(st, buf, n * 4);
        frames -= n;
    }
}

bool audio_init(void) {
    if (!audio_mixer_init()) return false;
    SDL_AudioSpec spec = { SDL_AUDIO_S16LE, 2, 44100 };
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, NULL);
    if (!g_stream) { fprintf(stderr, "audio: %s (seguindo sem som)\n", SDL_GetError()); return true; }
    SDL_ResumeAudioStreamDevice(g_stream);
    return true;
}

void audio_shutdown(void) {
    if (g_stream) { SDL_DestroyAudioStream(g_stream); g_stream = NULL; }
    audio_mixer_shutdown();
}
#endif
