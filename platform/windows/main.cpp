#define UNICODE
#define _UNICODE
#include <windows.h>
#include <string>
#include "game_world.hpp"

static solaria::GameWorld world;
static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps{}; HDC dc = BeginPaint(hwnd, &ps);
        RECT r{}; GetClientRect(hwnd, &r);
        HBRUSH sky = CreateSolidBrush(RGB(128, 194, 226));
        FillRect(dc, &r, sky); DeleteObject(sky);
        RECT ground{0, r.bottom/2, r.right, r.bottom};
        HBRUSH grass = CreateSolidBrush(RGB(83, 157, 91));
        FillRect(dc, &ground, grass); DeleteObject(grass);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255,255,255));
        const std::wstring title = L"S O L A R I A";
        TextOutW(dc, 32, 28, title.c_str(), (int)title.size());
        const std::wstring hint = L"WASD / Arrows: move    Crystals: " + std::to_wstring(world.collectedCount());
        TextOutW(dc, 32, 58, hint.c_str(), (int)hint.size());
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
        if (wp == 'W' || wp == VK_UP) world.movePlayer(1,0,0.08f);
        if (wp == 'S' || wp == VK_DOWN) world.movePlayer(-1,0,0.08f);
        if (wp == 'A' || wp == VK_LEFT) world.movePlayer(0,-1,0.08f);
        if (wp == 'D' || wp == VK_RIGHT) world.movePlayer(0,1,0.08f);
        InvalidateRect(hwnd, nullptr, TRUE); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    const wchar_t CLASS_NAME[] = L"SOLARIA_ENGINELESS_WINDOW";
    WNDCLASSW wc{}; wc.lpfnWndProc = WindowProc; wc.hInstance = instance;
    wc.lpszClassName = CLASS_NAME; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"SOLARIA ENGINELESS - Prototype",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1100, 700,
        nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
