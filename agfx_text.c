#include "agfx_text.h"

#if UINTPTR_MAX == 0xFFFFFFFFFFFFFFFFULL
    #define AGFX_ONES_MASK  0x0101010101010101ULL
    #define AGFX_HIGHS_MASK 0x8080808080808080ULL
#else
    #define AGFX_ONES_MASK  0x01010101U
    #define AGFX_HIGHS_MASK 0x80808080U
#endif

#if defined(__x86_64__) || defined(__i386__) || defined(__aarch64__) || defined(__ARM_FEATURE_UNALIGNED)
    #define AGFX_FAST_UNALIGNED_ACCESS 1
#else
    #define AGFX_FAST_UNALIGNED_ACCESS 0
#endif

typedef uintptr_t __attribute__((__may_alias__, __aligned__(1))) agfx_unaligned_word_t;
typedef uintptr_t __attribute__((__may_alias__)) agfx_aligned_word_t;

#define AGFX_HAS_ZERO_BYTE(w) (((w) - AGFX_ONES_MASK) & ~(w) & AGFX_HIGHS_MASK)

static size_t internal_strlen(const char* s) {
    const uint8_t* p8 = (const uint8_t*)s;
    while (((uintptr_t)p8 & (sizeof(uintptr_t) - 1)) != 0) {
        if (*p8 == '\0') return (size_t)((const char*)p8 - s);
        p8++;
    }
    const agfx_aligned_word_t* p_word = (const agfx_aligned_word_t*)p8;
    while (1) {
        if (AGFX_HAS_ZERO_BYTE(p_word[0])) break;
        if (AGFX_HAS_ZERO_BYTE(p_word[1])) { p_word += 1; break; }
        if (AGFX_HAS_ZERO_BYTE(p_word[2])) { p_word += 2; break; }
        if (AGFX_HAS_ZERO_BYTE(p_word[3])) { p_word += 3; break; }
        p_word += 4;
    }
    p8 = (const uint8_t*)p_word;
    while (*p8 != '\0') p8++;
    return (size_t)((const char*)p8 - s);
}

static void* internal_memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d8 = (uint8_t*)dest;
    const uint8_t* s8 = (const uint8_t*)src;
    if (n < sizeof(uintptr_t) * 2) {
        while (n--) *d8++ = *s8++;
        return dest;
    }
    while (((uintptr_t)d8 & (sizeof(uintptr_t) - 1)) != 0) {
        *d8++ = *s8++;
        n--;
    }
#if AGFX_FAST_UNALIGNED_ACCESS
    agfx_aligned_word_t* d_word = (agfx_aligned_word_t*)d8;
    const agfx_unaligned_word_t* s_word = (const agfx_unaligned_word_t*)s8;
    size_t words = n / sizeof(uintptr_t);
    size_t unrolled = words >> 3;
    while (unrolled--) {
        d_word[0] = s_word[0]; d_word[1] = s_word[1];
        d_word[2] = s_word[2]; d_word[3] = s_word[3];
        d_word[4] = s_word[4]; d_word[5] = s_word[5];
        d_word[6] = s_word[6]; d_word[7] = s_word[7];
        d_word += 8; s_word += 8;
    }
    size_t rem_words = words & 7;
    while (rem_words--) *d_word++ = *s_word++;
    d8 = (uint8_t*)d_word;
    s8 = (const uint8_t*)s_word;
    n &= (sizeof(uintptr_t) - 1);
#else
    if (((uintptr_t)s8 & (sizeof(uintptr_t) - 1)) == 0) {
        agfx_aligned_word_t* d_word = (agfx_aligned_word_t*)d8;
        const agfx_aligned_word_t* s_word = (const agfx_aligned_word_t*)s8;
        size_t words = n / sizeof(uintptr_t);
        size_t unrolled = words >> 3;
        while (unrolled--) {
            d_word[0] = s_word[0]; d_word[1] = s_word[1];
            d_word[2] = s_word[2]; d_word[3] = s_word[3];
            d_word[4] = s_word[4]; d_word[5] = s_word[5];
            d_word[6] = s_word[6]; d_word[7] = s_word[7];
            d_word += 8; s_word += 8;
        }
        size_t rem_words = words & 7;
        while (rem_words--) *d_word++ = *s_word++;
        d8 = (uint8_t*)d_word;
        s8 = (const uint8_t*)s_word;
        n &= (sizeof(uintptr_t) - 1);
    } else {
        size_t unrolled_bytes = n >> 3;
        while (unrolled_bytes--) {
            d8[0] = s8[0]; d8[1] = s8[1]; d8[2] = s8[2]; d8[3] = s8[3];
            d8[4] = s8[4]; d8[5] = s8[5]; d8[6] = s8[6]; d8[7] = s8[7];
            d8 += 8; s8 += 8;
        }
        n &= 7;
    }
#endif
    while (n--) *d8++ = *s8++;
    return dest;
}

