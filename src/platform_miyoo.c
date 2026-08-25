#include "platform_miyoo.h"
#include "ps1_pad.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Linux syscall prototypes and constants
int open(const char *pathname, int flags);
int close(int fd);
long read(int fd, void *buf, size_t count);
long write(int fd, const void *buf, size_t count);
int ioctl(int fd, unsigned long request, void *argp);
void *mmap(void *addr, size_t length, int prot, int flags, int fd, long offset);
int munmap(void *addr, size_t length);
void exit(int status);

#define O_RDONLY    00
#define O_RDWR      02
#define O_NONBLOCK  04000
#define PROT_READ   0x1
#define PROT_WRITE  0x2
#define MAP_SHARED  0x01
#define MAP_FAILED  ((void*)-1)

#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602

struct fb_var_screeninfo {
    uint32_t xres, yres;
    uint32_t xres_virtual, yres_virtual;
    uint32_t xoffset, yoffset;
    uint32_t bits_per_pixel;
    uint32_t grayscale;
    uint32_t pad[24];
};

struct fb_fix_screeninfo {
    char id[16];
    unsigned long smem_start;
    uint32_t smem_len;
    uint32_t type;
    uint32_t type_aux;
    uint32_t visual;
    uint16_t xpanstep, ypanstep, ywrapstep;
    uint32_t line_length;
    unsigned long mmio_start;
    uint32_t mmio_len;
    uint32_t accel;
    uint16_t capabilities;
    uint16_t reserved[2];
};

struct input_event {
    long time_sec;
    long time_usec;
    uint16_t type;
    uint16_t code;
    int32_t value;
};

#define EV_KEY 0x01

#define KEY_UP        103
#define KEY_DOWN      108
#define KEY_LEFT      105
#define KEY_RIGHT     106
#define KEY_SPACE     57
#define KEY_LEFTCTRL  29
#define KEY_LEFTALT   56
#define KEY_LEFTSHIFT 42
#define KEY_TAB       15
#define KEY_BACKSPACE 14
#define KEY_ENTER     28
#define KEY_ESC       1
#define KEY_HOME      102

static int s_fb_fd = -1;
static int s_input_fd = -1;
static uint32_t *s_fb_ptr32 = NULL;
static uint16_t *s_fb_ptr16 = NULL;
static int s_fb_bpp = 32;
static int s_fb_width = 640;
static int s_fb_height = 480;
static size_t s_fb_size = 0;

bool Miyoo_Init(void) {
    // 1. Open Framebuffer /dev/fb0
    s_fb_fd = open("/dev/fb0", O_RDWR);
    if (s_fb_fd < 0) {
        return false;
    }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    if (ioctl(s_fb_fd, FBIOGET_VSCREENINFO, &vinfo) == 0 &&
        ioctl(s_fb_fd, FBIOGET_FSCREENINFO, &finfo) == 0) {
        s_fb_width = vinfo.xres;
        s_fb_height = vinfo.yres;
        s_fb_bpp = vinfo.bits_per_pixel;
        s_fb_size = finfo.smem_len;
    } else {
        s_fb_width = 640;
        s_fb_height = 480;
        s_fb_bpp = 32;
        s_fb_size = 640 * 480 * 4;
    }

    void *mapped = mmap(NULL, s_fb_size, PROT_READ | PROT_WRITE, MAP_SHARED, s_fb_fd, 0);
    if (mapped == MAP_FAILED) {
        close(s_fb_fd);
        s_fb_fd = -1;
        return false;
    }

    if (s_fb_bpp == 16) {
        s_fb_ptr16 = (uint16_t*)mapped;
    } else {
        s_fb_ptr32 = (uint32_t*)mapped;
    }

    // 2. Open Input /dev/input/event0 (or event1)
    s_input_fd = open("/dev/input/event0", O_RDONLY | O_NONBLOCK);
    if (s_input_fd < 0) {
        s_input_fd = open("/dev/input/event1", O_RDONLY | O_NONBLOCK);
    }

    return true;
}

