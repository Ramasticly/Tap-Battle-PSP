/* audio_psp.c - saida de audio no PSP: uma thread puxa o mixer em blocos de 1024 quadros e envia
 * para um canal de hardware (sceAudioOutputPannedBlocking), com buffer duplo. */
#ifdef __PSP__
#include "audio.h"
#include "plat.h"
#include <pspkernel.h>
#include <pspaudio.h>

#define BLOCK 1024

bool audio_mixer_init(void);
void audio_mixer_shutdown(void);

static int g_hw = -1;
static SceUID g_thread = -1;
static volatile int g_run;
static int16_t __attribute__((aligned(64))) g_buf[2][BLOCK * 2];

static int audio_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cur = 0;
    while (g_run) {
        audio_mix(g_buf[cur], BLOCK);
        sceAudioOutputPannedBlocking(g_hw, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, g_buf[cur]);
        cur ^= 1;
    }
    return 0;
}

bool audio_init(void) {
    if (!audio_mixer_init()) return false;
    g_hw = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, BLOCK, PSP_AUDIO_FORMAT_STEREO);
    if (g_hw < 0) { LOGI("audio", "sceAudioChReserve falhou: %08x", (unsigned)g_hw); return false; }
    g_run = 1;
    /* prioridade maior que a da thread principal (0x20) para nao engasgar */
    g_thread = sceKernelCreateThread("audio", audio_thread, 0x12, 0x10000, PSP_THREAD_ATTR_USER, NULL);
    if (g_thread < 0) { LOGI("audio", "thread de audio falhou"); g_run = 0; return false; }
    sceKernelStartThread(g_thread, 0, NULL);
    return true;
}

void audio_shutdown(void) {
    if (g_thread >= 0) {
        g_run = 0;
        sceKernelWaitThreadEnd(g_thread, NULL);
        sceKernelDeleteThread(g_thread);
        g_thread = -1;
    }
    if (g_hw >= 0) { sceAudioChRelease(g_hw); g_hw = -1; }
    audio_mixer_shutdown();
}
#endif
