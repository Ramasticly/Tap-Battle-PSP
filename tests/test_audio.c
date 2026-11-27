/* test_audio.c - mixer (platform/audio_mix.c) + SoundEffect portado.
 * Uso: TB_ASSETS=<pasta com bgm_01.ogg e se_02.ogg> TB_DATA=<pasta> build/host/test_audio [saida.wav]
 * Os WAVs de efeito/voz sao gerados pelo proprio teste. */
#include "platform/plat.h"
#include "platform/audio.h"
#include "game/soundeffect.h"
#include "game/jrt.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

bool audio_host_dump(const char *path, int frames);

/* WAV PCM16 com um seno */
static uint8_t *make_wav(int rate, int ch, int frames, int amp, double hz, int32_t *len) {
    *len = 44 + frames * ch * 2;
    uint8_t *b = (uint8_t *)calloc(1, (size_t)*len);
    uint32_t bytes = (uint32_t)frames * ch * 2, riff = bytes + 36, br = (uint32_t)rate * ch * 2;
    memcpy(b, "RIFF", 4); memcpy(b + 8, "WAVEfmt ", 8); memcpy(b + 36, "data", 4);
    for (int i = 0; i < 4; i++) { b[4 + i] = (uint8_t)(riff >> 8 * i); b[24 + i] = (uint8_t)((uint32_t)rate >> 8 * i);
                                  b[28 + i] = (uint8_t)(br >> 8 * i); b[40 + i] = (uint8_t)(bytes >> 8 * i); }
    b[16] = 16; b[20] = 1; b[22] = (uint8_t)ch; b[32] = (uint8_t)(ch * 2); b[34] = 16;
    for (int i = 0; i < frames; i++)
        for (int c = 0; c < ch; c++) {
            int16_t v = (int16_t)(amp * sin(2 * M_PI * hz * i / rate));
            b[44 + (i * ch + c) * 2] = (uint8_t)v;
            b[45 + (i * ch + c) * 2] = (uint8_t)(v >> 8);
        }
    return b;
}

/* Mistura 'frames' e devolve o pico e o ultimo quadro com som (> limiar). */
static int16_t buf[44100 * 2 * 3];
static void render(int frames, int *peak, int *last_loud, int *longest_silence) {
    audio_mix(buf, frames);
    *peak = 0; *last_loud = -1;
    int run = 0, worst = 0;
    for (int i = 0; i < frames; i++) {
        int a = abs(buf[i * 2]) > abs(buf[i * 2 + 1]) ? abs(buf[i * 2]) : abs(buf[i * 2 + 1]);
        if (a > *peak) *peak = a;
        if (a > 200) { *last_loud = i; run = 0; } else if (++run > worst) worst = run;
    }
    if (longest_silence) *longest_silence = worst;
}

