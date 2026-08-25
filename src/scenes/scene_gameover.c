#include "scene.h"
#include "ps1_gpu.h"
#include "ps1_pad.h"
#include "ps1_spu.h"
#include "ps1_cd.h"
#include "systems/score_manager.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef enum {
    PHASE_ROLLING_SCORE,
    PHASE_NAME_ENTRY,
    PHASE_SHOW_RANKING
} GameOverPhase;

static GameOverPhase s_phase = PHASE_ROLLING_SCORE;
static int s_final_score = 0;
static int s_display_score = 0;
static float s_roll_timer = 0.0f;
static bool s_is_victory = false;

static char s_entered_name[9] = "GUTO    ";
static int s_cursor_pos = 0;
static float s_cursor_blink = 0.0f;

static const char s_charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-!";
#define CHARSET_LEN (sizeof(s_charset) - 1)

void SceneGameOver_Enter(int final_score, bool is_victory) {
    s_phase = PHASE_ROLLING_SCORE;
    s_final_score = final_score;
    s_display_score = 0;
    s_roll_timer = 0.0f;
    s_is_victory = is_victory;
    s_cursor_pos = 0;
    s_cursor_blink = 0.0f;

    const char *last = ScoreManager_GetLastName();
    snprintf(s_entered_name, sizeof(s_entered_name), "%-8s", (last && last[0]) ? last : "GUTO");

    CD_StopTrack();
    if (is_victory) {
        SPU_PlaySFX(SFX_ID_SFX_CONGRATULATIONS);
        SPU_PlaySFX(SFX_ID_SFX_YOUWIN);
    } else {
        SPU_PlaySFX(SFX_ID_SFX_GAMEOVER);
    }
}

void SceneGameOver_Update(float dt) {
    s_cursor_blink += dt * 5.0f;

    switch (s_phase) {
    case PHASE_ROLLING_SCORE:
        s_roll_timer += dt;
        if (s_roll_timer >= 0.04f) {
            s_roll_timer = 0.0f;
            int step = (s_final_score / 20) + 1;
            s_display_score += step;
            if (s_display_score >= s_final_score) {
                s_display_score = s_final_score;
                s_phase = PHASE_NAME_ENTRY;
            } else {
                SPU_PlaySFX(SFX_ID_SFX_TWEENER);
            }
        }
        if (PAD_IsJustPressed(PAD_CROSS) || PAD_IsJustPressed(PAD_START)) {
            s_display_score = s_final_score;
            s_phase = PHASE_NAME_ENTRY;
        }
        break;

    case PHASE_NAME_ENTRY:
        if (PAD_IsJustPressed(PAD_LEFT)) {
            s_cursor_pos = (s_cursor_pos - 1 + 8) % 8;
            SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        }
        if (PAD_IsJustPressed(PAD_RIGHT)) {
            s_cursor_pos = (s_cursor_pos + 1) % 8;
            SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        }
        if (PAD_IsJustPressed(PAD_UP)) {
            char c = s_entered_name[s_cursor_pos];
            char *found = strchr(s_charset, c);
            int idx = found ? (int)(found - s_charset) : 0;
            idx = (idx + 1) % CHARSET_LEN;
            s_entered_name[s_cursor_pos] = s_charset[idx];
            SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        }
        if (PAD_IsJustPressed(PAD_DOWN)) {
            char c = s_entered_name[s_cursor_pos];
            char *found = strchr(s_charset, c);
            int idx = found ? (int)(found - s_charset) : 0;
            idx = (idx - 1 + CHARSET_LEN) % CHARSET_LEN;
            s_entered_name[s_cursor_pos] = s_charset[idx];
            SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        }

        // Quick suggestions with L1 / R1
        if (PAD_IsJustPressed(PAD_L1)) {
            strncpy(s_entered_name, "GUTO    ", 8);
            SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        }
        if (PAD_IsJustPressed(PAD_R1)) {
            strncpy(s_entered_name, "SPINELLI", 8);
            SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        }

        // Confirm
        if (PAD_IsJustPressed(PAD_START) || PAD_IsJustPressed(PAD_CROSS)) {
            // Trim trailing spaces
            char trimmed[9];
            strncpy(trimmed, s_entered_name, 8);
            trimmed[8] = '\0';
            for (int i = 7; i >= 0; i--) {
                if (trimmed[i] == ' ') trimmed[i] = '\0';
                else break;
            }
            if (trimmed[0] == '\0') strcpy(trimmed, "ANON");

            ScoreManager_AddScore(trimmed, s_final_score);
            s_phase = PHASE_SHOW_RANKING;
            SPU_PlaySFX(SFX_ID_SFX_CONGRATULATIONS);
        }
        break;

    case PHASE_SHOW_RANKING:
        if (PAD_IsJustPressed(PAD_CROSS) || PAD_IsJustPressed(PAD_START) ||
            PAD_IsJustPressed(PAD_CIRCLE) || PAD_IsJustPressed(PAD_TRIANGLE)) {
            Scene_Switch(SCENE_MENU);
        }
        break;
    }
}

