#ifndef GAME_CONSTANTS_H
#define GAME_CONSTANTS_H

#include <stdint.h>
#include <stdbool.h>

// Screen dimensions for PS1 (320x240 4:3 native)
#define SCREEN_WIDTH         320
#define SCREEN_HEIGHT        240
#define SCREEN_MID_X         (SCREEN_WIDTH / 2)
#define SCREEN_MID_Y         (SCREEN_HEIGHT / 2)

// Tennis Court Boundaries in 320x240
#define COURT_LEFT           20
#define COURT_RIGHT          300
#define COURT_TOP            20
#define COURT_BOTTOM         225
#define COURT_NET_Y          120  // Tennis net vertical line separating player and top court

// Maximum active entities in pools
#define MAX_ZOMBIES          32
#define MAX_PROJECTILES      16
#define MAX_PICKUPS          32
#define MAX_PARTICLES        48
#define MAX_SKILLS           3
#define MAX_HIGH_SCORES      10

// Physics Categories / Bitmasks
typedef enum {
    PHYS_NONE        = 0,
    PHYS_PLAYER      = (1 << 0),
    PHYS_ZOMBIE      = (1 << 1),
    PHYS_PROJECTILE  = (1 << 2),
    PHYS_NET         = (1 << 3),
    PHYS_XP          = (1 << 4),
    PHYS_GOLD        = (1 << 5),
    PHYS_BOSS_SHOT   = (1 << 6)
} PhysicsCategory;

// Ordering Table (Z-depth) Layers (0 = back, 15 = front)
typedef enum {
    Z_FLOOR          = 1,
    Z_SHADOWS        = 2,
    Z_NET            = 3,
    Z_PICKUPS        = 4,
    Z_CHARACTERS     = 6,
    Z_PROJECTILES    = 8,
    Z_EFFECTS        = 10,
    Z_FOG            = 12,
    Z_UI             = 14
} ZLayer;

// Game Scenes
typedef enum {
    SCENE_SPLASH,
    SCENE_MENU,
    SCENE_STORY,
    SCENE_GAME,
    SCENE_GAMEOVER,
    SCENE_BGM
} GameSceneID;

typedef enum {
    BLEND_OFF = 0,
    BLEND_50_50,
    BLEND_ADDITIVE,
    BLEND_SUBTRACT
} BlendMode;

#endif /* GAME_CONSTANTS_H */
