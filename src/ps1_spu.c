#include "ps1_spu.h"
#include "systems/embedded_audio.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX_VOICES 8

typedef struct {
    bool active;
    const int16_t *samples;
    int len;
    int pos;
    int volume;
} VoiceChannel;

static VoiceChannel s_voices[MAX_VOICES];
static int s_master_volume = 100;

void SPU_Init(void) {
    for (int i = 0; i < MAX_VOICES; i++) {
        s_voices[i].active = false;
        s_voices[i].samples = NULL;
        s_voices[i].len = 0;
        s_voices[i].pos = 0;
        s_voices[i].volume = 100;
    }
    s_master_volume = 100;
}

void SPU_PlaySFX(SFX_ID id) {
    SPU_PlaySFXEx(id, 100, 0);
}

void SPU_PlaySFXEx(SFX_ID id, int volume, int pitch) {
    (void)pitch;
    const int16_t *pcm = NULL;
    int len = 0;

    switch (id) {
    case SFX_ID_SFX_BOSSDEAD:        pcm = s_sfx_bossdead_pcm; len = S_SFX_BOSSDEAD_LEN; break;
    case SFX_ID_SFX_CONGRATULATIONS: pcm = s_sfx_congratulations_pcm; len = S_SFX_CONGRATULATIONS_LEN; break;
    case SFX_ID_SFX_GAMEOVER:        pcm = s_sfx_gameover_pcm; len = S_SFX_GAMEOVER_LEN; break;
    case SFX_ID_SFX_NADALLASSO:      pcm = s_sfx_nadallasso_pcm; len = S_SFX_NADALLASSO_LEN; break;
    case SFX_ID_SFX_OHBH:            pcm = s_sfx_ohbh_pcm; len = S_SFX_OHBH_LEN; break;
    case SFX_ID_SFX_POTRO:           pcm = s_sfx_potro_pcm; len = S_SFX_POTRO_LEN; break;
    case SFX_ID_SFX_SAMPRAS:         pcm = s_sfx_sampras_pcm; len = S_SFX_SAMPRAS_LEN; break;
    case SFX_ID_SFX_TWEENER:         pcm = s_sfx_tweener_pcm; len = S_SFX_TWEENER_LEN; break;
    case SFX_ID_SFX_YOUWIN:          pcm = s_sfx_youwin_pcm; len = S_SFX_YOUWIN_LEN; break;
    case SFX_ID_SFX_ZOMBIEATTACK1:   pcm = s_sfx_zombieattack1_pcm; len = S_SFX_ZOMBIEATTACK1_LEN; break;
    case SFX_ID_SFX_ZOMBIEATTACK2:   pcm = s_sfx_zombieattack2_pcm; len = S_SFX_ZOMBIEATTACK2_LEN; break;
    default: break;
    }

    if (!pcm || len <= 0) return;

    // Find free voice channel
    int chosen = -1;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!s_voices[i].active) {
            chosen = i;
            break;
        }
    }
    if (chosen < 0) chosen = 0;

    s_voices[chosen].samples = pcm;
    s_voices[chosen].len = len;
    s_voices[chosen].pos = 0;
    s_voices[chosen].volume = volume;
    s_voices[chosen].active = true;
}

void SPU_StopSFX(SFX_ID id) {
    (void)id;
}

void SPU_StopAll(void) {
    for (int i = 0; i < MAX_VOICES; i++) {
        s_voices[i].active = false;
        s_voices[i].samples = NULL;
    }
}

void SPU_SetMasterVolume(int volume) {
    s_master_volume = volume;
}

// Mix active SFX voices into 44.1kHz Stereo buffer
void SPU_Mix(int16_t *stream, int num_frames) {
    if (!stream || num_frames <= 0) return;

    for (int i = 0; i < num_frames; i++) {
        int32_t mix_l = stream[i * 2];
        int32_t mix_r = stream[i * 2 + 1];

        for (int v = 0; v < MAX_VOICES; v++) {
            if (!s_voices[v].active || !s_voices[v].samples) continue;

            VoiceChannel *vc = &s_voices[v];
            int sample_idx = vc->pos / 2; // 22050Hz -> 44100Hz
            if (sample_idx >= vc->len) {
                vc->active = false;
                vc->samples = NULL;
                continue;
            }

            int32_t s = (int32_t)vc->samples[sample_idx];
            s = (s * vc->volume * s_master_volume) / 10000;

            mix_l += s;
            mix_r += s;

            vc->pos++;
        }

        if (mix_l > 32767) mix_l = 32767;
        else if (mix_l < -32768) mix_l = -32768;
        if (mix_r > 32767) mix_r = 32767;
        else if (mix_r < -32768) mix_r = -32768;

        stream[i * 2]     = (int16_t)mix_l;
        stream[i * 2 + 1] = (int16_t)mix_r;
    }
}
