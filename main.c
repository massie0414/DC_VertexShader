#include <kos.h>
#include <dc/fmath.h>
#include "vertex_shader.h"
#include "hud.h"

KOS_INIT_FLAGS(INIT_DEFAULT);

enum { COLS = 48, ROWS = 32, TEX_SIZE = 64 };
static VertexIn mesh[ROWS + 1][COLS + 1];
static pvr_vertex_t vertices[ROWS + 1][COLS + 1];
static pvr_poly_hdr_t surface;

// 平面を格子に分割する。頂点色は左から青紫、シアン、黄、朱、ピンク。
static void init_mesh(void) {
    static const float palette[][3] = {
        { 0.38f, 0.23f, 1.00f }, { 0.08f, 0.58f, 1.00f },
        { 0.04f, 1.00f, 0.92f }, { 1.00f, 0.90f, 0.40f },
        { 1.00f, 0.36f, 0.22f }, { 1.00f, 0.12f, 0.51f }
    };
    for(int j = 0; j <= ROWS; ++j) {
        for(int i = 0; i <= COLS; ++i) {
            float u = (float)i / COLS, v = (float)j / ROWS;
            float p = 5.0f * (0.8f * u + 0.2f * v);
            int k = p < 5.0f ? (int)p : 4;
            float t = p - k;
            const float *a = palette[k], *b = palette[k + 1];
            mesh[j][i] = (VertexIn){
                6.9f * (u - 0.5f), 0.0f, 4.5f * (v - 0.5f),
                a[0] + t * (b[0] - a[0]),
                a[1] + t * (b[1] - a[1]),
                a[2] + t * (b[2] - a[2]), u, v
            };
        }
    }
}

static pvr_ptr_t init_surface(void) {
    // RGB565 の白黒格子。色はテクスチャではなく頂点から来る。
    static uint16_t pixels[TEX_SIZE][TEX_SIZE] __attribute__((aligned(32)));
    for(int y = 0; y < TEX_SIZE; ++y) {
        for(int x = 0; x < TEX_SIZE; ++x) {
            int dx = x % 32, dy = y % 32;
            bool grid = dx == 0 || dx == 31 || dy == 0 || dy == 31;
            bool dark = (x < 32) != (y < 32);
            pixels[y][x] = grid ? 0x8410 : (dark ? 0xe73c : 0xffff);
        }
    }
    pvr_ptr_t texture = pvr_mem_malloc(sizeof(pixels));
    if(!texture)
        return NULL;
    pvr_txr_load(pixels, texture, sizeof(pixels));

    pvr_poly_cxt_t ctx;
    pvr_poly_cxt_txr(&ctx, PVR_LIST_OP_POLY, PVR_TXRFMT_RGB565 | PVR_TXRFMT_NONTWIDDLED,
                     TEX_SIZE, TEX_SIZE, texture, PVR_FILTER_BILINEAR);
    ctx.gen.culling = PVR_CULLING_NONE;
    ctx.gen.shading = true;                // 頂点色を三角形内で補間
    ctx.txr.env = PVR_TXRENV_MODULATE;     // テクスチャ色 × 頂点色
    ctx.txr.uv_clamp = PVR_UVCLAMP_NONE;
    pvr_poly_compile(&surface, &ctx);
    return texture;
}

static void to_pvr_vertex(const VertexOut *out, pvr_vertex_t *dst) {
    // このモデルは常に視錐台内に収まる。汎用モデルでは除算前にクリップする。
    float inv_w = 1.0f / out->clip.w;
    dst->flags = PVR_CMD_VERTEX;
    dst->x = (1.0f + out->clip.x * inv_w) * 320.0f;
    dst->y = (1.0f - out->clip.y * inv_w) * 240.0f;
    dst->z = inv_w;  // PowerVR2 の深度は 1/w。手前ほど大きくなる。
    dst->argb = PVR_PACK_COLOR(1.0f, out->r, out->g, out->b);
    dst->oargb = 0;
    dst->u = out->u;
    dst->v = out->v;
}

static void transform_mesh(const Uniforms *uniforms) {
    load_mvp(uniforms->phase);
    for(int j = 0; j <= ROWS; ++j) {
        for(int i = 0; i <= COLS; ++i) {
            VertexOut out = vertex_shader(&mesh[j][i], uniforms);
            to_pvr_vertex(&out, &vertices[j][i]);
        }
    }
}

static void draw_mesh(void) {
    // 隣り合う 2 行の頂点を交互に並べ、1 行分をまとめて送信。
    static pvr_vertex_t strip[2 * (COLS + 1)];
    pvr_prim(&surface, sizeof(surface));
    for(int j = 0; j < ROWS; ++j) {
        for(int i = 0; i <= COLS; ++i) {
            strip[2 * i]     = vertices[j][i];
            strip[2 * i + 1] = vertices[j + 1][i];
        }
        strip[2 * COLS + 1].flags = PVR_CMD_VERTEX_EOL;
        pvr_prim(strip, sizeof(strip));
    }
}

static uint32_t pressed_buttons(void) {
    static uint32_t previous;
    maple_device_t *pad = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    const cont_state_t *state = pad ? maple_dev_status(pad) : NULL;
    uint32_t buttons = state ? state->buttons : 0;
    uint32_t pressed = buttons & ~previous;
    previous = buttons;
    return pressed;
}

int main(void) {
    vid_set_mode(DM_640x480, PM_RGB565);
    if(pvr_init_defaults() < 0)
        return 1;
    init_mesh();
    pvr_ptr_t texture = init_surface();
    if(!texture || !hud_init()) {
        printf("PVR texture allocation failed\n");
        pvr_shutdown();
        return 1;
    }

    Uniforms uniforms = { .wave = true, .color = true, .uv = true };
    bool paused = false;
    uint64_t previous = timer_ms_gettime64();
    for(;;) {
        uint32_t pressed = pressed_buttons();
        if(pressed & CONT_START) break;
        if(pressed & CONT_A) uniforms.wave = !uniforms.wave;
        if(pressed & CONT_B) uniforms.color = !uniforms.color;
        if(pressed & CONT_X) uniforms.uv = !uniforms.uv;
        if(pressed & CONT_Y) paused = !paused;

        uint64_t now = timer_ms_gettime64();
        if(!paused) {
            uniforms.phase += (float)(now - previous) * (2.0f * F_PI / 16000.0f);
            if(uniforms.phase >= 2.0f * F_PI)
                uniforms.phase -= 2.0f * F_PI;
        }
        previous = now;
        transform_mesh(&uniforms);

        pvr_wait_ready();
        pvr_scene_begin();
        pvr_list_begin(PVR_LIST_OP_POLY);
        hud_background();
        draw_mesh();
        pvr_list_finish();
        pvr_list_begin(PVR_LIST_TR_POLY);
        hud_draw(&uniforms, paused);
        pvr_list_finish();
        pvr_scene_finish();
    }

    pvr_wait_ready();
    pvr_wait_render_done();
    hud_shutdown();
    pvr_mem_free(texture);
    pvr_shutdown();
    return 0;
}
