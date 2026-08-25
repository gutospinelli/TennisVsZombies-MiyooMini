#ifndef PLATFORM_MIYOO_H
#define PLATFORM_MIYOO_H

#include <stdint.h>
#include <stdbool.h>

bool Miyoo_Init(void);
void Miyoo_Shutdown(void);
void Miyoo_PollInput(void);
void Miyoo_Flip(const uint16_t *framebuffer_320x240);
void Miyoo_PlayAudioPCM(const int16_t *samples, int num_samples);

#endif /* PLATFORM_MIYOO_H */
