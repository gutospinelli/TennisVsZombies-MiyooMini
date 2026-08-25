#include "scene.h"
#include "ps1_gpu.h"
#include "ps1_pad.h"
#include "ps1_spu.h"
#include "ps1_cd.h"
#include "ui/lyrics_node.h"
#include "systems/score_manager.h"
#include <stdio.h>
#include <math.h>

#define MENU_OPTION_COUNT 4

static const char *s_menu_options[MENU_OPTION_COUNT] = {
    "NEW GAME",
    "SCOREBOARD",
    "STORY",
    "BGM ROOM"
};

static int s_selected_idx = 0;
static float s_pulse_timer = 0.0f;
static bool s_showing_scoreboard = false;

void SceneMenu_Enter(void) {
    s_selected_idx = 0;
    s_pulse_timer = 0.0f;
    s_showing_scoreboard = false;
    CD_PlayTrack(CD_TRACK_MENU, true);
    LyricsNode_Init();
}

void SceneMenu_Update(float dt) {
    s_pulse_timer += dt * 5.0f;
    LyricsNode_Update(dt);

    if (s_showing_scoreboard) {
        if (PAD_IsJustPressed(PAD_CROSS) || PAD_IsJustPressed(PAD_CIRCLE) ||
            PAD_IsJustPressed(PAD_START) || PAD_IsJustPressed(PAD_TRIANGLE)) {
            s_showing_scoreboard = false;
            SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        }
        return;
    }

    if (PAD_IsJustPressed(PAD_UP)) {
        s_selected_idx = (s_selected_idx - 1 + MENU_OPTION_COUNT) % MENU_OPTION_COUNT;
        SPU_PlaySFX(SFX_ID_SFX_TWEENER);
    }
    if (PAD_IsJustPressed(PAD_DOWN)) {
        s_selected_idx = (s_selected_idx + 1) % MENU_OPTION_COUNT;
        SPU_PlaySFX(SFX_ID_SFX_TWEENER);
    }

    if (PAD_IsJustPressed(PAD_CROSS) || PAD_IsJustPressed(PAD_START) || PAD_IsJustPressed(PAD_CIRCLE)) {
        SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        switch (s_selected_idx) {
        case 0: // NEW GAME
            Scene_Switch(SCENE_GAME);
            break;
        case 1: // SCOREBOARD
            s_showing_scoreboard = true;
            break;
        case 2: // STORY
            Scene_Switch(SCENE_STORY);
            break;
        case 3: // BGM ROOM
            Scene_Switch(SCENE_BGM);
            break;
        }
    }
}

void SceneMenu_Render(void) {
    if (s_showing_scoreboard) {
        // Scoreboard Overlay
        GPU_DrawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 10, 10, 20, Z_FLOOR);
        GPU_DrawTextCenteredShadowed(20, "HALL OF FAME", 255, 30, 30, 0, 0, 0, Z_UI);

        int start_y = 50;
        int count = ScoreManager_GetCount();
        for (int i = 0; i < count; i++) {
            const HighScoreEntry *entry = ScoreManager_GetEntry(i);
            if (!entry) continue;
            char line[64];
            snprintf(line, sizeof(line), "%2d. %-8s  %6d", i + 1, entry->name, entry->score);
            GPU_DrawTextCentered(start_y + (i * 14), line, 220, 220, (i < 3) ? 0 : 220, Z_UI);
        }

        GPU_DrawTextCenteredShadowed(SCREEN_HEIGHT - 25, "PRESS ANY BUTTON TO RETURN", 0, 255, 255, 0, 0, 0, Z_UI);
        return;
    }

    // Title
    GPU_DrawTextCenteredShadowed(35, "TENNIS vs ZOMBIES", 255, 30, 30, 0, 0, 0, Z_UI);
    GPU_DrawTextCentered(48, "ASSOCIATION OF TENNIS ZOMBIES", 180, 180, 180, Z_UI);

    // Menu Options
    int start_y = 90;
    for (int i = 0; i < MENU_OPTION_COUNT; i++) {
        int y = start_y + (i * 22);
        if (i == s_selected_idx) {
            uint8_t pulse = (uint8_t)(200 + sinf(s_pulse_timer) * 55.0f);
            char sel_text[32];
            snprintf(sel_text, sizeof(sel_text), "> %s <", s_menu_options[i]);
            GPU_DrawTextCenteredShadowed(y, sel_text, pulse, pulse, 0, 0, 0, 0, Z_UI);
        } else {
            GPU_DrawTextCentered(y, s_menu_options[i], 120, 120, 120, Z_UI);
        }
    }

    // Controls Help
    GPU_DrawTextCentered(SCREEN_HEIGHT - 55, "D-PAD: SELECT   CROSS/START: CONFIRM", 100, 100, 140, Z_UI);

    // Lyrics Subtitles
    LyricsNode_Render(SCREEN_HEIGHT - 30);
}
