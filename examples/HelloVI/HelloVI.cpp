// HelloVI - the smallest useful ScriptHookVI mod.
//
// Press F5 in game: the player's position, heading and health go to mods\ScriptHookVI\ScriptHookVI.log.
// Press F6: the player is moved 2 metres up.
//
// Build (x64 Native Tools prompt):
//   cl /nologo /O2 /MT /EHa /std:c++17 /utf-8 /LD /I<sdk> HelloVI.cpp /FeHelloVI.asi /link <sdk>\ScriptHookVI.lib
// Install: <game>\mods\HelloVI\HelloVI.asi
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "main.h"

// Native hashes, looked up by name once the core has found the game's natives (0 = not known).
static UINT64 PLAYER_PED_ID, GET_ENTITY_COORDS, GET_ENTITY_HEADING, GET_ENTITY_HEALTH, SET_ENTITY_COORDS;

static void LoadNatives()
{
    PLAYER_PED_ID      = shviNativeByName("PLAYER_PED_ID");
    GET_ENTITY_COORDS  = shviNativeByName("GET_ENTITY_COORDS");
    GET_ENTITY_HEADING = shviNativeByName("GET_ENTITY_HEADING");
    GET_ENTITY_HEALTH  = shviNativeByName("GET_ENTITY_HEALTH");
    SET_ENTITY_COORDS  = shviNativeByName("SET_ENTITY_COORDS");
}

// Key presses arrive on another thread; the script picks them up on the game's script thread.
static volatile LONG g_request;   // 0 = nothing, 5 = F5, 6 = F6

static void OnKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow)
{
    if (isUpNow || wasDownBefore) return;               // react once, on key down
    if (key == VK_F5) InterlockedExchange(&g_request, 5);
    if (key == VK_F6) InterlockedExchange(&g_request, 6);
}

static void ScriptMain()
{
    // Wait until the core has found the natives; shviNativeByName returns 0 before that.
    while (!(PLAYER_PED_ID && GET_ENTITY_COORDS)) { LoadNatives(); WAIT(1000); }

    char line[200];
    sprintf(line, "HelloVI running (ScriptHookVI %s, language %s). F5 = info, F6 = 2 m up", shviVersion(), shviLanguage());
    shviLog(line);

    for (;;) {
        LONG r = InterlockedExchange(&g_request, 0);
        if (r) {
            Entity ped = invoke<Entity>(PLAYER_PED_ID);
            if (!ped.valid()) shviLog("HelloVI: no player ped yet");
            else if (r == 5) {
                Vector3 p = invoke<Vector3>(GET_ENTITY_COORDS, ped, false);
                float heading = GET_ENTITY_HEADING ? invoke<float>(GET_ENTITY_HEADING, ped) : 0.0f;
                int health = GET_ENTITY_HEALTH ? invoke<int>(GET_ENTITY_HEALTH, ped) : -1;
                sprintf(line, "HelloVI: x %.2f y %.2f z %.2f heading %.1f health %d", p.x, p.y, p.z, heading, health);
                shviLog(line);
            } else if (r == 6 && SET_ENTITY_COORDS) {
                Vector3 p = invoke<Vector3>(GET_ENTITY_COORDS, ped, false);
                p.z += 2.0f; p.w = 0;
                invokeVoid(SET_ENTITY_COORDS, ped, p, 0.0f, false, false, 0.0f);
            }
        }
        WAIT(0);                                        // give control back to the game every frame
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        scriptRegister(inst, ScriptMain);
        keyboardHandlerRegister(OnKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(OnKey);
        scriptUnregister(inst);
    }
    return TRUE;
}
