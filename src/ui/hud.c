#include "hud.h"
#include "ps1_gpu.h"
#include <stdio.h>
#include <math.h>

static float s_glow_timer = 0.0f;

void HUD_Init(void) {
    s_glow_timer = 0.0f;
}

void HUD_Update(float dt) {
    s_glow_timer += dt * 6.0f;
}

void HUD_Render(const Player *player, const Boss *boss, const SpawnManager *sm) {
    if (!player) return;

    // 1. Top HUD Background Bar
    GPU_DrawRectBlend(0, 0, SCREEN_WIDTH, 24, 0, 0, 0, BLEND_50_50, Z_UI);

    // 2. Player HP Bar
    int hp_bar_w = 60;
    int hp_bar_h = 5;
    int hp_x = 8;
    int hp_y = 6;
    float hp_ratio = (float)player->stats.health / (float)player->stats.max_health;
    if (hp_ratio < 0.0f) hp_ratio = 0.0f;
    if (hp_ratio > 1.0f) hp_ratio = 1.0f;

    // Background border
    GPU_DrawRect(hp_x - 1, hp_y - 1, hp_bar_w + 2, hp_bar_h + 2, 80, 80, 80, Z_UI);
    GPU_DrawRect(hp_x, hp_y, hp_bar_w, hp_bar_h, 30, 30, 30, Z_UI);

    // HP Fill color
    uint8_t hp_r = 0, hp_g = 255, hp_b = 0;
    if (hp_ratio < 0.25f) {
        hp_r = 255; hp_g = 0; hp_b = 0;
    } else if (hp_ratio < 0.5f) {
        hp_r = 255; hp_g = 255; hp_b = 0;
    }
    int fill_w = (int)(hp_bar_w * hp_ratio);
    if (fill_w > 0) {
        GPU_DrawRect(hp_x, hp_y, fill_w, hp_bar_h, hp_r, hp_g, hp_b, Z_UI);
    }

    char buf[32];
    snprintf(buf, sizeof(buf), "HP:%d", player->stats.health);
    GPU_DrawText(hp_x + hp_bar_w + 4, hp_y - 1, buf, 255, 255, 255, Z_UI);

    // 3. Level & XP Bar
    int xp_x = 120;
    int xp_y = 6;
    int xp_bar_w = 40;
    float xp_ratio = (float)player->stats.experience / (float)(player->stats.level * 100);
    if (xp_ratio > 1.0f) xp_ratio = 1.0f;

    snprintf(buf, sizeof(buf), "LV%d", player->stats.level);
    GPU_DrawText(xp_x, xp_y - 1, buf, 255, 255, 0, Z_UI);

    GPU_DrawRect(xp_x + 28, xp_y, xp_bar_w, hp_bar_h, 30, 30, 30, Z_UI);
    int xp_fill = (int)(xp_bar_w * xp_ratio);
    if (xp_fill > 0) {
        GPU_DrawRect(xp_x + 28, xp_y, xp_fill, hp_bar_h, 0, 255, 255, Z_UI);
    }

    // 4. Special Energy Bar
    int sp_x = 200;
    int sp_y = 6;
    int sp_bar_w = 30;
    float sp_ratio = player->stats.special_energy / 100.0f;
    if (sp_ratio > 1.0f) sp_ratio = 1.0f;

    GPU_DrawText(sp_x, sp_y - 1, "SP", 255, 200, 0, Z_UI);
    GPU_DrawRect(sp_x + 18, sp_y, sp_bar_w, hp_bar_h, 30, 30, 30, Z_UI);
    int sp_fill = (int)(sp_bar_w * sp_ratio);
    if (sp_fill > 0) {
        uint8_t glow = (sp_ratio >= 1.0f) ? (uint8_t)(200 + sinf(s_glow_timer) * 55.0f) : 220;
        GPU_DrawRect(sp_x + 18, sp_y, sp_fill, hp_bar_h, glow, glow, 0, Z_UI);
    }

    // 5. Score Text (Right aligned)
    snprintf(buf, sizeof(buf), "%06d", player->stats.score);
    GPU_DrawText(SCREEN_WIDTH - 54, 5, buf, 255, 255, 100, Z_UI);

    // 6. Boss HP Bar (When active)
    if (boss && boss->active && boss->health > 0) {
        int b_bar_w = 160;
        int b_bar_h = 6;
        int b_x = (SCREEN_WIDTH - b_bar_w) / 2;
        int b_y = SCREEN_HEIGHT - 20;

        float b_ratio = (float)boss->health / (float)boss->max_health;
        if (b_ratio < 0.0f) b_ratio = 0.0f;

        GPU_DrawRect(b_x - 1, b_y - 1, b_bar_w + 2, b_bar_h + 2, 100, 0, 0, Z_UI);
        GPU_DrawRect(b_x, b_y, b_bar_w, b_bar_h, 30, 0, 0, Z_UI);
        int b_fill = (int)(b_bar_w * b_ratio);
        if (b_fill > 0) {
            GPU_DrawRect(b_x, b_y, b_fill, b_bar_h, 255, 20, 20, Z_UI);
        }
        GPU_DrawTextCenteredShadowed(b_y - 10, boss->name, 255, 80, 80, 0, 0, 0, Z_UI);
    }

    // 7. Special Move Announcement
    if (player->special_announcement_timer > 0.0f && player->last_special_name) {
        GPU_DrawTextCenteredShadowed(SCREEN_MID_Y - 20, player->last_special_name,
                                     255, 0, 255, 0, 0, 0, Z_UI);
    }

    // 8. Court Announcement
    if (sm && sm->court_announcement_timer > 0.0f && sm->court_announcement) {
        GPU_DrawTextCenteredShadowed(SCREEN_MID_Y - 40, sm->court_announcement,
                                     255, 40, 40, 0, 0, 0, Z_UI);
    }
}
