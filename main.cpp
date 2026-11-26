#include "tgaimage.h"
#include "geometry.h"
#include "model.h"
#include "windowseries.h"
#include "profiler.h"
#include "renderer.h"
#include <cstdlib>
#include <vector>
#include <iostream>
#include <filesystem>
#include <cstring>
#include <string>
#include <chrono>


constexpr TGAColor white = { 255, 255, 255, 255 }; // attention, BGRA order
constexpr TGAColor green = { 0, 255,   0, 255 };
constexpr TGAColor red = { 0,   0, 255, 255 };
constexpr TGAColor blue = { 255, 128,  64, 255 };
constexpr TGAColor yellow = { 0, 200, 255, 255 };


int main(int argc, char** argv) {

    Profiler profile;
    Camerainfo camera;

    profile.bmode = BenchMode::Idle;
    namespace fs = std::filesystem;
    while (!fs::exists("obj") && fs::current_path().has_parent_path() && fs::current_path() != fs::current_path().root_path())
    {
        fs::current_path(fs::current_path().parent_path());
    }


    constexpr int width = 1000;
    constexpr int height = 1000;
    WindowContext win = InitWindow(width, height, L"TinyRenderer");;


    VertexOut v_out[3];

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


    RenderUniform uniform;
    uniform.light_dir = normalized(vec3{ 0.0f, 0.0f, -1.0f });
    uniform.cameravec = { 0.0f, 0.0f, 1.0f };
    uniform.mode = ShadingMode::PHONG;


    vec3 center = { 0.0f, 0.0f, 0.0f }; // target's position
    vec3 up = { 0.0f, 1.0f, 0.0f };


    mat<4, 4> Projection = {};

    for (int i = 0; i < 4; ++i)
    {
        Projection[i][i] = 1.0f;
    }

    float c = 5.0f; // c - z カメラの焦点距離みたいな
    Projection[3][2] = -1.0f / c; // Perspective Projection : 透視図法

    // mainループ 
    //int frame_count = 0;

    while (true)
    {
        InputState input = ProcessMessages();
        if (input.quit) break;

        camera.yaw -= input.dx * 0.005f;
        camera.pitch += input.dy * 0.005f;
        camera.pitch = std::clamp(camera.pitch, -1.5f, 1.5f);

        if (input.wheel != 0) {
            camera.zoom *= (input.wheel > 0) ? 1.05f : 0.95f;
            camera.zoom = std::clamp(camera.zoom, 0.5f, 4.0f);
        }

        if (input.b_pressed) {
            profile.start();
        }

        auto start=std::chrono::high_resolution_clock::now();
        std::fill(framebuffer.begin(), framebuffer.end(), 0);
        std::fill(zbuffer.begin(), zbuffer.end(), -std::numeric_limits<float>::max());
        auto t1 = std::chrono::high_resolution_clock::now();

  
        vec3 eye; // camera's position
        if (profile.bmode == BenchMode::Static || profile.bmode == BenchMode::WarmUp)
        {
            camera.yaw = 0.3f;
            camera.pitch = 0.3f;
            camera.radius = 3.2f;
            camera.zoom = 1.0f;
        }
        
        eye.x = center.x + camera.radius * cos(camera.pitch) * sin(camera.yaw);
        eye.y = center.y + camera.radius * sin(camera.pitch);
        eye.z = center.z + camera.radius * cos(camera.pitch) * cos(camera.yaw);
       

        mat<4, 4> ModelView = lookat(eye, center, up);

        for (const Model* model : models) {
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

                    v_out[j].screen.x = (ndc.x * camera.zoom + 1.f) * width / 2.f;
                    v_out[j].screen.y = (ndc.y * camera.zoom + 1.f) * height / 2.f;
                }

                vec3 edge1 = v_out[2].ndc - v_out[0].ndc;
                vec3 edge2 = v_out[1].ndc - v_out[0].ndc;

                if (cross(edge1, edge2).z < 0)
                {
                    triangle(
                        v_out,
                        uniform,
                        model,
                        framebuffer, width, height, 
                        zbuffer
                    );
                }
            }
        }
        auto t2 = std::chrono::high_resolution_clock::now();
        PresentFrame(win, framebuffer);

        auto end = std::chrono::high_resolution_clock::now();
        double clear = std::chrono::duration<double, std::milli>(t1 - start).count();
        double render = std::chrono::duration<double, std::milli>(t2 - t1).count();
        double present = std::chrono::duration<double, std::milli>(end - t2).count();
        double total_t = std::chrono::duration<double, std::milli>(end - start).count();

        RenderProfile(profile, win, camera, clear, render, present);
        //SetWindowTextA(win.hwnd, title.c_str());
    }
    output(profile);
    for (Model* model : models)
    {
        delete model;
    }
    CleanWindow(win);
    return 0;
}