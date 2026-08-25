#include "ps1_gpu.h"
#include "ui/font_data.h"
#include "systems/texture_table.h"
#include "systems/embedded_assets.h"
#include <string.h>
#include <math.h>

static uint16_t s_framebuffer[SCREEN_HEIGHT][SCREEN_WIDTH];
static uint8_t s_ambient_r = 255;
static uint8_t s_ambient_g = 255;
static uint8_t s_ambient_b = 255;

static inline uint16_t RGB555(uint8_t r, uint8_t g, uint8_t b) {
    return ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
}

static inline void BlendPixel(uint16_t *dst, uint8_t r, uint8_t g, uint8_t b, BlendMode blend) {
    if (blend == BLEND_OFF) {
        *dst = RGB555(r, g, b);
        return;
    }

    uint16_t d = *dst;
    uint8_t dr = (d & 0x1F) << 3;
    uint8_t dg = ((d >> 5) & 0x1F) << 3;
    uint8_t db = ((d >> 10) & 0x1F) << 3;

    if (blend == BLEND_50_50) {
        *dst = RGB555((r + dr) >> 1, (g + dg) >> 1, (b + db) >> 1);
    } else if (blend == BLEND_ADDITIVE) {
        int nr = dr + r; if (nr > 255) nr = 255;
        int ng = dg + g; if (ng > 255) ng = 255;
        int nb = db + b; if (nb > 255) nb = 255;
        *dst = RGB555((uint8_t)nr, (uint8_t)ng, (uint8_t)nb);
    } else if (blend == BLEND_SUBTRACT) {
        int nr = dr - r; if (nr < 0) nr = 0;
        int ng = dg - g; if (ng < 0) ng = 0;
        int nb = db - b; if (nb < 0) nb = 0;
        *dst = RGB555((uint8_t)nr, (uint8_t)ng, (uint8_t)nb);
    }
}

void GPU_Init(void) {
    s_ambient_r = 255;
    s_ambient_g = 255;
    s_ambient_b = 255;
    memset(s_framebuffer, 0, sizeof(s_framebuffer));
}

const uint16_t* GPU_GetFramebuffer(void) {
    return &s_framebuffer[0][0];
}

void GPU_BeginFrame(void) {
    // Clear screen with black
    memset(s_framebuffer, 0, sizeof(s_framebuffer));
}

void GPU_EndFrame(void) {
    // Ambient light dimming overlay
    if (s_ambient_r < 255 || s_ambient_g < 255 || s_ambient_b < 255) {
        uint8_t dark_r = 255 - s_ambient_r;
        uint8_t dark_g = 255 - s_ambient_g;
        uint8_t dark_b = 255 - s_ambient_b;
        GPU_DrawRectBlend(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, dark_r, dark_g, dark_b, BLEND_SUBTRACT, Z_FOG);
    }
}

void GPU_SetAmbientLight(uint8_t r, uint8_t g, uint8_t b) {
    s_ambient_r = r;
    s_ambient_g = g;
    s_ambient_b = b;
}

void GPU_DrawRect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b, int layer) {
    GPU_DrawRectBlend(x, y, w, h, r, g, b, BLEND_OFF, layer);
}

void GPU_DrawRectBlend(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer) {
    (void)layer;
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > SCREEN_WIDTH) ? SCREEN_WIDTH : (x + w);
    int y1 = (y + h > SCREEN_HEIGHT) ? SCREEN_HEIGHT : (y + h);

    if (x0 >= x1 || y0 >= y1) return;

    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            BlendPixel(&s_framebuffer[py][px], r, g, b, blend);
        }
    }
}

