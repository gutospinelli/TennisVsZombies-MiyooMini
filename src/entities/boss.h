#ifndef BOSS_H
#define BOSS_H

#include "game_constants.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    BOSS_ALCARAGE   = 0,
    BOSS_ILSINCCATORE = 1,
    BOSS_DJOKOVOID  = 2,
    BOSS_GUGAMORTEN = 3,
    BOSS_MURRAI     = 4,
    BOSS_AGHASTLY   = 5,
    BOSS_ELTOROMIURA = 6,
    BOSS_FEDEATER   = 7,
    BOSS_COUNT      = 8
} BossID;

typedef enum {
    BOSS_ANIM_IDLE,
    BOSS_ANIM_ATTACK,
    BOSS_ANIM_HIT,
    BOSS_ANIM_DEATH
} BossAnimState;

typedef struct {
    BossID id;
    const char *name;
    float x, y;
    float target_x, target_y;
    int health;
    int max_health;
    float speed;

    float attack_timer;
    float attack_cooldown;
    bool is_enraged;

    // Dash / Charge state (Alca-Rage, El Toro)
    bool is_dashing;
    float dash_tx, dash_ty;
    float dash_duration;
    float dash_timer;

    BossAnimState anim_state;
    int anim_frame;
    float anim_timer;
    float hit_flash_timer;

    bool active;
    bool defeated;
} Boss;

void Boss_Init(void);
Boss* Boss_Spawn(BossID id);
void Boss_Update(Boss *boss, float dt, float player_x, float player_y);
void Boss_Render(const Boss *boss);
void Boss_TakeDamage(Boss *boss, int amount);
void Boss_Kill(Boss *boss);
Boss* Boss_GetInstance(void);

#endif /* BOSS_H */
