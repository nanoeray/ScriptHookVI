// NativeTrainerVI - the classic in-game trainer menu, as the first ScriptHookVI mod.
//
// The menu is drawn in a small click-through window laid over the game (no game drawing natives needed).
// Menu actions are queued and carried out by the script (ScriptMain), which runs on the game's script
// thread. Native hashes come from the shared table mods\\ScriptHookVI\\natives.ini (NAME=HASH): an entry whose natives are not
// listed there yet is shown as "not mapped" and does nothing.
// All user-visible text lives in lang.h (5 languages).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <string>
#include <algorithm>
#include "main.h"
#include "lang.h"
#include "vehicles.h"
#include "locations.h"
#include "weapons.h"

static HMODULE g_mod;
static wchar_t g_dir[MAX_PATH];

// ------------------------------------------------------------------------------------------ natives by name
struct NamedNative { const char* name; UINT64 hash; };
static NamedNative g_names[] = {
    { "PLAYER_PED_ID", 0 },
    { "GET_ENTITY_COORDS", 0 }, { "SET_ENTITY_COORDS", 0 }, { "GET_ENTITY_HEADING", 0 },
    { "GET_ENTITY_HEALTH", 0 }, { "GET_ENTITY_MAX_HEALTH", 0 }, { "SET_ENTITY_HEALTH", 0 },
    { "GET_CLOCK_HOURS", 0 }, { "GET_CLOCK_MINUTES", 0 }, { "GET_CLOCK_SECONDS", 0 },
    { "GET_CLOCK_DAY_OF_MONTH", 0 }, { "GET_CLOCK_MONTH", 0 }, { "GET_CLOCK_YEAR", 0 },
    { "GET_VEHICLE_MODEL_FROM_SPEC", 0 }, { "GET_PED_WANTED_LEVEL", 0 }, { "SET_PED_WANTED_LEVEL", 0 }, { "CLEAR_PED_WANTED_LEVEL", 0 },
    // not identified yet:
    { "SET_ENTITY_INVINCIBLE", 0 }, { "SET_CLOCK_TIME", 0 },
};
static UINT64 N(const char* name) { for (auto& n : g_names) if (!strcmp(n.name, name)) return n.hash; return 0; }

static int LoadNatives()
{
    int mapped = 0;
    for (auto& n : g_names) { n.hash = shviNativeByName(n.name); if (n.hash) ++mapped; }
    return mapped;
}

// ------------------------------------------------------------------------------------------ menu model
enum { ACT_NONE, ACT_HEALTH_INFO, ACT_HEAL, ACT_SHOW_POS, ACT_SAVE_POS, ACT_LOAD_POS, ACT_FORWARD, ACT_UP, ACT_SHOW_TIME, ACT_RELOAD_NATIVES, ACT_WANTED_INFO, ACT_WANTED_CLEAR, ACT_WANTED_UP, ACT_WANTED_5, ACT_MARK1, ACT_MARK2, ACT_MARK3, ACT_MARK4, ACT_MARK5, ACT_MARK6, ACT_MARK7, ACT_MARK8, ACT_MARK9, ACT_MARK10, ACT_SPAWN, ACT_TP_POINT, ACT_TP_PLACE, ACT_SET_TIME, ACT_GIVE_WEAPON };
// label: a string id from lang.h, or (vehicle list) text built at run time; arg: extra value for the action
struct Item { int label; int action; bool* toggle; const char* needs[4]; int arg; const wchar_t* text; };
struct Page { int title; std::vector<Item> items; };

