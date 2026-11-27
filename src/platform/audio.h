/* audio.h - mixer de audio por software (44.100 Hz, estereo, s16).
 *
 *   canais 0..AUDIO_SE_CHANNELS-1 ........ efeitos (alocados automaticamente; o mais antigo e
 *                                           reaproveitado quando todos estao ocupados)
 *   canais AUDIO_VOICE_FIRST.. (3) ....... slots fixos de voz (os 3 AudioTrack do Android)
 *   + 1 trilha (BGM) em OGG, decodificada em streaming com stb_vorbis
 *
 * O PCM passado para os canais NAO e copiado: precisa continuar valido enquanto toca
 * (quem chama para o canal antes de liberar). Saida: audio_psp.c (thread + sceAudio) ou
 * audio_host.c (puxado a mao nos testes). */
#ifndef AUDIO_H
#define AUDIO_H
#include <stdint.h>
#include <stdbool.h>

#define AUDIO_RATE 44100
#define AUDIO_SE_CHANNELS 16
#define AUDIO_VOICE_FIRST AUDIO_SE_CHANNELS
#define AUDIO_VOICE_SLOTS 3
#define AUDIO_CHANNELS (AUDIO_SE_CHANNELS + AUDIO_VOICE_SLOTS)

bool audio_init(void);
void audio_shutdown(void);

/* Toca PCM16 intercalado (channels = 1 ou 2, qualquer taxa) num canal de efeito livre.
 * Retorna o canal ou -1. */
int  audio_play_se(const int16_t *pcm, int32_t frames, int channels, int rate, float volume);
/* Toca num canal especifico (slots de voz). */
bool audio_play_on(int ch, const int16_t *pcm, int32_t frames, int channels, int rate, float volume);
bool audio_busy(int ch);
void audio_stop(int ch);
void audio_stop_all_se(void);

/* Trilha: abre um OGG do disco e toca (loop opcional). false se o arquivo nao abrir. */
bool audio_bgm_play(const char *path, float volume, bool loop);
void audio_bgm_stop(void);
bool audio_bgm_playing(void);

/* Mistura 'frames' quadros estereo em out (uso interno dos backends e dos testes). */
void audio_mix(int16_t *out, int frames);

#endif
