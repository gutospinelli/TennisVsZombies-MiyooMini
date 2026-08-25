#ifndef PLAYER_H
#define PLAYER_H

#include "game_constants.h"
#include "components/skill.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    DIR_DOWN  = 0,
    DIR_UP    = 1,
    DIR_RIGHT = 2,
    DIR_LEFT  = 3
} PlayerDirection;

typedef struct {
    int health;
    int max_health;
    float speed;
    int power;
    int level;
    int experience;
    int gold_this_run;
    int score;
    float special_energy; // 0.0 to 100.0
} PlayerStats;

typedef struct {
    float x, y;
    PlayerDirection direction;
    int anim_frame;
    float anim_timer;
    bool is_moving;

    PlayerStats stats;
    Skill skills[MAX_SKILLS];

    bool is_invincible;
    float invincible_timer;
    float damage_flash_timer;

    const char *last_special_name;
    float special_announcement_timer;

    bool is_dead;
} Player;

void Player_Init(Player *player);
void Player_Update(Player *player, float dt);
void Player_Render(const Player *player);
void Player_TakeDamage(Player *player, int amount);
void Player_GainXP(Player *player, int amount);
void Player_GainSpecialEnergy(Player *player, float amount);
void Player_CollectGold(Player *player, int amount);
void Player_TriggerSpecialMove(Player *player);

Player* Player_GetInstance(void);

#endif /* PLAYER_H */
