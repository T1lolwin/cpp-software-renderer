#include "profiler.h"
#include <algorithm>
#include <iostream>
#include <string>

void RenderProfile(Profiler& profile, WindowContext& win, Camerainfo& camera, double clear, double render, double present) {
    switch (profile.bmode)
    {
    case BenchMode::Idle:
    {
        std::string time = std::to_string(clear + render + present);
        SetWindowTitle(win, time.c_str());
        break;
    }

    case BenchMode::WarmUp:
        SetWindowTitle(win, ("Benchmark: WarmUp (" + std::to_string(profile.counter) + "/15)").c_str());
        ++profile.counter;
        if (profile.counter == 15)
        {
            profile.counter = 0;
            profile.bmode = BenchMode::Static;
        }
        break;

    case BenchMode::Static:
        SetWindowTitle(win, ("Benchmark: Static (" + std::to_string(profile.counter) + "/200)").c_str());
        if (profile.counter < 200)
        {
            profile.s.push_back({ clear, render, present });
            profile.counter += 1;
        }
        else
        {
            profile.counter = 0;
            profile.bmode = BenchMode::Orbit;
        }

        break;

    case BenchMode::Orbit:
        SetWindowTitle(win, ("Benchmark: Orbit (" + std::to_string(profile.counter) + "/200)").c_str());
        if (profile.counter < 200)
        {
            camera.yaw += 2.0f * 3.14159265f / 200.0f;
            profile.o.push_back({ clear, render, present });
            profile.counter += 1;
        }
        else
        {
            profile.counter = 0;
            profile.bmode = BenchMode::Idle;
        }

        break;
    }
}

void output(const Profiler& profile) {
    if (profile.s.empty() || profile.o.empty()) return;
    std::vector<frametime> sorted_s = profile.s;
    std::vector<frametime> sorted_o = profile.o;

    double avets_c = 0.0, avets_r = 0.0, avets_p = 0.0;
    for (const auto& ft : profile.s) {
        avets_c += ft.clear;
        avets_r += ft.render;
        avets_p += ft.present;
    }
    avets_c /= 200.0;
    avets_r /= 200.0;
    avets_p /= 200.0;

    double totalts = avets_c + avets_r + avets_p;


    double aveto_c = 0.0, aveto_r = 0.0, aveto_p = 0.0;
    for (const auto& ft : profile.o) {
        aveto_c += ft.clear;
        aveto_r += ft.render;
        aveto_p += ft.present;
    }

    aveto_c /= 200.0;
    aveto_r /= 200.0;
    aveto_p /= 200.0;

    double totalto = aveto_c + aveto_r + aveto_p;

    std::sort(sorted_s.begin(), sorted_s.end(), [](const frametime& a, const frametime& b) {
        return a.render < b.render; // 合計時間で並べたい場合は (a.clear + a.render + a.present) < ...
        });
    std::sort(sorted_o.begin(), sorted_o.end(), [](const frametime& a, const frametime& b) {
        return a.render < b.render;
        });

    frametime w1s = sorted_s[static_cast<size_t>(sorted_s.size() * 0.99)];
    frametime w1o = sorted_o[static_cast<size_t>(sorted_o.size() * 0.99)];

    std::string title_s =
        "[Static] Clear :"
        + std::to_string(avets_c)
        + "ms | Render "
        + std::to_string(avets_r)
        + "ms | Present "
        + std::to_string(avets_p)
        + "ms | Total "
        + std::to_string(totalts)
        + "ms / ("
        + std::to_string(1000.0 / totalts)
        + ")";

    std::string title_o =
        "[Orbit] Clear :"
        + std::to_string(aveto_c)
        + "ms | Render "
        + std::to_string(aveto_r)
        + "ms | Present "
        + std::to_string(aveto_p)
        + "ms | Total "
        + std::to_string(totalto)
        + "ms / ("
        + std::to_string(1000.0 / totalto)
        + ")";

    std::string worst_s = "[Static] Clear :"
        + std::to_string(w1s.clear)
        + "ms | Render "
        + std::to_string(w1s.render)
        + "ms | Present "
        + std::to_string(w1s.present)
        + "ms";

    std::string worst_o = "[Orbit] Clear :"
        + std::to_string(w1o.clear)
        + "ms | Render "
        + std::to_string(w1o.render)
        + "ms | Present "
        + std::to_string(w1o.present)
        + "ms";


    std::cout << "====Result====" << "\n";
    std::cout << title_s << "\n";
    std::cout << worst_s << "\n";
    std::cout << title_o << "\n";
    std::cout << worst_o << "\n";

}

void Profiler::start() {
    counter = 0;
        s.clear();
        o.clear();
        bmode = BenchMode::WarmUp;
}