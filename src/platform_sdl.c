#include "platform_sdl.h"
#include "ps1_pad.h"
#include "ps1_spu.h"
#include "ps1_cd.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Standard SDL 1.2 Type Definitions
typedef struct SDL_Surface {
    uint32_t flags;
    void *format;
    int w, h;
    uint16_t pitch;
    void *pixels;
    int offset;
} SDL_Surface;

typedef struct SDL_AudioSpec {
    int freq;
    uint16_t format;
    uint8_t channels;
    uint8_t silence;
    uint16_t samples;
    uint16_t padding;
    uint32_t size;
    void (*callback)(void *userdata, uint8_t *stream, int len);
    void *userdata;
} SDL_AudioSpec;

typedef struct SDL_KeyboardEvent {
    uint8_t type;
    uint8_t which;
    uint8_t state;
    struct {
        uint8_t scancode;
        int sym;
        int mod;
        uint16_t unicode;
    } keysym;
} SDL_KeyboardEvent;

typedef union SDL_Event {
    uint8_t type;
    SDL_KeyboardEvent key;
    uint8_t padding[64];
} SDL_Event;

#define SDL_INIT_VIDEO    0x00000020
#define SDL_INIT_AUDIO    0x00000010
#define SDL_SWSURFACE     0x00000000
#define SDL_HWSURFACE     0x00000001
#define SDL_DOUBLEBUF     0x40000000
#define AUDIO_S16SYS      0x8010
#define SDL_KEYDOWN       2
#define SDL_KEYUP         3
#define SDL_QUIT          12

int SDL_Init(uint32_t flags);
void SDL_Quit(void);
SDL_Surface* SDL_SetVideoMode(int width, int height, int bpp, uint32_t flags);
int SDL_Flip(SDL_Surface *screen);
int SDL_PollEvent(SDL_Event *event);
int SDL_ShowCursor(int toggle);
int SDL_OpenAudio(SDL_AudioSpec *desired, SDL_AudioSpec *obtained);
void SDL_PauseAudio(int pause_on);
void SDL_CloseAudio(void);
void exit(int status);

static SDL_Surface *s_screen = NULL;

// Audio Callback: Mixes real CD music and SPU sound effects
static void SDLAudioCallback(void *userdata, uint8_t *stream, int len) {
    (void)userdata;
    int16_t *out = (int16_t*)stream;
    int num_frames = len / 4; // 16-bit stereo (4 bytes per frame)

    for (int i = 0; i < num_frames * 2; i++) {
        out[i] = 0;
    }

    CD_Mix(out, num_frames);
    SPU_Mix(out, num_frames);
}

// Converts PS1 15-bit (BGR: b[14:10], g[9:5], r[4:0]) to Native Miyoo Mini RGB565 (R[15:11], G[10:5], B[4:0])
static inline uint16_t PS1_to_RGB565(uint16_t c) {
    uint16_t r = (c & 0x001F);
    uint16_t g = (c & 0x03E0) >> 5;
    uint16_t b = (c & 0x7C00) >> 10;
    return (uint16_t)((r << 11) | ((g << 1) << 5) | b);
}

