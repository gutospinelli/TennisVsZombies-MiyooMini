#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "game_constants.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    float x, y;
    float vx, vy;
    int damage;
    float lifespan;
    float radius;
    bool is_boss_shot;
    uint8_t r, g, b;
    bool active;
} Projectile;

void Projectile_InitPool(void);
Projectile* Projectile_Spawn(float x, float y, float vx, float vy, int damage, bool is_boss_shot);
void Projectile_Update(float dt);
void Projectile_Render(void);
Projectile* Projectile_GetArray(void);

#endif /* PROJECTILE_H */