void Miyoo_Shutdown(void) {
    if (s_fb_ptr32) {
        munmap(s_fb_ptr32, s_fb_size);
        s_fb_ptr32 = NULL;
    }
    if (s_fb_ptr16) {
        munmap(s_fb_ptr16, s_fb_size);
        s_fb_ptr16 = NULL;
    }
    if (s_fb_fd >= 0) {
        close(s_fb_fd);
        s_fb_fd = -1;
    }
    if (s_input_fd >= 0) {
        close(s_input_fd);
        s_input_fd = -1;
    }
}

void Miyoo_PollInput(void) {
    if (s_input_fd < 0) return;

    struct input_event ev;
    while (read(s_input_fd, &ev, sizeof(ev)) == sizeof(ev)) {
        if (ev.type != EV_KEY) continue;

        bool pressed = (ev.value != 0);
        uint16_t mask = 0;

        switch (ev.code) {
        case KEY_UP:        mask = PAD_UP; break;
        case KEY_DOWN:      mask = PAD_DOWN; break;
        case KEY_LEFT:      mask = PAD_LEFT; break;
        case KEY_RIGHT:     mask = PAD_RIGHT; break;
        case KEY_SPACE:
        case KEY_LEFTCTRL:  mask = PAD_CROSS; break;    // A button
        case KEY_LEFTALT:   mask = PAD_CIRCLE; break;   // B button
        case KEY_LEFTSHIFT: mask = PAD_SQUARE; break;   // X button
        case KEY_TAB:       mask = PAD_L1; break;       // L1
        case KEY_BACKSPACE: mask = PAD_R1; break;       // R1
        case KEY_ENTER:     mask = PAD_START; break;    // Start
        case KEY_ESC:       mask = PAD_SELECT; break;   // Select
        case KEY_HOME:                                  // Menu Button (Exit)
            if (pressed) exit(0);
            break;
        default:
            break;
        }

        if (mask) {
            uint16_t state = PAD_GetRawState();
            if (pressed) {
                state |= mask;
            } else {
                state &= ~mask;
            }
            PAD_SetRawState(state);
        }
    }
}

void Miyoo_Flip(const uint16_t *src_320x240) {
    if (!src_320x240) return;

    // 2x Integer Scaling: 320x240 -> 640x480
    if (s_fb_ptr32 && s_fb_width == 640 && s_fb_height == 480) {
        for (int y = 0; y < 240; y++) {
            const uint16_t *src_row = &src_320x240[y * 320];
            uint32_t *dst_row0 = &s_fb_ptr32[(y * 2) * 640];
            uint32_t *dst_row1 = &s_fb_ptr32[(y * 2 + 1) * 640];

            for (int x = 0; x < 320; x++) {
                uint16_t rgb555 = src_row[x];
                uint32_t r = ((rgb555 & 0x001F) * 255) / 31;
                uint32_t g = (((rgb555 >> 5) & 0x001F) * 255) / 31;
                uint32_t b = (((rgb555 >> 10) & 0x001F) * 255) / 31;
                uint32_t color = (0xFF << 24) | (r << 16) | (g << 8) | b;

                int dx = x * 2;
                dst_row0[dx]     = color;
                dst_row0[dx + 1] = color;
                dst_row1[dx]     = color;
                dst_row1[dx + 1] = color;
            }
        }
    } else if (s_fb_ptr16 && s_fb_width == 640 && s_fb_height == 480) {
        for (int y = 0; y < 240; y++) {
            const uint16_t *src_row = &src_320x240[y * 320];
            uint16_t *dst_row0 = &s_fb_ptr16[(y * 2) * 640];
            uint16_t *dst_row1 = &s_fb_ptr16[(y * 2 + 1) * 640];

            for (int x = 0; x < 320; x++) {
                uint16_t c = src_row[x];
                int dx = x * 2;
                dst_row0[dx]     = c;
                dst_row0[dx + 1] = c;
                dst_row1[dx]     = c;
                dst_row1[dx + 1] = c;
            }
        }
    }
}
