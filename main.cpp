#include "tgaimage.h"
#include "geometry.h"
#include "model.h"
#include <cstdlib>
#include <vector>
#include <iostream>
#include <filesystem>
#include <cstring>
#include <cstdint>
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>

enum class ShadingMode
{
    GOUROUD,
    PHONG
};

constexpr TGAColor white = { 255, 255, 255, 255 }; // attention, BGRA order
constexpr TGAColor green = { 0, 255,   0, 255 };
constexpr TGAColor red = { 0,   0, 255, 255 };
constexpr TGAColor blue = { 255, 128,  64, 255 };
constexpr TGAColor yellow = { 0, 200, 255, 255 };

float yaw = 0.3f;
float pitch = 0.3f;
float radius = 3.2f;
bool is_dragging = false;
int last_x = 0, last_y = 0;

vec3 barycentric(vec2 A, vec2 B, vec2 C, vec2 P) {
    float denom = (B.y - C.y) * (A.x - C.x) + (C.x - B.x) * (A.y - C.y);

    if (std::abs(denom) < 1e-2) return { -1.f , 1.f, 1.f };

    float alpha = ((B.y - C.y) * (P.x - C.x) + (C.x - B.x) * (P.y - C.y)) / denom;
    float beta = ((C.y - A.y) * (P.x - C.x) + (A.x - C.x) * (P.y - C.y)) / denom;
    float gamma = 1.0f - alpha - beta;

    return { alpha, beta, gamma };
}

/*
void line_naive(int x0, int y0, int x1, int y1, TGAImage &image, const TGAColor &color) {
    float m = (y1 - y0) / static_cast<float>(x1 - x0);
    float temp;
    if (abs(m) < 1)
    {
        image.set(x0, y0, color);
        for (int i = x0+1; i <= x1; ++i)
        {
            temp = (i * m) + (y0-m*x0);
            image.set(i, std::round(temp), color);
        }
    }
    else
    {
        m /= m * m;
        image.set(x0, y0, color);
        for (int i = y0+1; i <= y1; ++i)
        {
            temp = (i * m) + (x0-m*y0);
            image.set(std::round(temp), i, color);
        }
    }
}


void line_dda(int x0, int y0, int x1, int y1, TGAImage &image, const TGAColor &color) {
    float m = (y1 - y0) / static_cast<float>(x1 - x0);
    if (abs(m) < 1)
    {
        image.set(x0, y0, color);
        float y = y0;
        for (int i = x0 + 1; i <= x1; ++i)
        {
            y += m;
            image.set(i, std::round(y), color);
        }
    }
    else
    {
        m /= m * m;
        image.set(x0, y0, color);
        float x = x0;
        for (int i = y0 + 1; i <= y1; ++i)
        {
            x += m;
            image.set(std::round(x), i, color);
        }
    }
}

void line_error(int x0, int y0, int x1, int y1, TGAImage& image, const TGAColor& color) {
    float m = (y1 - y0) / static_cast<float>(x1 - x0);
    float error=0.0f;
    float derror = std::abs(m);

    if (std::abs(m) < 1)
    {
        int y = y0;
        for (int i = x0; i <= x1; ++i)
        {
            image.set(i, y, color);
            error += derror;
            if (error >= 0.5f)
            {
                ++y;
                error -= 1.0f;
            }
        }
    }
    else
    {
        derror /= derror * derror;
        int x = x0;
        for (int i = y0; i <= y1; ++i)
        {
            image.set(x, i, color);
            error += derror;
            if (error >= 0.5f)
            {
                ++x;
                error -= 1.0f;
            }
        }
    }
}


void line_bresenham(int x0, int y0, int x1, int y1, TGAImage& image, const TGAColor& color) {
    int dy = std::abs(y1 - y0);
    int dx = std::abs(x1 - x0);
    int error2 = 0;

    if (dy < dx)
    {
        int y = y0;
        int derror2 = 2 * dy;
        for (int i = x0; i <= x1; ++i)
        {
            image.set(i, y, color);
            error2 += derror2;
            if (error2 >= dx)
            {
                ++y;
                error2 -= 2*dx;
            }
        }
    }
    else
    {
        int x = x0;
        int derror2 = 2 * dx;
        for (int i = y0; i <= y1; ++i)
        {
            image.set(x, i, color);
            error2 += derror2;
            if (error2 >= dy)
            {
                ++x;
                error2 -= 2*dy;
            }
        }
    }
}
*/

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

