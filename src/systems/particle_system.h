#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include "game_constants.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    FX_NONE,
    FX_TWEENER_BEAM,      // Roger Tweener cyan laser column
    FX_OHBD_SWEEP,         // Stan OHBD diagonal purple beam
    FX_BRUTEHAND_CONE,     // Potro Brutehand expanding orange cone
    FX_LASSO_WHIP,         // Spaniard Lasso green Z-whip
    FX_SAMPRAS_DUNK,       // Sampras Dunk expanding radial blast
    FX_CLAY_SHOCKWAVE,     // Guga Morten clay shockwave
    FX_EXPLOSION,          // Drop Shot blast
    FX_SCREEN_SHAKE        // Screen shake
} EffectType;

typedef struct {
    EffectType type;
    float x, y;
    float timer;
    float duration;
    float param1;
    float param2;
    uint8_t r, g, b;
    bool active;
} SpecialEffect;

typedef struct {
    float x, y;
    float vx, vy;
    float alpha;
    float size;
    bool active;
} FogParticle;

void ParticleSystem_Init(void);
void ParticleSystem_Update(float dt);
void ParticleSystem_Render(void);

// Triggers
void ParticleSystem_TriggerTweener(float x);
void ParticleSystem_TriggerOHBD(float x, float y);
void ParticleSystem_TriggerBrutehand(float x, float y);
void ParticleSystem_TriggerLasso(float x, float y);
void ParticleSystem_TriggerSamprasDunk(float x, float y);
void ParticleSystem_TriggerClayShockwave(float x, float y);
void ParticleSystem_TriggerExplosion(float x, float y, float radius);
void ParticleSystem_TriggerScreenShake(float intensity, float duration);

// Fog Emitter
void ParticleSystem_SpawnFog(int count);
void ParticleSystem_RenderFog(void);

// Screen shake offset
int ParticleSystem_GetShakeX(void);
int ParticleSystem_GetShakeY(void);

#endif /* PARTICLE_SYSTEM_H */
