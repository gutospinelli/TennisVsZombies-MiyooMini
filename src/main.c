#include "game_constants.h"
#include "ps1_gpu.h"
#include "ps1_pad.h"
#include "ps1_spu.h"
#include "ps1_cd.h"
#include "systems/score_manager.h"
#include "scenes/scene.h"

#ifdef PLATFORM_MIYOO
#include "platform_sdl.h"
int usleep(unsigned int usec);
#endif

static GameSceneID s_current_scene = SCENE_SPLASH;

void Scene_Switch(GameSceneID next_scene) {
    s_current_scene = next_scene;
    switch (next_scene) {
    case SCENE_SPLASH:   SceneSplash_Enter(); break;
    case SCENE_MENU:     SceneMenu_Enter(); break;
    case SCENE_STORY:    SceneStory_Enter(); break;
    case SCENE_GAME:     SceneGame_Enter(); break;
    case SCENE_GAMEOVER: break;
    case SCENE_BGM:      SceneBGM_Enter(); break;
    }
}

GameSceneID Scene_GetCurrent(void) {
    return s_current_scene;
}

int main(void) {
#ifdef PLATFORM_MIYOO
    Platform_Init();
#endif

    // 1. Initialize Subsystems
    GPU_Init();
    PAD_Init();
    SPU_Init();
    CD_Init();
    ScoreManager_Init();

    // 2. Start with Splash Scene
    Scene_Switch(SCENE_SPLASH);

    const float dt = 1.0f / 60.0f; // 60 FPS update rate

    // 3. Master Game Loop
    while (1) {
#ifdef PLATFORM_MIYOO
        Platform_PollInput();
#endif
        // Poll Controller Input
        PAD_Update();

        // Update CD-DA Audio Subsystem
        CD_Update(dt);

        // Update Active Scene
        switch (s_current_scene) {
        case SCENE_SPLASH:   SceneSplash_Update(dt); break;
        case SCENE_MENU:     SceneMenu_Update(dt); break;
        case SCENE_STORY:    SceneStory_Update(dt); break;
        case SCENE_GAME:     SceneGame_Update(dt); break;
        case SCENE_GAMEOVER: SceneGameOver_Update(dt); break;
        case SCENE_BGM:      SceneBGM_Update(dt); break;
        }

        // Render Frame
        GPU_BeginFrame();
        switch (s_current_scene) {
        case SCENE_SPLASH:   SceneSplash_Render(); break;
        case SCENE_MENU:     SceneMenu_Render(); break;
        case SCENE_STORY:    SceneStory_Render(); break;
        case SCENE_GAME:     SceneGame_Render(); break;
        case SCENE_GAMEOVER: SceneGameOver_Render(); break;
        case SCENE_BGM:      SceneBGM_Render(); break;
        }
        GPU_EndFrame();

#ifdef PLATFORM_MIYOO
        Platform_Flip(GPU_GetFramebuffer());
        usleep(16666); // ~60 FPS
#endif
    }

#ifdef PLATFORM_MIYOO
    Platform_Shutdown();
#endif
    return 0;
}
