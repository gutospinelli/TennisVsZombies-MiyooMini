#ifndef ZOMBIE_H
#define ZOMBIE_H

#include "game_constants.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    ZOMBIE_NORMAL   = 0,
    ZOMBIE_STRONG   = 1,
    ZOMBIE_SKELETON = 2
} ZombieType;

typedef struct {
    float x, y;
    ZombieType type;
    int health;
    int max_health;
    float speed;
    int points;
    float energy_reward;

    int anim_frame;
    float anim_timer;
    bool facing_left;
    float damage_flash_timer;

    bool active;
} Zombie;

void Zombie_InitPool(void);
Zombie* Zombie_Spawn(float x, float y, ZombieType type);
void Zombie_UpdateAll(float dt, float player_x, float player_y);
void Zombie_RenderAll(void);
void Zombie_TakeDamage(Zombie *zombie, int amount);
void Zombie_Kill(Zombie *zombie);
Zombie* Zombie_GetArray(void);

#endif /* ZOMBIE_H */
