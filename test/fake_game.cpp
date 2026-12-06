// Stand-in for the game: a large executable block full of handlers built exactly like the title's,
// called from a "script thread" in a frame loop. Loads out\ScriptHookVI.dll and checks that the survey,
// return capture, tick hook, fibers and nativeCall all work and never disturb a result.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

struct Ctx { uint64_t* args; uint64_t* ret; int32_t argc; int32_t pad; uint64_t more[28]; };
typedef void (*Handler)(Ctx*);
static const int COUNT = 2000;
static uint8_t* g_code;
static uint64_t HashOf(int i) { return 0x9E3779B97F4A7C15ull * (uint64_t)(i + 1) | 0x8000000000000000ull; }
static Handler At(int i) { return (Handler)(g_code + 0x1000 + (size_t)i * 64); }

static void Build()
{
    g_code = (uint8_t*)VirtualAlloc(0, 0x2100000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    memset(g_code, 0xCC, 0x2100000);
    for (int i = 0; i < COUNT; ++i) {
        uint8_t* p = (uint8_t*)At(i); uint64_t h = HashOf(i); int32_t add = i;
        const uint8_t pro[] = { 0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x1A };
        memcpy(p, pro, 15);
        uint8_t body[] = { 0x48, 0x8B, 0x06, 0x48, 0x8B, 0x00, 0x48, 0x05, 0, 0, 0, 0, 0x48, 0x8B, 0x4E, 0x08, 0x48, 0x89, 0x01, 0x48, 0x83, 0xC4, 0x28, 0x5F, 0x5E, 0xC3 };
        memcpy(body + 8, &add, 4); memcpy(p + 15, body, 26);
        uint8_t stub[] = { 0x48, 0x8B, 0x06, 0x48, 0xB9, 0, 0, 0, 0, 0, 0, 0, 0, 0x48, 0x89, 0x08, 0xEB, 0xD4 };
        memcpy(stub + 5, &h, 8); memcpy(p + 41, stub, 18);
    }
    DWORD old; VirtualProtect(g_code, 0x2100000, PAGE_EXECUTE_READ, &old);
}

static volatile LONG g_stop, g_frames, g_errors, g_scriptLoops;
static DWORD WINAPI ScriptThread(void*)
{
    uint64_t args[8], ret[8];
    while (!g_stop) {
        for (int i = 0; i < 300; ++i) {
            Ctx c = {}; c.args = args; c.ret = ret; c.argc = 1; args[0] = 1000 + g_frames; ret[0] = 0;
            At(i)(&c);
            if (ret[0] != args[0] + i) InterlockedIncrement(&g_errors);
        }
        InterlockedIncrement(&g_frames);
        Sleep(10);
    }
    return 0;
}

struct ShviStatus { int size; int ready; int natives; int nativesSeen; int ticks; unsigned scriptThread; UINT64 tickNative; UINT64 gameBase; };
static void (*nativeInit)(UINT64); static void (*nativePush64)(UINT64); static PUINT64 (*nativeCall)(); static void (*scriptWait)(DWORD);

static void ModScript()
{
    for (;;) {
        nativeInit(HashOf(1500)); nativePush64(42);
        if (*nativeCall() != 42 + 1500) InterlockedIncrement(&g_errors);
        nativeInit(HashOf(7)); nativePush64(5);                  // one the "game" calls too
        if (*nativeCall() != 5 + 7) InterlockedIncrement(&g_errors);
        InterlockedIncrement(&g_scriptLoops);
        scriptWait(0);
    }
}

int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);                       // output must survive TerminateProcess
    Build();
    CreateThread(0, 0, ScriptThread, 0, 0, 0);
    HMODULE h = LoadLibraryA(argc > 1 ? argv[1] : "ScriptHookVI.dll");
    if (!h) { printf("cannot load ScriptHookVI.dll (%lu)\n", GetLastError()); return 2; }
    nativeInit = (void (*)(UINT64))GetProcAddress(h, "nativeInit"); nativePush64 = (void (*)(UINT64))GetProcAddress(h, "nativePush64");
    nativeCall = (PUINT64 (*)())GetProcAddress(h, "nativeCall"); scriptWait = (void (*)(DWORD))GetProcAddress(h, "scriptWait");
    auto scriptRegister = (void (*)(HMODULE, void (*)()))GetProcAddress(h, "scriptRegister");
    auto shviGetStatus = (void (*)(ShviStatus*))GetProcAddress(h, "shviGetStatus");
    scriptRegister(GetModuleHandleA(0), ModScript);
    int secs = argc > 2 ? atoi(argv[2]) : 30;
    for (int s = 0; s < secs; ++s) {
        Sleep(1000);
        ShviStatus st = { sizeof st }; shviGetStatus(&st);
        if (s % 5 == 4 || s == secs - 1)
            printf("t=%2d ready=%d natives=%d seen=%d ticks=%d tickNative=%016llX frames=%ld scriptLoops=%ld errors=%ld\n",
                s + 1, st.ready, st.natives, st.nativesSeen, st.ticks, st.tickNative, g_frames, g_scriptLoops, g_errors);
    }
    ShviStatus st = { sizeof st }; shviGetStatus(&st);
    auto shviLanguage = (const char* (*)())GetProcAddress(h, "shviLanguage");
    const char* lang = shviLanguage ? shviLanguage() : nullptr;
    printf("language=%s\n", lang ? lang : "(missing)");
    bool langOk = lang && (!strcmp(lang, "en") || !strcmp(lang, "tr") || !strcmp(lang, "de") || !strcmp(lang, "es") || !strcmp(lang, "ru"));
    bool ok = langOk && st.natives == COUNT && st.nativesSeen >= 299 && st.ticks > 100 && g_scriptLoops > 100 && g_errors == 0;
    printf(ok ? "RESULT: PASS\n" : "RESULT: FAIL\n");
    g_stop = 1; Sleep(100);
    TerminateProcess(GetCurrentProcess(), ok ? 0 : 1);
}
