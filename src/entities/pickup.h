#ifndef PICKUP_H
#define PICKUP_H

#include "game_constants.h"
#include <stdbool.h>

typedef enum {
    PICKUP_XP,
    PICKUP_GOLD
} PickupType;

typedef struct {
    float x, y;
    int amount;
    PickupType type;
    float bob_timer;
    bool active;
} Pickup;

void Pickup_InitPool(void);
Pickup* Pickup_Spawn(float x, float y, PickupType type, int amount);
void Pickup_Update(float dt);
void Pickup_Render(void);
Pickup* Pickup_GetArray(void);

#endif /* PICKUP_H */
