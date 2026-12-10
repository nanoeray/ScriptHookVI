// Stand-in for ScriptHookVI.dll, for looking at a mod's menu without the game (see preview.cpp).
// It answers what a mod asks at start-up and runs no script: every native "exists", nothing is ever called.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#define EXPORT extern "C" __declspec(dllexport)
struct ShviStatus { int size; int ready; int natives; int nativesSeen; int ticks; unsigned scriptThread; UINT64 tickNative; UINT64 gameBase; };
static UINT64 g_ret[4];
EXPORT void scriptRegister(HMODULE, void (*)()) {}
EXPORT void scriptRegisterAdditionalThread(HMODULE, void (*)()) {}
EXPORT void scriptUnregister(HMODULE) {}
EXPORT void scriptWait(DWORD ms) { Sleep(ms); }
EXPORT void nativeInit(UINT64) {}
EXPORT void nativePush64(UINT64) {}
EXPORT PUINT64 nativeCall() { return g_ret; }
EXPORT int shviNativeExists(UINT64) { return 1; }
EXPORT void shviGetStatus(ShviStatus* s) { if (s && s->size >= (int)sizeof(ShviStatus)) { s->ready = 1; s->natives = 6829; s->nativesSeen = 0; s->ticks = 1; s->scriptThread = 0; s->tickNative = 0; s->gameBase = 0; } }
EXPORT UINT64 shviNativeByName(const char*) { return 1; }
EXPORT const wchar_t* shviModsDir() { return L"."; }
EXPORT void shviLog(const char*) {}
EXPORT void shviMark(int) {}
EXPORT const char* shviVersion() { return "0.9.0"; }
EXPORT const char* shviLanguage() { const char* l = getenv("PREVIEW_LANG"); return l && *l ? l : "en"; }
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
