/* audio_mix.c - mixer comum ao PSP e ao PC (ver audio.h). */
#include "audio.h"
#include "plat.h"
#include <stdlib.h>
#include <string.h>

#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"

typedef struct {
    const int16_t *pcm;
    int32_t frames;
    int channels;
    uint64_t pos;          /* posicao em quadros, ponto fixo 32.32 */
    uint64_t step;         /* rate / AUDIO_RATE em 32.32 */
    float volume;
    bool active;
    uint32_t serial;       /* ordem de inicio (para reaproveitar o efeito mais antigo) */
} Chan;

#define BGM_BUF 2048        /* quadros decodificados por vez */

static struct {
    PlatMutex *lock;
    Chan ch[AUDIO_CHANNELS];
    uint32_t serial;
    /* trilha */
    stb_vorbis *vorb;
    uint64_t bgm_step, bgm_pos;     /* posicao 32.32 dentro de bgm_buf */
    int16_t bgm_buf[(BGM_BUF + 1) * 2];
    int32_t bgm_len;                /* quadros validos em bgm_buf */
    float bgm_volume;
    bool bgm_loop, bgm_on;
    bool inited;
} A;

static void lock(void) { plat_mutex_lock(A.lock); }
static void unlock(void) { plat_mutex_unlock(A.lock); }

bool audio_mixer_init(void) {
    if (A.inited) return true;
    memset(&A, 0, sizeof A);
    A.lock = plat_mutex_create();
    A.inited = A.lock != NULL;
    return A.inited;
}

void audio_mixer_shutdown(void) {
    if (!A.inited) return;
    audio_bgm_stop();
    plat_mutex_destroy(A.lock);
    A.inited = false;
}

static void start(Chan *c, const int16_t *pcm, int32_t frames, int channels, int rate, float volume) {
    c->pcm = pcm;
    c->frames = frames;
    c->channels = channels == 2 ? 2 : 1;
    c->pos = 0;
    c->step = ((uint64_t)(rate > 0 ? rate : AUDIO_RATE) << 32) / AUDIO_RATE;
    c->volume = volume;
    c->serial = ++A.serial;
    c->active = pcm != NULL && frames > 0;
}

int audio_play_se(const int16_t *pcm, int32_t frames, int channels, int rate, float volume) {
    if (!A.inited) return -1;
    lock();
    int best = 0;
    for (int i = 0; i < AUDIO_SE_CHANNELS; i++) {
        if (!A.ch[i].active) { best = i; break; }
        if (A.ch[i].serial < A.ch[best].serial) best = i;
    }
    start(&A.ch[best], pcm, frames, channels, rate, volume);
    unlock();
    return best;
}

bool audio_play_on(int ch, const int16_t *pcm, int32_t frames, int channels, int rate, float volume) {
    if (!A.inited || ch < 0 || ch >= AUDIO_CHANNELS) return false;
    lock();
    start(&A.ch[ch], pcm, frames, channels, rate, volume);
    unlock();
    return true;
}

bool audio_busy(int ch) {
    if (!A.inited || ch < 0 || ch >= AUDIO_CHANNELS) return false;
    lock();
    bool b = A.ch[ch].active;
    unlock();
    return b;
}

void audio_stop(int ch) {
    if (!A.inited || ch < 0 || ch >= AUDIO_CHANNELS) return;
    lock();
    A.ch[ch].active = false;
    unlock();
}

void audio_stop_all_se(void) {
    if (!A.inited) return;
    lock();
    for (int i = 0; i < AUDIO_SE_CHANNELS; i++) A.ch[i].active = false;
    unlock();
}

/* ---------------- trilha ---------------- */

bool audio_bgm_play(const char *path, float volume, bool loop) {
    if (!A.inited) return false;
    int err = 0;
    FILE *fh = plat_fopen(path, "rb");                       /* caminho UTF-8 tambem no Windows */
    stb_vorbis *v = fh ? stb_vorbis_open_file(fh, 1, &err, NULL) : NULL;   /* 1: fecha o FILE junto */
    if (fh && !v) fclose(fh);
    if (!v) { LOGI("audio", "trilha nao abriu: %s (erro %d)", path, err); }
    lock();
    if (A.vorb) stb_vorbis_close(A.vorb);
    A.vorb = v;
    A.bgm_on = v != NULL;
    if (v) {
        stb_vorbis_info info = stb_vorbis_get_info(v);
        A.bgm_step = ((uint64_t)info.sample_rate << 32) / AUDIO_RATE;
        A.bgm_pos = 0;
        A.bgm_len = 0;
        A.bgm_volume = volume;
        A.bgm_loop = loop;
    }
    unlock();
    return v != NULL;
}

