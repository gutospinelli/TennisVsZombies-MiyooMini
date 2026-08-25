#include "pickup.h"
#include "ps1_gpu.h"
#include "systems/texture_table.h"
#include <stddef.h>
#include <math.h>

static Pickup s_pickups[MAX_PICKUPS];

void Pickup_InitPool(void) {
    for (int i = 0; i < MAX_PICKUPS; i++) {
        s_pickups[i].active = false;
    }
}

Pickup* Pickup_Spawn(float x, float y, PickupType type, int amount) {
    for (int i = 0; i < MAX_PICKUPS; i++) {
        if (!s_pickups[i].active) {
            Pickup *p = &s_pickups[i];
            p->x = x;
            p->y = y;
            p->type = type;
            p->amount = amount;
            p->bob_timer = (float)(i * 0.5f);
            p->active = true;
            return p;
        }
    }
    return NULL;
}

void Pickup_Update(float dt) {
    for (int i = 0; i < MAX_PICKUPS; i++) {
        if (s_pickups[i].active) {
            s_pickups[i].bob_timer += dt * 4.0f;
        }
    }
}

void Pickup_Render(void) {
    for (int i = 0; i < MAX_PICKUPS; i++) {
        if (!s_pickups[i].active) continue;
        Pickup *p = &s_pickups[i];
        int bob_y = (int)(sinf(p->bob_timer) * 2.0f);
        int px = (int)p->x - 4;
        int py = (int)p->y - 4 + bob_y;

        if (p->type == PICKUP_XP) {
            // Cyan XP Gem at U=16, V=0 in UI atlas
            GPU_DrawSprite(px, py, 8, 8, 16, 0,
                           TEX_UI_VRAM_X, TEX_UI_VRAM_Y, TEX_UI_CLUT_X, TEX_UI_CLUT_Y, Z_PICKUPS);
        } else {
            // Yellow Gold Coin at U=32, V=0 in UI atlas
            GPU_DrawSprite(px, py, 8, 8, 32, 0,
                           TEX_UI_VRAM_X, TEX_UI_VRAM_Y, TEX_UI_CLUT_X, TEX_UI_CLUT_Y, Z_PICKUPS);
        }
    }
}

Pickup* Pickup_GetArray(void) {
    return s_pickups;
}