static bool t_god, t_neverWanted, t_keepHealth;
static std::vector<Page> g_pages = {
    { S_PAGE_PLAYER, {
        { S_HEALTH_INFO, ACT_HEALTH_INFO, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH" } },
        { S_HEAL, ACT_HEAL, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH", "SET_ENTITY_HEALTH" } },
        { S_KEEP_HEALTH, ACT_NONE, &t_keepHealth, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH", "SET_ENTITY_HEALTH" } },
        { S_GOD, ACT_NONE, &t_god, { "PLAYER_PED_ID", "SET_ENTITY_INVINCIBLE" } } } },
    { S_PAGE_WANTED, {
        { S_WANTED_INFO, ACT_WANTED_INFO, nullptr, { "PLAYER_PED_ID", "GET_PED_WANTED_LEVEL" } },
        { S_WANTED_CLEAR, ACT_WANTED_CLEAR, nullptr, { "PLAYER_PED_ID", "SET_PED_WANTED_LEVEL" } },
        { S_NEVER_WANTED, ACT_NONE, &t_neverWanted, { "PLAYER_PED_ID", "GET_PED_WANTED_LEVEL", "SET_PED_WANTED_LEVEL" } },
        { S_WANTED_UP, ACT_WANTED_UP, nullptr, { "PLAYER_PED_ID", "GET_PED_WANTED_LEVEL", "SET_PED_WANTED_LEVEL" } },
        { S_WANTED_5, ACT_WANTED_5, nullptr, { "PLAYER_PED_ID", "SET_PED_WANTED_LEVEL" } } } },
    { S_PAGE_TELEPORT, {
        { S_SHOW_POS, ACT_SHOW_POS, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS" } },
        { S_SAVE_POS, ACT_SAVE_POS, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS" } },
        { S_LOAD_POS, ACT_LOAD_POS, nullptr, { "PLAYER_PED_ID", "SET_ENTITY_COORDS" } },
        { S_FORWARD, ACT_FORWARD, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "SET_ENTITY_COORDS" } },
        { S_UP, ACT_UP, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "SET_ENTITY_COORDS" } } } },
    { S_PAGE_PLACES, {} },                                     // filled by BuildPlacesPage
    { S_PAGE_WORLD, {
        { S_SHOW_TIME, ACT_SHOW_TIME, nullptr, { "GET_CLOCK_HOURS", "GET_CLOCK_MINUTES", "GET_CLOCK_SECONDS" } },
        { S_TIME_0, ACT_SET_TIME, nullptr, { "GET_CLOCK_HOURS", "GET_CLOCK_MINUTES" }, 0 },
        { S_TIME_6, ACT_SET_TIME, nullptr, { "GET_CLOCK_HOURS", "GET_CLOCK_MINUTES" }, 6 },
        { S_TIME_12, ACT_SET_TIME, nullptr, { "GET_CLOCK_HOURS", "GET_CLOCK_MINUTES" }, 12 },
        { S_TIME_18, ACT_SET_TIME, nullptr, { "GET_CLOCK_HOURS", "GET_CLOCK_MINUTES" }, 18 } } },
    { S_PAGE_WEAPONS, {} },                                    // filled by BuildWeaponsPage
    { S_PAGE_VEHICLE, {} },                                    // filled by BuildVehiclePage
    { S_PAGE_RECORD, {
        { S_MARK1, ACT_MARK1, nullptr, {} },
        { S_MARK2, ACT_MARK2, nullptr, {} },
        { S_MARK3, ACT_MARK3, nullptr, {} },
        { S_MARK4, ACT_MARK4, nullptr, {} },
        { S_MARK5, ACT_MARK5, nullptr, {} },
        { S_MARK6, ACT_MARK6, nullptr, {} },
        { S_MARK7, ACT_MARK7, nullptr, {} },
        { S_MARK8, ACT_MARK8, nullptr, {} },
        { S_MARK9, ACT_MARK9, nullptr, {} },
        { S_MARK10, ACT_MARK10, nullptr, {} } } },
    { S_PAGE_DIAG, {
        { S_RELOAD_NATIVES, ACT_RELOAD_NATIVES, nullptr, {} } } },
};
static const int VISIBLE_ROWS = 16;
static volatile LONG g_open, g_page = -1, g_sel, g_pending, g_pendingArg;      // g_page -1 = page list
static Page& VehiclePage() { for (auto& p : g_pages) if (p.title == S_PAGE_VEHICLE) return p; return g_pages[0]; }

// "ganado_base_spec" -> "Ganado", "lowline_police_spec" -> "Lowline (police)" (suffix in the user's language)
static void BuildVehiclePage()
{
    static std::vector<std::wstring> labels;
    const int n = (int)(sizeof g_vehicleSpecs / sizeof g_vehicleSpecs[0]);
    labels.reserve(n);
    for (int i = 0; i < n; ++i) {
        std::string s = g_vehicleSpecs[i];
        s.resize(s.size() - 5);                                                    // "_spec"
        size_t u = s.rfind('_'); std::string kind = u == std::string::npos ? "" : s.substr(u + 1);
        if (u != std::string::npos) s.resize(u);
        std::wstring w(s.begin(), s.end());
        for (auto& c : w) if (c == L'_') c = L' ';
        if (!w.empty() && w[0] >= L'a' && w[0] <= L'z') w[0] -= 32;
        if (kind == "police") w += T(S_VEH_POLICE); else if (kind == "taxi") w += T(S_VEH_TAXI); else if (kind == "lifeguard") w += T(S_VEH_LIFEGUARD);
        labels.push_back(w);
    }
    auto& items = VehiclePage().items;
    for (int i = 0; i < n; ++i) items.push_back({ S_PAGE_VEHICLE, ACT_SPAWN, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING" }, i, labels[i].c_str() });
}
// "weaponspec_pistol_military_default" -> "Pistol military default"
static std::vector<std::wstring> g_weaponLabels;
static void BuildWeaponsPage()
{
    const int n = (int)(sizeof g_weaponSpecs / sizeof g_weaponSpecs[0]);
    g_weaponLabels.reserve(n);
    for (int i = 0; i < n; ++i) {
        std::string s = g_weaponSpecs[i] + 11;                                    // "weaponspec_"
        std::wstring w(s.begin(), s.end());
        for (auto& c : w) if (c == L'_') c = L' ';
        if (!w.empty() && w[0] >= L'a' && w[0] <= L'z') w[0] -= 32;
        g_weaponLabels.push_back(w);
    }
    for (auto& p : g_pages) if (p.title == S_PAGE_WEAPONS)
        for (int i = 0; i < n; ++i) p.items.push_back({ S_PAGE_WEAPONS, ACT_GIVE_WEAPON, nullptr, { "PLAYER_PED_ID" }, i, g_weaponLabels[i].c_str() });
}
// Fixed points first, then the named places (resolved by the game when one is picked).
static const int POINT_COUNT = (int)(sizeof g_teleportPoints / sizeof g_teleportPoints[0]), PLACE_COUNT = (int)(sizeof g_placeIds / sizeof g_placeIds[0]);
static std::vector<std::wstring> g_placeLabels;
static void BuildPlacesPage()
{
    g_placeLabels.reserve(POINT_COUNT + PLACE_COUNT);
    for (int i = 0; i < POINT_COUNT + PLACE_COUNT; ++i) { std::string s = i < POINT_COUNT ? g_teleportPoints[i].label : g_placeIds[i - POINT_COUNT].label; g_placeLabels.push_back(std::wstring(s.begin(), s.end())); }
    for (auto& p : g_pages) if (p.title == S_PAGE_PLACES)
        for (int i = 0; i < POINT_COUNT + PLACE_COUNT; ++i)
            p.items.push_back({ S_PAGE_PLACES, i < POINT_COUNT ? ACT_TP_POINT : ACT_TP_PLACE, nullptr, { "PLAYER_PED_ID", "SET_ENTITY_COORDS" }, i, g_placeLabels[i].c_str() });
}
static const wchar_t* Label(const Item& it) { return it.text ? it.text : T(it.label); }
static wchar_t g_toast[160]; static DWORD g_toastUntil;
static void Toast(const wchar_t* t, DWORD ms = 4000) { wcsncpy(g_toast, t, 159); g_toastUntil = GetTickCount() + ms; }

static bool IsDiagPage() { return g_page >= 0 && g_pages[g_page].title == S_PAGE_DIAG; }
static bool Mapped(const Item& it) { for (auto n : it.needs) if (n && !N(n)) return false; return true; }

// ------------------------------------------------------------------------------------------ script side
static Vector3 g_saved; static bool g_haveSaved;

static Entity Player() { return invoke<Entity>(N("PLAYER_PED_ID")); }
static Vector3 Coords(Entity e) { return invoke<Vector3>(N("GET_ENTITY_COORDS"), e, false); }
static void SetCoords(Entity e, float x, float y, float z)
{
    Vector3 v = { x, y, z, 0 };
    invokeVoid(N("SET_ENTITY_COORDS"), e, v, 0.0f, false, false, 0.0f);
}
static UINT32 Joaat(const char* s)
{
    UINT32 h = 0;
    for (; *s; ++s) { char c = *s; if (c >= 'A' && c <= 'Z') c += 32; h += (BYTE)c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
// ---- vehicle spawn, by calling the game's own (non-script) request function.
// The script native for this (E964952958DEF7B3) wraps the request in a script callback object that a mod
// cannot supply, so we do what the native does minus that part. Addresses are for title build
// 930.048.020 (image b99f876b74d4a77f) and are checked before use.
struct Closure { void* ctx; void* invoke; void* copy; void* destroy; };
struct alignas(32) SpawnParams { UINT8 raw[0x60]; };
// Diagnostic pass-through wrappers around the three closures of a request: they only log and forward.
static UINT8* g_gameBase; static volatile LONG g_cbDone, g_cbFail, g_cbCond; static void* volatile g_lastEntity;
static void SpawnDone(void* ctx, int id, void* entity)
{
    char l[160]; sprintf(l, "spawn callback: request %d created entity %p", id, entity); shviLog(l);
    g_lastEntity = entity; InterlockedIncrement(&g_cbDone);
    ((void (*)(void*, int, void*))(g_gameBase + 0x4ab8fc0))(ctx, id, entity);
}
static void SpawnFail(void* ctx, int id)
{
    char l[160]; sprintf(l, "spawn callback: request %d FAILED", id); shviLog(l);
    InterlockedIncrement(&g_cbFail);
    ((void (*)(void*, int))(g_gameBase + 0x4ab8e60))(ctx, id);
}
// "Is this request still wanted?" The game's own version (4ab8e10) looks the request id up in the table
// of script promises, where a request made without a script promise is never present, so it would
// always cancel ours. Ours is wanted until it completes.
static bool SpawnCond(void* ctx, int id)
{
    LONG n = InterlockedIncrement(&g_cbCond);
    if (n <= 4) { char l[120]; sprintf(l, "spawn callback: condition for request %d -> 1", id); shviLog(l); }
    return true;
}
static int SpawnVehicle(UINT64 model, float x, float y, float z, float heading)
{
    ShviStatus st = { sizeof(ShviStatus) }; shviGetStatus(&st);
    UINT8* base = (UINT8*)st.gameBase;
    static const UINT8 sigNative[] = { 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xB0, 0x08, 0x00, 0x00 };   // 4ab82c0
    static const UINT8 sigRequest[] = { 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0xC4, 0xC1, 0x7C, 0x10, 0x01 };           // 7920b0
    if (!base || memcmp(base + 0x4ab82c0, sigNative, sizeof sigNative) || memcmp(base + 0x7920b0, sigRequest, sizeof sigRequest)) return -100;

    g_gameBase = base;
    auto lockEnter   = (void (*)(void*))(base + 0x4b40);
    auto lockLeave   = (void (*)(void*))(base + 0x4d9dab0);
    auto canRequest  = (bool (*)(void*))(base + 0x4ab85f0);
    auto checkModel  = (bool (*)(void*, void*))(base + 0x4ab8720);
    auto checkType   = (bool (*)(void*, void*))(base + 0x4ab8800);
    auto scriptId    = (void (*)(int*))(base + 0x4f61e80);
    auto descInit    = (void (*)(void*))(base + 0x5285ab0);
    auto descFill    = (void (*)(void*, void*, int))(base + 0x4ab8920);
    auto request     = (int (*)(Closure*, Closure*, void*, Closure*))(base + 0x7920b0);
    void* nativeLock = base + 0xaad44e0;

    static SpawnParams p; memset(&p, 0, sizeof p);
    memcpy(p.raw + 0x00, &model, 8);                               // 64-bit model key, used directly (0x46/0x47 = 0)
    UINT32 none = 0xFFFFFFFF; memcpy(p.raw + 0x1C, &none, 4);
    float pos[4] = { x, y, z, 0 }; memcpy(p.raw + 0x20, pos, 16);
    memcpy(p.raw + 0x30, &heading, 4);
    p.raw[0x3A] = 1;                                               // as in the game's own calls
    float minus1 = -1.0f; memcpy(p.raw + 0x54, &minus1, 4);

    struct alignas(32) Desc { UINT8 raw[0x1000]; };
    static Desc d; memset(&d, 0, sizeof d);
    struct alignas(32) CtxA { int id; int pad[3]; UINT8 params[0x60]; };
    static CtxA ctxA; struct CtxC { int id; UINT8 flag; }; static CtxC ctxC; static UINT8 dummy;

    int result;
    lockEnter(nativeLock);
    if (!canRequest(nullptr)) result = -11;
    else if (!checkModel(&p, nullptr)) result = -12;
    else if (!checkType(&p, nullptr)) result = -13;
    else {
        int id = 0; scriptId(&id);
        descInit(&d);
        *(UINT16*)(d.raw + 0x730) = 0x10; d.raw[0x691] = 1; d.raw[0x693] = d.raw[0x694] = p.raw[0x48]; d.raw[0x696] = 1;
        descFill(&p, &d, id);
        ctxA.id = id; memcpy(ctxA.params, p.raw, 0x60);
        ctxC.id = id; ctxC.flag = p.raw[0x39];
        Closure A = { &ctxA, (void*)SpawnDone, base + 0x4ab91c0, base + 0x4380 };
        Closure B = { &dummy, (void*)SpawnFail, base + 0x4380, base + 0x4380 };
        Closure C = { &ctxC, (void*)SpawnCond, base + 0x2533cd0, base + 0x4380 };
        result = request(&A, &B, &d, &C);
        if (result == -1) result = -14;
    }
    lockLeave(nativeLock);
    return result;
}
static int MaxHealth(Entity e, int current)
{
    int max = N("GET_ENTITY_MAX_HEALTH") ? invoke<int>(N("GET_ENTITY_MAX_HEALTH"), e) : 0;
    if (max < current || max > 100000) max = current > 200 ? current : 200;   // the max-health native is still a candidate
    return max;
}
static void SetHealth(Entity e, int hp) { invokeVoid(N("SET_ENTITY_HEALTH"), e, hp, Entity{ 0, 0 }, false, 0); }

// ---- give weapon, by calling the game's own (non-script) functions.
// The script native for this (F6B90B9A3B4F8493) ends in a script callback object a mod cannot supply, so we
// run its two inner steps ourselves: 192da80 turns the options into a request, 192d2a0 queues it for the
// ped's inventory. Addresses are for title build 930.048.020 and are checked before use.
// Options (0x30 bytes, as the script passes them): +0x10 weapon spec hash, +0x18 ammo mode (1 = the amount
// at +0x1C), +0x1C amount, +0x24 inventory slot id (0 = the game's default), +0x28 placement (0, 1 or 2).
// The weapon goes to the ped's carried weapons; the game keeps its carry limit (e.g. two long guns), so a
// request for a full slot is refused. Other placement values and slotid_owned_weapons_0 were tried in game
// and did not get around that. Returns the request id, or a negative step number.
static int GiveWeapon(Entity ped, UINT32 spec, int ammo)
{
    ShviStatus st = { sizeof(ShviStatus) }; shviGetStatus(&st);
    UINT8* base = (UINT8*)st.gameBase;
    static const UINT8 sigParse[] = { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x28, 0x02, 0x00, 0x00 };   // 192da80
    static const UINT8 sigGive[] = { 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xA8, 0x01, 0x00, 0x00 };                                       // 192d2a0
    if (!base || memcmp(base + 0x192da80, sigParse, sizeof sigParse) || memcmp(base + 0x192d2a0, sigGive, sizeof sigGive)) return -100;
    auto lockEnter = (void (*)(void*))(base + 0x4b40);
    auto lockLeave = (void (*)(void*))(base + 0x4d9dab0);
    auto parse = (bool (*)(void*, void*, void*))(base + 0x192da80);
    auto give = (void (*)(void*, void*, int*, void*))(base + 0x192d2a0);
    struct alignas(32) Block { UINT8 raw[0x140]; };
    static Block opts, out, req, res, who;
    memset(&opts, 0, sizeof opts); memset(&out, 0, sizeof out); memset(&req, 0, sizeof req); memset(&res, 0, sizeof res);
    memcpy(who.raw, &ped, 16);
    memcpy(opts.raw + 0x10, &spec, 4);
    int mode = 1; memcpy(opts.raw + 0x18, &mode, 4); memcpy(opts.raw + 0x1C, &ammo, 4);
    UINT64 tag = 0xA1212100; memcpy(out.raw + 0x78, &tag, 8);                    // as the native prepares it
    int result, other = -1;
    lockEnter(base + 0xaad44e0);
    if (!parse(who.raw, opts.raw, out.raw)) result = -11;
    else if (out.raw[0] == 1) result = -12;                                    // a variant the native handles separately
    else {
        req.raw[0] = out.raw[0];
        memcpy(req.raw + 0x28, out.raw + 0x28, 0x5B);
        int none = -1; memcpy(res.raw, &none, 4);
        give(res.raw, who.raw, &other, req.raw);
        memcpy(&result, res.raw, 4);
        if (result <= 0) result = -13;                                          // 0 / -1: the inventory did not take it
    }
    lockLeave(base + 0xaad44e0);
    return result;
}

static void DoAction(int a, int arg = 0)
{
    wchar_t b[160];
    if (a >= ACT_MARK1 && a <= ACT_MARK10) { shviMark(a - ACT_MARK1 + 1); swprintf(b, 160, T(S_T_MARK), a - ACT_MARK1 + 1); Toast(b); return; }
    if (a == ACT_RELOAD_NATIVES) { swprintf(b, 160, T(S_T_MAPPED), LoadNatives()); Toast(b); return; }
    Entity ped = N("PLAYER_PED_ID") ? Player() : Entity{ 0, 0 };
    if (a != ACT_SHOW_TIME && a != ACT_SET_TIME && !ped.valid()) { Toast(T(S_T_NO_PLAYER)); return; }
    switch (a) {
    case ACT_HEALTH_INFO: {
        int hp = invoke<int>(N("GET_ENTITY_HEALTH"), ped);
        int raw = N("GET_ENTITY_MAX_HEALTH") ? invoke<int>(N("GET_ENTITY_MAX_HEALTH"), ped) : -1;
        swprintf(b, 160, T(S_T_HEALTH), hp, raw); Toast(b, 6000); break; }
    case ACT_HEAL: {
        int hp = invoke<int>(N("GET_ENTITY_HEALTH"), ped), max = MaxHealth(ped, hp);
        SetHealth(ped, max);
        swprintf(b, 160, T(S_T_HEAL), hp, max, invoke<int>(N("GET_ENTITY_HEALTH"), ped)); Toast(b, 6000); break; }
    case ACT_SHOW_POS: {
        Vector3 v = Coords(ped);
        swprintf(b, 160, T(S_T_POS), v.x, v.y, v.z); Toast(b, 6000); break; }
    case ACT_SAVE_POS:
        g_saved = Coords(ped); g_haveSaved = true;
        swprintf(b, 160, T(S_T_POS_SAVED), g_saved.x, g_saved.y, g_saved.z); Toast(b, 5000); break;
    case ACT_LOAD_POS:
        if (!g_haveSaved) { Toast(T(S_T_SAVE_FIRST)); break; }
        SetCoords(ped, g_saved.x, g_saved.y, g_saved.z);
        Toast(T(S_T_RETURNED)); break;
    case ACT_SPAWN: {
        const char* spec = g_vehicleSpecs[arg];
        const wchar_t* name = Label(VehiclePage().items[arg]);
        // spec hash -> the 64-bit model key the game itself passes to the create request
        UINT64 model = invoke<UINT64>(0x745232A5EAF4CDBFull, (DWORD)Joaat(spec));
        int known = model ? invoke<int>(0x53852E42645E00E9ull, model) & 0xFF : 0;
        if (!model) { swprintf(b, 160, T(S_T_NO_MODEL), name); Toast(b); break; }
        Vector3 v = Coords(ped);
        float h = invoke<float>(N("GET_ENTITY_HEADING"), ped) * 3.14159265f / 180.0f;
        int req = SpawnVehicle(model, v.x - sinf(h) * 6.0f, v.y + cosf(h) * 6.0f, v.z + 0.5f, h);
        if (req == -100) swprintf(b, 160, L"%ls", T(S_T_UNKNOWN_BUILD));
        else if (req <= -10) swprintf(b, 160, T(S_T_REFUSED), name, -req - 10);
        else swprintf(b, 160, T(S_T_REQUESTED), name);
        Toast(b, 6000);
        char line[200]; sprintf(line, "spawn %s key %016llX known %d -> %d", spec, model, known, req); shviLog(line);
        break; }
    case ACT_FORWARD: {
        Vector3 v = Coords(ped);
        float h = invoke<float>(N("GET_ENTITY_HEADING"), ped) * 3.14159265f / 180.0f;
        SetCoords(ped, v.x - sinf(h) * 5.0f, v.y + cosf(h) * 5.0f, v.z);
        Toast(T(S_FORWARD)); break; }
    case ACT_UP: {
        Vector3 v = Coords(ped);
        SetCoords(ped, v.x, v.y, v.z + 3.0f);
        Toast(T(S_UP)); break; }
    case ACT_WANTED_INFO:
        swprintf(b, 160, T(S_T_WANTED), invoke<int>(N("GET_PED_WANTED_LEVEL"), ped)); Toast(b); break;
    case ACT_WANTED_CLEAR:
        invokeVoid(N("SET_PED_WANTED_LEVEL"), ped, 0);
        swprintf(b, 160, T(S_T_WANTED_CLEARED), N("GET_PED_WANTED_LEVEL") ? invoke<int>(N("GET_PED_WANTED_LEVEL"), ped) : -1); Toast(b); break;
    case ACT_WANTED_UP: case ACT_WANTED_5: {
        int now = N("GET_PED_WANTED_LEVEL") ? invoke<int>(N("GET_PED_WANTED_LEVEL"), ped) : 0, want = a == ACT_WANTED_5 ? 5 : (now < 5 ? now + 1 : 5);
        invokeVoid(N("SET_PED_WANTED_LEVEL"), ped, want);
        swprintf(b, 160, T(S_T_WANTED_SET), now, want, N("GET_PED_WANTED_LEVEL") ? invoke<int>(N("GET_PED_WANTED_LEVEL"), ped) : -1); Toast(b, 6000); break; }
    case ACT_TP_POINT: case ACT_TP_PLACE: {
        const wchar_t* name = g_placeLabels[arg].c_str();
        Vector3 v = { 0, 0, 0, 0 };
        if (a == ACT_TP_POINT) { const TeleportPoint& p = g_teleportPoints[arg]; v.x = p.x; v.y = p.y; v.z = p.z; }
        else v = invoke<Vector3>(0x46672075B8E14E2Eull, (DWORD)g_placeIds[arg - POINT_COUNT].id);      // place id -> world position
        char line[200]; sprintf(line, "teleport %ls -> %.1f %.1f %.1f", name, v.x, v.y, v.z); shviLog(line);
        if (v.x == 0.0f && v.y == 0.0f) { swprintf(b, 160, T(S_T_NO_PLACE), name); Toast(b, 5000); break; }
        SetCoords(ped, v.x, v.y, v.z + 0.5f);
        swprintf(b, 160, T(S_T_TELEPORTED), name); Toast(b, 5000); break; }
    case ACT_GIVE_WEAPON: {
        const wchar_t* name = g_weaponLabels[arg].c_str();
        int req = GiveWeapon(ped, Joaat(g_weaponSpecs[arg]), 250);
        if (req == -100) swprintf(b, 160, T(S_T_UNKNOWN_BUILD));
        else if (req <= -10) swprintf(b, 160, T(S_T_WEAPON_REFUSED), name, -req - 10);
        else swprintf(b, 160, T(S_T_WEAPON_GIVEN), name);
        Toast(b, 6000);
        char line[200]; sprintf(line, "give weapon %s -> %d", g_weaponSpecs[arg], req); shviLog(line);
        break; }
    case ACT_SET_TIME: {
        invokeVoid(0x88FE2CC95483DAE3ull, arg, 0, 0);                                                   // SET_CLOCK_TIME(hour, minute, second)
        int h = invoke<int>(N("GET_CLOCK_HOURS")), m = invoke<int>(N("GET_CLOCK_MINUTES"));
        char line[120]; sprintf(line, "set time %02d:00 -> reads %02d:%02d", arg, h, m); shviLog(line);
        swprintf(b, 160, T(S_T_TIME_SET), arg, h, m); Toast(b, 6000); break; }
    case ACT_SHOW_TIME:
        swprintf(b, 160, T(S_T_TIME), invoke<int>(N("GET_CLOCK_HOURS")), invoke<int>(N("GET_CLOCK_MINUTES")), invoke<int>(N("GET_CLOCK_SECONDS")),
            N("GET_CLOCK_DAY_OF_MONTH") ? invoke<int>(N("GET_CLOCK_DAY_OF_MONTH")) : 0, N("GET_CLOCK_MONTH") ? invoke<int>(N("GET_CLOCK_MONTH")) : 0, N("GET_CLOCK_YEAR") ? invoke<int>(N("GET_CLOCK_YEAR")) : 0);
        Toast(b, 6000); break;
    }
}

static void ScriptMain()
{
    LoadNatives();
    DWORD lastKeep = 0, lastWanted = 0;
    for (;;) {
        int a = InterlockedExchange(&g_pending, 0);
        if (a) DoAction(a, g_pendingArg);
        if (t_keepHealth && GetTickCount() - lastKeep > 250 && N("PLAYER_PED_ID") && N("GET_ENTITY_HEALTH") && N("SET_ENTITY_HEALTH")) {
            lastKeep = GetTickCount();
            Entity ped = Player();
            if (ped.valid()) {
                int hp = invoke<int>(N("GET_ENTITY_HEALTH"), ped), max = MaxHealth(ped, hp);
                if (hp > 0 && hp < max) SetHealth(ped, max);
            }
        }
        if (t_neverWanted && GetTickCount() - lastWanted > 250 && N("PLAYER_PED_ID") && N("GET_PED_WANTED_LEVEL") && N("SET_PED_WANTED_LEVEL")) {
            lastWanted = GetTickCount();
            Entity ped = Player();
            if (ped.valid() && invoke<int>(N("GET_PED_WANTED_LEVEL"), ped) > 0) invokeVoid(N("SET_PED_WANTED_LEVEL"), ped, 0);
        }
        WAIT(0);
    }
}

// ------------------------------------------------------------------------------------------ overlay window
static HWND g_wnd; static HFONT g_font, g_fontBold;
static const int W = 440, ROW = 26;

static BOOL CALLBACK FindGameWnd(HWND h, LPARAM out)
{
    DWORD pid; GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || h == g_wnd || !IsWindowVisible(h)) return TRUE;
    RECT r; GetClientRect(h, &r);
    HWND* best = (HWND*)out; RECT b = {};
    if (*best) GetClientRect(*best, &b);
    if (r.right * r.bottom > b.right * b.bottom) *best = h;
    return TRUE;
}

static void Line(HDC dc, int& y, const wchar_t* text, COLORREF col, bool sel = false, const wchar_t* right = nullptr)
{
    RECT r = { 0, y, W, y + ROW };
    if (sel) { HBRUSH b = CreateSolidBrush(RGB(240, 165, 58)); FillRect(dc, &r, b); DeleteObject(b); col = RGB(26, 19, 5); }
    SetTextColor(dc, col);
    RECT t = { 12, y, W - 12, y + ROW };
    DrawTextW(dc, text, -1, &t, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    if (right) DrawTextW(dc, right, -1, &t, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
    y += ROW;
}

static int Paint(HDC dc, bool measure)
{
    int y = 0; wchar_t b[200];
    const COLORREF text = RGB(230, 232, 236), dim = RGB(141, 149, 163), acc = RGB(240, 165, 58);
    bool open = g_open != 0, toast = GetTickCount() < g_toastUntil;
    if (measure) {
        int rows = 0;
        if (open) rows = 2 + (g_page < 0 ? (int)g_pages.size() : std::min((int)g_pages[g_page].items.size(), VISIBLE_ROWS)) + (IsDiagPage() ? 6 : 0) + 1;
        if (toast) rows += 1;
        return rows * ROW;
    }
    SetBkMode(dc, TRANSPARENT);
    if (open) {
        SelectObject(dc, g_fontBold);
        Line(dc, y, L"NATIVE TRAINER VI", acc, false, L"ScriptHookVI");
        SelectObject(dc, g_font);
        int count = g_page < 0 ? 0 : (int)g_pages[g_page].items.size(), sel = g_sel;
        int top = count > VISIBLE_ROWS ? std::max(0, std::min(sel - VISIBLE_ROWS / 2, count - VISIBLE_ROWS)) : 0;
        if (count > VISIBLE_ROWS) { swprintf(b, 200, L"%d / %d", sel + 1, count); Line(dc, y, T(g_pages[g_page].title), dim, false, b); }
        else Line(dc, y, g_page < 0 ? T(S_MAIN_MENU) : T(g_pages[g_page].title), dim);
        if (g_page < 0) {
            for (int i = 0; i < (int)g_pages.size(); ++i) Line(dc, y, T(g_pages[i].title), text, i == g_sel, L"›");
        } else {
            auto& items = g_pages[g_page].items;
            for (int i = top; i < (int)items.size() && i < top + VISIBLE_ROWS; ++i) {
                const wchar_t* right = !Mapped(items[i]) ? T(S_NOT_MAPPED) : items[i].toggle ? (*items[i].toggle ? T(S_ON) : T(S_OFF)) : nullptr;
                Line(dc, y, Label(items[i]), Mapped(items[i]) ? text : dim, i == g_sel, right);
            }
            if (IsDiagPage()) {
                ShviStatus s = { sizeof(ShviStatus) }; shviGetStatus(&s);
                int mapped = 0; for (auto& n : g_names) if (n.hash) ++mapped;
                swprintf(b, 200, T(S_DIAG_VERSION), shviVersion(), s.ready ? T(S_CORE_READY) : T(S_CORE_WAITING)); Line(dc, y, b, dim);
                swprintf(b, 200, T(S_DIAG_FOUND), s.natives); Line(dc, y, b, dim);
                swprintf(b, 200, T(S_DIAG_SEEN), s.nativesSeen); Line(dc, y, b, dim);
                swprintf(b, 200, T(S_DIAG_TICK), s.ticks, s.scriptThread); Line(dc, y, b, s.ticks ? RGB(88, 196, 138) : RGB(238, 107, 107));
                swprintf(b, 200, T(S_DIAG_TICK_NATIVE), s.tickNative); Line(dc, y, b, dim);
                swprintf(b, 200, T(S_DIAG_MAPPED), mapped, (int)(sizeof g_names / sizeof g_names[0])); Line(dc, y, b, dim);
            }
        }
        Line(dc, y, count > VISIBLE_ROWS ? T(S_HELP_LONG) : T(S_HELP), dim);
    }
    if (toast) Line(dc, y, g_toast, acc);
    return y;
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        RECT c; GetClientRect(h, &c);
        HDC mem = CreateCompatibleDC(dc); HBITMAP bmp = CreateCompatibleBitmap(dc, c.right, c.bottom); HGDIOBJ old = SelectObject(mem, bmp);
        HBRUSH bg = CreateSolidBrush(RGB(20, 22, 26)); FillRect(mem, &c, bg); DeleteObject(bg);
        Paint(mem, false);
        BitBlt(dc, 0, 0, c.right, c.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem);
        EndPaint(h, &ps); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static bool Pressed(int vk, bool* was) { bool d = (GetAsyncKeyState(vk) & 0x8000) != 0; bool p = d && !*was; *was = d; return p; }
// Like Pressed, but repeats while the key is held (for long lists).
static bool Repeating(int vk, DWORD* since)
{
    bool d = (GetAsyncKeyState(vk) & 0x8000) != 0; DWORD now = GetTickCount();
    if (!d) { *since = 0; return false; }
    if (!*since) { *since = now + 350; return true; }
    if ((int)(now - *since) >= 0) { *since = now + 45; return true; }
    return false;
}


static void HandleKeys()
{
    static bool k[16];
    bool toggle = Pressed(VK_F4, &k[0]);
    static DWORD rep[4];
    bool up = Repeating(VK_NUMPAD8, &rep[0]) | Repeating(VK_UP, &rep[1]);
    bool down = Repeating(VK_NUMPAD2, &rep[2]) | Repeating(VK_DOWN, &rep[3]);
    bool pgUp = Pressed(VK_PRIOR, &k[9]) | Pressed(VK_NUMPAD9, &k[10]), pgDown = Pressed(VK_NEXT, &k[11]) | Pressed(VK_NUMPAD3, &k[12]);
    bool ok = Pressed(VK_NUMPAD5, &k[5]) | Pressed(VK_RETURN, &k[6]);
    bool back = Pressed(VK_NUMPAD0, &k[7]) | Pressed(VK_BACK, &k[8]);
    if (toggle) { g_open = !g_open; return; }
    if (!g_open) return;
    int count = g_page < 0 ? (int)g_pages.size() : (int)g_pages[g_page].items.size();
    if (up) g_sel = (g_sel + count - 1) % count;
    if (down) g_sel = (g_sel + 1) % count;
    if (pgUp) g_sel = std::max(0, (int)g_sel - VISIBLE_ROWS);
    if (pgDown) g_sel = std::min(count - 1, (int)g_sel + VISIBLE_ROWS);
    if (back) { if (g_page < 0) g_open = 0; else { g_sel = g_page; g_page = -1; } }
    if (ok) {
        if (g_page < 0) { g_page = g_sel; g_sel = 0; return; }
        Item& it = g_pages[g_page].items[g_sel];
        if (!Mapped(it)) { Toast(T(S_T_NOT_MAPPED)); return; }
        ShviStatus s = { sizeof(ShviStatus) }; shviGetStatus(&s);
        if (!s.ticks && it.action != ACT_RELOAD_NATIVES) { Toast(T(S_T_NO_TICK)); return; }
        if (it.toggle) *it.toggle = !*it.toggle;
        else if ((it.action == ACT_RELOAD_NATIVES && !s.ticks) || (it.action >= ACT_MARK1 && it.action <= ACT_MARK10)) DoAction(it.action);
        else { g_pendingArg = it.arg; InterlockedExchange(&g_pending, it.action); }
    }
}

static DWORD WINAPI OverlayThread(void*)
{
    WNDCLASSW wc = {}; wc.lpfnWndProc = WndProc; wc.hInstance = g_mod; wc.lpszClassName = L"NativeTrainerVIOverlay";
    RegisterClassW(&wc);
    g_wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        wc.lpszClassName, L"", WS_POPUP, 0, 0, W, ROW, nullptr, nullptr, g_mod, nullptr);
    SetLayeredWindowAttributes(g_wnd, 0, 235, LWA_ALPHA);
    g_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_fontBold = CreateFontW(-15, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    LoadNatives();
    Toast(T(S_T_LOADED), 12000);
    bool shown = false; DWORD lastPaint = 0;
    for (;;) {
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        Sleep(15);
        DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        bool focus = pid == GetCurrentProcessId();
        if (focus) HandleKeys();
        HWND game = nullptr; EnumWindows(FindGameWnd, (LPARAM)&game);
        int h = Paint(nullptr, true);
        bool want = focus && game && h > 0;
        if (want) {
            POINT p = { 40, 90 }; ClientToScreen(game, &p);
            SetWindowPos(g_wnd, HWND_TOPMOST, p.x, p.y, W, h, SWP_NOACTIVATE | (shown ? 0 : SWP_SHOWWINDOW));
            shown = true;
            if (GetTickCount() - lastPaint > 80) { InvalidateRect(g_wnd, nullptr, FALSE); lastPaint = GetTickCount(); }
        } else if (shown) { ShowWindow(g_wnd, SW_HIDE); shown = false; }
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_mod = inst;
        SetLanguage(shviLanguage());
        BuildPlacesPage();
        BuildWeaponsPage();
        BuildVehiclePage();                                    // after SetLanguage: labels carry translated suffixes
        GetModuleFileNameW(inst, g_dir, MAX_PATH);
        wchar_t* slash = wcsrchr(g_dir, L'\\'); if (slash) *slash = 0;
        scriptRegister(inst, ScriptMain);
        CreateThread(nullptr, 0, OverlayThread, nullptr, 0, nullptr);
    } else if (reason == DLL_PROCESS_DETACH) scriptUnregister(inst);
    return TRUE;
}
