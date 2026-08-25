#include "ps1_pad.h"

static PadState s_pad_state = { 0, 0, 0 };
static uint16_t s_prev_pad = 0;

void PAD_Init(void) {
    s_pad_state.held = 0;
    s_pad_state.just_pressed = 0;
    s_pad_state.released = 0;
    s_prev_pad = 0;
}

void PAD_Update(void) {
    // In PS1 bare-metal: read from Joypad registers (0x1F801040) or BIOS pad buffer
    // Active low in hardware, inverted here to active high
    uint16_t current = s_pad_state.held;
    s_pad_state.just_pressed = current & (~s_prev_pad);
    s_pad_state.released = (~current) & s_prev_pad;
    s_prev_pad = current;
}

bool PAD_IsHeld(PadButton btn) {
    return (s_pad_state.held & btn) != 0;
}

bool PAD_IsJustPressed(PadButton btn) {
    return (s_pad_state.just_pressed & btn) != 0;
}

bool PAD_IsReleased(PadButton btn) {
    return (s_pad_state.released & btn) != 0;
}

const PadState* PAD_GetState(void) {
    return &s_pad_state;
}

uint16_t PAD_GetRawState(void) {
    return s_pad_state.held;
}

void PAD_SetRawState(uint16_t state) {
    s_pad_state.held = state;
}
