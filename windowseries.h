#pragma once
#define NOMINMAX
#include <windows.h>
#include <vector>
#include <cstdint>
#include <string>

struct InputState {
    bool quit = false;// 終了通知（WM_QUIT）

    int dx=0;
    int dy=0;
    int wheel=0;
    bool b_pressed=false;
    
    // 更新し続けるから変えない
    bool is_dragging = false;
    int last_x = 0, last_y = 0;
};

struct WindowContext {
    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    BITMAPINFO bmi = {};
    int width = 0;
    int height = 0;
};

WindowContext InitWindow(int width, int height, const wchar_t* title);
InputState ProcessMessages();
void PresentFrame(const WindowContext& win, const std::vector<uint8_t>& framebuffer);
void CleanWindow(WindowContext& win);
void SetWindowTitle(const WindowContext& win, const std::string& title);