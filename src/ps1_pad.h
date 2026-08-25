#ifndef PS1_PAD_H
#define PS1_PAD_H

#include <stdint.h>
#include <stdbool.h>

// PS1 Controller Bitmasks
typedef enum {
    PAD_SELECT   = (1 << 0),
    PAD_L3       = (1 << 1),
    PAD_R3       = (1 << 2),
    PAD_START    = (1 << 3),
    PAD_UP       = (1 << 4),
    PAD_RIGHT    = (1 << 5),
    PAD_DOWN     = (1 << 6),
    PAD_LEFT     = (1 << 7),
    PAD_L2       = (1 << 8),
    PAD_R2       = (1 << 9),
    PAD_L1       = (1 << 10),
    PAD_R1       = (1 << 11),
    PAD_TRIANGLE = (1 << 12),
    PAD_CIRCLE   = (1 << 13),
    PAD_CROSS    = (1 << 14),
    PAD_SQUARE   = (1 << 15)
} PadButton;

typedef struct {
    uint16_t held;         // Currently held buttons
    uint16_t just_pressed; // Buttons pressed on this exact frame
    uint16_t released;     // Buttons released on this frame
} PadState;

void PAD_Init(void);
void PAD_Update(void);
bool PAD_IsHeld(PadButton btn);
bool PAD_IsJustPressed(PadButton btn);
bool PAD_IsReleased(PadButton btn);
const PadState* PAD_GetState(void);
uint16_t PAD_GetRawState(void);
void PAD_SetRawState(uint16_t state);

#endif /* PS1_PAD_H */
