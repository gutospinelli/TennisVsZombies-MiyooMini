#include "ps1_cd.h"
#include "systems/embedded_music.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

static CDTrack s_current_track = CD_TRACK_DATA;
static bool s_is_playing = false;
static bool s_is_looping = true;
static float s_playback_time = 0.0f;

static const int16_t *s_bgm_samples = NULL;
static int s_bgm_len = 0;
static int s_bgm_pos = 0;

void CD_Init(void) {
    s_current_track = CD_TRACK_DATA;
    s_is_playing = false;
    s_is_looping = true;
    s_playback_time = 0.0f;
    s_bgm_samples = NULL;
    s_bgm_len = 0;
    s_bgm_pos = 0;
}

void CD_Update(float dt) {
    if (!s_is_playing) return;
    s_playback_time += dt;

    float loop_len = 30.7f;
    if (s_current_track == CD_TRACK_REGULAR) loop_len = 29.0f;

    if (s_playback_time >= loop_len && loop_len > 0.0f) {
        if (s_is_looping) {
            while (s_playback_time >= loop_len) {
                s_playback_time -= loop_len;
            }
        } else {
            s_is_playing = false;
        }
    }
}

void CD_PlayTrack(CDTrack track, bool loop) {
    if (track <= CD_TRACK_DATA || track > CD_TRACK_LASTBOSS) return;

    // Do not restart if already playing the exact same track
    if (s_current_track == track && s_is_playing && s_bgm_samples != NULL) {
        return;
    }

    s_current_track = track;
    s_is_looping = loop;
    s_playback_time = 0.0f;
    s_bgm_pos = 0;

    switch (track) {
    case CD_TRACK_MENU:
        s_bgm_samples = s_music_menu_pcm;
        s_bgm_len = S_MUSIC_MENU_LEN;
        break;
    case CD_TRACK_REGULAR:
        s_bgm_samples = s_music_regular_pcm;
        s_bgm_len = S_MUSIC_REGULAR_LEN;
        break;
    case CD_TRACK_BOSS:
        s_bgm_samples = s_music_boss_pcm;
        s_bgm_len = S_MUSIC_BOSS_LEN;
        break;
    case CD_TRACK_LASTBOSS:
        s_bgm_samples = s_music_lastboss_pcm;
        s_bgm_len = S_MUSIC_LASTBOSS_LEN;
        break;
    default:
        s_bgm_samples = NULL;
        s_bgm_len = 0;
        break;
    }

    s_is_playing = (s_bgm_samples != NULL && s_bgm_len > 0);
}

void CD_StopTrack(void) {
    s_is_playing = false;
    s_playback_time = 0.0f;
    s_bgm_samples = NULL;
    s_bgm_len = 0;
    s_bgm_pos = 0;
    s_current_track = CD_TRACK_DATA;
}

void CD_PauseTrack(void) {
    s_is_playing = false;
}

void CD_ResumeTrack(void) {
    if (s_bgm_samples != NULL && s_bgm_len > 0) {
        s_is_playing = true;
    }
}

float CD_GetPlaybackSeconds(void) {
    return s_playback_time;
}

CDTrack CD_GetCurrentTrack(void) {
    return s_current_track;
}

bool CD_IsPlaying(void) {
    return s_is_playing;
}

// 100% In-Memory 44.1kHz Stereo BGM Mixer with Infinite Seamless Loop and Zero Latency
void CD_Mix(int16_t *stream, int num_frames) {
    if (!s_is_playing || !stream || num_frames <= 0 || !s_bgm_samples || s_bgm_len <= 0) return;

    for (int i = 0; i < num_frames; i++) {
        int sample_idx = s_bgm_pos / 2; // 22050Hz -> 44100Hz (2 output frames per sample)

        if (sample_idx >= s_bgm_len) {
            if (s_is_looping) {
                s_bgm_pos = 0; // Infinite seamless memory loop!
                sample_idx = 0;
            } else {
                s_is_playing = false;
                break;
            }
        }

        int16_t val = s_bgm_samples[sample_idx];
        int32_t ml = stream[i * 2]     + val;
        int32_t mr = stream[i * 2 + 1] + val;

        if (ml > 32767) ml = 32767; else if (ml < -32768) ml = -32768;
        if (mr > 32767) mr = 32767; else if (mr < -32768) mr = -32768;

        stream[i * 2]     = (int16_t)ml;
        stream[i * 2 + 1] = (int16_t)mr;

        s_bgm_pos++;
    }
}
