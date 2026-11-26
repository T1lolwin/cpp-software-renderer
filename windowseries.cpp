#include "windowseries.h"
#include <windowsx.h>


static InputState g_input;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_LBUTTONDOWN:
        g_input.is_dragging = true;
        g_input.last_x = GET_X_LPARAM(lParam);
        g_input.last_y = GET_Y_LPARAM(lParam);
        SetCapture(hwnd); // 画面外も追跡
        return 0;

    case WM_LBUTTONUP:
        g_input.is_dragging = false;
        ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE:
        if (g_input.is_dragging)
        {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            g_input.dx += x - g_input.last_x;
            g_input.dy += y - g_input.last_y;
            g_input.last_x = x;
            g_input.last_y = y;
        }
        return 0;

    case WM_MOUSEWHEEL:
    {
        g_input.wheel += GET_WHEEL_DELTA_WPARAM(wParam);
        return 0;
    }

    case WM_KEYDOWN:
        if (wParam == 'B') {
            g_input.b_pressed = true;
        }
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

WindowContext InitWindow(int width, int height, const wchar_t* title) {
    WindowContext win;
    win.width = width;
    win.height = height;

    // WNDCLASSを登録
    HINSTANCE hInstance = GetModuleHandle(nullptr);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"TinyRendererWindow";
    RegisterClassW(&wc);

    // windowを作製して表示
    win.hwnd = CreateWindowExW(
        0, wc.lpszClassName, title,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, width, height,
        nullptr, nullptr, hInstance, nullptr
    );

    win.bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    win.bmi.bmiHeader.biWidth = width;
    win.bmi.bmiHeader.biHeight = height;
    win.bmi.bmiHeader.biPlanes = 1;
    win.bmi.bmiHeader.biBitCount = 32;
    win.bmi.bmiHeader.biCompression = BI_RGB;

    win.hdc = GetDC(win.hwnd);
    return win;
}

InputState ProcessMessages() {
    MSG msg = {};
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT) g_input.quit = true;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    InputState result =  g_input;

    g_input.dx = 0;
    g_input.dy = 0;
    g_input.wheel = 0;
    g_input.b_pressed = false;

    return result;
}

void PresentFrame(const WindowContext& win, const std::vector<uint8_t>& framebuffer) {
    StretchDIBits(
        win.hdc,
        0, 0, win.width, win.height,
        0, 0, win.width, win.height,
        framebuffer.data(), &win.bmi, DIB_RGB_COLORS, SRCCOPY
    );
}

void CleanWindow(WindowContext& win) {
    GetDC(win.hwnd);
}

void SetWindowTitle(const WindowContext& win, const std::string& title) {
    SetWindowTextA(win.hwnd, title.c_str());
}