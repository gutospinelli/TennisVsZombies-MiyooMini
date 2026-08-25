#ifndef PS1_GPU_H
#define PS1_GPU_H

#include "game_constants.h"
#include <stdint.h>
#include <stdbool.h>

void GPU_Init(void);
void GPU_BeginFrame(void);
void GPU_EndFrame(void);
void GPU_SetAmbientLight(uint8_t r, uint8_t g, uint8_t b);

// Direct Framebuffer access
const uint16_t* GPU_GetFramebuffer(void);

// Primitive Rendering
void GPU_DrawRect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b, int layer);
void GPU_DrawRectBlend(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer);
void GPU_DrawLine(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b, int layer);
void GPU_DrawCircle(int cx, int cy, int radius, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer);
void GPU_DrawCone(int x, int y, int width_top, int height, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer);

// Sprite Rendering
void GPU_DrawSprite(int x, int y, int w, int h, int u, int v,
                    int tpage_x, int tpage_y, int clut_x, int clut_y, int layer);

void GPU_DrawSpriteTinted(int x, int y, int w, int h, int u, int v,
                          int tpage_x, int tpage_y, int clut_x, int clut_y,
                          uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer);

void GPU_DrawSpriteFlipped(int x, int y, int w, int h, int u, int v,
                           int tpage_x, int tpage_y, int clut_x, int clut_y,
                           bool flip_h, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer);

// Font / Text Rendering
void GPU_DrawText(int x, int y, const char *text, uint8_t r, uint8_t g, uint8_t b, int layer);
void GPU_DrawTextShadowed(int x, int y, const char *text,
                          uint8_t r, uint8_t g, uint8_t b,
                          uint8_t sr, uint8_t sg, uint8_t sb, int layer);
void GPU_DrawTextCentered(int y, const char *text, uint8_t r, uint8_t g, uint8_t b, int layer);
void GPU_DrawTextCenteredShadowed(int y, const char *text,
                                  uint8_t r, uint8_t g, uint8_t b,
                                  uint8_t sr, uint8_t sg, uint8_t sb, int layer);

#endif /* PS1_GPU_H */
