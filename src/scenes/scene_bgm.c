#include "scene.h"
#include "ps1_gpu.h"
#include "ps1_pad.h"
#include "ps1_spu.h"
#include "ps1_cd.h"
#include <stdio.h>
#include <math.h>

typedef struct {
    const char *label;
    bool is_cd_track;
    int id; // CDTrack or SFX_ID
} SoundItem;

static const SoundItem s_sound_items[] = {
    { "[BGM] Menu Theme",         true,  CD_TRACK_MENU },
    { "[BGM] Regular Match",       true,  CD_TRACK_REGULAR },
    { "[BGM] Elite Boss",          true,  CD_TRACK_BOSS },
    { "[BGM] Final Showdown",      true,  CD_TRACK_LASTBOSS },
    { "[SFX] Boss Dead",           false, SFX_ID_SFX_BOSSDEAD },
    { "[SFX] Congratulations",     false, SFX_ID_SFX_CONGRATULATIONS },
    { "[SFX] Game Over",           false, SFX_ID_SFX_GAMEOVER },
    { "[SFX] Nadal Lasso",         false, SFX_ID_SFX_NADALLASSO },
    { "[SFX] Stan OHBH",           false, SFX_ID_SFX_OHBH },
    { "[SFX] Del Potro Bomb",      false, SFX_ID_SFX_POTRO },
    { "[SFX] Sampras Dunk",        false, SFX_ID_SFX_SAMPRAS },
    { "[SFX] Roger Tweener",       false, SFX_ID_SFX_TWEENER },
    { "[SFX] You Win",             false, SFX_ID_SFX_YOUWIN },
    { "[SFX] Zombie Attack 1",     false, SFX_ID_SFX_ZOMBIEATTACK1 },
    { "[SFX] Zombie Attack 2",     false, SFX_ID_SFX_ZOMBIEATTACK2 }
};

#define NUM_SOUND_ITEMS (sizeof(s_sound_items) / sizeof(s_sound_items[0]))

static int s_bgm_selected = 0;
static int s_scroll_offset = 0;
static float s_bgm_pulse = 0.0f;

void SceneBGM_Enter(void) {
    s_bgm_selected = 0;
    s_scroll_offset = 0;
    s_bgm_pulse = 0.0f;
}

void SceneBGM_Update(float dt) {
    s_bgm_pulse += dt * 6.0f;

    if (PAD_IsJustPressed(PAD_UP)) {
        s_bgm_selected = (s_bgm_selected - 1 + NUM_SOUND_ITEMS) % NUM_SOUND_ITEMS;
        if (s_bgm_selected < s_scroll_offset) s_scroll_offset = s_bgm_selected;
        if (s_bgm_selected >= s_scroll_offset + 9) s_scroll_offset = s_bgm_selected - 8;
    }
    if (PAD_IsJustPressed(PAD_DOWN)) {
        s_bgm_selected = (s_bgm_selected + 1) % NUM_SOUND_ITEMS;
        if (s_bgm_selected >= s_scroll_offset + 9) s_scroll_offset = s_bgm_selected - 8;
        if (s_bgm_selected < s_scroll_offset) s_scroll_offset = s_bgm_selected;
    }

    if (PAD_IsJustPressed(PAD_CROSS) || PAD_IsJustPressed(PAD_CIRCLE)) {
        const SoundItem *item = &s_sound_items[s_bgm_selected];
        if (item->is_cd_track) {
            CD_PlayTrack((CDTrack)item->id, true);
        } else {
            SPU_PlaySFX((SFX_ID)item->id);
        }
    }

    if (PAD_IsJustPressed(PAD_START) || PAD_IsJustPressed(PAD_TRIANGLE)) {
        CD_PlayTrack(CD_TRACK_MENU, true);
        Scene_Switch(SCENE_MENU);
    }
}

void SceneBGM_Render(void) {
    GPU_DrawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 10, 5, 20, Z_FLOOR);

    GPU_DrawTextCenteredShadowed(15, "BGM & SFX JUKEBOX", 255, 40, 40, 0, 0, 0, Z_UI);
    GPU_DrawTextCentered(30, "PRESS CROSS TO PLAY SOUND", 180, 180, 180, Z_UI);

    int start_y = 52;
    for (int i = 0; i < 9; i++) {
        int idx = s_scroll_offset + i;
        if (idx >= (int)NUM_SOUND_ITEMS) break;

        int y = start_y + (i * 18);
        const SoundItem *item = &s_sound_items[idx];

        if (idx == s_bgm_selected) {
            uint8_t pulse = (uint8_t)(200 + sinf(s_bgm_pulse) * 55.0f);
            char line[64];
            snprintf(line, sizeof(line), "> %-24s <", item->label);
            GPU_DrawTextCenteredShadowed(y, line, pulse, pulse, 0, 0, 0, 0, Z_UI);
        } else {
            GPU_DrawTextCentered(y, item->label, item->is_cd_track ? 100 : 180, 200, 255, Z_UI);
        }
    }

    GPU_DrawTextCenteredShadowed(SCREEN_HEIGHT - 20, "PRESS START / TRIANGLE: RETURN TO MENU", 0, 255, 255, 0, 0, 0, Z_UI);
}
