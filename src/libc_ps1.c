#include <stddef.h>
#include <stdint.h>

// Standard String & Memory Functions
void* memcpy(void *dest, const void *src, size_t n) {
    uint8_t *d = (uint8_t*)dest;
    const uint8_t *s = (const uint8_t*)src;
    while (n--) *d++ = *s++;
    return dest;
}

void* memset(void *s, int c, size_t n) {
    uint8_t *p = (uint8_t*)s;
    while (n--) *p++ = (uint8_t)c;
    return s;
}

void* memmove(void *dest, const void *src, size_t n) {
    uint8_t *d = (uint8_t*)dest;
    const uint8_t *s = (const uint8_t*)src;
    if (d < s) {
        while (n--) *d++ = *s++;
    } else {
        d += n;
        s += n;
        while (n--) *--d = *--s;
    }
    return dest;
}

size_t strlen(const char *s) {
    size_t len = 0;
    while (s && s[len]) len++;
    return len;
}

char* strcpy(char *dest, const char *src) {
    char *d = dest;
    while ((*d++ = *src++));
    return dest;
}

char* strncpy(char *dest, const char *src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i] != '\0'; i++)
        dest[i] = src[i];
    for (; i < n; i++)
        dest[i] = '\0';
    return dest;
}

char* strchr(const char *s, int c) {
    while (*s != (char)c) {
        if (!*s++) return NULL;
    }
    return (char*)s;
}

void* memchr(const void *s, int c, size_t n) {
    const unsigned char *p = (const unsigned char*)s;
    while (n--) {
        if (*p == (unsigned char)c) return (void*)p;
        p++;
    }
    return NULL;
}

// Pseudo-random number generator (LCG)
static unsigned long s_rand_seed = 123456789;

void srand(unsigned int seed) {
    s_rand_seed = seed;
}

int rand(void) {
    s_rand_seed = s_rand_seed * 1103515245 + 12345;
    return (int)((s_rand_seed / 65536) % 32768);
}

// Fast Math Functions for 3D/2D Game Logic
float fabsf(float x) {
    return (x < 0.0f) ? -x : x;
}

float fmodf(float x, float y) {
    if (y == 0.0f) return 0.0f;
    int n = (int)(x / y);
    return x - (float)n * y;
}

float sqrtf(float x) {
    if (x <= 0.0f) return 0.0f;
    // Fast inverse sqrt + Newton-Raphson
    float xhalf = 0.5f * x;
    union { float f; uint32_t i; } conv;
    conv.f = x;
    conv.i = 0x5f3759df - (conv.i >> 1);
    conv.f = conv.f * (1.5f - (xhalf * conv.f * conv.f));
    conv.f = conv.f * (1.5f - (xhalf * conv.f * conv.f));
    return x * conv.f;
}

// Taylor series approximation for sinf and cosf (normalized to [-PI, PI])
#define M_PI_F 3.14159265358979323846f

float sinf(float x) {
    // Wrap to [-PI, PI]
    while (x > M_PI_F) x -= 2.0f * M_PI_F;
    while (x < -M_PI_F) x += 2.0f * M_PI_F;

    // Polynomial approximation (Bhaskara / Taylor)
    float x2 = x * x;
    float x3 = x * x2;
    float x5 = x3 * x2;
    float x7 = x5 * x2;
    return x - (x3 / 6.0f) + (x5 / 120.0f) - (x7 / 5040.0f);
}

float cosf(float x) {
    return sinf(x + (M_PI_F * 0.5f));
}

// Minimal snprintf formatter for score/HUD strings (%d, %s, %06d, %2d, %-8s)
static void itoa_dec(int val, char *buf, int width, char pad_char, int left_align) {
    char temp[16];
    int pos = 0;
    int is_neg = (val < 0);
    unsigned int uval = is_neg ? (unsigned int)(-val) : (unsigned int)val;

    if (uval == 0) {
        temp[pos++] = '0';
    } else {
        while (uval > 0) {
            temp[pos++] = '0' + (uval % 10);
            uval /= 10;
        }
    }
    if (is_neg) temp[pos++] = '-';

    int len = pos;
    int pad = (width > len) ? (width - len) : 0;
    int out_pos = 0;

    if (!left_align) {
        for (int i = 0; i < pad; i++) buf[out_pos++] = pad_char;
    }
    for (int i = len - 1; i >= 0; i--) {
        buf[out_pos++] = temp[i];
    }
    if (left_align) {
        for (int i = 0; i < pad; i++) buf[out_pos++] = ' ';
    }
    buf[out_pos] = '\0';
}

int snprintf(char *str, size_t size, const char *format, ...) {
    if (!str || size == 0) return 0;
    __builtin_va_list args;
    __builtin_va_start(args, format);

    size_t out_idx = 0;
    const char *p = format;

    while (*p && out_idx + 1 < size) {
        if (*p != '%') {
            str[out_idx++] = *p++;
            continue;
        }
        p++; // Skip '%'

        int left_align = 0;
        if (*p == '-') {
            left_align = 1;
            p++;
        }

        char pad_char = ' ';
        if (*p == '0') {
            pad_char = '0';
            p++;
        }

        int width = 0;
        while (*p >= '0' && *p <= '9') {
            width = width * 10 + (*p - '0');
            p++;
        }

        if (*p == 'd' || *p == 'i') {
            int val = __builtin_va_arg(args, int);
            char num_buf[32];
            itoa_dec(val, num_buf, width, pad_char, left_align);
            for (int k = 0; num_buf[k] && out_idx + 1 < size; k++) {
                str[out_idx++] = num_buf[k];
            }
            p++;
        } else if (*p == 's') {
            const char *s_arg = __builtin_va_arg(args, const char*);
            if (!s_arg) s_arg = "(null)";
            int s_len = (int)strlen(s_arg);
            int pad = (width > s_len) ? (width - s_len) : 0;

            if (!left_align) {
                for (int k = 0; k < pad && out_idx + 1 < size; k++) str[out_idx++] = ' ';
            }
            for (int k = 0; s_arg[k] && out_idx + 1 < size; k++) {
                str[out_idx++] = s_arg[k];
            }
            if (left_align) {
                for (int k = 0; k < pad && out_idx + 1 < size; k++) str[out_idx++] = ' ';
            }
            p++;
        } else if (*p == '%') {
            str[out_idx++] = '%';
            p++;
        } else {
            str[out_idx++] = *p++;
        }
    }

    str[out_idx] = '\0';
    __builtin_va_end(args);
    return (int)out_idx;
}
