// Shows NativeTrainerVI's menu without the game and saves pictures of its pages (used for the README).
// It opens a full-screen stand-in "game" window, loads stub.cpp's ScriptHookVI.dll and the trainer, presses
// the menu keys and copies the screen. Usage: build.bat, then preview.exe (language: set PREVIEW_LANG=tr).
// The window is in front for about 30 seconds; do not type meanwhile.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
static LRESULT CALLBACK WP(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_ERASEBKGND) { RECT r; GetClientRect(h, &r); TRIVERTEX v[2] = { { 0, 0, 0x3000, 0x6000, 0x9000, 0 }, { r.right, r.bottom, 0xE000, 0x8000, 0x5000, 0 } }; GRADIENT_RECT g = { 0, 1 }; GradientFill((HDC)w, v, 2, &g, 1, GRADIENT_FILL_RECT_V); return 1; }
    return DefWindowProcW(h, m, w, l);
}
static void Pump(int ms) { DWORD e = GetTickCount() + ms; while (GetTickCount() < e) { MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(5); } }
static void Tap(int vk) { keybd_event((BYTE)vk, 0, 0, 0); Pump(60); keybd_event((BYTE)vk, 0, KEYEVENTF_KEYUP, 0); Pump(120); }
static void Shot(HWND h, const char* file)
{
    RECT r; GetClientRect(h, &r); POINT p = { 0, 0 }; ClientToScreen(h, &p);
    int w = 620, ht = r.bottom; HDC s = GetDC(0), m = CreateCompatibleDC(s);
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = ht; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 24;
    void* px; HBITMAP b = CreateDIBSection(m, &bi, 0, &px, 0, 0); SelectObject(m, b);
    BitBlt(m, 0, 0, w, ht, s, p.x, p.y, SRCCOPY | CAPTUREBLT);
    int row = (w * 3 + 3) & ~3; BITMAPFILEHEADER fh = { 0x4D42, (DWORD)(54 + row * ht), 0, 0, 54 };
    FILE* f = fopen(file, "wb"); if (f) { fwrite(&fh, 1, 14, f); fwrite(&bi.bmiHeader, 1, 40, f); fwrite(px, 1, row * ht, f); fclose(f); }
}
int main()
{
    WNDCLASSW wc = {}; wc.lpfnWndProc = WP; wc.hInstance = GetModuleHandle(0); wc.lpszClassName = L"prev"; RegisterClassW(&wc);
    HWND h = CreateWindowExW(WS_EX_TOPMOST, L"prev", L"preview", WS_POPUP | WS_VISIBLE, 0, 0, 1600, 1080, 0, 0, wc.hInstance, 0);
    if (!LoadLibraryA("ScriptHookVI.dll") || !LoadLibraryA("NativeTrainerVI.asi")) { printf("put the stub ScriptHookVI.dll and NativeTrainerVI.asi beside preview.exe\n"); return 1; }
    keybd_event(VK_MENU, 0, 0, 0); SetForegroundWindow(h); keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);
    Pump(13000); Shot(h, "base.bmp");                          // the start-up message is gone by now
    Tap(VK_F4); Pump(300); Shot(h, "menu-main.bmp");
    // page (position in the main menu), then keys on that page: d down, e enter, r right
    static const struct { int page; const char* keys; const char* file; } shots[] = {
        { 0, "ddedede", "menu-player.bmp" }, { 1, "edrrr", "menu-movement.bmp" }, { 6, "ed", "menu-weapons.bmp" },
        { 10, "ddd", "menu-vehicles.bmp" }, { 4, "dd", "menu-places.bmp" } };
    for (auto& sh : shots) {
        for (int i = 0; i < sh.page; ++i) Tap(VK_DOWN);
        Tap(VK_RETURN);
        for (const char* k = sh.keys; *k; ++k) Tap(*k == 'd' ? VK_DOWN : *k == 'e' ? VK_RETURN : VK_RIGHT);
        Pump(4500); Shot(h, sh.file);                           // let the "on / off" messages pass
        Tap(VK_SUBTRACT); for (int i = 0; i < sh.page; ++i) Tap(VK_UP);
    }
    Tap(VK_F4);
    return 0;
}
