#pragma once
#include "tgaimage.h"
#include "model.h"
#include "geometry.h"
#include "renderer.h"
#include <memory>

enum class ShadingMode
{
    GOUROUD,
    PHONG
};

struct VertexOut
{
    vec2 screen;     // スクリーン座標 バウンディングボックス、重心座標 
    vec3 ndc;        // 正規化デバイス座標　かリング、zバッファ
    vec3 view;       // ビュー座標　カメラを原点とした補正されてない座標、T,Bの計算

    vec3 normal;     // 頂点法線　法線補間、TBNのN軸
    vec2 uv;         // UV座標　テクスチャの色、法線マップの参照

    double w;         // クリップ空間のW　透視投影前の奥行距離　透視投影補正に
    double intensity; // gouroud
};

struct RenderUniform {
    vec3 light_dir;
    vec3 cameravec;
    ShadingMode mode;
};

vec3 barycentric(vec2 A, vec2 B, vec2 C, vec2 P);
void line_bresenham(int x0, int y0, int x1, int y1, TGAImage& image, const TGAColor& color);
TGAColor ShadingPixel(
    const VertexOut v[3], vec3 bc,
    const Model* model,
    const RenderUniform& uniform
);
void triangle(
    const VertexOut v[3],
    const RenderUniform& uniform,
    const Model* model,
    std::vector<uint8_t>& framebuffer, int width, int height,
    std::vector<double>& zbuffer
);
mat<4, 4> lookat(vec3 eye, vec3 center, vec3 up);
void RenderScene(
    const std::vector<std::unique_ptr<Model>>& models,
    const mat<4, 4>& ModelView,
    const mat<4, 4>& Projection,
    float zoom,
    const RenderUniform& uniform,
    std::vector<uint8_t>& framebuffer,
    std::vector<double>& zbuffer,
    int width, int height);