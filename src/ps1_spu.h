#ifndef PS1_SPU_H
#define PS1_SPU_H

#include "systems/sfx_table.h"
#include <stdint.h>
#include <stdbool.h>

void SPU_Init(void);
void SPU_PlaySFX(SFX_ID id);
void SPU_PlaySFXEx(SFX_ID id, int volume, int pitch);
void SPU_StopSFX(SFX_ID id);
void SPU_StopAll(void);
void SPU_SetMasterVolume(int volume);
void SPU_Mix(int16_t *stream, int num_frames);

#endif /* PS1_SPU_H */