void triangle(
    vec2 t0, vec2 t1, vec2 t2,
    vec3 w0, vec3 w1, vec3 w2,
    float ity0, float ity1, float ity2,
    vec3 n0, vec3 n1, vec3 n2, vec3 light_dir, vec3 cameravec,
    vec2 uv0, vec2 uv1, vec2 uv2, const Model* model,
    float clip_w0, float clip_w1, float clip_w2,
    vec3 view0, vec3 view1, vec3 view2,
    ShadingMode mode,
    std::vector<uint8_t>& framebuffer, int width, int height,
    std::vector<float>& zbuffer
) {
    int minX = std::min({ (int)t0.x, (int)t1.x, (int)t2.x });
    int maxX = std::max({ (int)t0.x, (int)t1.x, (int)t2.x });
    int minY = std::min({ (int)t0.y, (int)t1.y, (int)t2.y });
    int maxY = std::max({ (int)t0.y, (int)t1.y, (int)t2.y });

    if (minX < 0) minX = 0;
    if (minY < 0) minY = 0;
    if (maxX >= width) maxX = width - 1;
    if (maxY >= height) maxY = height - 1;

    float ambient = 0.1;
    float invw0 = 1 / clip_w0;  float invw1 = 1 / clip_w1;  float invw2 = 1 / clip_w2;

    for (int x = minX; x <= maxX; ++x)
    {
        for (int y = minY; y <= maxY; ++y)
        {
            vec2 p = { x, y };
            vec3 bc = barycentric(t0, t1, t2, p);

            if (bc.x < 0 || bc.y < 0 || bc.z < 0) continue;

            int idx = x + y * width;
            float pz = bc.x * w0.z + bc.y * w1.z + bc.z * w2.z;
            if (zbuffer[idx] >= pz) continue;

            vec3 np = bc.x * n0 + bc.y * n1 + bc.z * n2;
            np = normalized(np);

            vec2 uw = bc.x * uv0 * invw0 + bc.y * uv1 * invw1 + bc.z * uv2 * invw2;
            float invw = bc.x * invw0 + bc.y * invw1 + bc.z * invw2;
            vec2 uv_p = uw / invw;

            int tx = std::clamp(static_cast<int>(model->diffuse().width() * uv_p.x), 0, model->diffuse().width() - 1);
            int ty = std::clamp(static_cast<int>(model->diffuse().height() * uv_p.y), 0, model->diffuse().height() - 1);

            vec3 n_tangent = model->normal(uv_p).xyz();

            mat<3, 3> A = { view1 - view0, view2 - view0, np };
            mat<3, 3> AI = A.invert();
            vec3 u = { uv1.x - uv0.x, uv2.x - uv0.x, 0 };
            vec3 v = { uv1.y - uv0.y, uv2.y - uv0.y, 0 };

            vec3 T = normalized(AI * u);
            vec3 B = normalized(AI * v);

            vec3 n_final = normalized(n_tangent.x * T + n_tangent.y * B + n_tangent.z * np);


            float ity = 0;

            if (mode == ShadingMode::GOUROUD)
            {
                ity = bc.x * ity0 + bc.y * ity1 + bc.z * ity2;
            }
            else
            {
                float IdotN = (-1 * light_dir.x) * n_final.x + (-1 * light_dir.y) * n_final.y + (-1 * light_dir.z) * n_final.z;

                float diffuse = std::clamp(IdotN, 0.0f, 1.0f);;

                vec3 reflect = normalized(light_dir + 2 * (IdotN)*n_final);
                float specular = reflect.x * cameravec.x + reflect.y * cameravec.y + reflect.z * cameravec.z;
                specular = std::pow(std::clamp(specular, 0.0f, 1.0f), 32);


                ity = ambient + 0.7 * diffuse + 0.5 * specular; // 1超えないように仮の係数をかける
            }


            TGAColor tex_color = model->diffuse().get(tx, ty);
            uint8_t b = std::clamp(tex_color.bgra[0] * ity, 0.0f, 255.0f);
            uint8_t g = std::clamp(tex_color.bgra[1] * ity, 0.0f, 255.0f);
            uint8_t r = std::clamp(tex_color.bgra[2] * ity, 0.0f, 255.0f);


            int pixel_idx = idx * 4;
            framebuffer[pixel_idx + 0] = b;
            framebuffer[pixel_idx + 1] = g;
            framebuffer[pixel_idx + 2] = r;
            framebuffer[pixel_idx + 3] = 255;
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

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_DESTROY)
    {
        PostQuitMessage(0); // xボタンでループおわり
        return 0;
    }

    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_LBUTTONDOWN:
        is_dragging = true;
        last_x = GET_X_LPARAM(lParam);
        last_y = GET_Y_LPARAM(lParam);
        SetCapture(hwnd); // 画面外も追跡
        return 0;

    case WM_LBUTTONUP:
        is_dragging = false;
        ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE:
        if (is_dragging)
        {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            int dx = x - last_x;
            int dy = y - last_y;

            yaw -= dx * 0.005f;
            pitch += dy * 0.005f;
            pitch = std::clamp(pitch, -1.5f, 1.5f);

            last_x = x;
            last_y = y;
        }
        return 0;

    case WM_MOUSEWHEEL: 
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        radius -= (delta / 120.0f) * 0.3f;
        radius = std::clamp(radius, 1.2f, 10.0f);
        return 0;
    }
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    while (!fs::exists("obj") && fs::current_path().has_parent_path() && fs::current_path() != fs::current_path().root_path())
    {
        fs::current_path(fs::current_path().parent_path());
    }

    constexpr int width = 1000;
    constexpr int height = 1000;

    // WNDCLASSを登録
    HINSTANCE hInstance = GetModuleHandle(nullptr);
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = TEXT("TinyRendererWindow");
    RegisterClass(&wc);

    // windowを作製して表示
    HWND hwnd = CreateWindowEx(
        0, wc.lpszClassName, TEXT("test"),
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, width, height,
        nullptr, nullptr, hInstance, nullptr
    );

    // framebuffer用意
    std::vector<uint8_t> framebuffer(width * height * 4, 0);

    std::vector<float> zbuffer(width * height, -std::numeric_limits<float>::max());

    std::vector<std::string> model_path = {
        "obj/african_head/african_head.obj",
        "obj/african_head/african_head_eye_inner.obj"
    };
    if (argc >= 2) model_path = { argv[1] };

    std::vector<Model*> models;
    for (const std::string& path : model_path) {
        models.push_back(new Model(path.c_str()));
    }

    //TGAImage diffuse_map;
    //TGAImage normal_map;
    //diffuse_map.read_tga_file("obj/african_head/african_head_diffuse.tga");
    //normal_map.read_tga_file("obj/african_head/african_head_nm_tangent.tga");

    ShadingMode mode = ShadingMode::PHONG;


    vec3 light_dir = normalized(vec3{ 0.0f, 0.0f, -1.0f });

    vec3 center = { 0.0f, 0.0f, 0.0f }; // target's position
    vec3 up = { 0.0f, 1.0f, 0.0f };

    vec3 cameravec = { 0.0f, 0.0f, 1.0f };

    mat<4, 4> Projection = {};

    for (int i = 0; i < 4; ++i)
    {
        Projection[i][i] = 1.0f;
    }


    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC hdc = GetDC(hwnd);

    // mainループ
    MSG msg = {};
    bool running = true;
    int frame_count = 0;

    while (running) 
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        std::fill(framebuffer.begin(), framebuffer.end(), 0);
        std::fill(zbuffer.begin(), zbuffer.end(), -std::numeric_limits<float>::max());

        vec3 eye; // camera's position
        eye.x = center.x + radius * cos(pitch) * sin(yaw);
        eye.y = center.y + radius * sin(pitch);
        eye.z = center.z + radius * cos(pitch) * cos(yaw);

        mat<4, 4> ModelView = lookat(eye, center, up);

        float c = norm(eye - center); // c - z
        Projection[3][2] = -1.0f / c; // Perspective Projection : 透視図法

        for (const Model* model : models) {


            for (int i = 0; i < model->nfaces(); i++)
            {

                vec2 screen_coords[3]; // coordinate : 座標
                vec3 view_coords[3];
                vec2 uvs[3];
                vec3 ndc_coords[3];
                float intensity[3]; //gouroud
                float w_coords[3];
                vec3 normals[3]; // phong

                for (int j = 0; j < 3; j++)
                {
                    vec4 v = model->vert(i, j);
                    vec4 n_local = model->normal(i, j);
                    uvs[j] = model->uv(i, j);
                    n_local[3] = 0.0f;

                    vec3 n = normalized((ModelView * n_local).xyz());

                    normals[j] = n;
                    intensity[j] = std::clamp(n * -1 * light_dir, 0.0, 1.0);

                    vec4 view_v = ModelView * v;
                    view_coords[j] = view_v.xyz();

                    vec4 clip_coords = Projection * view_v;
                    w_coords[j] = clip_coords.w;

                    vec3 ndc = {
                        clip_coords.x / clip_coords.w,
                        clip_coords.y / clip_coords.w,
                        clip_coords.z / clip_coords.w
                    };

                    ndc_coords[j] = ndc;

                    screen_coords[j].x = (ndc.x + 1.f) * width / 2.f;
                    screen_coords[j].y = (ndc.y + 1.f) * height / 2.f;
                }

                vec3 edge1 = ndc_coords[2] - ndc_coords[0];
                vec3 edge2 = ndc_coords[1] - ndc_coords[0];

                if (cross(edge1, edge2).z < 0)
                {
                    triangle(
                        screen_coords[0], screen_coords[1], screen_coords[2],
                        ndc_coords[0], ndc_coords[1], ndc_coords[2],
                        intensity[0], intensity[1], intensity[2],
                        normals[0], normals[1], normals[2], light_dir, cameravec,
                        uvs[0], uvs[1], uvs[2], model,
                        w_coords[0], w_coords[1], w_coords[2],
                        view_coords[0], view_coords[1], view_coords[2],
                        mode,
                        framebuffer, width, height, zbuffer
                    );
                }
            }


        }

        StretchDIBits(
            hdc,
            0, 0, width, height,
            0, 0, width, height,
            framebuffer.data(), &bmi, DIB_RGB_COLORS, SRCCOPY
        );

    }

    for (Model* model : models)
    {
        delete model;
    }
    ReleaseDC(hwnd, hdc);

    return 0;
}