#include "skill.h"
#include "entities/projectile.h"
#include "entities/zombie.h"
#include "entities/boss.h"
#include "systems/particle_system.h"
#include "ps1_spu.h"
#include <math.h>

void Skill_Init(Skill *skill, SkillType type) {
    skill->type = type;
    skill->level = 1;
    skill->timer = 0.0f;
    skill->unlocked = (type == SKILL_FOREHAND); // Forehand is unlocked by default

    switch (type) {
    case SKILL_FOREHAND:
        skill->name = "Forehand";
        skill->base_cooldown = 1.2f;
        break;
    case SKILL_BACKHAND:
        skill->name = "Backhand";
        skill->base_cooldown = 1.5f;
        break;
    case SKILL_DROPSHOT:
        skill->name = "Drop Shot";
        skill->base_cooldown = 4.0f;
        break;
    default:
        skill->name = "Unknown";
        skill->base_cooldown = 2.0f;
        break;
    }
    skill->current_cooldown = skill->base_cooldown;
}

void Skill_Upgrade(Skill *skill) {
    if (!skill->unlocked) {
        skill->unlocked = true;
        skill->level = 1;
        skill->current_cooldown = skill->base_cooldown;
    } else if (skill->level < 5) {
        skill->level++;
        skill->current_cooldown *= 0.9f;
    }
}

const char* Skill_GetName(SkillType type) {
    switch (type) {
    case SKILL_FOREHAND: return "Forehand";
    case SKILL_BACKHAND: return "Backhand";
    case SKILL_DROPSHOT: return "Drop Shot";
    default: return "Skill";
    }
}

void Skill_Update(Skill *skill, float dt, float player_x, float player_y) {
    if (!skill->unlocked) return;

    skill->timer += dt;
    if (skill->timer < skill->current_cooldown) return;
    skill->timer = 0.0f;

    // Find nearest target
    float target_x = player_x;
    float target_y = player_y - 100.0f;
    bool found_target = false;
    float min_dist_sq = 1000000.0f;

    // Check Boss first
    Boss *boss = Boss_GetInstance();
    if (boss && boss->active) {
        target_x = boss->x;
        target_y = boss->y;
        found_target = true;
    } else {
        // Check Zombies
        Zombie *zombies = Zombie_GetArray();
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active) {
                float dx = zombies[i].x - player_x;
                float dy = zombies[i].y - player_y;
                float dist_sq = dx*dx + dy*dy;
                if (dist_sq < min_dist_sq) {
                    min_dist_sq = dist_sq;
                    target_x = zombies[i].x;
                    target_y = zombies[i].y;
                    found_target = true;
                }
            }
        }
    }

    if (skill->type == SKILL_FOREHAND) {
        int dmg = 10 + (skill->level * 5);
        float speed = 240.0f;
        float vx = 0.0f;
        float vy = -speed;
        if (found_target) {
            float dx = target_x - player_x;
            float dy = target_y - player_y;
            float len = sqrtf(dx*dx + dy*dy);
            if (len > 0.001f) {
                vx = (dx / len) * speed;
                vy = (dy / len) * speed;
            }
        }
        Projectile_Spawn(player_x, player_y - 8.0f, vx, vy, dmg, false);
    } else if (skill->type == SKILL_BACKHAND) {
        int dmg = 15 + (skill->level * 3);
        float speed = 260.0f;
        float vx = -60.0f;
        float vy = -speed;
        if (found_target) {
            float dx = target_x - player_x;
            float dy = target_y - player_y;
            float len = sqrtf(dx*dx + dy*dy);
            if (len > 0.001f) {
                vx = (dx / len) * speed;
                vy = (dy / len) * speed;
            }
        }
        Projectile_Spawn(player_x, player_y - 8.0f, vx, vy, dmg, false);
    } else if (skill->type == SKILL_DROPSHOT) {
        int dmg = 20 + (skill->level * 10);
        float expl_x = found_target ? target_x : player_x;
        float expl_y = found_target ? target_y : (player_y - 60.0f);
        float radius = 35.0f;

        ParticleSystem_TriggerExplosion(expl_x, expl_y, radius);
        SPU_PlaySFX(SFX_ID_SFX_POTRO);

        // Deal AOE damage to all zombies in radius
        Zombie *zombies = Zombie_GetArray();
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active) {
                float dx = zombies[i].x - expl_x;
                float dy = zombies[i].y - expl_y;
                if (sqrtf(dx*dx + dy*dy) < radius) {
                    Zombie_TakeDamage(&zombies[i], dmg);
                }
            }
        }
        if (boss && boss->active) {
            float dx = boss->x - expl_x;
            float dy = boss->y - expl_y;
            if (sqrtf(dx*dx + dy*dy) < radius + 20.0f) {
                Boss_TakeDamage(boss, dmg);
            }
        }
    }
}
