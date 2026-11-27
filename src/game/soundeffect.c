/* soundeffect.c - port de SoundEffect.java (ver soundeffect.h). */
#include "soundeffect.h"
#include "jrt.h"
#include "../platform/audio.h"
#include "../platform/plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SE_MAX 79            /* SoundPool(79, ...) e o limite de load() */
#define WAVE_MAX 40          /* byte[40][] wave */
#define AUDIO_MAX 3          /* 3 AudioTrack */
#define VOICE_RATE 22050     /* new AudioTrack(3, 22050, MONO, PCM_16BIT, ...) */

typedef struct { int16_t *pcm; int32_t frames; int channels; int rate; } Pcm;

static struct {
    Pcm se[SE_MAX];
    int sound_count;
    int play_id;
    int16_t *wave[WAVE_MAX];        /* PCM das vozes (copia dos bytes a partir do offset 44) */
    int32_t wave_frames[WAVE_MAX];
    int audio_count;
    int audio_play_index;
    bool at_created;                /* "this.at != null" */
} S = { .play_id = -1 };

/* stb_vorbis esta compilado em audio_mix.c; aqui so a funcao de decodificacao inteira. */
extern int stb_vorbis_decode_memory(const unsigned char *mem, int len, int *channels, int *sample_rate, short **output);

static int16_t rd16(const uint8_t *p) { return (int16_t)(p[0] | p[1] << 8); }
static int32_t rd32(const uint8_t *p) { return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24); }

/* WAV PCM 16 bits -> Pcm (copia). */
static bool parse_wav(const uint8_t *b, int32_t n, Pcm *out) {
    if (n < 12 || memcmp(b, "RIFF", 4) != 0 || memcmp(b + 8, "WAVE", 4) != 0) return false;
    int fmt = 0, ch = 0, rate = 0, bits = 0;
    for (int32_t p = 12; p + 8 <= n;) {
        int32_t len = rd32(b + p + 4);
        if (len < 0) break;
        if (memcmp(b + p, "fmt ", 4) == 0 && p + 24 <= n) {
            fmt = rd16(b + p + 8); ch = rd16(b + p + 10); rate = rd32(b + p + 12); bits = rd16(b + p + 22);
        } else if (memcmp(b + p, "data", 4) == 0) {
            if (fmt != 1 || bits != 16 || (ch != 1 && ch != 2)) return false;
            int32_t bytes = len < n - (p + 8) ? len : n - (p + 8);
            out->channels = ch;
            out->rate = rate;
            out->frames = bytes / (2 * ch);
            out->pcm = (int16_t *)malloc((size_t)out->frames * ch * 2 + 2);
            if (!out->pcm) return false;
            for (int32_t i = 0; i < out->frames * ch; i++) out->pcm[i] = rd16(b + p + 8 + i * 2);
            return true;
        }
        p += 8 + len + (len & 1);
    }
    return false;
}

static bool load_pcm(const char *name, Pcm *out) {
    char fn[96];
    int32_t n;
    snprintf(fn, sizeof fn, "%s.wav", name);
    uint8_t *b = plat_read_file(plat_path(plat_assets_dir(), fn), &n);
    if (b) {
        bool ok = parse_wav(b, n, out);
        free(b);
        if (!ok) LOGI("SoundEffect", "%s: WAV nao suportado", fn);
        return ok;
    }
    snprintf(fn, sizeof fn, "%s.ogg", name);
    b = plat_read_file(plat_path(plat_assets_dir(), fn), &n);
    if (!b) return false;
    short *pcm = NULL;
    int ch = 0, rate = 0;
    int frames = stb_vorbis_decode_memory(b, n, &ch, &rate, &pcm);
    free(b);
    if (frames <= 0 || !pcm) return false;
    out->pcm = pcm;
    out->frames = frames;
    out->channels = ch >= 2 ? 2 : 1;
    if (ch > 2) {   /* mistura para estereo: fica so com os 2 primeiros canais */
        for (int i = 0; i < frames; i++) { pcm[i * 2] = pcm[i * ch]; pcm[i * 2 + 1] = pcm[i * ch + 1]; }
    }
    out->rate = rate;
    return true;
}

void SoundEffect_dispose(void) {
    audio_stop_all_se();
    for (int i = 0; i < S.sound_count; i++) { free(S.se[i].pcm); S.se[i].pcm = NULL; }
    S.sound_count = 0;
    S.play_id = -1;
    SoundEffect_stopBgm();
    SoundEffect_stopAudio();
    SoundEffect_releaseAudio();
    S.at_created = false;
}

int SoundEffect_load(const char *name) {
    if (S.sound_count >= SE_MAX) return -1;
    Pcm p;
    if (!load_pcm(name, &p)) { LOGI("SoundEffect", "efeito ausente: %s", name); return -1; }
    S.se[S.sound_count] = p;
    return S.sound_count++;
}

void SoundEffect_playSE(int no, float volume) {
    if (no < 0 || no >= S.sound_count) return;
    const Pcm *p = &S.se[no];
    S.play_id = audio_play_se(p->pcm, p->frames, p->channels, p->rate, volume);
}

void SoundEffect_stopSE(void) {
    /* Como no original: so esquece o id, o som continua. */
    if (S.play_id != -1) S.play_id = -1;
}

int SoundEffect_loadAudioTrack(const int8_t *data) {
    if (S.audio_count >= WAVE_MAX) return -1;   /* Java: ArrayIndexOutOfBounds -> catch -> -1 */
    S.at_created = true;
    int32_t len = JLEN(data);
    int32_t frames = len > 44 ? (len - 44) / 2 : 0;
    int16_t *pcm = (int16_t *)malloc((size_t)frames * 2 + 2);
    if (!pcm) return -1;
    for (int32_t i = 0; i < frames; i++) pcm[i] = rd16((const uint8_t *)data + 44 + i * 2);
    S.wave[S.audio_count] = pcm;
    S.wave_frames[S.audio_count] = frames;
    return ++S.audio_count;
}

void SoundEffect_releaseAudio(void) {
    /* No Java as vozes que estao tocando seguem ate o fim (o GC mantem os dados). Aqui os dados sao
     * liberados, entao os slots de voz param antes. */
    SoundEffect_stopAudio();
    for (int i = 0; i < WAVE_MAX; i++) { free(S.wave[i]); S.wave[i] = NULL; }
    S.audio_count = 0;
}

/* getAudioIndex(): proximo slot parado, em rodizio. */
static int get_audio_index(void) {
    if (!S.at_created) return -1;
    for (int i = 0; i < AUDIO_MAX; i++) {
        int index = (S.audio_play_index + i) % AUDIO_MAX;
        if (!audio_busy(AUDIO_VOICE_FIRST + index)) {
            S.audio_play_index++;
            return index;
        }
    }
    return -1;
}

void SoundEffect_playAudio(int no, float volume) {
    if (no < 0 || no >= S.audio_count || !S.wave[no]) return;
    int index = get_audio_index();
    if (index >= 0)
        audio_play_on(AUDIO_VOICE_FIRST + index, S.wave[no], S.wave_frames[no], 1, VOICE_RATE, volume);
}

void SoundEffect_stopAudio(void) {
    for (int i = 0; i < AUDIO_MAX; i++) audio_stop(AUDIO_VOICE_FIRST + i);
}

void SoundEffect_playBgm(const char *name, float volume, bool loop) {
    char fn[96];
    snprintf(fn, sizeof fn, "%s.ogg", name);
    audio_bgm_play(plat_path(plat_assets_dir(), fn), volume, loop);
}

void SoundEffect_stopBgm(void) { audio_bgm_stop(); }
