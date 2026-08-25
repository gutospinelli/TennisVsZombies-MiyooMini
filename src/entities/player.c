#include "player.h"
#include "ps1_pad.h"
#include "ps1_gpu.h"
#include "ps1_spu.h"
#include "systems/texture_table.h"
#include "systems/particle_system.h"
#include "entities/zombie.h"
#include "entities/boss.h"
#include <stdlib.h>
#include <math.h>

static Player s_player_instance;

Player* Player_GetInstance(void) {
    return &s_player_instance;
}

void Player_Init(Player *player) {
    player->x = SCREEN_MID_X;
    player->y = COURT_NET_Y + 60.0f;
    player->direction = DIR_DOWN;
    player->anim_frame = 0;
    player->anim_timer = 0.0f;
    player->is_moving = false;

    player->stats.max_health = 100;
    player->stats.health = 100;
    player->stats.speed = 95.0f;
    player->stats.power = 10;
    player->stats.level = 1;
    player->stats.experience = 0;
    player->stats.gold_this_run = 0;
    player->stats.score = 0;
    player->stats.special_energy = 0.0f;

    player->is_invincible = false;
    player->invincible_timer = 0.0f;
    player->damage_flash_timer = 0.0f;

    player->last_special_name = NULL;
    player->special_announcement_timer = 0.0f;
    player->is_dead = false;

    Skill_Init(&player->skills[0], SKILL_FOREHAND);
    Skill_Init(&player->skills[1], SKILL_BACKHAND);
    Skill_Init(&player->skills[2], SKILL_DROPSHOT);
}

void Player_Update(Player *player, float dt) {
    if (player->is_dead) return;

    // Handle Input & Movement
    float dx = 0.0f;
    float dy = 0.0f;

    if (PAD_IsHeld(PAD_LEFT))  dx -= 1.0f;
    if (PAD_IsHeld(PAD_RIGHT)) dx += 1.0f;
    if (PAD_IsHeld(PAD_UP))    dy -= 1.0f;
    if (PAD_IsHeld(PAD_DOWN))  dy += 1.0f;

    player->is_moving = (dx != 0.0f || dy != 0.0f);

    if (player->is_moving) {
        // Normalize diagonal
        if (dx != 0.0f && dy != 0.0f) {
            dx *= 0.7071f;
            dy *= 0.7071f;
        }

        // Determine direction
        if (fabsf(dx) > fabsf(dy)) {
            player->direction = (dx > 0.0f) ? DIR_RIGHT : DIR_LEFT;
        } else {
            player->direction = (dy > 0.0f) ? DIR_DOWN : DIR_UP;
        }

        // Update position clamped to full court
        player->x += dx * player->stats.speed * dt;
        player->y += dy * player->stats.speed * dt;

        if (player->x < COURT_LEFT + 12.0f) player->x = COURT_LEFT + 12.0f;
        if (player->x > COURT_RIGHT - 12.0f) player->x = COURT_RIGHT - 12.0f;
        if (player->y < COURT_TOP + 12.0f) player->y = COURT_TOP + 12.0f;
        if (player->y > COURT_BOTTOM - 12.0f) player->y = COURT_BOTTOM - 12.0f;

        // Animation
        player->anim_timer += dt;
        if (player->anim_timer >= 0.1f) {
            player->anim_timer = 0.0f;
            player->anim_frame = (player->anim_frame + 1) % 10;
        }
    } else {
        player->anim_frame = 0;
    }

    // Invincibility and Flash timers
    if (player->is_invincible) {
        player->invincible_timer -= dt;
        if (player->invincible_timer <= 0.0f) {
            player->is_invincible = false;
        }
    }
    if (player->damage_flash_timer > 0.0f) {
        player->damage_flash_timer -= dt;
    }
    if (player->special_announcement_timer > 0.0f) {
        player->special_announcement_timer -= dt;
    }

    // Update Skills
    for (int i = 0; i < MAX_SKILLS; i++) {
        Skill_Update(&player->skills[i], dt, player->x, player->y);
    }
}

void Player_TakeDamage(Player *player, int amount) {
    if (player->is_invincible || player->is_dead) return;

    player->stats.health -= amount;
    player->damage_flash_timer = 0.15f;
    player->is_invincible = true;
    player->invincible_timer = 0.5f;

    // Play random zombie attack sound
    if (rand() % 2 == 0) {
        SPU_PlaySFX(SFX_ID_SFX_ZOMBIEATTACK1);
    } else {
        SPU_PlaySFX(SFX_ID_SFX_ZOMBIEATTACK2);
    }

    if (player->stats.health <= 0) {
        player->stats.health = 0;
        player->is_dead = true;
        SPU_PlaySFX(SFX_ID_SFX_GAMEOVER);
    }
}

void Player_GainXP(Player *player, int amount) {
    player->stats.experience += amount;
    int needed = player->stats.level * 100;
    if (player->stats.experience >= needed) {
        player->stats.level++;
        player->stats.experience -= needed;

        // Level up: upgrade or unlock skill
        int unlk_count = 0;
        for (int i = 0; i < MAX_SKILLS; i++) {
            if (player->skills[i].unlocked) unlk_count++;
        }

        if (unlk_count < MAX_SKILLS && (rand() % 2 == 0)) {
            for (int i = 0; i < MAX_SKILLS; i++) {
                if (!player->skills[i].unlocked) {
                    Skill_Upgrade(&player->skills[i]);
                    break;
                }
            }
        } else {
            int r = rand() % unlk_count;
            int cur = 0;
            for (int i = 0; i < MAX_SKILLS; i++) {
                if (player->skills[i].unlocked) {
                    if (cur == r) {
                        Skill_Upgrade(&player->skills[i]);
                        break;
                    }
                    cur++;
                }
            }
        }
    }
}

