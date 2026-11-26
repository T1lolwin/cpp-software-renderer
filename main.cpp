#include "geometry.h"
#include "model.h"
#include "windowseries.h"
#include "profiler.h"
#include "renderer.h"
#include <vector>
#include <filesystem>>
#include <string>
#include <chrono>
#include <memory>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <cmath>


int main(int argc, char** argv) {

    namespace fs = std::filesystem;
    while (!fs::exists("obj") && fs::current_path().has_parent_path() && fs::current_path() != fs::current_path().root_path())
    {
        fs::current_path(fs::current_path().parent_path());
    }


    constexpr int width = 1000;
    constexpr int height = 1000;
    WindowContext win = InitWindow(width, height, L"TinyRenderer");

    // framebuffer用意
    std::vector<uint8_t> framebuffer(width * height * 4, 0);
    std::vector<float> zbuffer(width * height, -std::numeric_limits<float>::max());

    // モデルぱす
    std::vector<std::string> model_path = {
        "obj/african_head/african_head.obj",
        "obj/african_head/african_head_eye_inner.obj"
    };
    if (argc >= 2) model_path = { argv[1] };

    // ユニークポインタでモデルを管理
    std::vector < std::unique_ptr < Model >> models;
    for (const std::string& path : model_path) {
        models.push_back(std::make_unique<Model>(path));
    }

    // 光は固定
    RenderUniform uniform;
    uniform.light_dir = normalized(vec3{ 0.0f, 0.0f, -1.0f });
    uniform.cameravec = { 0.0f, 0.0f, 1.0f };
    uniform.mode = ShadingMode::PHONG;


    vec3 center = { 0.0f, 0.0f, 0.0f }; // target's position
    vec3 up = { 0.0f, 1.0f, 0.0f }; // カメラの傾き

    // 透視投影行列
    mat<4, 4> Projection = {};

    for (int i = 0; i < 4; ++i)
    {
        Projection[i][i] = 1.0f;
    }

    float c = 5.0f; // c - z カメラの焦点距離みたいな
    Projection[3][2] = -1.0f / c; // Perspective Projection : 透視図法


    Profiler profile;
    Camerainfo camera;


    // mainループ
    while (true)
    {
        InputState input = ProcessMessages(); // g_input受け取り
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

        // 固定したいモード
        if (profile.bmode == BenchMode::Static || profile.bmode == BenchMode::WarmUp)
        {
            camera.yaw = 0.3f;
            camera.pitch = 0.3f;
            camera.radius = 3.2f;
            camera.zoom = 1.0f;
        }
        
        // カメラの位置＆ビュー行列（斉次行列計算）
        vec3 eye; // camera's position
        eye.x = center.x + camera.radius * cos(camera.pitch) * sin(camera.yaw);
        eye.y = center.y + camera.radius * sin(camera.pitch);
        eye.z = center.z + camera.radius * cos(camera.pitch) * cos(camera.yaw);
        mat<4, 4> ModelView = lookat(eye, center, up);

        // Clear バッファのリセット
        auto start=std::chrono::high_resolution_clock::now();
        
        std::fill(framebuffer.begin(), framebuffer.end(), 0);
        std::fill(zbuffer.begin(), zbuffer.end(), -std::numeric_limits<float>::max());
        
        auto t1 = std::chrono::high_resolution_clock::now();
        // Render　レンダリング
        RenderScene(models, ModelView, Projection, camera.zoom, uniform, framebuffer, zbuffer, width, height);
        
        auto t2 = std::chrono::high_resolution_clock::now();
        //　Present　画面転送
        PresentFrame(win, framebuffer);
        
        auto end = std::chrono::high_resolution_clock::now();

        // 時間の合計
        double clear = std::chrono::duration<double, std::milli>(t1 - start).count();
        double render = std::chrono::duration<double, std::milli>(t2 - t1).count();
        double present = std::chrono::duration<double, std::milli>(end - t2).count();
 
        // 静止と回転で計測
        RenderProfile(profile, win, camera, clear, render, present);
    }
    // プロファイル結果を出す
    output(profile);
    CleanWindow(win);
    return 0;
}