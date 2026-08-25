#include "boss.h"
#include "entities/player.h"
#include "entities/projectile.h"
#include "ps1_gpu.h"
#include "ps1_spu.h"
#include "systems/texture_table.h"
#include "systems/particle_system.h"
#include <math.h>

static Boss s_boss_instance;

static const char *s_boss_names[BOSS_COUNT] = {
    "Alca-Rage",
    "Sin-Eater",
    "Djokovoid",
    "Guga Morten",
    "Murr-AI!",
    "Aghastly",
    "El Toro Miura",
    "Fed-Eater"
};

static const int s_boss_healths[BOSS_COUNT] = {
    1200, 1500, 1800, 2200, 2800, 3500, 4500, 6000
};

Boss* Boss_GetInstance(void) {
    return &s_boss_instance;
}

void Boss_Init(void) {
    s_boss_instance.active = false;
    s_boss_instance.defeated = false;
}

Boss* Boss_Spawn(BossID id) {
    if (id < 0 || id >= BOSS_COUNT) id = BOSS_ALCARAGE;
    Boss *boss = &s_boss_instance;
    boss->id = id;
    boss->name = s_boss_names[id];
    boss->x = SCREEN_MID_X;
    boss->y = COURT_TOP + 30.0f;
    boss->max_health = s_boss_healths[id];
    boss->health = boss->max_health;
    boss->speed = 20.0f;

    boss->attack_timer = 0.0f;
    boss->attack_cooldown = 4.0f;
    boss->is_enraged = false;

    boss->is_dashing = false;
    boss->dash_timer = 0.0f;
    boss->dash_duration = 0.0f;

    boss->anim_state = BOSS_ANIM_IDLE;
    boss->anim_frame = 0;
    boss->anim_timer = 0.0f;
    boss->hit_flash_timer = 0.0f;

    boss->active = true;
    boss->defeated = false;
    return boss;
}

static void Boss_PerformSpecialAttack(Boss *boss, float target_x, float target_y) {
    boss->anim_state = BOSS_ANIM_ATTACK;
    boss->anim_frame = 0;
    boss->anim_timer = 0.0f;

    switch (boss->id) {
    case BOSS_ALCARAGE:
        SPU_PlaySFX(SFX_ID_SFX_TWEENER);
        boss->is_dashing = true;
        boss->dash_tx = target_x;
        boss->dash_ty = target_y;
        boss->dash_duration = 0.8f;
        boss->dash_timer = 0.0f;
        break;

    case BOSS_ILSINCCATORE: {
        SPU_PlaySFX(SFX_ID_SFX_SAMPRAS);
        float dx = target_x - boss->x;
        float dy = target_y - boss->y;
        float len = sqrtf(dx*dx + dy*dy);
        if (len > 0.001f) {
            Projectile *p = Projectile_Spawn(boss->x, boss->y + 16.0f, (dx/len)*140.0f, (dy/len)*140.0f, 20, true);
            if (p) { p->r = 0; p->g = 255; p->b = 255; p->radius = 6.0f; }
        }
        break;
    }

    case BOSS_DJOKOVOID: {
        SPU_PlaySFX(SFX_ID_SFX_OHBH);
        float dx = target_x - boss->x;
        float dy = target_y - boss->y;
        float len = sqrtf(dx*dx + dy*dy);
        if (len > 0.001f) {
            Projectile *p = Projectile_Spawn(boss->x, boss->y + 16.0f, (dx/len)*120.0f + 30.0f, (dy/len)*120.0f, 25, true);
            if (p) { p->r = 200; p->g = 0; p->b = 255; p->radius = 7.0f; }
        }
        break;
    }

    case BOSS_GUGAMORTEN:
        SPU_PlaySFX(SFX_ID_SFX_POTRO);
        ParticleSystem_TriggerClayShockwave(boss->x, boss->y);
        // Player damage if within 90px
        {
            Player *p = Player_GetInstance();
            float dist = sqrtf((p->x - boss->x)*(p->x - boss->x) + (p->y - boss->y)*(p->y - boss->y));
            if (dist < 90.0f) {
                Player_TakeDamage(p, 25);
            }
        }
        break;

    case BOSS_MURRAI:
        SPU_PlaySFX(SFX_ID_SFX_NADALLASSO);
        // Vertical laser strike
        GPU_DrawRectBlend((int)boss->x - 6, (int)boss->y, 12, SCREEN_HEIGHT, 0, 255, 0, BLEND_ADDITIVE, Z_EFFECTS);
        {
            Player *p = Player_GetInstance();
            if (fabsf(p->x - boss->x) < 16.0f) {
                Player_TakeDamage(p, 30);
            }
        }
        break;

    case BOSS_AGHASTLY:
        SPU_PlaySFX(SFX_ID_SFX_YOUWIN);
        // 5-way spread fan
        for (int i = -2; i <= 2; i++) {
            float angle = 1.5708f + ((float)i * 0.25f);
            float vx = cosf(angle) * 110.0f;
            float vy = sinf(angle) * 110.0f;
            Projectile *p = Projectile_Spawn(boss->x, boss->y + 16.0f, vx, vy, 20, true);
            if (p) { p->r = 255; p->g = 0; p->b = 180; p->radius = 5.0f; }
        }
        break;

    case BOSS_ELTOROMIURA:
        SPU_PlaySFX(SFX_ID_SFX_POTRO);
        ParticleSystem_TriggerScreenShake(5.0f, 0.4f);
        boss->is_dashing = true;
        boss->dash_tx = target_x;
        boss->dash_ty = target_y;
        boss->dash_duration = 0.5f;
        boss->dash_timer = 0.0f;
        break;

    case BOSS_FEDEATER: {
        SPU_PlaySFX(SFX_ID_SFX_SAMPRAS);
        float dx = target_x - boss->x;
        float dy = target_y - boss->y;
        float len = sqrtf(dx*dx + dy*dy);
        if (len > 0.001f) {
            Projectile *p = Projectile_Spawn(boss->x, boss->y + 16.0f, (dx/len)*100.0f, (dy/len)*100.0f, 40, true);
            if (p) { p->r = 255; p->g = 255; p->b = 255; p->radius = 10.0f; }
        }
        break;
    }
    default:
        break;
    }
}

