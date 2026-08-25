#include "zombie.h"
#include "entities/player.h"
#include "entities/pickup.h"
#include "ps1_gpu.h"
#include "systems/texture_table.h"
#include <stdlib.h>
#include <math.h>

static Zombie s_zombies[MAX_ZOMBIES];

void Zombie_InitPool(void) {
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        s_zombies[i].active = false;
    }
}

Zombie* Zombie_Spawn(float x, float y, ZombieType type) {
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        if (!s_zombies[i].active) {
            Zombie *z = &s_zombies[i];
            z->x = x;
            z->y = y;
            z->type = type;
            z->anim_frame = rand() % 8;
            z->anim_timer = 0.0f;
            z->facing_left = false;
            z->damage_flash_timer = 0.0f;
            z->active = true;

            switch (type) {
            case ZOMBIE_NORMAL:
                z->max_health = 20;
                z->health = 20;
                z->speed = 30.0f;
                z->points = 10;
                z->energy_reward = 3.0f;
                break;
            case ZOMBIE_STRONG:
                z->max_health = 45;
                z->health = 45;
                z->speed = 22.0f;
                z->points = 30;
                z->energy_reward = 8.0f;
                break;
            case ZOMBIE_SKELETON:
                z->max_health = 25;
                z->health = 25;
                z->speed = 38.0f;
                z->points = 20;
                z->energy_reward = 5.0f;
                break;
            }
            return z;
        }
    }
    return NULL;
}

void Zombie_UpdateAll(float dt, float player_x, float player_y) {
    Player *player = Player_GetInstance();

    for (int i = 0; i < MAX_ZOMBIES; i++) {
        if (!s_zombies[i].active) continue;
        Zombie *z = &s_zombies[i];

        // Move towards player
        float dx = player_x - z->x;
        float dy = player_y - z->y;
        float len = sqrtf(dx*dx + dy*dy);

        if (len > 0.001f) {
            z->x += (dx / len) * z->speed * dt;
            z->y += (dy / len) * z->speed * dt;
            z->facing_left = (dx < 0.0f);
        }

        // Animation
        z->anim_timer += dt;
        int frame_count = (z->type == ZOMBIE_SKELETON) ? 12 : 14;
        if (z->anim_timer >= 0.12f) {
            z->anim_timer = 0.0f;
            z->anim_frame = (z->anim_frame + 1) % frame_count;
        }

        if (z->damage_flash_timer > 0.0f) {
            z->damage_flash_timer -= dt;
        }

        // Contact damage with player
        if (len < 16.0f && !player->is_dead) {
            Player_TakeDamage(player, 10);
        }
    }
}

void Zombie_TakeDamage(Zombie *zombie, int amount) {
    if (!zombie->active) return;
    zombie->health -= amount;
    zombie->damage_flash_timer = 0.12f;

    if (zombie->health <= 0) {
        Zombie_Kill(zombie);
    }
}

void Zombie_Kill(Zombie *zombie) {
    if (!zombie->active) return;
    zombie->active = false;

    Player *player = Player_GetInstance();
    if (player) {
        player->stats.score += zombie->points;
        Player_GainSpecialEnergy(player, zombie->energy_reward);
    }

    // Spawn XP
    Pickup_Spawn(zombie->x, zombie->y, PICKUP_XP, 10);

    // 20% chance to spawn Gold
    if (rand() % 5 == 0) {
        Pickup_Spawn(zombie->x + 8.0f, zombie->y, PICKUP_GOLD, 1);
    }
}

void Zombie_RenderAll(void) {
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        if (!s_zombies[i].active) continue;
        Zombie *z = &s_zombies[i];

        uint8_t r = 128, g = 128, b = 128;
        if (z->damage_flash_timer > 0.0f) {
            r = 255; g = 50; b = 50;
        }

        // In zombie atlas (256x256), 8 frames per row, 32x32 per frame:
        // Row offset: normal = 0, strong = 14 frames, skeleton = 28 frames
        int base_frame = (z->type == ZOMBIE_NORMAL) ? 0 :
                         ((z->type == ZOMBIE_STRONG) ? 14 : 28);
        int frame_index = base_frame + z->anim_frame;

        int u = (frame_index % 8) * 32;
        int v = (frame_index / 8) * 32;

        int zx = (int)z->x - 16;
        int zy = (int)z->y - 16;

        GPU_DrawSpriteFlipped(zx, zy, 32, 32, u, v,
                              TEX_ZOMBIE_VRAM_X, TEX_ZOMBIE_VRAM_Y,
                              TEX_ZOMBIE_CLUT_X, TEX_ZOMBIE_CLUT_Y,
                              z->facing_left, r, g, b, BLEND_OFF, Z_CHARACTERS);
    }
}

Zombie* Zombie_GetArray(void) {
    return s_zombies;
}
