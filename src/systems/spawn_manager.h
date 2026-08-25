#ifndef SPAWN_MANAGER_H
#define SPAWN_MANAGER_H

#include "game_constants.h"
#include <stdbool.h>

typedef struct {
    float wave_timer;
    float last_spawn_timer;
    float spawn_interval;
    int current_boss_index; // 0 to 7
    bool is_boss_active;
    bool is_victory;

    int current_court_index;
    const char *court_announcement;
    float court_announcement_timer;
} SpawnManager;

void SpawnManager_Init(SpawnManager *sm);
void SpawnManager_Update(SpawnManager *sm, float dt);
void SpawnManager_OnBossDefeated(SpawnManager *sm);
const char* SpawnManager_GetCourtName(int court_idx);

#endif /* SPAWN_MANAGER_H */