void audio_bgm_stop(void) {
    if (!A.inited) return;
    lock();
    if (A.vorb) stb_vorbis_close(A.vorb);
    A.vorb = NULL;
    A.bgm_on = false;
    unlock();
}

bool audio_bgm_playing(void) {
    if (!A.inited) return false;
    lock();
    bool b = A.bgm_on;
    unlock();
    return b;
}

/* Decodifica o proximo bloco da trilha em bgm_buf (sempre estereo). false no fim sem loop. */
static bool bgm_refill(void) {
    for (int tries = 0; tries < 2; tries++) {
        /* sempre 2 canais: o stb_vorbis duplica trilhas mono nos dois lados */
        int n = stb_vorbis_get_samples_short_interleaved(A.vorb, 2, A.bgm_buf, BGM_BUF * 2);
        if (n > 0) { A.bgm_len = n; return true; }
        if (!A.bgm_loop) return false;
        stb_vorbis_seek_start(A.vorb);   /* loop sem lacuna: continua no mesmo bloco de mixagem */
    }
    return false;
}

static void mix_bgm(int32_t *acc, int frames) {
    if (!A.bgm_on || !A.vorb) return;
    for (int i = 0; i < frames; i++) {
        uint32_t idx = (uint32_t)(A.bgm_pos >> 32);
        while (idx >= (uint32_t)A.bgm_len) {
            A.bgm_pos -= (uint64_t)A.bgm_len << 32;
            if (!bgm_refill()) { A.bgm_on = false; return; }
            idx = (uint32_t)(A.bgm_pos >> 32);
        }
        uint32_t frac = (uint32_t)(A.bgm_pos & 0xFFFFFFFFu) >> 16;   /* 0..65535 */
        for (int c = 0; c < 2; c++) {
            int s0 = A.bgm_buf[idx * 2 + c];
            int s1 = idx + 1 < (uint32_t)A.bgm_len ? A.bgm_buf[(idx + 1) * 2 + c] : s0;
            int s = s0 + (int)(((int64_t)(s1 - s0) * frac) >> 16);
            acc[i * 2 + c] += (int32_t)(s * A.bgm_volume);
        }
        A.bgm_pos += A.bgm_step;
    }
}

static void mix_chan(Chan *c, int32_t *acc, int frames) {
    for (int i = 0; i < frames && c->active; i++) {
        uint32_t idx = (uint32_t)(c->pos >> 32);
        if (idx >= (uint32_t)c->frames) { c->active = false; break; }
        uint32_t frac = (uint32_t)(c->pos & 0xFFFFFFFFu) >> 16;
        bool last = idx + 1 >= (uint32_t)c->frames;
        for (int k = 0; k < 2; k++) {
            int src = c->channels == 2 ? k : 0;
            int s0 = c->pcm[idx * c->channels + src];
            int s1 = last ? s0 : c->pcm[(idx + 1) * c->channels + src];
            int s = s0 + (int)(((int64_t)(s1 - s0) * frac) >> 16);
            acc[i * 2 + k] += (int32_t)(s * c->volume);
        }
        c->pos += c->step;
    }
}

void audio_mix(int16_t *out, int frames) {
    static int32_t acc[2048 * 2];
    while (frames > 0) {
        int n = frames > 2048 ? 2048 : frames;
        memset(acc, 0, sizeof(int32_t) * (size_t)n * 2);
        if (A.inited) {
            lock();
            mix_bgm(acc, n);
            for (int i = 0; i < AUDIO_CHANNELS; i++)
                if (A.ch[i].active) mix_chan(&A.ch[i], acc, n);
            unlock();
        }
        for (int i = 0; i < n * 2; i++) {
            int32_t v = acc[i];
            out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        out += n * 2;
        frames -= n;
    }
}
