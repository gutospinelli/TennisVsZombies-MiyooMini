#include "projectile.h"
#include "ps1_gpu.h"
#include "systems/texture_table.h"
#include <stddef.h>

static Projectile s_projectiles[MAX_PROJECTILES];

void Projectile_InitPool(void) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        s_projectiles[i].active = false;
    }
}

Projectile* Projectile_Spawn(float x, float y, float vx, float vy, int damage, bool is_boss_shot) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!s_projectiles[i].active) {
            Projectile *p = &s_projectiles[i];
            p->x = x;
            p->y = y;
            p->vx = vx;
            p->vy = vy;
            p->damage = damage;
            p->lifespan = 3.0f;
            p->radius = is_boss_shot ? 6.0f : 4.0f;
            p->is_boss_shot = is_boss_shot;
            p->r = 255; p->g = 255; p->b = 0; // Yellow ball
            p->active = true;
            return p;
        }
    }
    return NULL;
}

void Projectile_Update(float dt) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!s_projectiles[i].active) continue;
        Projectile *p = &s_projectiles[i];
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->lifespan -= dt;

        if (p->lifespan <= 0.0f || p->x < -10.0f || p->x > SCREEN_WIDTH + 10.0f ||
            p->y < -10.0f || p->y > SCREEN_HEIGHT + 10.0f) {
            p->active = false;
        }
    }
}

void Projectile_Render(void) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!s_projectiles[i].active) continue;
        Projectile *p = &s_projectiles[i];
        if (p->is_boss_shot) {
            // Glowing Boss Orb
            GPU_DrawCircle((int)p->x, (int)p->y, (int)p->radius, p->r, p->g, p->b, BLEND_ADDITIVE, Z_PROJECTILES);
        } else {
            // Tennis Ball Sprite (8x8 from UI atlas at 0,0)
            GPU_DrawSprite((int)p->x - 4, (int)p->y - 4, 8, 8, 0, 0,
                           TEX_UI_VRAM_X, TEX_UI_VRAM_Y, TEX_UI_CLUT_X, TEX_UI_CLUT_Y, Z_PROJECTILES);
        }
    }
}

Projectile* Projectile_GetArray(void) {
    return s_projectiles;
}