void SceneGameOver_Render(void) {
    GPU_DrawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 5, 0, 10, Z_FLOOR);

    if (s_phase == PHASE_ROLLING_SCORE) {
        if (s_is_victory) {
            GPU_DrawTextCenteredShadowed(40, "VICTORY!", 255, 255, 0, 0, 0, 0, Z_UI);
            GPU_DrawTextCentered(60, "ALL ATZ LEGENDS DEFEATED", 255, 200, 100, Z_UI);
        } else {
            GPU_DrawTextCenteredShadowed(40, "GAME OVER", 255, 20, 20, 0, 0, 0, Z_UI);
        }

        GPU_DrawTextCentered(100, "FINAL SCORE", 200, 200, 200, Z_UI);

        char buf[32];
        snprintf(buf, sizeof(buf), "%06d", s_display_score);
        GPU_DrawTextCenteredShadowed(120, buf, 0, 255, 255, 0, 0, 0, Z_UI);
        return;
    }

    if (s_phase == PHASE_NAME_ENTRY) {
        GPU_DrawTextCenteredShadowed(25, "NEW HIGH SCORE!", 255, 255, 0, 0, 0, 0, Z_UI);
        GPU_DrawTextCentered(40, "ENTER YOUR INITIALS", 180, 180, 180, Z_UI);

        char score_str[32];
        snprintf(score_str, sizeof(score_str), "SCORE: %d", s_final_score);
        GPU_DrawTextCentered(60, score_str, 0, 255, 255, Z_UI);

        // Render 8 letter boxes
        int box_start_x = (SCREEN_WIDTH - (8 * 18)) / 2;
        int box_y = 100;

        for (int i = 0; i < 8; i++) {
            int bx = box_start_x + (i * 18);
            // Underline
            GPU_DrawRect(bx, box_y + 12, 12, 2, 0, 200, 255, Z_UI);

            char ch[2] = { s_entered_name[i], '\0' };
            GPU_DrawText(bx + 2, box_y, ch, 255, 255, 255, Z_UI);

            // Cursor
            if (i == s_cursor_pos && sinf(s_cursor_blink) > 0.0f) {
                GPU_DrawRect(bx, box_y + 14, 12, 2, 255, 255, 0, Z_UI);
            }
        }

        // Suggestions
        GPU_DrawTextCentered(140, "SHORTCUTS: [L1] GUTO   [R1] SPINELLI", 140, 140, 180, Z_UI);
        GPU_DrawTextCentered(160, "D-PAD: CHANGE LETTER   START: CONFIRM", 255, 200, 0, Z_UI);
        return;
    }

    if (s_phase == PHASE_SHOW_RANKING) {
        GPU_DrawTextCenteredShadowed(18, "HALL OF FAME", 255, 30, 30, 0, 0, 0, Z_UI);

        int start_y = 42;
        int count = ScoreManager_GetCount();
        for (int i = 0; i < count; i++) {
            const HighScoreEntry *entry = ScoreManager_GetEntry(i);
            if (!entry) continue;
            char line[64];
            snprintf(line, sizeof(line), "%2d. %-8s  %6d", i + 1, entry->name, entry->score);

            bool is_player = (entry->score == s_final_score);
            uint8_t r = is_player ? 255 : 220;
            uint8_t g = is_player ? 255 : 220;
            uint8_t b = is_player ? 0 : 220;

            if (is_player && sinf(s_cursor_blink) < 0.0f) {
                // Flash highlight
                r = 255; g = 100; b = 0;
            }
            GPU_DrawTextCentered(start_y + (i * 14), line, r, g, b, Z_UI);
        }

        GPU_DrawTextCenteredShadowed(SCREEN_HEIGHT - 20, "PRESS ANY BUTTON TO RETURN TO MENU", 0, 255, 255, 0, 0, 0, Z_UI);
    }
}
