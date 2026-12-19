// デモの表示補助。シェーダーの仕組みは vertex_shader.c と main.c を参照。
#include <kos.h>
#include "hud.h"

static pvr_ptr_t atlas;
static pvr_poly_hdr_t letters, backdrop;

// 5 × 7 の自作フォント。1 バイトが縦 1 列、下位ビットが上。
static const uint8_t font[128][5] = {
    ['A']={126,9,9,9,126}, ['B']={127,73,73,73,54}, ['C']={62,65,65,65,34},
    ['D']={127,65,65,34,28}, ['E']={127,73,73,73,65}, ['H']={127,8,8,8,127},
    ['I']={65,65,127,65,65}, ['L']={127,64,64,64,64}, ['O']={62,65,65,65,62},
    ['P']={127,9,9,9,6}, ['R']={127,9,25,41,70}, ['S']={38,73,73,73,50},
    ['T']={1,1,127,1,1}, ['U']={63,64,64,64,63}, ['V']={31,32,64,32,31},
    ['W']={63,64,56,64,63}, ['X']={99,20,8,20,99}, ['Y']={3,4,120,4,3},
    ['2']={98,81,73,73,70}, ['4']={24,20,18,127,16}, ['-']={8,8,8,8,8},
    ['>']={0,65,34,20,8}, ['/']={96,120,30,7,1}
};

bool hud_init(void) {
    static uint16_t pixels[64][128] __attribute__((aligned(32)));
    atlas = pvr_mem_malloc(sizeof(pixels));
    if(!atlas)
        return false;
    for(int c = 0; c < 128; ++c) {
        for(int y = 0; y < 8; ++y) {
            for(int x = 0; x < 8; ++x) {
                bool lit = x < 5 && (font[c][x] & (1 << y));
                if(c == '#')  // ボタン
                    lit = (x > 0 && x < 7) || (y > 0 && y < 7);
                if(c == '=')  // 罫線
                    lit = true;
                pixels[c / 16 * 8 + y][c % 16 * 8 + x] = lit ? 0xffff : 0;
            }
        }
    }
    pvr_txr_load(pixels, atlas, sizeof(pixels));
    pvr_poly_cxt_t ctx;
    pvr_poly_cxt_txr(&ctx, PVR_LIST_TR_POLY, PVR_TXRFMT_ARGB4444 | PVR_TXRFMT_NONTWIDDLED,
                     128, 64, atlas, PVR_FILTER_NONE);
    ctx.gen.culling = PVR_CULLING_NONE;
    pvr_poly_compile(&letters, &ctx);
    pvr_poly_cxt_col(&ctx, PVR_LIST_OP_POLY);
    ctx.gen.culling = PVR_CULLING_NONE;
    pvr_poly_compile(&backdrop, &ctx);
    return true;
}

static void quad(int c, float x, float y, float w, float h, float z,
                 uint32_t top, uint32_t bottom) {
    float u = (c % 16) / 16.0f, v = (c / 16) / 8.0f;
    float du = 1.0f / 16.0f, dv = 1.0f / 8.0f;
    pvr_vertex_t q[] = {
        { .flags=PVR_CMD_VERTEX,     .x=x,   .y=y,   .z=z, .u=u,    .v=v,    .argb=top },
        { .flags=PVR_CMD_VERTEX,     .x=x+w, .y=y,   .z=z, .u=u+du, .v=v,    .argb=top },
        { .flags=PVR_CMD_VERTEX,     .x=x,   .y=y+h, .z=z, .u=u,    .v=v+dv, .argb=bottom },
        { .flags=PVR_CMD_VERTEX_EOL, .x=x+w, .y=y+h, .z=z, .u=u+du, .v=v+dv, .argb=bottom }
    };
    pvr_prim(q, sizeof(q));
}

void hud_background(void) {
    pvr_prim(&backdrop, sizeof(backdrop));
    quad(0, 0, 0,   640, 240, 0.01f, 0xff070c1c, 0xff192b46);
    quad(0, 0, 240, 640, 240, 0.01f, 0xff192b46, 0xff070c1c);
}

static void text(int x, int y, int scale, uint32_t color, const char *s) {
    for(; *s; ++s, x += scale * 6)
        quad(*s, x, y, scale * 8, scale * 8, 2, color, color);
}

static void key(int x, const char *button, const char *label, uint32_t color, bool on) {
    if(!on)
        color = 0xff526980;
    quad('#', x, 425, 24, 24, 1, color, color);
    text(x + 7, 430, 2, 0xff081224, button);
    text(x + 32, 430, 2, on ? 0xffecf6ff : 0xff7a90a8, label);
}

void hud_draw(const Uniforms *uniforms, bool paused) {
    pvr_prim(&letters, sizeof(letters));
    text(32, 32, 3, 0xff6373ff, "/");
    text(44, 32, 3, 0xff24edd7, "/");
    text(56, 32, 3, 0xffff8560, "/");
    text(84, 32, 3, 0xffeff8ff, "VERTEX SHADER");
    text(478, 36, 2, 0xff98b7d2, "SH-4 > PVR2");
    quad('=', 32, 70, 576, 2, 1, 0xff304360, 0xff304360);
    quad('=', 32, 406, 576, 2, 1, 0xff304360, 0xff304360);
    key(32,  "A", "WAVE",  0xffff725b, uniforms->wave);
    key(143, "B", "COLOR", 0xffffca52, uniforms->color);
    key(266, "X", "UV",    0xff48bfff, uniforms->uv);
    key(353, "Y", paused ? "PLAY" : "PAUSE", 0xff53edd1, true);
    text(490, 430, 2, 0xff97aec7, "START EXIT");
}

void hud_shutdown(void) {
    pvr_mem_free(atlas);
}