static void* internal_memset(void* ptr, int value, size_t n) {
    uint8_t* p8 = (uint8_t*)ptr;
    uint8_t byte_val = (uint8_t)value;
    if (n < sizeof(uintptr_t) * 2) {
        while (n--) *p8++ = byte_val;
        return ptr;
    }
    while (((uintptr_t)p8 & (sizeof(uintptr_t) - 1)) != 0) {
        *p8++ = byte_val;
        n--;
    }
    uintptr_t pattern = byte_val;
    pattern |= pattern << 8;
#if UINTPTR_MAX >= 0xFFFFFFFFU
    pattern |= pattern << 16;
#endif
#if UINTPTR_MAX >= 0xFFFFFFFFFFFFFFFFULL
    pattern |= pattern << 32;
#endif
    agfx_aligned_word_t* p_word = (agfx_aligned_word_t*)p8;
    size_t words = n / sizeof(uintptr_t);
    size_t unrolled = words >> 3;
    while (unrolled--) {
        p_word[0] = pattern; p_word[1] = pattern;
        p_word[2] = pattern; p_word[3] = pattern;
        p_word[4] = pattern; p_word[5] = pattern;
        p_word[6] = pattern; p_word[7] = pattern;
        p_word += 8;
    }
    size_t rem_words = words & 7;
    while (rem_words--) *p_word++ = pattern;
    p8 = (uint8_t*)p_word;
    size_t rem_bytes = n & (sizeof(uintptr_t) - 1);
    while (rem_bytes--) *p8++ = byte_val;
    return ptr;
}

static int agfx_ifloor(float x) { return (int)x - (x < 0.0f && x != (int)x); }
static int agfx_iceil(float x) { return (int)x + (x > 0.0f && x != (int)x); }
static float agfx_fabs(float x) { return x < 0.0f ? -x : x; }
static float agfx_fmod(float x, float y) { return x - (int)(x / y) * y; }

static float agfx_sqrt(float x) {
    if (x <= 0.0f) return 0.0f;
    float res = x;
    for (int i = 0; i < 10; i++) res = 0.5f * (res + x / res);
    return res;
}

static float agfx_cos(float x) {
    float x2 = x * x;
    return 1.0f - x2/2.0f + (x2*x2)/24.0f - (x2*x2*x2)/720.0f;
}

static float agfx_acos(float x) {
    float negate = (float)(x < 0);
    x = agfx_fabs(x);
    float ret = -0.0187293f;
    ret = ret * x + 0.0742610f;
    ret = ret * x - 0.2121144f;
    ret = ret * x + 1.5707288f;
    ret = ret * agfx_sqrt(1.0f - x);
    ret = ret - 2.0f * negate * ret;
    return negate * 3.14159265358979f + ret;
}

static float agfx_pow(float x, float y) {
    (void)y;
    if (x == 0.0f) return 0.0f;
    float z = x < 0 ? -x : x;
    float res = z;
    for(int i=0; i<15; i++) res = (2.0f*res + z/(res*res))/3.0f;
    return x < 0 ? -res : res;
}

#undef AGFX_ONES_MASK
#undef AGFX_HIGHS_MASK
#undef AGFX_FAST_UNALIGNED_ACCESS
#undef AGFX_HAS_ZERO_BYTE

#define STBTT_NO_STDIO
#define STBTT_assert(x)    ((void)(0))
#define STBTT_malloc(x,u)  ((void)(u), agfx_malloc(x))
#define STBTT_free(x,u)    ((void)(u), agfx_free(x))

#define STBTT_strlen       internal_strlen
#define STBTT_memcpy       internal_memcpy
#define STBTT_memset       internal_memset

#define STBTT_ifloor(x)    agfx_ifloor(x)
#define STBTT_iceil(x)     agfx_iceil(x)
#define STBTT_fabs(x)      agfx_fabs(x)
#define STBTT_sqrt(x)      agfx_sqrt(x)
#define STBTT_fmod(x,y)    agfx_fmod(x,y)
#define STBTT_cos(x)       agfx_cos(x)
#define STBTT_acos(x)      agfx_acos(x)
#define STBTT_pow(x,y)     agfx_pow(x,y)

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

int agfx_font_init(agfx_font_t* font, const uint8_t* ttf_buffer, int pixel_height) {
    if (!font || !ttf_buffer) return 0;

    font->info = agfx_malloc(sizeof(stbtt_fontinfo));
    if (!font->info) return 0;

    stbtt_fontinfo* info = (stbtt_fontinfo*)font->info;

    if (!stbtt_InitFont(info, ttf_buffer, stbtt_GetFontOffsetForIndex(ttf_buffer, 0))) {
        agfx_free(font->info);
        font->info = NULL;
        return 0;
    }

    font->scale = stbtt_ScaleForPixelHeight(info, (float)pixel_height);
    stbtt_GetFontVMetrics(info, &font->ascent, &font->descent, &font->line_gap);

    for (int i = 0; i < 96; i++) {
        int codepoint = i + 32;
        agfx_glyph_t* glyph = &font->glyph_cache[i];
        
        int lsb;
        stbtt_GetCodepointHMetrics(info, codepoint, &glyph->advance, &lsb);
        glyph->advance = (int)(glyph->advance * font->scale);
        
        glyph->bitmap = stbtt_GetCodepointBitmap(info, 0, font->scale, codepoint, 
                                                 &glyph->w, &glyph->h, 
                                                 &glyph->xoff, &glyph->yoff);
    }

    return 1;
}

