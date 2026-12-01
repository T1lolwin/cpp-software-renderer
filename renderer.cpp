#include "renderer.h"
#include <cstdint>
#include <algorithm>


vec3 barycentric(vec2 A, vec2 B, vec2 C, vec2 P) {
    double denom = (B.y - C.y) * (A.x - C.x) + (C.x - B.x) * (A.y - C.y);

    if (std::abs(denom) < 1e-2) return { -1.f , 1.f, 1.f };

    double alpha = ((B.y - C.y) * (P.x - C.x) + (C.x - B.x) * (P.y - C.y)) / denom;
    double beta = ((C.y - A.y) * (P.x - C.x) + (A.x - C.x) * (P.y - C.y)) / denom;
    double gamma = 1.0f - alpha - beta;

    return { alpha, beta, gamma };
}

void line_bresenham(int x0, int y0, int x1, int y1, TGAImage& image, const TGAColor& color) {
    bool steep = false;

    if (std::abs(y1 - y0) > std::abs(x1 - x0))
    {
        std::swap(x0, y0);
        std::swap(x1, y1);
        steep = true;
    }

    if (x1 < x0)
    {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    int dy = std::abs(y1 - y0);
    int dx = std::abs(x1 - x0);
    int error2 = 0;
    int y = y0;
    int derror2 = 2 * dy;

    int y_step = (y1 > y0) ? 1 : -1;

    for (int i = x0; i <= x1; ++i)
    {
        if (!steep)
        {
            image.set(i, y, color);
        }
        else
        {
            image.set(y, i, color);
        }

        error2 += derror2;
        if (error2 >= dx)
        {
            y += y_step;
            error2 -= 2 * dx;
        }
    }
}

TGAColor ShadingPixel(
    const VertexOut v[3], vec3 bc, vec3 T_flat, vec3 np, vec2 uv_p,
    const Model* model,
    const RenderUniform& uniform
) {
    // GramShumit
    vec3 T = normalized(T_flat - (T_flat * np)*np);
    vec3 B = cross(np, T);


    int tx = std::clamp(static_cast<int>(model->diffuse().width() * uv_p.x), 0, model->diffuse().width() - 1);
    int ty = std::clamp(static_cast<int>(model->diffuse().height() * uv_p.y), 0, model->diffuse().height() - 1);

    vec3 n_tangent = model->normal(uv_p).xyz();

    vec3 n_final = normalized(n_tangent.x * T + n_tangent.y * B + n_tangent.z * np);


    double ity;
    double ambient = 0.1; // 環境光の補正の仮の値

    if (uniform.mode == ShadingMode::GOUROUD)
    {
        ity = bc.x * v[0].intensity + bc.y * v[1].intensity + bc.z * v[2].intensity;
    }
    else
    {
        double IdotN =
            (-1 * uniform.light_dir.x) * n_final.x +
            (-1 * uniform.light_dir.y) * n_final.y +
            (-1 * uniform.light_dir.z) * n_final.z;

        double diffuse = std::clamp(IdotN, 0.0, 1.0);;

        vec3 reflect = normalized(uniform.light_dir + 2 * (IdotN)*n_final);
        double specular =
            reflect.x * uniform.cameravec.x +
            reflect.y * uniform.cameravec.y +
            reflect.z * uniform.cameravec.z;
        specular = std::pow(std::clamp(specular, 0.0, 1.0), 32);


        ity = ambient + 0.7 * diffuse + 0.5 * specular; // 1超えないように仮の係数をかける
    }


    TGAColor tex_color = model->diffuse().get(tx, ty);
    uint8_t b = static_cast<uint8_t>(std::clamp(tex_color.bgra[0] * ity, 0.0, 255.0));
    uint8_t g = static_cast<uint8_t>(std::clamp(tex_color.bgra[1] * ity, 0.0, 255.0));
    uint8_t r = static_cast<uint8_t>(std::clamp(tex_color.bgra[2] * ity, 0.0, 255.0));
    TGAColor color = { b,g,r,255 };

    return color;

}

void triangle(
    const VertexOut v[3],
    const RenderUniform& uniform,
    const Model* model,
    std::vector<uint8_t>& framebuffer, int width, int height,
    std::vector<double>& zbuffer
) {
    int minX = std::min({ (int)v[0].screen.x, (int)v[1].screen.x, (int)v[2].screen.x });
    int maxX = std::max({ (int)v[0].screen.x, (int)v[1].screen.x, (int)v[2].screen.x });
    int minY = std::min({ (int)v[0].screen.y, (int)v[1].screen.y, (int)v[2].screen.y });
    int maxY = std::max({ (int)v[0].screen.y, (int)v[1].screen.y, (int)v[2].screen.y });

    if (minX < 0) minX = 0;
    if (minY < 0) minY = 0;
    if (maxX >= width) maxX = width - 1;
    if (maxY >= height) maxY = height - 1;

    vec3 T_flat = {1.0, 0.0, 0.0};
    vec3 e1 = v[1].view - v[0].view;
    vec3 e2 = v[2].view - v[0].view;

    double u1 = v[1].uv.x - v[0].uv.x;
    double u2 = v[2].uv.x - v[0].uv.x;
    double v1 = v[1].uv.y - v[0].uv.y;
    double v2 = v[2].uv.y - v[0].uv.y;

    double D = u1 * v2 - u2 * v1;
    if (std::abs(D) > 1e-6) T_flat = normalized((v2*e1 - v1*e2)/D);

    double invw0 = 1 / v[0].w;  
    double invw1 = 1 / v[1].w;  
    double invw2 = 1 / v[2].w;
    vec2 uv0_w = v[0].uv * invw0;
    vec2 uv1_w = v[1].uv * invw1;
    vec2 uv2_w = v[2].uv * invw2;

    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            // バウンディングボックスチェック
            vec2 p = { static_cast<double>(x), static_cast<double>(y) };
            vec3 bc = barycentric(v[0].screen, v[1].screen, v[2].screen, p);

            if (bc.x < 0 || bc.y < 0 || bc.z < 0) continue;

            // かリングチェック
            int idx = x + y * width;
            double pz = bc.x * v[0].ndc.z + bc.y * v[1].ndc.z + bc.z * v[2].ndc.z;
            if (zbuffer[idx] >= pz) continue;

            // 法線補間
            vec3 np = bc.x * v[0].normal + bc.y * v[1].normal + bc.z * v[2].normal;
            np = normalized(np);

            // テクスチャの透視投影補正
            double invw = bc.x * invw0 + bc.y * invw1 + bc.z * invw2;
            vec2 uw = bc.x * uv0_w + bc.y * uv1_w + bc.z * uv2_w;
            vec2 uv_p = uw / invw;
            

            TGAColor color = ShadingPixel(
                v, bc, T_flat, np, uv_p,
                model,
                uniform
            );

            int pixel_idx = idx * 4;
            framebuffer[pixel_idx + 0] = color.bgra[0];
            framebuffer[pixel_idx + 1] = color.bgra[1];
            framebuffer[pixel_idx + 2] = color.bgra[2];
            framebuffer[pixel_idx + 3] = color.bgra[3];
            zbuffer[idx] = pz;
        }
    }
}

