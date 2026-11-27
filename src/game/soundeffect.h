/* soundeffect.h - port de SoundEffect.java (singleton) sobre o mixer (platform/audio.h).
 *
 *   load/playSE/stopSE ............ SoundPool do Android: efeitos se_NN (ate 79), sobrepostos
 *   loadAudioTrack/playAudio ...... 3 AudioTrack: vozes dos personagens, PCM 16 bits mono 22050 Hz
 *                                   lido do byte 44 em diante (cabecalho ignorado, como no original)
 *   playBgm/stopBgm ............... MediaPlayer: trilha bgm_NN.ogg com loop opcional
 *
 * Arquivos: load(name) procura <name>.wav (saida do conversor) e, se nao houver, <name>.ogg;
 * playBgm(name) usa <name>.ogg. Tudo em assets/. */
#ifndef SOUNDEFFECT_H
#define SOUNDEFFECT_H
#include <stdint.h>
#include <stdbool.h>

void SoundEffect_dispose(void);
/* Retorna o indice do efeito ou -1. */
int  SoundEffect_load(const char *name);
void SoundEffect_playSE(int no, float volume);
void SoundEffect_stopSE(void);
/* data: array Java (JLEN) com o WAV inteiro. Copiado. Retorna ++audio_count ou -1. */
int  SoundEffect_loadAudioTrack(const int8_t *data);
void SoundEffect_releaseAudio(void);
void SoundEffect_playAudio(int no, float volume);
void SoundEffect_stopAudio(void);
void SoundEffect_playBgm(const char *name, float volume, bool loop);
void SoundEffect_stopBgm(void);

#endif
