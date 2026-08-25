#ifndef SCENE_H
#define SCENE_H

#include "game_constants.h"

// Scene lifecycle functions
void SceneSplash_Enter(void);
void SceneSplash_Update(float dt);
void SceneSplash_Render(void);

void SceneMenu_Enter(void);
void SceneMenu_Update(float dt);
void SceneMenu_Render(void);

void SceneStory_Enter(void);
void SceneStory_Update(float dt);
void SceneStory_Render(void);

void SceneGame_Enter(void);
void SceneGame_Update(float dt);
void SceneGame_Render(void);

void SceneGameOver_Enter(int final_score, bool is_victory);
void SceneGameOver_Update(float dt);
void SceneGameOver_Render(void);

void SceneBGM_Enter(void);
void SceneBGM_Update(float dt);
void SceneBGM_Render(void);

// Scene switcher
void Scene_Switch(GameSceneID next_scene);
GameSceneID Scene_GetCurrent(void);

#endif /* SCENE_H */
