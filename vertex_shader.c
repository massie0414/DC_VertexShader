#include <dc/fmath.h>
#include <dc/matrix3d.h>
#include "vertex_shader.h"

// 毎フレーム 1 回だけ、SH-4 の行列レジスタ XMTRX に P * V * M を作る。
void load_mvp(float phase) {
    const float near_z = 0.5f, far_z = 20.0f;
    const float f = 2.25f;  // 1 / tan(垂直画角 / 2)
    const float a = (far_z + near_z) / (near_z - far_z);
    const float b = 2.0f * far_z * near_z / (near_z - far_z);

    // KOS の matrix_t は [列][行]。カメラの正面は -Z、clip.w = -view.z。
    const matrix_t projection = {
        { f * (480.0f / 640.0f), 0, 0,  0 },
        { 0,                     f, 0,  0 },
        { 0,                     0, a, -1 },
        { 0,                     0, b,  0 }
    };
    mat_load(&projection);
    mat_translate(0.0f, 0.4f, -9.1f);
    mat_rotate_x(-0.78f);
    mat_rotate_y(0.05f + 0.22f * fsin(phase));
}

// 1 頂点につき 1 回呼ぶ。ここでは透視除算も PVR への送信も行わない。
VertexOut vertex_shader(const VertexIn *in, const Uniforms *uniforms) {
    VertexOut out;
    float t = uniforms->phase;
    float s1, c1, s2, c2;
    fsincosr(2.0f * in->x + 1.45f * in->z - 4.0f * t, &s1, &c1);
    fsincosr(2.6f * in->z - 1.10f * in->x + 3.0f * t, &s2, &c2);
    float wave = 0.65f * s1 + 0.35f * s2;

    // A 位置。高さを変え、FTRV 命令でモデル空間からクリップ空間へ。
    float x = in->x;
    float y = in->y + (uniforms->wave ? 0.8f * wave : 0.0f);
    float z = in->z;
    float w = 1.0f;
    mat_trans_nodiv(x, y, z, w);
    out.clip = (vector_t){ x, y, z, w };

    // B 色。波の傾きと高さで明暗を付け、明るい斜面にハイライトを加える。
    float slope = 0.65f * c1 + 0.35f * c2;
    float light = 0.66f + 0.22f * slope + 0.12f * wave;
    float shine = slope > 0.0f ? 0.52f * slope * slope * slope * slope : 0.0f;
    out.r = uniforms->color ? in->r * light + (1.0f - in->r) * shine : 1.0f;
    out.g = uniforms->color ? in->g * light + (1.0f - in->g) * shine : 1.0f;
    out.b = uniforms->color ? in->b * light + (1.0f - in->b) * shine : 1.0f;

    // X UV。模様を 9 × 6 回繰り返して横に流す。OFF 時は白い 1 点を参照。
    out.u = uniforms->uv ? in->u * 9.0f + t / (2.0f * F_PI) : 0.25f;
    out.v = uniforms->uv ? in->v * 6.0f : 0.25f;
    return out;
}