mat<4, 4> lookat(vec3 eye, vec3 center, vec3 up) {
    vec3 z = normalized(eye - center);
    vec3 x = normalized(cross(up, z));
    vec3 y = normalized(cross(z, x));

    mat<4, 4> Minv = {}; // Matrix Inverse
    mat<4, 4> Tr = {}; // Translation

    for (int i = 0; i < 4; ++i)
    {
        Minv[i][i] = 1.0f;
        Tr[i][i] = 1.0f;
    }

    for (int i = 0; i < 3; i++)
    {
        Minv[0][i] = x[i];
        Minv[1][i] = y[i];
        Minv[2][i] = z[i];

        Tr[i][3] = -eye[i];
    }

    return Minv * Tr;
}

void RenderScene(
    const std::vector<std::unique_ptr<Model>>& models,
    const mat<4, 4>& ModelView,
    const mat<4, 4>& Projection,
    float zoom,
    const RenderUniform& uniform,
    std::vector<uint8_t>& framebuffer,
    std::vector<double>& zbuffer,
    int width, int height) 
{
    VertexOut v_out[3];
    for (const auto& model : models) {
        for (int i = 0; i < model->nfaces(); i++)
        {
            for (int j = 0; j < 3; j++)
            {
                vec4 v = model->vert(i, j);
                vec4 n_local = model->normal(i, j);
                v_out[j].uv = model->uv(i, j);
                n_local[3] = 0.0f;

                vec3 n = normalized((ModelView * n_local).xyz());
                v_out[j].normal = n;

                v_out[j].intensity = std::clamp(n * -1 * uniform.light_dir, 0.0, 1.0);

                vec4 view_v = ModelView * v;
                v_out[j].view = view_v.xyz();

                vec4 clip_coords = Projection * view_v;
                v_out[j].w = clip_coords.w;

                vec3 ndc = {
                    clip_coords.x / clip_coords.w,
                    clip_coords.y / clip_coords.w,
                    clip_coords.z / clip_coords.w
                };

                v_out[j].ndc = ndc;

                v_out[j].screen.x = (ndc.x * zoom + 1.f) * width / 2.f;
                v_out[j].screen.y = (ndc.y * zoom + 1.f) * height / 2.f;
            }

            vec3 edge1 = v_out[2].ndc - v_out[0].ndc;
            vec3 edge2 = v_out[1].ndc - v_out[0].ndc;

            if (cross(edge1, edge2).z < 0)
            {
                triangle(
                    v_out,
                    uniform,
                    model.get(),
                    framebuffer, width, height,
                    zbuffer
                );
            }
        }
    }
}