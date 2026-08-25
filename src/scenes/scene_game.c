#include "scene.h"
#include "ps1_gpu.h"
#include "ps1_pad.h"
#include "ps1_spu.h"
#include "ps1_cd.h"
#include "entities/player.h"
#include "entities/zombie.h"
#include "entities/boss.h"
#include "entities/projectile.h"
#include "entities/pickup.h"
#include "systems/spawn_manager.h"
#include "systems/particle_system.h"
#include "systems/texture_table.h"
#include "ui/hud.h"
#include <stddef.h>
#include <math.h>

static Player *s_player = NULL;
static Boss *s_boss = NULL;
static SpawnManager s_spawn_mgr;
static float s_game_time = 0.0f;

void SceneGame_Enter(void) {
    s_player = Player_GetInstance();
    Player_Init(s_player);

    Zombie_InitPool();
    Boss_Init();
    s_boss = Boss_GetInstance();

    Projectile_InitPool();
    Pickup_InitPool();
    ParticleSystem_Init();
    SpawnManager_Init(&s_spawn_mgr);
    HUD_Init();

    s_game_time = 0.0f;
    CD_PlayTrack(CD_TRACK_REGULAR, true);
    GPU_SetAmbientLight(255, 255, 255);
}

void SceneGame_Update(float dt) {
    s_game_time += dt;

    // Day-to-night ambient lighting cycle (dims over 15 minutes)
    float night_progress = s_game_time / 900.0f;
    if (night_progress > 1.0f) night_progress = 1.0f;
    uint8_t ambient = (uint8_t)(255 - (night_progress * 130.0f));
    GPU_SetAmbientLight(ambient, ambient, (uint8_t)(ambient * 0.9f));

    // Update Entities
    Player_Update(s_player, dt);
    Zombie_UpdateAll(dt, s_player->x, s_player->y);
    if (s_boss && s_boss->active) {
        Boss_Update(s_boss, dt, s_player->x, s_player->y);
    }
    Projectile_Update(dt);
    Pickup_Update(dt);
    ParticleSystem_Update(dt);
    SpawnManager_Update(&s_spawn_mgr, dt);
    HUD_Update(dt);

    // Collision: Projectiles vs Zombies & Boss
    Projectile *projectiles = Projectile_GetArray();
    Zombie *zombies = Zombie_GetArray();

    for (int p_idx = 0; p_idx < MAX_PROJECTILES; p_idx++) {
        if (!projectiles[p_idx].active) continue;
        Projectile *p = &projectiles[p_idx];

        if (p->is_boss_shot) {
            // Boss shot vs Player
            float dist_p = sqrtf((p->x - s_player->x)*(p->x - s_player->x) + (p->y - s_player->y)*(p->y - s_player->y));
            if (dist_p < p->radius + 8.0f) {
                Player_TakeDamage(s_player, p->damage);
                p->active = false;
            }
            continue;
        }

        // Player projectile vs Zombies
        bool hit = false;
        for (int z_idx = 0; z_idx < MAX_ZOMBIES; z_idx++) {
            if (!zombies[z_idx].active) continue;
            Zombie *z = &zombies[z_idx];
            float dist_z = sqrtf((p->x - z->x)*(p->x - z->x) + (p->y - z->y)*(p->y - z->y));
            if (dist_z < 16.0f) {
                Zombie_TakeDamage(z, p->damage);
                hit = true;
                break;
            }
        }

        // Player projectile vs Boss
        if (!hit && s_boss && s_boss->active) {
            float dist_b = sqrtf((p->x - s_boss->x)*(p->x - s_boss->x) + (p->y - s_boss->y)*(p->y - s_boss->y));
            if (dist_b < 28.0f) {
                Boss_TakeDamage(s_boss, p->damage);
                hit = true;
            }
        }

        if (hit) {
            p->active = false;
        }
    }

    // Collision: Player vs Pickups (XP & Gold)
    Pickup *pickups = Pickup_GetArray();
    for (int i = 0; i < MAX_PICKUPS; i++) {
        if (!pickups[i].active) continue;
        Pickup *pk = &pickups[i];
        float dist = sqrtf((s_player->x - pk->x)*(s_player->x - pk->x) + (s_player->y - pk->y)*(s_player->y - pk->y));
        if (dist < 18.0f) {
            if (pk->type == PICKUP_XP) {
                Player_GainXP(s_player, pk->amount);
            } else {
                Player_CollectGold(s_player, pk->amount);
            }
            pk->active = false;
        }
    }

    // Check Victory
    if (s_spawn_mgr.is_victory) {
        SceneGameOver_Enter(s_player->stats.score, true);
        Scene_Switch(SCENE_GAMEOVER);
        return;
    }

    // Check Game Over
    if (s_player->is_dead) {
        SceneGameOver_Enter(s_player->stats.score, false);
        Scene_Switch(SCENE_GAMEOVER);
        return;
    }
}

void SceneGame_Render(void) {
    int shake_x = ParticleSystem_GetShakeX();
    int shake_y = ParticleSystem_GetShakeY();

    // 1. Court Background
    int court_clut_y = TEX_COURT_CLUT_Y_BASE + (s_spawn_mgr.current_court_index % 8);
    int cx = (SCREEN_WIDTH - 256) / 2 + shake_x;
    int cy = (SCREEN_HEIGHT - 240) / 2 + shake_y;

    GPU_DrawSprite(cx, cy, 256, 240, 0, 0,
                   TEX_COURT_VRAM_X, TEX_COURT_VRAM_Y,
                   TEX_COURT_CLUT_X, court_clut_y, Z_FLOOR);

    // 2. Tennis Net
    int net_y = COURT_NET_Y + shake_y;
    GPU_DrawLine(COURT_LEFT + shake_x, net_y, COURT_RIGHT + shake_x, net_y, 255, 255, 255, Z_NET);
    GPU_DrawLine(COURT_LEFT + shake_x, net_y + 1, COURT_RIGHT + shake_x, net_y + 1, 200, 200, 200, Z_NET);

    // Net Posts
    GPU_DrawRect(COURT_LEFT - 2 + shake_x, net_y - 6, 3, 12, 100, 100, 100, Z_NET);
    GPU_DrawRect(COURT_RIGHT + shake_x, net_y - 6, 3, 12, 100, 100, 100, Z_NET);

    // 3. Pickups
    Pickup_Render();

    // 4. Projectiles
    Projectile_Render();

    // 5. Enemies (Zombies & Boss)
    Zombie_RenderAll();
    if (s_boss && s_boss->active) {
        Boss_Render(s_boss);
    }

    // 6. Player
    Player_Render(s_player);

    // 7. Special Effects & Fog
    ParticleSystem_Render();

    // 8. HUD
    HUD_Render(s_player, s_boss, &s_spawn_mgr);
}
