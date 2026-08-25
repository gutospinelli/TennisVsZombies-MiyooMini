#include "spawn_manager.h"
#include "entities/zombie.h"
#include "entities/boss.h"
#include "ps1_cd.h"
#include <stdlib.h>

static const char *s_court_names[8] = {
    "Clay Court",
    "Grass Court",
    "Hard Court",
    "Zombie Court",
    "Roland Ghouls",
    "Royal Wimbledoom",
    "The Undead Open",
    "ZTP Final: Last Survivors"
};

const char* SpawnManager_GetCourtName(int court_idx) {
    if (court_idx < 0 || court_idx >= 8) return "Tennis Court";
    return s_court_names[court_idx];
}

void SpawnManager_Init(SpawnManager *sm) {
    sm->wave_timer = 0.0f;
    sm->last_spawn_timer = 0.0f;
    sm->spawn_interval = 1.5f;
    sm->current_boss_index = 0;
    sm->is_boss_active = false;
    sm->is_victory = false;
    sm->current_court_index = 0;
    sm->court_announcement = s_court_names[0];
    sm->court_announcement_timer = 3.0f;
}

void SpawnManager_Update(SpawnManager *sm, float dt) {
    if (sm->is_victory) return;

    if (sm->court_announcement_timer > 0.0f) {
        sm->court_announcement_timer -= dt;
    }

    // Check Boss status
    Boss *boss = Boss_GetInstance();
    if (sm->is_boss_active) {
        if (boss && boss->defeated) {
            SpawnManager_OnBossDefeated(sm);
        }
        return; // Halt regular horde spawning while fighting boss
    }

    sm->wave_timer += dt;

    // After 60 seconds of survival, summon Boss
    if (sm->wave_timer >= 60.0f && !sm->is_boss_active) {
        sm->is_boss_active = true;
        Boss_Spawn((BossID)sm->current_boss_index);

        if (sm->current_boss_index == 7) {
            // Fed-Eater Final Showdown
            CD_PlayTrack(CD_TRACK_LASTBOSS, true);
        } else {
            CD_PlayTrack(CD_TRACK_BOSS, true);
        }
        return;
    }

    // Regular horde spawning
    sm->last_spawn_timer += dt;
    if (sm->last_spawn_timer >= sm->spawn_interval) {
        sm->last_spawn_timer = 0.0f;

        // Decrease interval slowly
        if (sm->spawn_interval > 0.4f) {
            sm->spawn_interval -= 0.005f;
        }

        // Spawn zombie above court
        float spawn_x = (float)(COURT_LEFT + 20 + (rand() % (COURT_RIGHT - COURT_LEFT - 40)));
        float spawn_y = (float)(COURT_TOP - 15);

        // Random type: 60% normal, 25% strong, 15% skeleton
        int r = rand() % 100;
        ZombieType zt = ZOMBIE_NORMAL;
        if (r >= 85) zt = ZOMBIE_SKELETON;
        else if (r >= 60) zt = ZOMBIE_STRONG;

        Zombie_Spawn(spawn_x, spawn_y, zt);
    }
}

void SpawnManager_OnBossDefeated(SpawnManager *sm) {
    sm->is_boss_active = false;
    sm->current_boss_index++;
    sm->wave_timer = 0.0f;

    if (sm->current_boss_index >= BOSS_COUNT) {
        // Victory!
        sm->is_victory = true;
    } else {
        sm->current_court_index = sm->current_boss_index % 8;
        sm->court_announcement = s_court_names[sm->current_court_index];
        sm->court_announcement_timer = 3.0f;
        CD_PlayTrack(CD_TRACK_REGULAR, true);
    }
}
