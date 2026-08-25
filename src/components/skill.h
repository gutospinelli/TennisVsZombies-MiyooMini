#ifndef SKILL_H
#define SKILL_H

#include "game_constants.h"
#include <stdbool.h>

typedef enum {
    SKILL_FOREHAND,
    SKILL_BACKHAND,
    SKILL_DROPSHOT,
    SKILL_TYPE_COUNT
} SkillType;

typedef struct {
    SkillType type;
    const char *name;
    int level;           // 1 to 5
    float base_cooldown;
    float current_cooldown;
    float timer;
    bool unlocked;
} Skill;

void Skill_Init(Skill *skill, SkillType type);
void Skill_Update(Skill *skill, float dt, float player_x, float player_y);
void Skill_Upgrade(Skill *skill);
const char* Skill_GetName(SkillType type);

#endif /* SKILL_H */