int main(int argc, char **argv) {
    plat_init();
    CHECK(audio_init());
    int peak, last, sil;

    /* --- efeito a 22050 Hz mono, 0,2 s: deve durar 8820 quadros a 44100 --- */
    int32_t n;
    uint8_t *w = make_wav(22050, 1, 4410, 10000, 440, &n);
    CHECK(plat_write_file(plat_path(plat_assets_dir(), "se_00.wav"), w, n));
    free(w);
    w = make_wav(44100, 2, 4410, 8000, 880, &n);
    CHECK(plat_write_file(plat_path(plat_assets_dir(), "se_01.wav"), w, n));
    free(w);
    CHECK(SoundEffect_load("se_00") == 0);
    CHECK(SoundEffect_load("se_01") == 1);
    CHECK(SoundEffect_load("se_02") == 2);          /* so existe .ogg: decodificado na hora */
    CHECK(SoundEffect_load("nao_existe") == -1);

    SoundEffect_playSE(0, 1.0f);
    render(44100 / 2, &peak, &last, NULL);
    CHECK(peak > 9500 && peak <= 10001);
    CHECK(last > 8700 && last < 8830);

    SoundEffect_playSE(0, 0.5f);                    /* volume escala o sinal */
    render(44100 / 2, &peak, &last, NULL);
    CHECK(peak > 4700 && peak < 5100);

    SoundEffect_playSE(1, 1.0f);
    SoundEffect_stopSE();                           /* nao corta o som (igual ao original) */
    render(44100 / 2, &peak, &last, NULL);
    CHECK(peak > 7500);
    CHECK(last > 4300 && last < 4420);

    SoundEffect_playSE(2, 1.0f);                    /* ogg 0,5 s a 22050 */
    render(44100, &peak, &last, NULL);
    CHECK(peak > 3000);
    CHECK(last > 44100 * 45 / 100 && last < 44100 * 6 / 10);

    /* --- vozes: 3 slots; a 4a chamada nao toca --- */
    for (int i = 0; i < 4; i++) {
        w = make_wav(22050, 1, 11025, 8000, 300 + 100 * i, &n);   /* 0,5 s */
        int8_t *arr = JNEW(int8_t, n);
        memcpy(arr, w, (size_t)n);
        CHECK(SoundEffect_loadAudioTrack(arr) == i + 1);
        jarr_free(arr);
        free(w);
    }
    for (int i = 0; i < 4; i++) SoundEffect_playAudio(i, 1.0f);
    CHECK(audio_busy(AUDIO_VOICE_FIRST) && audio_busy(AUDIO_VOICE_FIRST + 1) && audio_busy(AUDIO_VOICE_FIRST + 2));
    render(44100 * 6 / 10, &peak, &last, NULL);
    CHECK(peak > 16000);                            /* 3 senos somados */
    CHECK(last > 22000 && last < 22100);            /* 11025 quadros a 22050 = 22050 a 44100 */
    CHECK(!audio_busy(AUDIO_VOICE_FIRST));
    SoundEffect_playAudio(3, 1.0f);                 /* agora ha slot livre */
    CHECK(audio_busy(AUDIO_VOICE_FIRST) || audio_busy(AUDIO_VOICE_FIRST + 1) || audio_busy(AUDIO_VOICE_FIRST + 2));
    SoundEffect_releaseAudio();                     /* para as vozes antes de liberar os dados */
    render(1000, &peak, &last, NULL);
    CHECK(peak == 0);

    /* --- trilha: 0,3 s em loop -> sem lacuna; sem loop -> silencio depois do fim --- */
    SoundEffect_playBgm("bgm_01", 1.0f, true);
    CHECK(audio_bgm_playing());
    render(44100 * 2, &peak, &last, &sil);
    CHECK(peak > 2500);                             /* o proprio arquivo tem pico 2984 */
    CHECK(last > 44100 * 2 - 50);                   /* tocou ate o fim do trecho */
    CHECK(sil < 40);                                /* nenhuma lacuna nas emendas do loop */
    SoundEffect_stopBgm();
    CHECK(!audio_bgm_playing());
    SoundEffect_playBgm("bgm_01", 1.0f, false);
    render(44100, &peak, &last, NULL);
    CHECK(last > 44100 * 25 / 100 && last < 44100 * 35 / 100);
    CHECK(!audio_bgm_playing());
    SoundEffect_playBgm("nao_existe", 1.0f, true);  /* arquivo ausente: nada toca, sem travar */
    CHECK(!audio_bgm_playing());

    /* amostra audivel: trilha + efeitos + vozes */
    if (argc > 1) {
        SoundEffect_playBgm("bgm_01", 0.6f, true);
        SoundEffect_playSE(0, 1.0f);
        audio_host_dump(argv[1], 44100 * 2);
        SoundEffect_stopBgm();
    }

    SoundEffect_dispose();
    audio_shutdown();
    printf(fails ? "%d falha(s)\n" : "OK: todos os testes de audio passaram\n", fails);
    return fails ? 1 : 0;
}
