#ifndef VERTEX_SHADER_H
#define VERTEX_SHADER_H

#include <stdbool.h>
#include <dc/vector.h>

typedef struct {
    float x, y, z;           // モデル空間
    float r, g, b;           // 0 ～ 1
    float u, v;
} VertexIn;

typedef struct {
    float phase;             // 1 周分の時間を 0 ～ 2π で表す
    bool wave, color, uv;
} Uniforms;

typedef struct {
    vector_t clip;           // 同次クリップ座標 (x, y, z, w)
    float r, g, b;
    float u, v;
} VertexOut;

void load_mvp(float phase);
VertexOut vertex_shader(const VertexIn *in, const Uniforms *uniforms);

#endif