bool Platform_Init(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        return false;
    }

    SDL_ShowCursor(0);

    // Miyoo Mini 640x480 or 320x240 RGB565 display
    s_screen = SDL_SetVideoMode(320, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
    if (!s_screen) {
        s_screen = SDL_SetVideoMode(640, 480, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
    }
    if (!s_screen) {
        s_screen = SDL_SetVideoMode(320, 240, 16, SDL_SWSURFACE);
    }

    // Initialize 44.1kHz Stereo Audio
    SDL_AudioSpec desired, obtained;
    desired.freq = 44100;
    desired.format = AUDIO_S16SYS;
    desired.channels = 2;
    desired.samples = 1024;
    desired.callback = SDLAudioCallback;
    desired.userdata = NULL;

    if (SDL_OpenAudio(&desired, &obtained) == 0) {
        SDL_PauseAudio(0);
    }

    return (s_screen != NULL);
}

void Platform_Shutdown(void) {
    SDL_CloseAudio();
    SDL_Quit();
}

void Platform_PollInput(void) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            Platform_Shutdown();
            exit(0);
        }

        if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
            bool pressed = (ev.type == SDL_KEYDOWN);
            int sym = ev.key.keysym.sym;
            uint16_t mask = 0;

            switch (sym) {
            case 273: mask = PAD_UP; break;       // SDLK_UP
            case 274: mask = PAD_DOWN; break;     // SDLK_DOWN
            case 276: mask = PAD_LEFT; break;     // SDLK_LEFT
            case 275: mask = PAD_RIGHT; break;    // SDLK_RIGHT
            case 306:                             // SDLK_LCTRL (Miyoo A)
            case 32:  mask = PAD_CROSS; break;    // SDLK_SPACE
            case 308: mask = PAD_CIRCLE; break;   // SDLK_LALT (Miyoo B)
            case 304: mask = PAD_SQUARE; break;   // SDLK_LSHIFT (Miyoo X)
            case 9:   mask = PAD_L1; break;       // SDLK_TAB (Miyoo L1)
            case 8:   mask = PAD_R1; break;       // SDLK_BACKSPACE (Miyoo R1)
            case 13:  mask = PAD_START; break;    // SDLK_RETURN (Miyoo START)
            case 27:  mask = PAD_SELECT; break;   // SDLK_ESCAPE (Miyoo SELECT)

            // Miyoo Mini Center Small Round MENU Button / Quit keys
            case 278: // SDLK_HOME (Center small round button)
            case 113: // SDLK_q
            case 102: // KEY_HOME
            case 139: // KEY_MENU
            case 305: // SDLK_RCTRL
            case 316: // SDLK_PRINT
                if (pressed) {
                    Platform_Shutdown();
                    exit(0);
                }
                break;
            default:
                break;
            }

            if (mask) {
                uint16_t state = PAD_GetRawState();
                if (pressed) state |= mask;
                else state &= ~mask;
                PAD_SetRawState(state);
            }
        }
    }

    // Universal Shortcut: Hold SELECT + START to quit game
    if (PAD_IsHeld(PAD_SELECT) && PAD_IsHeld(PAD_START)) {
        Platform_Shutdown();
        exit(0);
    }
}

// 180-Degree Rotation + RGB565 True Color Display Driver
void Platform_Flip(const uint16_t *src_320x240) {
    if (!src_320x240 || !s_screen) return;

    uint16_t *dst = (uint16_t*)s_screen->pixels;
    int pitch_pixels = s_screen->pitch / 2;

    if (s_screen->w == 320 && s_screen->h == 240) {
        for (int y = 0; y < 240; y++) {
            const uint16_t *s_row = &src_320x240[y * 320];
            int dy = 239 - y; // Invert Y (180° rotation)
            uint16_t *d_row = &dst[dy * pitch_pixels];
            for (int x = 0; x < 320; x++) {
                int dx = 319 - x; // Invert X (180° rotation)
                d_row[dx] = PS1_to_RGB565(s_row[x]);
            }
        }
    } else if (s_screen->w >= 640 && s_screen->h >= 480) {
        for (int y = 0; y < 240; y++) {
            const uint16_t *s_row = &src_320x240[y * 320];
            int dy = 239 - y; // Invert Y (180° rotation)
            uint16_t *d0 = &dst[(dy * 2) * pitch_pixels];
            uint16_t *d1 = &dst[(dy * 2 + 1) * pitch_pixels];
            for (int x = 0; x < 320; x++) {
                int dx = 319 - x; // Invert X (180° rotation)
                uint16_t c = PS1_to_RGB565(s_row[x]);
                d0[dx * 2]     = c;
                d0[dx * 2 + 1] = c;
                d1[dx * 2]     = c;
                d1[dx * 2 + 1] = c;
            }
        }
    }

    SDL_Flip(s_screen);
}