void GPU_DrawLine(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b, int layer) {
    (void)layer;
    int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    int dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    uint16_t col = RGB555(r, g, b);

    while (1) {
        if (x0 >= 0 && x0 < SCREEN_WIDTH && y0 >= 0 && y0 < SCREEN_HEIGHT) {
            s_framebuffer[y0][x0] = col;
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void GPU_DrawCircle(int cx, int cy, int radius, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer) {
    (void)layer;
    if (radius <= 0) return;
    for (int dy = -radius; dy <= radius; dy++) {
        int py = cy + dy;
        if (py < 0 || py >= SCREEN_HEIGHT) continue;
        int half_w = (int)sqrtf((float)(radius * radius - dy * dy));
        int x0 = cx - half_w;
        int x1 = cx + half_w;
        if (x0 < 0) x0 = 0;
        if (x1 >= SCREEN_WIDTH) x1 = SCREEN_WIDTH - 1;
        for (int px = x0; px <= x1; px++) {
            BlendPixel(&s_framebuffer[py][px], r, g, b, blend);
        }
    }
}

void GPU_DrawCone(int x, int y, int width_top, int height, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer) {
    (void)layer;
    if (height <= 0) return;
    for (int dy = 0; dy < height; dy++) {
        int py = y + dy;
        if (py < 0 || py >= SCREEN_HEIGHT) continue;
        int w = (width_top * dy) / height;
        int x0 = x - w / 2;
        int x1 = x + w / 2;
        if (x0 < 0) x0 = 0;
        if (x1 >= SCREEN_WIDTH) x1 = SCREEN_WIDTH - 1;
        for (int px = x0; px <= x1; px++) {
            BlendPixel(&s_framebuffer[py][px], r, g, b, blend);
        }
    }
}

// Texture Sampling Lookup
static void GetTextureRef(int tpage_x, int tpage_y, int clut_y, const uint8_t **out_data, const uint16_t **out_clut, int *out_stride) {
    *out_stride = 256;
    if (tpage_x == TEX_PLAYER_VRAM_X) {
        *out_data = s_tex_player_data;
        *out_clut = s_tex_player_clut;
    } else if (tpage_x == TEX_ZOMBIE_VRAM_X) {
        *out_data = s_tex_zombies_data;
        *out_clut = s_tex_zombies_clut;
    } else if (tpage_x == TEX_BOSS_VRAM_X) {
        switch (clut_y - TEX_BOSS_CLUT_Y_BASE) {
        case 0: *out_data = s_tex_boss0_data; *out_clut = s_tex_boss0_clut; break;
        case 1: *out_data = s_tex_boss1_data; *out_clut = s_tex_boss1_clut; break;
        case 2: *out_data = s_tex_boss2_data; *out_clut = s_tex_boss2_clut; break;
        case 3: *out_data = s_tex_boss3_data; *out_clut = s_tex_boss3_clut; break;
        case 4: *out_data = s_tex_boss4_data; *out_clut = s_tex_boss4_clut; break;
        case 5: *out_data = s_tex_boss5_data; *out_clut = s_tex_boss5_clut; break;
        case 6: *out_data = s_tex_boss6_data; *out_clut = s_tex_boss6_clut; break;
        default: *out_data = s_tex_boss7_data; *out_clut = s_tex_boss7_clut; break;
        }
    } else if (tpage_x == TEX_COURT_VRAM_X) {
        switch (clut_y - TEX_COURT_CLUT_Y_BASE) {
        case 0: *out_data = s_tex_court0_data; *out_clut = s_tex_court0_clut; break;
        case 1: *out_data = s_tex_court1_data; *out_clut = s_tex_court1_clut; break;
        case 2: *out_data = s_tex_court2_data; *out_clut = s_tex_court2_clut; break;
        case 3: *out_data = s_tex_court3_data; *out_clut = s_tex_court3_clut; break;
        case 4: *out_data = s_tex_court4_data; *out_clut = s_tex_court4_clut; break;
        case 5: *out_data = s_tex_court5_data; *out_clut = s_tex_court5_clut; break;
        case 6: *out_data = s_tex_court6_data; *out_clut = s_tex_court6_clut; break;
        default: *out_data = s_tex_court7_data; *out_clut = s_tex_court7_clut; break;
        }
    } else if (tpage_x == TEX_UI_VRAM_X) {
        if (tpage_y >= 256) {
            *out_data = s_tex_splash_data;
            *out_clut = s_tex_splash_clut;
        } else {
            *out_stride = 128;
            *out_data = s_tex_ui_data;
            *out_clut = s_tex_ui_clut;
        }
    } else {
        *out_data = s_tex_player_data;
        *out_clut = s_tex_player_clut;
    }
}

void GPU_DrawSprite(int x, int y, int w, int h, int u, int v,
                    int tpage_x, int tpage_y, int clut_x, int clut_y, int layer) {
    GPU_DrawSpriteFlipped(x, y, w, h, u, v, tpage_x, tpage_y, clut_x, clut_y, false, 128, 128, 128, BLEND_OFF, layer);
}

void GPU_DrawSpriteTinted(int x, int y, int w, int h, int u, int v,
                          int tpage_x, int tpage_y, int clut_x, int clut_y,
                          uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer) {
    GPU_DrawSpriteFlipped(x, y, w, h, u, v, tpage_x, tpage_y, clut_x, clut_y, false, r, g, b, blend, layer);
}

void GPU_DrawSpriteFlipped(int x, int y, int w, int h, int u, int v,
                           int tpage_x, int tpage_y, int clut_x, int clut_y,
                           bool flip_h, uint8_t r, uint8_t g, uint8_t b, BlendMode blend, int layer) {
    (void)clut_x; (void)layer;
    if (x + w <= 0 || x >= SCREEN_WIDTH || y + h <= 0 || y >= SCREEN_HEIGHT) return;

    const uint8_t *tex_data = NULL;
    const uint16_t *clut = NULL;
    int tex_stride = 256;
    GetTextureRef(tpage_x, tpage_y, clut_y, &tex_data, &clut, &tex_stride);
    if (!tex_data || !clut) return;

    bool is_tinted = (r != 128 || g != 128 || b != 128);

    for (int dy = 0; dy < h; dy++) {
        int py = y + dy;
        if (py < 0 || py >= SCREEN_HEIGHT) continue;
        int tex_y = v + dy;

        for (int dx = 0; dx < w; dx++) {
            int px = x + dx;
            if (px < 0 || px >= SCREEN_WIDTH) continue;

            int tex_x = flip_h ? (u + (w - 1 - dx)) : (u + dx);
            uint8_t index = tex_data[tex_y * tex_stride + tex_x];

            // Index 0 is transparent key
            if (index == 0) continue;

            uint16_t color = clut[index];
            uint8_t pr = (color & 0x1F) << 3;
            uint8_t pg = ((color >> 5) & 0x1F) << 3;
            uint8_t pb = ((color >> 10) & 0x1F) << 3;

            if (is_tinted) {
                pr = (uint8_t)(((int)pr * r) / 128);
                pg = (uint8_t)(((int)pg * g) / 128);
                pb = (uint8_t)(((int)pb * b) / 128);
            }

            BlendPixel(&s_framebuffer[py][px], pr, pg, pb, blend);
        }
    }
}

void GPU_DrawText(int x, int y, const char *text, uint8_t r, uint8_t g, uint8_t b, int layer) {
    (void)layer;
    if (!text) return;
    int cur_x = x;
    int cur_y = y;

    uint16_t col = RGB555(r, g, b);

    while (*text) {
        char ch = *text++;
        if (ch == '\n') {
            cur_y += 10;
            cur_x = x;
            continue;
        }

        if (ch < 32 || ch > 127) ch = '?';
        const uint8_t *glyph = g_font_8x8[ch - 32];

        for (int row = 0; row < 8; row++) {
            int py = cur_y + row;
            if (py < 0 || py >= SCREEN_HEIGHT) continue;
            uint8_t row_bits = glyph[row];

            for (int col_i = 0; col_i < 8; col_i++) {
                int px = cur_x + col_i;
                if (px < 0 || px >= SCREEN_WIDTH) continue;
                if (row_bits & (0x80 >> col_i)) {
                    s_framebuffer[py][px] = col;
                }
            }
        }
        cur_x += 8;
    }
}

void GPU_DrawTextShadowed(int x, int y, const char *text,
                          uint8_t r, uint8_t g, uint8_t b,
                          uint8_t sr, uint8_t sg, uint8_t sb, int layer) {
    GPU_DrawText(x + 1, y + 1, text, sr, sg, sb, layer);
    GPU_DrawText(x, y, text, r, g, b, layer);
}

void GPU_DrawTextCentered(int y, const char *text, uint8_t r, uint8_t g, uint8_t b, int layer) {
    if (!text) return;
    int len = (int)strlen(text);
    int x = (SCREEN_WIDTH - (len * 8)) / 2;
    GPU_DrawText(x, y, text, r, g, b, layer);
}

void GPU_DrawTextCenteredShadowed(int y, const char *text,
                                  uint8_t r, uint8_t g, uint8_t b,
                                  uint8_t sr, uint8_t sg, uint8_t sb, int layer) {
    if (!text) return;
    int len = (int)strlen(text);
    int x = (SCREEN_WIDTH - (len * 8)) / 2;
    GPU_DrawTextShadowed(x, y, text, r, g, b, sr, sg, sb, layer);
}