void agfx_font_destroy(agfx_font_t* font) {
    if (font) {
        for (int i = 0; i < 96; i++) {
            if (font->glyph_cache[i].bitmap) {
                agfx_free(font->glyph_cache[i].bitmap);
                font->glyph_cache[i].bitmap = NULL;
            }
        }
        
        if (font->info) {
            agfx_free(font->info);
            font->info = NULL;
        }
    }
}

void agfx_mask_free(void* mask) {
    agfx_free(mask);
}

uint8_t* agfx_mask_generate_string(const agfx_font_t* font, const char* text, int* out_w, int* out_h) {
    if (!font || !font->info || !text || !out_w || !out_h) return NULL;

    stbtt_fontinfo* info = (stbtt_fontinfo*)font->info;

    int total_width = 0;
    int i = 0;
    
    while (text[i]) {
        unsigned char c = text[i];
        if (c < 32 || c > 127) c = 32;
        
        const agfx_glyph_t* glyph = &font->glyph_cache[c - 32];
        total_width += glyph->advance;
        
        if (text[i+1]) {
            total_width += (int)(stbtt_GetCodepointKernAdvance(info, c, text[i+1]) * font->scale);
        }
        i++;
    }

    int total_height = (int)((font->ascent - font->descent) * font->scale);
    if (total_width <= 0 || total_height <= 0) {
        return NULL;
    }

    *out_w = total_width;
    *out_h = total_height;
    
    uint8_t* string_mask = (uint8_t*)agfx_malloc(total_width * total_height);
    if (!string_mask) {
        return NULL;
    }
    internal_memset(string_mask, 0, total_width * total_height);

    int current_x = 0;
    int baseline = (int)(font->ascent * font->scale);

    i = 0;
    while (text[i]) {
        unsigned char c = text[i];
        if (c < 32 || c > 127) c = 32;
        
        const agfx_glyph_t* glyph = &font->glyph_cache[c - 32];

        if (glyph->bitmap) {
            int draw_y = baseline + glyph->yoff;
            int draw_x = current_x + glyph->xoff;

            for (int cy = 0; cy < glyph->h; cy++) {
                for (int cx = 0; cx < glyph->w; cx++) {
                    if (draw_y + cy >= 0 && draw_y + cy < total_height &&
                        draw_x + cx >= 0 && draw_x + cx < total_width) {
                        
                        int mask_idx = (draw_y + cy) * total_width + (draw_x + cx);
                        uint8_t src_val = glyph->bitmap[cy * glyph->w + cx];
                        
                        if (src_val > string_mask[mask_idx]) {
                            string_mask[mask_idx] = src_val;
                        }
                    }
                }
            }
        }

        current_x += glyph->advance;
        if (text[i+1]) {
            current_x += (int)(stbtt_GetCodepointKernAdvance(info, c, text[i+1]) * font->scale);
        }
        i++;
    }

    return string_mask;
}

void agfx_draw_text(agfx_surface_t* surface, const agfx_font_t* font, const char* text, int x, int y, uint32_t color) {
    if (!surface || !surface->buffer || !font || !text) return;

    int current_x = x;
    int baseline = y + (int)(font->ascent * font->scale);

    uint32_t text_rgb = color & 0x00FFFFFF;
    uint32_t text_a = (color >> 24) & 0xFF; 
    if (text_a == 0) return;

    int pitch_pixels = surface->pitch / 4;

    while (*text) {
        unsigned char c = *text;
        
        if (c < 32 || c > 127) {
            c = 32;
        }
        
        const agfx_glyph_t* glyph = &font->glyph_cache[c - 32];

        if (glyph->bitmap) {
            int draw_x = current_x + glyph->xoff;
            int draw_y = baseline + glyph->yoff;

            for (int cy = 0; cy < glyph->h; cy++) {
                int screen_y = draw_y + cy;
                if (screen_y < surface->clip_y || screen_y >= surface->clip_y + surface->clip_h) continue;

                uint32_t* row = surface->buffer + (screen_y * pitch_pixels);
                uint8_t* mask_row = glyph->bitmap + (cy * glyph->w);

                for (int cx = 0; cx < glyph->w; cx++) {
                    int screen_x = draw_x + cx;
                    if (screen_x < surface->clip_x || screen_x >= surface->clip_x + surface->clip_w) continue;

                    uint32_t mask_val = mask_row[cx];
                    if (mask_val == 0) continue;

                    uint32_t final_alpha = (mask_val * text_a) >> 8;
                    
                    if (final_alpha == 255) {
                        row[screen_x] = text_rgb | 0xFF000000;
                    } else {
                        uint32_t src_color = text_rgb | (final_alpha << 24);
                        row[screen_x] = agfx_blend(row[screen_x], src_color);
                    }
                }
            }
        }

        current_x += glyph->advance;
        
        if (*(text + 1)) {
            current_x += (int)(stbtt_GetCodepointKernAdvance((stbtt_fontinfo*)font->info, c, *(text + 1)) * font->scale);
        }
        
        text++;
    }
}