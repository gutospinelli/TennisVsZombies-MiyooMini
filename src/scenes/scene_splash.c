#include "scene.h"
#include "ps1_gpu.h"
#include "ps1_pad.h"
#include "ps1_cd.h"
#include "ui/lyrics_node.h"
#include "systems/texture_table.h"

static float s_timer = 0.0f;
static float s_fade = 0.0f;

void SceneSplash_Enter(void) {
    s_timer = 0.0f;
    s_fade = 0.0f;
    CD_PlayTrack(CD_TRACK_MENU, true);
    LyricsNode_Init();
}

void SceneSplash_Update(float dt) {
    s_timer += dt;
    LyricsNode_Update(dt);

    if (s_timer < 1.0f) {
        s_fade = s_timer; // Fade in
    } else if (s_timer < 3.5f) {
        s_fade = 1.0f; // Hold
    } else if (s_timer < 4.5f) {
        s_fade = 1.0f - (s_timer - 3.5f); // Fade out
    } else {
        Scene_Switch(SCENE_MENU);
        return;
    }

    // Any button press skips splash
    if (PAD_IsJustPressed(PAD_CROSS) || PAD_IsJustPressed(PAD_START) || PAD_IsJustPressed(PAD_CIRCLE)) {
        Scene_Switch(SCENE_MENU);
    }
}

void SceneSplash_Render(void) {
    // Draw Splash image centered
    int sx = (SCREEN_WIDTH - 256) / 2;
    int sy = (SCREEN_HEIGHT - 240) / 2;

    uint8_t tint = (uint8_t)(s_fade * 128.0f);
    GPU_DrawSpriteTinted(sx, sy, 256, 240, 0, 0,
                         TEX_SPLASH_VRAM_X, TEX_SPLASH_VRAM_Y,
                         TEX_SPLASH_CLUT_X, TEX_SPLASH_CLUT_Y,
                         tint, tint, tint, BLEND_OFF, Z_FLOOR);

    // Title text
    GPU_DrawTextCenteredShadowed(25, "TENNIS vs ZOMBIES", 255, 30, 30, 0, 0, 0, Z_UI);

    // Subtitle lyrics at bottom
    LyricsNode_Render(SCREEN_HEIGHT - 35);
}