void Boss_Update(Boss *boss, float dt, float player_x, float player_y) {
    if (!boss->active) return;

    // Check Enraged Phase 2 (<50% HP)
    if (!boss->is_enraged && boss->health < (boss->max_health / 2)) {
        boss->is_enraged = true;
        boss->speed = 36.0f;
        boss->attack_cooldown = 2.5f;
    }

    // Movement / Dashing
    if (boss->is_dashing) {
        boss->dash_timer += dt;
        float t = boss->dash_timer / boss->dash_duration;
        if (t >= 1.0f) {
            boss->is_dashing = false;
            boss->x = boss->dash_tx;
            boss->y = boss->dash_ty;
        } else {
            boss->x += (boss->dash_tx - boss->x) * (dt / (boss->dash_duration - boss->dash_timer + 0.01f));
            boss->y += (boss->dash_ty - boss->y) * (dt / (boss->dash_duration - boss->dash_timer + 0.01f));
        }
    } else {
        // Normal tracking / hovering in upper court half
        float target_x = player_x;
        float target_y = COURT_TOP + 40.0f;
        float dx = target_x - boss->x;
        float dy = target_y - boss->y;
        float len = sqrtf(dx*dx + dy*dy);
        if (len > 0.001f) {
            boss->x += (dx / len) * boss->speed * dt;
            boss->y += (dy / len) * boss->speed * dt;
        }
    }

    // Clamp inside court bounds
    if (boss->x < COURT_LEFT + 20.0f) boss->x = COURT_LEFT + 20.0f;
    if (boss->x > COURT_RIGHT - 20.0f) boss->x = COURT_RIGHT - 20.0f;
    if (boss->y < COURT_TOP + 10.0f) boss->y = COURT_TOP + 10.0f;
    if (boss->y > COURT_NET_Y - 10.0f) boss->y = COURT_NET_Y - 10.0f;

    // Attack cooldown
    boss->attack_timer += dt;
    if (boss->attack_timer >= boss->attack_cooldown) {
        boss->attack_timer = 0.0f;
        Boss_PerformSpecialAttack(boss, player_x, player_y);
    }

    // Animation state machine
    boss->anim_timer += dt;
    switch (boss->anim_state) {
    case BOSS_ANIM_IDLE:
        if (boss->anim_timer >= 0.15f) {
            boss->anim_timer = 0.0f;
            boss->anim_frame = (boss->anim_frame + 1) % 4;
        }
        break;
    case BOSS_ANIM_ATTACK:
        if (boss->anim_timer >= 0.10f) {
            boss->anim_timer = 0.0f;
            boss->anim_frame++;
            if (boss->anim_frame >= 6) {
                boss->anim_state = BOSS_ANIM_IDLE;
                boss->anim_frame = 0;
            }
        }
        break;
    case BOSS_ANIM_HIT:
        if (boss->anim_timer >= 0.10f) {
            boss->anim_timer = 0.0f;
            boss->anim_frame++;
            if (boss->anim_frame >= 3) {
                boss->anim_state = BOSS_ANIM_IDLE;
                boss->anim_frame = 0;
            }
        }
        break;
    case BOSS_ANIM_DEATH:
        if (boss->anim_timer >= 0.15f) {
            boss->anim_timer = 0.0f;
            boss->anim_frame++;
            if (boss->anim_frame >= 3) {
                boss->active = false;
                boss->defeated = true;
            }
        }
        break;
    }

    if (boss->hit_flash_timer > 0.0f) {
        boss->hit_flash_timer -= dt;
    }

    // Contact damage with player
    Player *player = Player_GetInstance();
    float dist_p = sqrtf((player->x - boss->x)*(player->x - boss->x) + (player->y - boss->y)*(player->y - boss->y));
    if (dist_p < 28.0f && !player->is_dead) {
        Player_TakeDamage(player, 20);
    }
}

