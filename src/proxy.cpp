// xinput1_4.dll stand-in placed beside darner.exe: passes every XInput call to Windows' own DLL and
// loads ScriptHookVI.dll from its own folder. darner imports xinput1_4.dll, so this is loaded at start
// without changing any existing file (winmm.dll, used by the Turkish patch, is left alone).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static HMODULE g_real;
static FARPROC g_fn[8];
static const char* const g_names[8] = { "XInputGetState", "XInputSetState", "XInputGetCapabilities", "XInputEnable",
    "XInputGetBatteryInformation", "XInputGetKeystroke", "XInputGetAudioDeviceIds", (const char*)100 /* XInputGetStateEx */ };

static FARPROC Real(int i)
{
    if (!g_real) {
        wchar_t p[MAX_PATH]; GetSystemDirectoryW(p, MAX_PATH); lstrcatW(p, L"\\xinput1_4.dll");
        g_real = LoadLibraryW(p);
    }
    if (!g_fn[i] && g_real) g_fn[i] = GetProcAddress(g_real, g_names[i]);
    return g_fn[i];
}
#define NOT_CONNECTED 1167L   // ERROR_DEVICE_NOT_CONNECTED

extern "C" {
DWORD WINAPI XInputGetState(DWORD i, void* s) { auto f = (DWORD(WINAPI*)(DWORD, void*))Real(0); return f ? f(i, s) : NOT_CONNECTED; }
DWORD WINAPI XInputSetState(DWORD i, void* v) { auto f = (DWORD(WINAPI*)(DWORD, void*))Real(1); return f ? f(i, v) : NOT_CONNECTED; }
DWORD WINAPI XInputGetCapabilities(DWORD i, DWORD fl, void* c) { auto f = (DWORD(WINAPI*)(DWORD, DWORD, void*))Real(2); return f ? f(i, fl, c) : NOT_CONNECTED; }
void  WINAPI XInputEnable(BOOL e) { auto f = (void(WINAPI*)(BOOL))Real(3); if (f) f(e); }
DWORD WINAPI XInputGetBatteryInformation(DWORD i, BYTE t, void* b) { auto f = (DWORD(WINAPI*)(DWORD, BYTE, void*))Real(4); return f ? f(i, t, b) : NOT_CONNECTED; }
DWORD WINAPI XInputGetKeystroke(DWORD i, DWORD r, void* k) { auto f = (DWORD(WINAPI*)(DWORD, DWORD, void*))Real(5); return f ? f(i, r, k) : NOT_CONNECTED; }
DWORD WINAPI XInputGetAudioDeviceIds(DWORD i, void* a, void* b, void* c, void* d) { auto f = (DWORD(WINAPI*)(DWORD, void*, void*, void*, void*))Real(6); return f ? f(i, a, b, c, d) : NOT_CONNECTED; }
DWORD WINAPI XInputGetStateEx(DWORD i, void* s) { auto f = (DWORD(WINAPI*)(DWORD, void*))Real(7); return f ? f(i, s) : NOT_CONNECTED; }
}

static DWORD WINAPI LoadHook(void* self)
{
    wchar_t p[MAX_PATH]; GetModuleFileNameW((HMODULE)self, p, MAX_PATH);
    wchar_t* slash = p; for (wchar_t* c = p; *c; ++c) if (*c == L'\\') slash = c;
    lstrcpyW(slash + 1, L"ScriptHookVI.dll");
    LoadLibraryW(p);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        CreateThread(nullptr, 0, LoadHook, inst, 0, nullptr);   // runs once the loader lock is released
    }
    return TRUE;
}
