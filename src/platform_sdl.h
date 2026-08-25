#ifndef PLATFORM_SDL_H
#define PLATFORM_SDL_H

#include <stdint.h>
#include <stdbool.h>

bool Platform_Init(void);
void Platform_Shutdown(void);
void Platform_PollInput(void);
void Platform_Flip(const uint16_t *framebuffer_320x240);

#endif /* PLATFORM_SDL_H */
