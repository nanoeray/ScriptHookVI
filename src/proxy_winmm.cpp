// winmm.dll stand-in for hosts that load mods through a winmm.dll placed beside their own exe (larp does:
// it reports it in logs\play.log as "mods  winmm.dll: ..."). Every winmm export is passed to Windows' own
// DLL (see proxy_winmm.asm) and ScriptHookVI.dll is loaded from the game's folder.
//
// Where ScriptHookVI.dll is looked for, in order:
//   1. the folder of the game exe named on the host's command line ("... run <folder>\game_xxx.exe ...");
//   2. the folder of this DLL (when the host exe lives in the game folder).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include "proxy_winmm_names.h"

enum { kExports = sizeof g_winmmExports / sizeof g_winmmExports[0] };

extern "C" {
// An export Windows' winmm.dll does not have (a much older Windows than the list was made on).
static UINT64 Missing() { return 0; }
FARPROC g_winmmReal[kExports];
}

static bool FileExists(const wchar_t* p)
{
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static void CutToFolder(wchar_t* path)
{
    wchar_t* slash = nullptr;
    for (wchar_t* c = path; *c; ++c) if (*c == L'\\' || *c == L'/') slash = c;
    if (slash) slash[1] = 0; else path[0] = 0;
}

static DWORD WINAPI LoadHook(void* self)
{
    wchar_t hook[MAX_PATH * 2] = L"";
    int argc = 0;
    if (wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc)) {
        for (int i = 1; i < argc && !hook[0]; ++i) {
            int n = lstrlenW(argv[i]);
            if (n < 5 || n >= MAX_PATH || lstrcmpiW(argv[i] + n - 4, L".exe") || !FileExists(argv[i])) continue;
            wchar_t p[MAX_PATH * 2]; lstrcpyW(p, argv[i]); CutToFolder(p); lstrcatW(p, L"ScriptHookVI.dll");
            if (FileExists(p)) lstrcpyW(hook, p);
        }
        LocalFree(argv);
    }
    if (!hook[0]) {
        wchar_t p[MAX_PATH * 2]; GetModuleFileNameW((HMODULE)self, p, MAX_PATH); CutToFolder(p); lstrcatW(p, L"ScriptHookVI.dll");
        if (FileExists(p)) lstrcpyW(hook, p);
    }
    // The hook's own folder first for its dependencies; none today, but a relative load would otherwise
    // search the host's folder.
    if (hook[0]) LoadLibraryExW(hook, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        // The table must be complete before the host makes its first winmm call, so this cannot wait for
        // a thread. Loading a system DLL by full path is safe under the loader lock.
        wchar_t p[MAX_PATH]; GetSystemDirectoryW(p, MAX_PATH); lstrcatW(p, L"\\winmm.dll");
        HMODULE real = LoadLibraryExW(p, nullptr, 0);
        for (int i = 0; i < kExports; ++i) {
            FARPROC f = nullptr;
            if (real) f = GetProcAddress(real, g_winmmExports[i].name ? g_winmmExports[i].name : (const char*)(UINT_PTR)g_winmmExports[i].ordinal);
            g_winmmReal[i] = f ? f : (FARPROC)Missing;
        }
        CreateThread(nullptr, 0, LoadHook, inst, 0, nullptr);   // runs once the loader lock is released
    }
    return TRUE;
}
