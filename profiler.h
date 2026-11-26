#pragma once
#include <vector>
#include "windowseries.h"

enum class BenchMode {
    Idle,
    WarmUp,
    Static,
    Orbit
};

struct frametime {
    double clear, render, present;
};

struct Profiler {
    std::vector<frametime> s, o;
    int counter = 0;

    void start();
    
    BenchMode bmode = BenchMode::Idle;
};

struct Camerainfo {
    float yaw = 0.3f; // 横の角度
    float pitch = 0.3f; // 縦の角度
    float radius = 3.2f; // 半径
    float zoom = 1.0f;
};

void RenderProfile(Profiler& profile, WindowContext& win, Camerainfo& camera,double clear, double render, double present);
void output(const Profiler& profile);