void Player_GainSpecialEnergy(Player *player, float amount) {
    player->stats.special_energy += amount;
    if (player->stats.special_energy >= 100.0f) {
        player->stats.special_energy = 0.0f;
        Player_TriggerSpecialMove(player);
    }
}

void Player_CollectGold(Player *player, int amount) {
    player->stats.gold_this_run += amount;
}

void Player_TriggerSpecialMove(Player *player) {
    const char *specials[] = {
        "ROGER TWEENER!",
        "STANS OHBD!",
        "POTROS BRUTEHAND!",
        "SPANIARD LASSO!",
        "SAMPRAS DUNK!"
    };

    int choice = rand() % 5;
    player->last_special_name = specials[choice];
    player->special_announcement_timer = 1.5f;

    Zombie *zombies = Zombie_GetArray();
    Boss *boss = Boss_GetInstance();

    switch (choice) {
    case 0: // ROGER TWEENER!
        SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        ParticleSystem_TriggerTweener(player->x);
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active && fabsf(zombies[i].x - player->x) < 25.0f) {
                Zombie_TakeDamage(&zombies[i], 1000);
            }
        }
        if (boss && boss->active && fabsf(boss->x - player->x) < 35.0f) {
            Boss_TakeDamage(boss, 300);
        }
        break;

    case 1: // STANS OHBD!
        SPU_PlaySFX(SFX_ID_SFX_OHBH);
        ParticleSystem_TriggerOHBD(player->x, player->y);
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active) {
                float dist = fabsf((zombies[i].x - player->x) - (zombies[i].y - player->y)) * 0.7071f;
                if (dist < 30.0f) {
                    Zombie_TakeDamage(&zombies[i], 1000);
                }
            }
        }
        if (boss && boss->active) {
            Boss_TakeDamage(boss, 300);
        }
        break;

    case 2: // POTROS BRUTEHAND!
        SPU_PlaySFX(SFX_ID_SFX_POTRO);
        ParticleSystem_TriggerBrutehand(player->x, player->y);
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active && zombies[i].y < player->y) {
                float dy = player->y - zombies[i].y;
                float allowed_w = (dy / player->y) * 90.0f;
                if (fabsf(zombies[i].x - player->x) < allowed_w) {
                    Zombie_TakeDamage(&zombies[i], 1000);
                }
            }
        }
        if (boss && boss->active) {
            Boss_TakeDamage(boss, 350);
        }
        break;

    case 3: // SPANIARD LASSO!
        SPU_PlaySFX(SFX_ID_SFX_NADALLASSO);
        ParticleSystem_TriggerLasso(player->x, player->y);
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active && zombies[i].y > COURT_TOP && zombies[i].y < player->y + 10.0f) {
                Zombie_TakeDamage(&zombies[i], 1000);
            }
        }
        if (boss && boss->active) {
            Boss_TakeDamage(boss, 350);
        }
        break;

    case 4: // SAMPRAS DUNK!
        SPU_PlaySFX(SFX_ID_SFX_SAMPRAS);
        ParticleSystem_TriggerSamprasDunk(player->x, player->y);
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active) {
                float dx = zombies[i].x - player->x;
                float dy = zombies[i].y - player->y;
                if (sqrtf(dx*dx + dy*dy) < 120.0f) {
                    Zombie_TakeDamage(&zombies[i], 1000);
                }
            }
        }
        if (boss && boss->active) {
            Boss_TakeDamage(boss, 400);
        }
        break;
    }
}

void Player_Render(const Player *player) {
    if (player->is_dead) return;

    // Flash white/red if invincible or damaged
    uint8_t r = 128, g = 128, b = 128;
    if (player->damage_flash_timer > 0.0f) {
        r = 255; g = 50; b = 50;
    } else if (player->is_invincible && ((int)(player->invincible_timer * 20.0f) % 2 == 0)) {
        return; // Blink
    }

    // In player atlas (256x256), 8 frames per row, each frame 32x32:
    // Direction mapping:
    // DIR_DOWN: row 0 (frames 0..7) + row 1 (frames 8..9)
    // DIR_UP: row 1 (frames 2..7) + row 2 (frames 0..3)
    // DIR_RIGHT: row 2 (frames 4..7) + row 3 (frames 0..5)
    // DIR_LEFT: row 3 (frames 6..7) + row 4 (frames 0..7)
    int frame_index = (int)player->direction * 10 + player->anim_frame;
    int u = (frame_index % 8) * 32;
    int v = (frame_index / 8) * 32;

    int px = (int)player->x - 16;
    int py = (int)player->y - 16;

    GPU_DrawSpriteTinted(px, py, 32, 32, u, v,
                         TEX_PLAYER_VRAM_X, TEX_PLAYER_VRAM_Y,
                         TEX_PLAYER_CLUT_X, TEX_PLAYER_CLUT_Y,
                         r, g, b, BLEND_OFF, Z_CHARACTERS);
}
