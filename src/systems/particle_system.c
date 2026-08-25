#include "particle_system.h"
#include "ps1_gpu.h"
#include <stdlib.h>
#include <math.h>

#define MAX_SPECIAL_EFFECTS 8
#define MAX_FOG_PARTICLES   24

static SpecialEffect s_effects[MAX_SPECIAL_EFFECTS];
static FogParticle s_fog[MAX_FOG_PARTICLES];
static float s_shake_intensity = 0.0f;
static float s_shake_timer = 0.0f;
static int s_shake_x = 0;
static int s_shake_y = 0;

void ParticleSystem_Init(void) {
    for (int i = 0; i < MAX_SPECIAL_EFFECTS; i++) s_effects[i].active = false;
    for (int i = 0; i < MAX_FOG_PARTICLES; i++) s_fog[i].active = false;
    s_shake_intensity = 0.0f;
    s_shake_timer = 0.0f;
    s_shake_x = 0;
    s_shake_y = 0;
}

static SpecialEffect* AllocEffect(EffectType type, float duration) {
    for (int i = 0; i < MAX_SPECIAL_EFFECTS; i++) {
        if (!s_effects[i].active) {
            s_effects[i].type = type;
            s_effects[i].duration = duration;
            s_effects[i].timer = 0.0f;
            s_effects[i].active = true;
            return &s_effects[i];
        }
    }
    return &s_effects[0]; // Overwrite oldest
}

void ParticleSystem_TriggerTweener(float x) {
    SpecialEffect *fx = AllocEffect(FX_TWEENER_BEAM, 0.5f);
    fx->x = x;
    fx->y = 0;
    fx->r = 0; fx->g = 255; fx->b = 255; // Cyan
}

void ParticleSystem_TriggerOHBD(float x, float y) {
    SpecialEffect *fx = AllocEffect(FX_OHBD_SWEEP, 0.6f);
    fx->x = x;
    fx->y = y;
    fx->r = 255; fx->g = 0; fx->b = 255; // Magenta
}

void ParticleSystem_TriggerBrutehand(float x, float y) {
    SpecialEffect *fx = AllocEffect(FX_BRUTEHAND_CONE, 0.5f);
    fx->x = x;
    fx->y = y;
    fx->r = 255; fx->g = 140; fx->b = 0; // Orange
}

void ParticleSystem_TriggerLasso(float x, float y) {
    SpecialEffect *fx = AllocEffect(FX_LASSO_WHIP, 0.6f);
    fx->x = x;
    fx->y = y;
    fx->r = 50; fx->g = 255; fx->b = 50; // Neon Green
}

void ParticleSystem_TriggerSamprasDunk(float x, float y) {
    SpecialEffect *fx = AllocEffect(FX_SAMPRAS_DUNK, 0.4f);
    fx->x = x;
    fx->y = y;
    fx->r = 255; fx->g = 255; fx->b = 255; // White
}

void ParticleSystem_TriggerClayShockwave(float x, float y) {
    SpecialEffect *fx = AllocEffect(FX_CLAY_SHOCKWAVE, 0.9f);
    fx->x = x;
    fx->y = y;
    fx->r = 220; fx->g = 100; fx->b = 20; // Clay Orange
}

void ParticleSystem_TriggerExplosion(float x, float y, float radius) {
    SpecialEffect *fx = AllocEffect(FX_EXPLOSION, 0.3f);
    fx->x = x;
    fx->y = y;
    fx->param1 = radius;
    fx->r = 255; fx->g = 160; fx->b = 0;
}

void ParticleSystem_TriggerScreenShake(float intensity, float duration) {
    s_shake_intensity = intensity;
    s_shake_timer = duration;
}

void ParticleSystem_SpawnFog(int count) {
    for (int i = 0; i < count && i < MAX_FOG_PARTICLES; i++) {
        s_fog[i].x = (float)(rand() % SCREEN_WIDTH);
        s_fog[i].y = (float)(rand() % SCREEN_HEIGHT);
        s_fog[i].vx = ((float)(rand() % 20) - 10.0f) * 0.5f;
        s_fog[i].vy = ((float)(rand() % 20) - 10.0f) * 0.5f;
        s_fog[i].size = (float)(16 + (rand() % 24));
        s_fog[i].alpha = 0.2f + ((rand() % 20) / 100.0f);
        s_fog[i].active = true;
    }
}

