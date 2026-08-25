#include "scene.h"
#include "ps1_gpu.h"
#include "ps1_pad.h"
#include "systems/particle_system.h"
#include <stddef.h>

static const char *s_story_lines[] = {
    "AFTER THE WORLD FELL, IT WASN'T WEAPONS",
    "OR ARMIES THAT REMAINED-IT WAS THE COURTS.",
    "ABANDONED, CRACKED, AND COVERED IN",
    "BLOODSTAINED FOOTPRINTS, THEY BECAME",
    "THE LAST RESISTANCE POSTS OF HUMANITY.",
    "",
    "WHEN THE ZOMBIE PLAGUE EMERGED, SOMETHING",
    "STRANGE HAPPENED: THE CREATURES BEGAN",
    "TO CONCENTRATE AROUND THE OLD TENNIS ARENAS,",
    "AS IF STILL BOUND TO FORGOTTEN RULES.",
    "",
    "AN UNLIKELY PLAYER EMERGES-TIRED, DIRTY,",
    "BUT DETERMINED-WIELDING A RACKET WRAPPED",
    "IN BARBED WIRE. FOR HIM, EACH STROKE IS",
    "NO LONGER ABOUT TROPHIES, BUT SURVIVAL.",
    "",
    "NOW, THE ATZ (ASSOCIATION OF TENNIS ZOMBIES)",
    "ORGANIZES THE CHAOS IN A MACABRE SEQUENCE",
    "OF GRAND SLAM TOURNAMENTS.",
    "",
    "WITH EACH MATCH, THE ENVIRONMENT DARKENS,",
    "AND CORRUPTED LEGENDS OF THE SPORT EMERGE",
    "FROM THE SHADOWS OF THE GRAVE.",
    "",
    "SURVIVE LONG ENOUGH TO PROVE THAT, EVEN",
    "AT THE END OF THE WORLD, TECHNIQUE, RHYTHM",
    "AND FIGHTING SPIRIT CANNOT BE KILLED.",
    "",
    "SERVE... AND SURVIVE!"
};

#define NUM_STORY_LINES (sizeof(s_story_lines) / sizeof(s_story_lines[0]))

static float s_scroll_y = 0.0f;
static float s_scroll_speed = 18.0f;
static bool s_fast_forward = false;

void SceneStory_Enter(void) {
    s_scroll_y = (float)SCREEN_HEIGHT;
    s_scroll_speed = 18.0f;
    s_fast_forward = false;
    ParticleSystem_SpawnFog(16);
}

void SceneStory_Update(float dt) {
    ParticleSystem_Update(dt);

    if (PAD_IsHeld(PAD_CROSS) || PAD_IsHeld(PAD_DOWN) || PAD_IsHeld(PAD_RIGHT)) {
        s_scroll_speed = 70.0f;
    } else {
        s_scroll_speed = 18.0f;
    }

    s_scroll_y -= s_scroll_speed * dt;

    if (PAD_IsJustPressed(PAD_START) || PAD_IsJustPressed(PAD_CIRCLE) || PAD_IsJustPressed(PAD_TRIANGLE)) {
        Scene_Switch(SCENE_MENU);
        return;
    }

    // Finished scrolling
    float total_height = NUM_STORY_LINES * 12.0f;
    if (s_scroll_y + total_height < -20.0f) {
        Scene_Switch(SCENE_MENU);
    }
}

void SceneStory_Render(void) {
    // Dark background with ambient fog
    GPU_DrawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 5, 5, 10, Z_FLOOR);
    ParticleSystem_RenderFog();

    // Render scrolling text
    for (size_t i = 0; i < NUM_STORY_LINES; i++) {
        int y = (int)(s_scroll_y + (i * 12.0f));
        if (y >= -10 && y <= SCREEN_HEIGHT) {
            GPU_DrawTextCenteredShadowed(y, s_story_lines[i], 240, 200, 80, 0, 0, 0, Z_UI);
        }
    }

    // Top and bottom fade masks
    GPU_DrawRect(0, 0, SCREEN_WIDTH, 20, 5, 5, 10, Z_UI);
    GPU_DrawRect(0, SCREEN_HEIGHT - 25, SCREEN_WIDTH, 25, 5, 5, 10, Z_UI);

    GPU_DrawTextCentered(SCREEN_HEIGHT - 18, "HOLD CROSS: FAST FORWARD   START: SKIP", 120, 120, 150, Z_UI);
}