void Boss_TakeDamage(Boss *boss, int amount) {
    if (!boss->active || boss->anim_state == BOSS_ANIM_DEATH) return;

    boss->health -= amount;
    boss->hit_flash_timer = 0.15f;
    boss->anim_state = BOSS_ANIM_HIT;
    boss->anim_frame = 0;
    boss->anim_timer = 0.0f;

    Player *player = Player_GetInstance();
    if (player) {
        Player_GainSpecialEnergy(player, 5.0f);
    }

    if (boss->health <= 0) {
        boss->health = 0;
        Boss_Kill(boss);
    }
}

void Boss_Kill(Boss *boss) {
    boss->anim_state = BOSS_ANIM_DEATH;
    boss->anim_frame = 0;
    boss->anim_timer = 0.0f;
    SPU_PlaySFX(SFX_ID_SFX_BOSSDEAD);

    Player *player = Player_GetInstance();
    if (player) {
        player->stats.score += 500;
        Player_GainSpecialEnergy(player, 50.0f);
    }
}

void Boss_Render(const Boss *boss) {
    if (!boss->active && boss->anim_state != BOSS_ANIM_DEATH) return;

    uint8_t r = 128, g = 128, b = 128;
    if (boss->hit_flash_timer > 0.0f) {
        r = 255; g = 50; b = 50;
    } else if (boss->is_enraged) {
        r = 255; g = 80; b = 80; // Enraged red glow
    }

    // Boss 4x4 atlas (256x256), 64x64 per frame:
    // Row 0: Idle (frames 0..3)
    // Row 1: Attack part 1 (frames 4..7)
    // Row 2: Attack part 2 (frames 8..9) + Hit part 1 (frames 10..11)
    // Row 3: Hit part 2 (frame 12) + Death (frames 13..15)
    int frame_index = 0;
    switch (boss->anim_state) {
    case BOSS_ANIM_IDLE:   frame_index = boss->anim_frame % 4; break;
    case BOSS_ANIM_ATTACK: frame_index = 4 + (boss->anim_frame % 6); break;
    case BOSS_ANIM_HIT:    frame_index = 10 + (boss->anim_frame % 3); break;
    case BOSS_ANIM_DEATH:  frame_index = 13 + (boss->anim_frame % 3); break;
    }

    int u = (frame_index % 4) * 64;
    int v = (frame_index / 4) * 64;

    int bx = (int)boss->x - 32;
    int by = (int)boss->y - 32;

    int clut_y = TEX_BOSS_CLUT_Y_BASE + boss->id;

    GPU_DrawSpriteTinted(bx, by, 64, 64, u, v,
                         TEX_BOSS_VRAM_X, TEX_BOSS_VRAM_Y,
                         TEX_BOSS_CLUT_X, clut_y,
                         r, g, b, BLEND_OFF, Z_CHARACTERS);
}
