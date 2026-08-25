#ifndef HUD_H
#define HUD_H

#include "entities/player.h"
#include "entities/boss.h"
#include "systems/spawn_manager.h"

void HUD_Init(void);
void HUD_Update(float dt);
void HUD_Render(const Player *player, const Boss *boss, const SpawnManager *sm);

#endif /* HUD_H */
