#ifndef FOX_LIBRARY_H
#define FOX_LIBRARY_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "fox_lut.h"
#include "fox_fixed.h"

#ifdef PLATFORM_WIN

#include <SDL2/SDL.h>

typedef FILE FileType;
typedef uint32_t Pixel_t;

static inline void* fox_realloc(void* ptr, size_t size) { return realloc(ptr, size); }
static inline void* fox_malloc(size_t size) { return malloc(size); }
static inline void fox_free(void* ptr) { free(ptr); }

static int fox_fgets(char *out, int maxLen, FileType *file) {
    if (fgets(out, maxLen, file) == NULL) return 0;

    int len = strlen(out);
    if (len > 0 && out[len-1] == '\n') { out[len-1] = '\0'; }

    return len;
}

#elif defined(PLAYDATE_SDK)

#include "pd_api.h"
extern PlaydateAPI* pd;

typedef SDFile FileType;
typedef uint8_t Pixel_t;

static inline void* fox_realloc(void* ptr, size_t size) { return pd->system->realloc(ptr, size); }
static inline void* fox_malloc(size_t size) { return pd->system->realloc(NULL, size); }
static inline void fox_free(void* ptr) { if (ptr) { pd->system->realloc(ptr, 0); } }

static int fox_fgets(char *out, int maxLen, FileType *file) {
    int i = 0;
    char c;

    while (i < maxLen - 1) {
        int r = pd->file->read(file, &c, 1);
        if (r <= 0) break;
        out[i++] = c;
        if (c == '\n') break;
    }

    out[i] = '\0';
    return i > 0;
}

#elif defined(POCKETBYTE_SDK)

#include "pocketbyte.h"
#include "gfx_pax.h"

typedef FILE FileType;
typedef uint16_t Pixel_t;

static inline void* fox_realloc(void* ptr, size_t size) { return realloc(ptr, size); }
static inline void* fox_malloc(size_t size) { return malloc(size); }
static inline void fox_free(void* ptr) { free(ptr); }

static int fox_fgets(char *out, int maxLen, FILE *file) {
    if (fgets(out, maxLen, file) == NULL) return 0;

    int len = strlen(out);
    if (len > 0 && out[len-1] == '\n') { out[len-1] = '\0'; }

    return len;
}

#elif defined(ESP_PLATFORM)

#include "swadge.h"

typedef struct {
    uint8_t* data;
    size_t   size;
    size_t   pos;
} FileType;
typedef paletteColor_t Pixel_t;

static inline void* fox_realloc(void* ptr, size_t size) { return realloc(ptr, size); }
static inline void* fox_malloc(size_t size) { return malloc(size); }
static inline void fox_free(void* ptr) { free(ptr); }

FileType* fox_fopen(cnfs_files id) {
    FileType* f = fox_malloc(sizeof(FileType));
    if (!f) return NULL;

    f->pos  = 0;
    f->data = cnfsReadFile(id, &f->size, false);
    if (!f->data) { fox_free(f); return NULL; }
    return f;
}

char* fox_fgets(char* buf, int n, FileType* f) {
    if (f->pos >= f->size) return NULL;

    int i = 0;
    while (i < n - 1 && f->pos < f->size) {
        char c = (char)f->data[f->pos++];
        buf[i++] = c;
        if (c == '\n') break;
    }

    buf[i] = '\0';
    return buf;
}

void fox_rewind(FileType* f) { f->pos = 0; }

void fox_fclose(FileType* f) {
    if (!f) return;
    free(f->data);
    fox_free(f);
}

#endif

extern const int MAIN_SCREEN_W;
extern const int MAIN_SCREEN_H;
extern const int SCREEN_W;
extern const int SCREEN_H;

extern Pixel_t *screenBuffer;
extern Pixel_t *mainBuffer;
extern int interlace;
extern int interlaceAmt;
extern bool canInterlace;
extern float *zBuffer;

#define DEG2RAD(x) ((x) * 0.0174532925f)

static inline float fastsqrt(float x) {
    union { float f; uint32_t i; } conv = { x };
    conv.i = 0x5f3759df - (conv.i >> 1);
    float y = conv.f;
    return y * (1.5f - 0.5f * x * y * y);
}

static inline int floor_div(float v, float s) {
    float d = v / s;
    int i = (int)d;

    if (d < 0.0f && d != (float)i) { i--; }
    return i;
}

#endif