void ParticleSystem_Update(float dt) {
    // Screen shake update
    if (s_shake_timer > 0.0f) {
        s_shake_timer -= dt;
        s_shake_x = (int)(((rand() % 100) - 50) * 0.02f * s_shake_intensity);
        s_shake_y = (int)(((rand() % 100) - 50) * 0.02f * s_shake_intensity);
    } else {
        s_shake_x = 0;
        s_shake_y = 0;
    }

    // Special effects update
    for (int i = 0; i < MAX_SPECIAL_EFFECTS; i++) {
        if (s_effects[i].active) {
            s_effects[i].timer += dt;
            if (s_effects[i].timer >= s_effects[i].duration) {
                s_effects[i].active = false;
            }
        }
    }

    // Fog update
    for (int i = 0; i < MAX_FOG_PARTICLES; i++) {
        if (s_fog[i].active) {
            s_fog[i].x += s_fog[i].vx * dt;
            s_fog[i].y += s_fog[i].vy * dt;
            if (s_fog[i].x < -30.0f) s_fog[i].x = SCREEN_WIDTH + 20.0f;
            if (s_fog[i].x > SCREEN_WIDTH + 30.0f) s_fog[i].x = -20.0f;
            if (s_fog[i].y < -30.0f) s_fog[i].y = SCREEN_HEIGHT + 20.0f;
            if (s_fog[i].y > SCREEN_HEIGHT + 30.0f) s_fog[i].y = -20.0f;
        }
    }
}

void ParticleSystem_Render(void) {
    for (int i = 0; i < MAX_SPECIAL_EFFECTS; i++) {
        if (!s_effects[i].active) continue;
        SpecialEffect *fx = &s_effects[i];
        float progress = fx->timer / fx->duration;

        switch (fx->type) {
        case FX_TWEENER_BEAM: {
            int beam_w = (int)(20.0f * (1.0f - progress * 0.5f));
            int bx = (int)fx->x - beam_w / 2;
            GPU_DrawRectBlend(bx, 0, beam_w, SCREEN_HEIGHT, fx->r, fx->g, fx->b, BLEND_ADDITIVE, Z_EFFECTS);
            GPU_DrawRectBlend(bx + beam_w / 4, 0, beam_w / 2, SCREEN_HEIGHT, 255, 255, 255, BLEND_ADDITIVE, Z_EFFECTS);
            break;
        }
        case FX_OHBD_SWEEP: {
            int cy = (int)fx->y;
            for (int dx = -SCREEN_WIDTH; dx < SCREEN_WIDTH; dx += 4) {
                int py = cy + dx;
                if (py >= 0 && py < SCREEN_HEIGHT) {
                    GPU_DrawRectBlend((int)fx->x + dx, py, 12, 12, fx->r, fx->g, fx->b, BLEND_ADDITIVE, Z_EFFECTS);
                }
            }
            break;
        }
        case FX_BRUTEHAND_CONE: {
            int top_w = (int)(180.0f * progress);
            int h = (int)(fx->y);
            GPU_DrawCone((int)fx->x, 0, top_w, h, fx->r, fx->g, fx->b, BLEND_ADDITIVE, Z_EFFECTS);
            break;
        }
        case FX_LASSO_WHIP: {
            int start_y = (int)fx->y;
            // Draw Z-whip lines
            GPU_DrawLine((int)fx->x, start_y, SCREEN_WIDTH - 20, start_y - 30, fx->r, fx->g, fx->b, Z_EFFECTS);
            GPU_DrawLine(SCREEN_WIDTH - 20, start_y - 30, 20, start_y - 70, fx->r, fx->g, fx->b, Z_EFFECTS);
            GPU_DrawLine(20, start_y - 70, SCREEN_WIDTH - 20, start_y - 110, fx->r, fx->g, fx->b, Z_EFFECTS);
            break;
        }
        case FX_SAMPRAS_DUNK: {
            int radius = (int)(160.0f * progress);
            GPU_DrawCircle((int)fx->x, (int)fx->y, radius, fx->r, fx->g, fx->b, BLEND_ADDITIVE, Z_EFFECTS);
            break;
        }
        case FX_CLAY_SHOCKWAVE: {
            int radius = (int)(120.0f * progress);
            GPU_DrawCircle((int)fx->x, (int)fx->y, radius, fx->r, fx->g, fx->b, BLEND_ADDITIVE, Z_EFFECTS);
            break;
        }
        case FX_EXPLOSION: {
            int radius = (int)(fx->param1 * (1.0f - progress * 0.3f));
            GPU_DrawCircle((int)fx->x, (int)fx->y, radius, fx->r, fx->g, fx->b, BLEND_ADDITIVE, Z_EFFECTS);
            break;
        }
        default:
            break;
        }
    }
}

void ParticleSystem_RenderFog(void) {
    for (int i = 0; i < MAX_FOG_PARTICLES; i++) {
        if (s_fog[i].active) {
            int s = (int)s_fog[i].size;
            GPU_DrawRectBlend((int)s_fog[i].x - s/2, (int)s_fog[i].y - s/2, s, s, 200, 200, 220, BLEND_50_50, Z_FOG);
        }
    }
}

int ParticleSystem_GetShakeX(void) { return s_shake_x; }
int ParticleSystem_GetShakeY(void) { return s_shake_y; }
