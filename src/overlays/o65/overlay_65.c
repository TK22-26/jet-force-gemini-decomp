// RunLink resolves this import on load. Keep the original header prototype.
#define mathRnd rl_mathRnd

#include "common.h"
#include "math/math.h"

#define FIRE_BORDER 3
#define FIRE_BASE_ROWS 5
#define FIRE_COOL_LIMIT 170
#define FIRE_ALPHA_OFFSET 52

extern u8 *rl_CpuTexSpaceA[];
extern u8 *rl_CpuTexSpaceB[];

// FIRE_BUFFER selects the buffer that holds the current heat map.
// FIRE_SEEDED is set once the base of the flame has been seeded.
#define FIRE_BUFFER D_overlay_65_000006A0_1F86ED8
#define FIRE_SEEDED D_overlay_65_000006A4_1F86EDC

void GenerateTorchFireTex(s32 index, TextureHeader *tex, UNUSED s32 arg2) {
    static u8 D_overlay_65_000006A0_1F86ED8 = 0;
    static s32 D_overlay_65_000006A4_1F86EDC = 0;
    s32 i;
    s32 j;
    s32 width;
    s32 height;
    s32 heat;
    s32 value;
    s32 alpha;
    s32 intensity;
    u16 *pixels;
    u8 *dst;
    u16 *row;
    u8 *src;
    u8 *buffer;
    u8 *source;
    s32 scale;
    s32 limit;

    width = tex->width;
    height = tex->height;
    if (FIRE_BUFFER) {
        source = rl_CpuTexSpaceA[index];
    } else {
        source = rl_CpuTexSpaceB[index];
    }

    // Disturb the row that feeds the flame.
    dst = source + ((height - 6) * width) + FIRE_BORDER;
    i = width - (FIRE_BORDER * 2);
    if (!FIRE_SEEDED) {
        while (i--) {
            value = (width >> 1) - i - FIRE_BORDER;
            if (value <= 0) {
                value = -value;
            }
            *dst++ = mathRnd(0, 255 - (value << 4));
        }
        FIRE_SEEDED = TRUE;
    } else {
        while (i--) {
            value = (width >> 1) - i - FIRE_BORDER;
            if (value <= 0) {
                value = -value;
            }
            limit = 255 - (value << 4);
            value = *dst + mathRnd(-96, 96);
            if (value > limit) {
                value = limit;
            }
            if (value < 0) {
                value = 0;
            }
            *dst++ = value;
        }
    }

    if (FIRE_BUFFER ^= 1) {
        buffer = rl_CpuTexSpaceA[index];
    } else {
        buffer = rl_CpuTexSpaceB[index];
    }

    // Move the heat up by one row, blending and cooling it.
    src = source;
    dst = buffer;
    i = height - 6;
    while (i--) {
        *dst++ = 0;
        src++;
        j = width - 2;
        while (j--) {
            heat = ((src[0] << 1) + src[width - 1] + src[width + 1] + (src[width] << 2)) >> 3;
            if (heat < FIRE_COOL_LIMIT) {
                heat--;
            }
            if (heat < 0) {
                heat = 0;
            }
            *dst++ = heat;
            src++;
        }
        *dst++ = 0;
        src++;
    }

    // The rows under the flame are a fading reflection.
    dst += width;
    src += width;
    i = FIRE_BASE_ROWS;
    while (i--) {
        *dst++ = 0;
        src++;
        j = width - 2;
        while (j--) {
            heat = (*(src - (width + 1)) + *(src - (width - 1)) + *(src - width)) >> 2;
            if (heat < FIRE_COOL_LIMIT) {
                heat--;
            }
            if (heat < 0) {
                heat = 0;
            }
            *dst++ = heat;
            src++;
        }
        *dst++ = 0;
        src++;
    }

    dst = buffer + ((height - 6) * width);
    src = dst - width;
    i = width;
    while (i--) {
        *dst++ = *src++;
    }

    // Convert the heat map to intensity and alpha. Even rows swap pairs of texels for TMEM interleaving.
    pixels = (u16 *) (tex + 1);
    src = buffer;
    i = height;
    while (i--) {
        row = pixels;
        if (i & 1) {
            j = width;
            while (j--) {
                alpha = *src;
                scale = alpha >> 4;
                intensity = *src++ + FIRE_ALPHA_OFFSET;
                if (scale) {
                    alpha *= scale;
                }
                if (intensity > 255) {
                    intensity = 255;
                }
                if (alpha > 255) {
                    alpha = 255;
                }
                *pixels++ = (intensity << 8) | alpha;
            }
        } else {
            for (j = 0; j < width; j++) {
                pixels = row + ((j & 2) ? -2 : 2) + j;
                alpha = *src;
                scale = alpha >> 4;
                intensity = alpha + FIRE_ALPHA_OFFSET;
                if (scale) {
                    alpha *= scale;
                }
                if (intensity > 255) {
                    intensity = 255;
                }
                if (alpha > 255) {
                    alpha = 255;
                }
                *pixels = (intensity << 8) | alpha;
                src++;
            }
            pixels = row + width;
        }
    }
}
