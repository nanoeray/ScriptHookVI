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
    { "SET_CLOCK_TIME", 0 },
};
static UINT64 N(const char* name) { for (auto& n : g_names) if (!strcmp(n.name, name)) return n.hash; return 0; }

static int LoadNatives()
{
    int mapped = 0;
    for (auto& n : g_names) { n.hash = shviNativeByName(n.name); if (n.hash) ++mapped; }
    return mapped;
}

// ------------------------------------------------------------------------------------------ menu model
enum { ACT_NONE, ACT_HEALTH_INFO, ACT_HEAL, ACT_SHOW_POS, ACT_SAVE_POS, ACT_LOAD_POS, ACT_FORWARD, ACT_UP, ACT_SHOW_TIME, ACT_RELOAD_NATIVES, ACT_WANTED_INFO, ACT_WANTED_CLEAR, ACT_WANTED_UP, ACT_WANTED_5, ACT_MARK1, ACT_MARK2, ACT_MARK3, ACT_MARK4, ACT_MARK5, ACT_MARK6, ACT_MARK7, ACT_MARK8, ACT_MARK9, ACT_MARK10, ACT_SPAWN, ACT_TP_POINT, ACT_TP_PLACE, ACT_SET_TIME, ACT_GIVE_WEAPON, ACT_PED };
// label: a string id from lang.h, or (vehicle list) text built at run time; arg: extra value for the action;
// num: a number the user changes with left / right (lo..hi in steps of step)
struct Item { int label; int action; bool* toggle; const char* needs[4]; int arg; const wchar_t* text; float* num; float lo, hi, step; };
struct Page { int title; std::vector<Item> items; };

static bool t_god, t_neverWanted, t_keepHealth, t_fly, t_tpGun, t_vehGun, t_sitInSpawned = true, t_stamina, t_ammo, t_armor, t_focus;
static float g_flySpeed = 25.0f;                           // metres per second
static std::vector<Page> g_pages = {
    { S_PAGE_PLAYER, {
        { S_HEALTH_INFO, ACT_HEALTH_INFO, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH" } },
        { S_HEAL, ACT_HEAL, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH", "SET_ENTITY_HEALTH" } },
        { S_KEEP_HEALTH, ACT_NONE, &t_keepHealth, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH", "SET_ENTITY_HEALTH" } },
        { S_GOD, ACT_NONE, &t_god, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH", "SET_ENTITY_HEALTH" } },
        { S_INF_STAMINA, ACT_NONE, &t_stamina, { "PLAYER_PED_ID" } },
        { S_INF_FOCUS, ACT_NONE, &t_focus, { "PLAYER_PED_ID" } },
        { S_INF_ARMOR, ACT_NONE, &t_armor, { "PLAYER_PED_ID" } },
        { S_INF_AMMO, ACT_NONE, &t_ammo, { "PLAYER_PED_ID" } } } },
    { S_PAGE_MOVE, {
        { S_FLY, ACT_NONE, &t_fly, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "SET_ENTITY_COORDS" } },
        { S_FLY_SPEED, ACT_NONE, nullptr, {}, 0, nullptr, &g_flySpeed, 5.0f, 300.0f, 5.0f } } },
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
    { S_PAGE_MODEL, {} },                                      // these three: BuildModelPage, then PublishPedDefs
    { S_PAGE_MODEL_PEOPLE, {} },
    { S_PAGE_MODEL_ANIMALS, {} },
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
static std::vector<std::wstring> g_vehLabels;
static void BuildVehiclePage()
{
    std::vector<std::wstring>& labels = g_vehLabels;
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
    items.push_back({ S_SIT_SPAWNED, ACT_NONE, &t_sitInSpawned, { "PLAYER_PED_ID" } });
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
    for (auto& p : g_pages) if (p.title == S_PAGE_WEAPONS) {
        p.items.push_back({ S_TP_GUN, ACT_NONE, &t_tpGun, { "PLAYER_PED_ID", "SET_ENTITY_COORDS" } });
        p.items.push_back({ S_VEH_GUN, ACT_NONE, &t_vehGun, { "PLAYER_PED_ID" } });
        for (int i = 0; i < n; ++i) p.items.push_back({ S_PAGE_WEAPONS, ACT_GIVE_WEAPON, nullptr, { "PLAYER_PED_ID" }, i, g_weaponLabels[i].c_str() });
    }
}
// ---- ped definitions. Scripts name a ped by a 32-bit "definition" hash; the game keeps them in a registry
// (global 9e2ff18: group count, groups of 16 control bytes + 16 entries of 0x130 bytes; an entry is the hash,
// then at +8 the value: +0 model key, +0x4c tag count, +0x50 tag hashes). The hash is joaat of a short name
// ("lucia", "policemale"); only some names are known, so the rest is listed by its tags and its hash.
// The registry is read once from the script thread and handed to the menu thread (PublishPedDefs).
struct PedDef { UINT32 hash; int group; std::wstring label; };            // group: 0 named, 1 people, 2 animals
static std::vector<PedDef> g_pedDefs;                                     // fixed once g_pedDefsState is 1
static volatile LONG g_pedDefsState;                                      // 0 not read, 1 read, 2 in the menu, -1 not readable
static const struct { const char* name; const wchar_t* shown; } kPedNames[] = {
    { "jason", L"Jason" }, { "lucia", L"Lucia" }, { "ali", L"Ali" }, { "andres", L"Andres" }, { "andresdeleon", L"Andres De Leon" },
    { "baelux", L"Bae-Luxe" }, { "bbt", L"BBT" }, { "boobieike", L"Boobie Ike" }, { "brian", L"Brian" }, { "donnie", L"Donnie" },
    { "drequan", L"Dre'Quan" }, { "dunk", L"Dunk" }, { "dwnply", L"Dwnply" }, { "felipe", L"Felipe" }, { "franciscodelgado", L"Francisco Delgado" },
    { "handler", L"Handler" }, { "hitman", L"Hitman" }, { "isabella", L"Isabella" }, { "kai", L"Kai" }, { "kat", L"Kat" }, { "kenton", L"Kenton" },
    { "leo", L"Leo" }, { "manuel", L"Manuel" }, { "mattia", L"Mattia" }, { "mistermangrove", L"Mister Mangrove" }, { "monty", L"Monty" },
    { "pilotpete", L"Pilot Pete" }, { "randy", L"Randy" }, { "raul", L"Raul" }, { "ray", L"Ray" }, { "roxyrashad", L"Roxy Rashad" }, { "sap", L"Sap" },
    { "tim", L"Tim" }, { "valentina", L"Valentina" }, { "vicki", L"Vicki" }, { "wyman", L"Wyman" }, { "yvonne", L"Yvonne" },
    { "policemale", L"Police (male)" }, { "policefemale", L"Police (female)" }, { "coastguardmale", L"Coast guard (male)" }, { "coastguardfemale", L"Coast guard (female)" },
    { "activewearmale", L"Activewear (male)" }, { "activewearfemale", L"Activewear (female)" }, { "trailerparkmale", L"Trailer park (male)" },
    { "trailerparkfemale", L"Trailer park (female)" }, { "urbanredneckmale", L"Urban redneck (male)" }, { "urbanredneckfemale", L"Urban redneck (female)" },
    { "vicecityphonymale", L"Vice City phony (male)" },
};
static const char* const kPedTags[] = {
    "male", "female", "animal", "police", "activewear", "airboat", "bank", "barber", "basic", "beach", "capri", "casual", "city", "coastguard",
    "construction", "criminal", "cuban", "deli", "deprecated", "dispatch", "dj", "driver", "feral", "finalchapter", "fire", "fishing", "general",
    "golfcourse", "guard", "guardiabrothers", "host", "keylento", "kingfishers", "koltandassociates", "legendary", "lifeguard", "local", "longarm",
    "melee", "military", "nightclub", "party", "patriot", "pistol", "player", "prison", "rare", "rifle", "rock", "san4san", "shootingrange",
    "shotgun", "sniper", "snowbird", "swimwear", "tactical", "tollbooth", "trailerpark", "urbanredneck", "vicecityphony", "worker",
};
struct RawPedDef { UINT32 hash; UINT32 tagCount; UINT32 tags[8]; };
static const int RAW_PED_MAX = 16384;
static RawPedDef g_rawPeds[RAW_PED_MAX];
static int ReadPedRegistryGuarded(UINT8* base)                             // memory reads only
{
    int n = 0;
    __try {
        UINT8* reg = *(UINT8**)(base + 0x9e2ff18);
        if (!reg) return -1;
        UINT32 groupCount = *(UINT32*)reg; UINT8* groups = *(UINT8**)(reg + 8);
        if (!groups || !groupCount || groupCount > 4096 || (groupCount & (groupCount - 1))) return -2;
        for (UINT32 g = 0; g < groupCount && n < RAW_PED_MAX; ++g) {
            UINT8* grp = groups + (size_t)g * 0x1310;
            for (int i = 0; i < 16 && n < RAW_PED_MAX; ++i) {
                if (grp[i] & 0x80) continue;                                // empty slot
                UINT8* e = grp + 0x10 + i * 0x130;
                RawPedDef& r = g_rawPeds[n];
                r.hash = *(UINT32*)e; r.tagCount = 0;
                if (!r.hash || !*(UINT64*)(e + 8)) continue;                // no model key: nothing to make
                UINT32 tc = *(UINT32*)(e + 8 + 0x4c); UINT32* tp = *(UINT32**)(e + 8 + 0x50);
                if (tp && tc && tc < 64) { r.tagCount = tc < 8 ? tc : 8; memcpy(r.tags, tp, r.tagCount * 4); }
                ++n;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -3; }
    return n;
}
static bool PedSupported(UINT8* base);
static UINT32 Joaat(const char* s);
static void ReadPedDefs()                                                  // script thread, once the game runs scripts
{
    if (g_pedDefsState) return;
    ShviStatus st = { sizeof(ShviStatus) }; shviGetStatus(&st);
    UINT8* base = (UINT8*)st.gameBase;
    int n = PedSupported(base) ? ReadPedRegistryGuarded(base) : -100;
    char line[100]; sprintf(line, "player model: %d ped definitions read", n); shviLog(line);
    if (n <= 0) { InterlockedExchange(&g_pedDefsState, -1); return; }
    const int nameCount = (int)(sizeof kPedNames / sizeof kPedNames[0]), tagCount = (int)(sizeof kPedTags / sizeof kPedTags[0]);
    std::vector<UINT32> nameHash(nameCount), tagHash(tagCount);
    for (int i = 0; i < nameCount; ++i) nameHash[i] = Joaat(kPedNames[i].name);
    for (int i = 0; i < tagCount; ++i) tagHash[i] = Joaat(kPedTags[i]);
    g_pedDefs.reserve(n);
    for (int k = 0; k < n; ++k) {
        const RawPedDef& r = g_rawPeds[k];
        PedDef d; d.hash = r.hash; d.group = 1;
        int named = -1; for (int i = 0; i < nameCount; ++i) if (nameHash[i] == r.hash) named = i;
        std::wstring kind, tags;
        for (UINT32 t = 0; t < r.tagCount; ++t)
            for (int i = 0; i < tagCount; ++i) if (tagHash[i] == r.tags[t]) {
                if (i == 2) d.group = 2;
                std::string a = kPedTags[i]; std::wstring w(a.begin(), a.end());
                if (i < 3) { if (kind.empty()) { w[0] -= 32; kind = w; } }
                else { if (!tags.empty()) tags += L", "; tags += w; }
            }
        wchar_t id[16]; swprintf(id, 16, L"%08X", r.hash);
        if (named >= 0) { d.group = 0; d.label = kPedNames[named].shown; }
        else {
            d.label = kind.empty() ? L"?" : kind;
            if (!tags.empty()) d.label += L" · " + tags;
            d.label += L" · "; d.label += id;
        }
        g_pedDefs.push_back(d);
    }
    std::stable_sort(g_pedDefs.begin(), g_pedDefs.end(), [](const PedDef& a, const PedDef& b) { return a.group != b.group ? a.group < b.group : a.label < b.label; });
    InterlockedExchange(&g_pedDefsState, 1);
}
static void BuildModelPage()                                               // at load: only what needs no game data
{
    for (auto& p : g_pages) {
        if (p.title == S_PAGE_MODEL) p.items.push_back({ S_MODEL_BACK, ACT_PED, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "SET_ENTITY_COORDS" }, -1 });
        if (p.title == S_PAGE_MODEL_PEOPLE || p.title == S_PAGE_MODEL_ANIMALS) p.items.push_back({ S_MODEL_LOADING, ACT_NONE, nullptr, {} });
    }
}
static void PublishPedDefs()                                               // menu thread: put the list that was read into the pages
{
    if (InterlockedCompareExchange(&g_pedDefsState, 2, 1) != 1) return;
    for (size_t pi = 0; pi < g_pages.size(); ++pi) {
        Page& p = g_pages[pi];
        int group = p.title == S_PAGE_MODEL ? 0 : p.title == S_PAGE_MODEL_PEOPLE ? 1 : p.title == S_PAGE_MODEL_ANIMALS ? 2 : -1;
        if (group < 0) continue;
        std::vector<Item> items;
        if (group == 0) items.push_back(p.items[0]);
        for (int i = 0; i < (int)g_pedDefs.size(); ++i) if (g_pedDefs[i].group == group)
            items.push_back({ p.title, ACT_PED, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING" }, i, g_pedDefs[i].label.c_str() });
        if (items.empty()) continue;
        if (g_page == (LONG)pi) g_sel = 0;
        p.items.swap(items);
    }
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
// What to do with a vehicle once the game has made it: sit in it (menu) or throw it (vehicle gun).
struct Arrival { int request; int kind; float vel[3]; Entity ref; bool done; DWORD at; };
static std::vector<Arrival> g_arrivals; static SRWLOCK g_arrivalLock = SRWLOCK_INIT;
static bool g_refKnown;                                    // 2a6520 (entity object -> script reference) checked
static void SpawnDone(void* ctx, int id, void* entity)
{
    char l[160]; sprintf(l, "spawn callback: request %d created entity %p", id, entity); shviLog(l);
    g_lastEntity = entity; InterlockedIncrement(&g_cbDone);
    // Entity object -> the 16-byte reference scripts use; the game's own completion makes the same call.
    Entity ref = { 0, 0 };
    if (entity && g_refKnown) ((void (*)(void*, Entity*, int))(g_gameBase + 0x2a6520))(entity, &ref, 2);
    AcquireSRWLockExclusive(&g_arrivalLock);
    Arrival* hit = nullptr;
    for (auto& a : g_arrivals) if (!a.done && a.request == id) { hit = &a; break; }
    if (!hit) for (auto& a : g_arrivals) if (!a.done) { hit = &a; break; }
    if (hit) { hit->ref = ref; hit->done = true; hit->at = GetTickCount(); }
    ReleaseSRWLockExclusive(&g_arrivalLock);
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
    static const UINT8 sigRef[] = { 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38, 0xC5, 0xF8, 0x57, 0xC0, 0x48, 0x89, 0xD6 };   // 2a6520
    g_refKnown = !memcmp(base + 0x2a6520, sigRef, sizeof sigRef);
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

// ---- player model: make a ped of another model and hand the player over to it (experimental).
// The game has no "set player model". What it has is the switch between its playable characters; the native
// behind that (0AB768C90340657C: player index, ped, 0, 1, 1) makes any ped the player's ped. So: ask the ped
// manager for a ped of the wanted model (c4ff40 with our own callbacks, as for vehicles), then switch to it.
// The player's own ped stays in the world and is switched back to on request or when the new one dies.
// All of this was read from the code of title build 930.048.020 and is checked before use.
// While another model is played the game does not know which story character is active: switch back before
// saving or starting a mission.
static const UINT64 kChangePlayerPed = 0x0AB768C90340657Cull;
static const UINT64 kDeleteEntity = 0xC9AB631CDA6A22BDull;     // (Entity* slot)
struct alignas(16) PedPlace { float pos[4]; UINT32 modelIdx; float heading; UINT32 pad[2]; };
struct alignas(16) PedDesc { UINT8 raw[0x200]; };
struct alignas(16) PedMatrix { float m[16]; };
static UINT32 g_pedOwner;
static struct { volatile LONG state; Entity ref; DWORD at; } g_pedMade;   // state: 1 asked, 2 made, 3 failed
static Entity g_ownPed, g_tempPed; static bool g_swapped; static int g_pedIndex;

static void PedRegisterGuarded(void* ped, Entity* ref)
{
    __try {                                                // hand the ped to the calling script, as the game's completion does
        Entity own = { 0, 0 };
        ((void (*)(Entity*, void*, UINT32, UINT32, int, int))(g_gameBase + 0x1933520))(&own, ped, g_pedOwner, 0xFFFFFFFF, 0, 0);
        if (own.valid()) *ref = own;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void PedDone(void**, int, void* ped)
{
    Entity ref = { 0, 0 };
    if (ped) { ((void (*)(void*, Entity*, int))(g_gameBase + 0x2a6520))(ped, &ref, 2); PedRegisterGuarded(ped, &ref); }
    g_pedMade.ref = ref; g_pedMade.at = GetTickCount();
    InterlockedExchange(&g_pedMade.state, ref.valid() ? 2 : 3);
}
static void PedFail(void**, int) { InterlockedExchange(&g_pedMade.state, 3); }
static bool PedCond(void**, int) { return true; }
static bool PedSupported(UINT8* base)
{
    static const UINT8 sigRequest[] = { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x78 };   // c4ff40
    static const UINT8 sigDesc[]    = { 0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x20, 0x31, 0xFF, 0x48, 0x89 };   // 9ac2e0
    static const UINT8 sigPlace[]   = { 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x68, 0xC5, 0x78, 0x29, 0x4C, 0x24, 0x50, 0xC5 };   // 4bed600
    static const UINT8 sigCopy[]    = { 0x48, 0x85, 0xC9, 0x74, 0x06, 0x48, 0x8B, 0x02, 0x48, 0x89, 0x01, 0xC3 };                           // 1167b0
    static const UINT8 sigDef[]     = { 0x56, 0x48, 0x8B, 0x05 };                                                                           // 1a3430
    static const UINT8 sigRef[]     = { 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38, 0xC5, 0xF8, 0x57, 0xC0, 0x48, 0x89, 0xD6 };   // 2a6520
    return base && !memcmp(base + 0xc4ff40, sigRequest, sizeof sigRequest) && !memcmp(base + 0x9ac2e0, sigDesc, sizeof sigDesc)
        && !memcmp(base + 0x4bed600, sigPlace, sizeof sigPlace) && !memcmp(base + 0x1167b0, sigCopy, sizeof sigCopy)
        && !memcmp(base + 0x1a3430, sigDef, sizeof sigDef) && !memcmp(base + 0x2a6520, sigRef, sizeof sigRef);
}
// Returns the request id (>= 0); -1 refused by the game, -2 the game has no such ped, -3 placement refused,
// -4 no script thread, -8 a fault inside the game, -100 unknown game build.
static int RequestPed(UINT32 defHash, float x, float y, float z, float headingRad)
{
    ShviStatus st = { sizeof(ShviStatus) }; shviGetStatus(&st);
    UINT8* base = (UINT8*)st.gameBase;
    if (!PedSupported(base)) return -100;
    g_gameBase = base;
    auto lockEnter = (void (*)(void*))(base + 0x4b40);
    auto lockLeave = (void (*)(void*))(base + 0x4d9dab0);
    void* nativeLock = base + 0xaad44e0;
    int result = -9;
    lockEnter(nativeLock);
    __try {
        UINT64* def = ((UINT64* (*)(UINT32))(base + 0x1a3430))(defHash);
        UINT64 key = def ? *def : 0;
        if (!key) result = -2;
        else {
            alignas(16) float pos[4] = { x, y, z, 0 };
            static PedPlace place; memset(&place, 0, sizeof place); place.modelIdx = 0x3fffff;
            bool placed = ((bool (*)(const float*, bool, UINT64, float, PedPlace*, bool))(base + 0x4bed600))(pos, false, key, headingRad, &place, false);
            int sid = 0; ((void (*)(int*))(base + 0x4f61e80))(&sid);
            UINT8* thread = sid ? ((UINT8* (*)(int))(base + 0x4f61f30))(sid) : nullptr;
            if (!placed) result = -3;
            else if (!thread) result = -4;
            else {
                float h = place.heading, s = sinf(h), c = cosf(h);
                static PedMatrix mat;
                float rows[16] = { c, s, 0, 0,  -s, c, 0, 0,  0, 0, 1, 0,  place.pos[0], place.pos[1], place.pos[2], place.pos[3] };
                memcpy(mat.m, rows, sizeof rows);
                static PedDesc d; memset(&d, 0, sizeof d);
                ((void (*)(void*, UINT32*, void*))(base + 0x9ac2e0))(&d, &place.modelIdx, &mat);
                *(UINT16*)(d.raw + 0) = 1; *(UINT32*)(d.raw + 4) = 7; d.raw[8] = 6;
                d.raw[0x60] = 0; d.raw[0x61] = 1; d.raw[0x62] = 0; d.raw[0x63] = 1; d.raw[0x64] = 1; d.raw[0x6d] = 1; d.raw[0x73] = 1;
                *(UINT32*)(d.raw + 0xa0) = defHash;
                g_pedOwner = *(UINT32*)(thread + 0x348);
                *(UINT32*)(d.raw + 0x154) = g_pedOwner; *(UINT32*)(d.raw + 0x158) = 0;
                static void* ctx; static UINT8 zero[32];
                static Closure done, fail, cond;
                done = { &ctx, (void*)PedDone, base + 0x1167b0, base + 0x4380 };
                fail = { &ctx, (void*)PedFail, base + 0x1167b0, base + 0x4380 };
                cond = { &ctx, (void*)PedCond, base + 0x1167b0, base + 0x4380 };
                InterlockedExchange(&g_pedMade.state, 1); g_pedMade.at = GetTickCount();
                result = ((int (*)(Closure*, Closure*, Closure*, void*, UINT16, void*))(base + 0xc4ff40))(&done, &fail, &cond, &d, 1, zero);
                if (result < 0) { result = -1; InterlockedExchange(&g_pedMade.state, 0); }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { result = -8; InterlockedExchange(&g_pedMade.state, 0); }
    lockLeave(nativeLock);
    return result;
}
static bool SwitchTo(Entity ped) { return shviNativeExists(kChangePlayerPed) && invoke<int>(kChangePlayerPed, 0, ped, 0, 1, 1) & 0xFF; }
static void DeletePed(Entity* e)
{
    if (e->valid() && shviNativeExists(kDeleteEntity)) invokeVoid(kDeleteEntity, (UINT64)e);
    *e = { 0, 0 };
}
// The story character a ped is (0x072B3FF4 Jason, 0xD058819F Lucia), 0 for any other ped.
static const UINT64 kPedCharacter = 0xE14D40F7F7B2B95Dull, kPlayerOfPed = 0xC2AFEF69CD5E1C47ull, kCharacterPed = 0xCFF4391AEED220A9ull;
static UINT32 g_ownChar; static DWORD g_swappedAt;
static UINT32 CharacterOf(Entity ped)
{
    if (!shviNativeExists(kPedCharacter)) return 0;
    UINT32 c = shviNativeExists(kPlayerOfPed) ? invoke<UINT32>(kPedCharacter, invoke<Entity>(kPlayerOfPed, ped)) : 0;
    return c ? c : invoke<UINT32>(kPedCharacter, ped);
}
// The handle kept from before the switch stops working once the game has moved the player away from that ped,
// so the own ped is asked for again by its character; the kept handle is only the last resort.
static Entity OwnPedNow()
{
    if (shviNativeExists(kCharacterPed)) {
        const UINT32 tries[] = { g_ownChar, 0x072B3FF4u, 0xD058819Fu };
        for (UINT32 c : tries) if (c) { Entity e = invoke<Entity>(kCharacterPed, (DWORD)c); if (e.valid()) return e; if (c == g_ownChar) break; }
    }
    return g_ownPed;
}
static void BackToOwnPed(bool tell)
{
    Entity now = Player();
    if (!g_swapped && (!now.valid() || CharacterOf(now))) { if (tell) Toast(T(S_T_MODEL_OWN)); return; }   // also after a reload of the mod
    Entity own = OwnPedNow();
    if (now.valid() && own.valid()) { Vector3 v = Coords(now); SetCoords(own, v.x, v.y, v.z); }
    bool ok = own.valid() && SwitchTo(own);
    char line[160]; sprintf(line, "player model: back to own ped (character %08X, ped %llX:%llX) -> %d", g_ownChar, (UINT64)own.type, (UINT64)own.id, ok); shviLog(line);
    if (!ok) { Toast(T(S_T_MODEL_FAIL), 6000); return; }
    g_swapped = false; g_ownPed = own;
    if (!g_tempPed.valid()) g_tempPed = now;
    DeletePed(&g_tempPed);
    Toast(T(S_T_MODEL_BACK));
}
// Runs every frame while a ped is being made or another model is played.
static void ModelTick(Entity ped)
{
    wchar_t b[200];
    LONG st = g_pedMade.state;
    if (st == 3 || (st == 1 && GetTickCount() - g_pedMade.at > 20000)) { InterlockedExchange(&g_pedMade.state, 0); Toast(T(S_T_MODEL_FAIL), 6000); }
    else if (st == 2 && GetTickCount() - g_pedMade.at > 600) {
        InterlockedExchange(&g_pedMade.state, 0);
        Entity made = g_pedMade.ref, old = g_tempPed;
        if (!g_swapped) { g_ownPed = ped; UINT32 c = CharacterOf(ped); if (c) g_ownChar = c; }
        bool ok = SwitchTo(made);
        char line[160]; sprintf(line, "player model: switch to %08X -> %d", g_pedDefs[g_pedIndex].hash, ok); shviLog(line);
        if (ok) {
            g_swapped = true; g_tempPed = made; g_swappedAt = GetTickCount();
            DeletePed(&old);                                // the model played before this one
            swprintf(b, 200, T(S_T_MODEL_ON), g_pedDefs[g_pedIndex].label.c_str()); Toast(b, 12000);
        } else { DeletePed(&made); Toast(T(S_T_MODEL_FAIL), 6000); }
    }
    if (g_swapped) {
        static DWORD last;
        if (GetTickCount() - last > 250 && GetTickCount() - g_swappedAt > 2000 && N("GET_ENTITY_HEALTH") && N("SET_ENTITY_HEALTH")) {
            last = GetTickCount();
            Entity cur = Player(), own = OwnPedNow();              // not the handles from before the switch
            if (cur.valid() && invoke<int>(N("GET_ENTITY_HEALTH"), cur) <= 0) { BackToOwnPed(false); return; }   // the played ped died
            if (own.valid()) {                                     // the waiting own ped must survive
                int hp = invoke<int>(N("GET_ENTITY_HEALTH"), own), max = MaxHealth(own, hp);
                if (hp > 0 && hp < max) SetHealth(own, max);
            }
        }
    }
}

static int g_gunVehicle = -1;                              // what the vehicle gun fires: the last vehicle picked from the list
static void Expect(int request, int kind, const float* vel)
{
    Arrival a = {}; a.request = request; a.kind = kind; a.at = GetTickCount();
    if (vel) { a.vel[0] = vel[0]; a.vel[1] = vel[1]; a.vel[2] = vel[2]; }
    AcquireSRWLockExclusive(&g_arrivalLock);
    if (g_arrivals.size() > 64) g_arrivals.erase(g_arrivals.begin());
    g_arrivals.push_back(a);
    ReleaseSRWLockExclusive(&g_arrivalLock);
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
        const wchar_t* name = g_vehLabels[arg].c_str();
        // spec hash -> the 64-bit model key the game itself passes to the create request
        UINT64 model = invoke<UINT64>(0x745232A5EAF4CDBFull, (DWORD)Joaat(spec));
        int known = model ? invoke<int>(0x53852E42645E00E9ull, model) & 0xFF : 0;
        if (!model) { swprintf(b, 160, T(S_T_NO_MODEL), name); Toast(b); break; }
        Vector3 v = Coords(ped);
        float h = invoke<float>(N("GET_ENTITY_HEADING"), ped) * 3.14159265f / 180.0f;
        int req = SpawnVehicle(model, v.x - sinf(h) * 6.0f, v.y + cosf(h) * 6.0f, v.z + 0.5f, h);
        g_gunVehicle = arg;
        if (req > 0 && t_sitInSpawned) Expect(req, 0, nullptr);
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
    case ACT_PED: {
        if (arg < 0) { BackToOwnPed(true); break; }
        if (g_pedMade.state || arg >= (int)g_pedDefs.size()) break;   // one at a time
        if (!shviNativeExists(kChangePlayerPed)) { Toast(T(S_T_NOT_MAPPED)); break; }
        Vector3 v = Coords(ped);
        float h = invoke<float>(N("GET_ENTITY_HEADING"), ped) * 3.14159265f / 180.0f;
        g_pedIndex = arg;
        int req = RequestPed(g_pedDefs[arg].hash, v.x - sinf(h) * 1.5f, v.y + cosf(h) * 1.5f, v.z, h);
        char line[200]; sprintf(line, "player model: request %08X -> %d", g_pedDefs[arg].hash, req); shviLog(line);
        if (req == -100) Toast(T(S_T_UNKNOWN_BUILD));
        else if (req < 0) { swprintf(b, 160, T(S_T_MODEL_NO), g_pedDefs[arg].label.c_str(), -req); Toast(b, 6000); }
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

// ------------------------------------------------------------------------------------------ fly mode and guns
static volatile LONG g_focus;                              // the game window has the keyboard (set by the overlay thread)
static bool Key(int vk) { return g_focus && (GetAsyncKeyState(vk) & 0x8000) != 0; }
static const UINT64 kVehiclePedIsIn = 0x1BAF6545A8D34CFDull;   // (ped) -> vehicle, zero when on foot
static const UINT64 kWarpIntoSeat   = 0xEE3A097B6582F6EBull;   // (ped, vehicle, int seat): -1 = driver
static const UINT64 kSetHeading     = 0xBA3B9AE430D463F9ull;   // (Entity, float radians)
static const UINT64 kSetVelocity    = 0x6C024422F1CAC1EAull;   // (Entity, Vector3); read from the code, not recorded
static const UINT64 kCamPos = 0x13D4BE90ACAD1FDAull, kCamRot = 0x7A22D9359FD97A42ull;   // () -> Vector3; (int order) -> Vector3 radians

// The camera on screen: rows right / forward / up / position. The game keeps this frame at a02cf40 (title
// build 930.048.020, checked through the functions next to it); on another build the natives give position
// and rotation, and the rows are rebuilt from pitch and yaw.
struct CamFrame { float right[3], fwd[3], up[3], pos[3]; };
static bool ReadCamMemory(UINT8* base, CamFrame* c)
{
    __try {
        const float* m = (const float*)(base + 0xa02cf40);
        for (int i = 0; i < 3; ++i) { c->right[i] = m[i]; c->fwd[i] = m[4 + i]; c->up[i] = m[8 + i]; c->pos[i] = m[12 + i]; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    float len = c->fwd[0] * c->fwd[0] + c->fwd[1] * c->fwd[1] + c->fwd[2] * c->fwd[2];
    return len > 0.98f && len < 1.02f && (c->pos[0] != 0 || c->pos[1] != 0);
}
static bool ReadCam(CamFrame* c)
{
    static int known = -1; static UINT8* base;
    if (known < 0) {
        ShviStatus st = { sizeof(ShviStatus) }; shviGetStatus(&st);
        base = (UINT8*)st.gameBase;
        static const UINT8 sigNative[] = { 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xB0, 0x08, 0x00, 0x00 };   // 4ab82c0
        if (base) known = !memcmp(base + 0x4ab82c0, sigNative, sizeof sigNative);
    }
    if (known == 1 && ReadCamMemory(base, c)) return true;
    if (!shviNativeExists(kCamPos) || !shviNativeExists(kCamRot)) return false;
    Vector3 pos = invoke<Vector3>(kCamPos), rot = invoke<Vector3>(kCamRot, 2);
    if (pos.x == 0 && pos.y == 0 && pos.z == 0) return false;
    float sx = sinf(rot.x), cx = cosf(rot.x), sz = sinf(rot.z), cz = cosf(rot.z);
    c->fwd[0] = -sz * cx; c->fwd[1] = cz * cx; c->fwd[2] = sx;
    c->right[0] = cz; c->right[1] = sz; c->right[2] = 0;
    c->up[0] = c->right[1] * c->fwd[2] - c->right[2] * c->fwd[1];
    c->up[1] = c->right[2] * c->fwd[0] - c->right[0] * c->fwd[2];
    c->up[2] = c->right[0] * c->fwd[1] - c->right[1] * c->fwd[0];
    c->pos[0] = pos.x; c->pos[1] = pos.y; c->pos[2] = pos.z;
    return true;
}
static void Stop(Entity e)
{
    if (shviNativeExists(kSetVelocity)) { Vector3 zero = { 0, 0, 0, 0 }; invokeVoid(kSetVelocity, e, zero); }
}

// Fly mode: the player (or the vehicle the player sits in) is put where the keys say, every frame, along
// the direction the camera looks. The game's own movement is overridden, so walls do not stop it.
static DWORD g_fallGuardUntil;                             // after flying: health is kept full while landing
static bool g_flying;
static void FlyTick(Entity ped, float dt)
{
    static Entity target; static float pos[3];
    if (!t_fly) {
        if (g_flying) { g_flying = false; g_fallGuardUntil = GetTickCount() + 8000; Toast(T(S_T_FLY_OFF)); }
        return;
    }
    Entity e = ped;
    if (shviNativeExists(kVehiclePedIsIn)) { Entity v = invoke<Entity>(kVehiclePedIsIn, ped); if (v.valid()) e = v; }
    if (!g_flying || e.id != target.id || e.type != target.type) {
        Vector3 c = Coords(e); pos[0] = c.x; pos[1] = c.y; pos[2] = c.z; target = e;
        if (!g_flying) Toast(T(S_T_FLY_ON), 9000);
        g_flying = true;
    }
    CamFrame c;
    if (!ReadCam(&c)) return;
    float f = (Key('W') ? 1.0f : 0.0f) - (Key('S') ? 1.0f : 0.0f), r = (Key('D') ? 1.0f : 0.0f) - (Key('A') ? 1.0f : 0.0f);
    float u = (Key(VK_SPACE) ? 1.0f : 0.0f) - (Key(VK_CONTROL) ? 1.0f : 0.0f);
    float step = g_flySpeed * (Key(VK_SHIFT) ? 4.0f : 1.0f) * (Key(VK_MENU) ? 0.2f : 1.0f) * dt;
    for (int i = 0; i < 3; ++i) pos[i] += (c.fwd[i] * f + c.right[i] * r) * step;
    pos[2] += u * step;
    SetCoords(e, pos[0], pos[1], pos[2]);
    Stop(e);
    if (shviNativeExists(kSetHeading)) invokeVoid(kSetHeading, e, atan2f(-c.fwd[0], c.fwd[1]));
}

// Vehicles the game has finished making for us (see SpawnDone).
struct Thrown { Entity ref; Vector3 vel; int ticks; };
static std::vector<Thrown> g_thrown;
static bool ArrivalsWaiting()
{
    AcquireSRWLockShared(&g_arrivalLock); bool any = !g_arrivals.empty(); ReleaseSRWLockShared(&g_arrivalLock);
    return any || !g_thrown.empty();
}
static void ArrivalsTick(Entity ped)
{
    Arrival todo[8]; int n = 0; DWORD now = GetTickCount();
    AcquireSRWLockExclusive(&g_arrivalLock);
    for (size_t i = 0; i < g_arrivals.size();) {
        Arrival& a = g_arrivals[i];
        bool ready = a.done && now - a.at >= (a.kind == 0 ? 250u : 0u);
        if (ready && n < 8) { todo[n++] = a; g_arrivals.erase(g_arrivals.begin() + i); }
        else if (!a.done && now - a.at > 30000) g_arrivals.erase(g_arrivals.begin() + i);
        else ++i;
    }
    ReleaseSRWLockExclusive(&g_arrivalLock);
    for (int i = 0; i < n; ++i) {
        if (!todo[i].ref.valid()) continue;
        if (todo[i].kind == 0) { if (shviNativeExists(kWarpIntoSeat)) invokeVoid(kWarpIntoSeat, ped, todo[i].ref, -1); }
        else g_thrown.push_back({ todo[i].ref, { todo[i].vel[0], todo[i].vel[1], todo[i].vel[2], 0 }, 8 });
    }
    for (size_t i = 0; i < g_thrown.size();) {
        if (shviNativeExists(kSetVelocity)) invokeVoid(kSetVelocity, g_thrown[i].ref, g_thrown[i].vel);
        if (--g_thrown[i].ticks <= 0) g_thrown.erase(g_thrown.begin() + i); else ++i;
    }
}

// Where the player is aiming: a ray from the camera through the middle of the screen, cast with the game's
// own line test (start C22B06F181160A27, result AEF704E212175383: both recorded from the game). The result
// comes a frame or two later and a started test must be read until it ends, or its slot stays taken.
static const UINT64 kProbeStart = 0xC22B06F181160A27ull;   // (Vector3 from, Vector3 to, int flags, Entity ignore, int options) -> handle
static const UINT64 kProbeResult = 0xAEF704E212175383ull;  // (handle, int* hit, Vector3* end, Vector3* normal, Entity* entity, bool) -> 0 gone, 1 running, 2 done
static int g_probe; static DWORD g_probeAt;
static void ProbeTick(Entity ped)
{
    if (!g_probe) return;
    struct alignas(16) Out { Vector3 end, normal; Entity ent; int hit; };       // the game stores the vectors aligned
    static Out o; memset(&o, 0, sizeof o);
    int st = invoke<int>(kProbeResult, g_probe, (UINT64)&o.hit, (UINT64)&o.end, (UINT64)&o.normal, (UINT64)&o.ent, false);
    if (st == 1 && GetTickCount() - g_probeAt < 3000) return;
    g_probe = 0;
    if (st == 2 && o.hit) SetCoords(ped, o.end.x + o.normal.x * 0.6f, o.end.y + o.normal.y * 0.6f, o.end.z + o.normal.z * 0.6f + 1.0f);
    else Toast(T(S_T_NO_AIM), 2500);
}

// The guns act when the player fires while aiming (right mouse button held, left pressed).
static void GunTick(Entity ped)
{
    static bool wasFire; static DWORD lastVehicle;
    bool aim = Key(VK_RBUTTON), fire = Key(VK_LBUTTON), edge = fire && !wasFire;
    wasFire = fire;
    ProbeTick(ped);
    if (!aim || !fire || (!t_tpGun && !t_vehGun)) return;
    CamFrame c;
    if (!ReadCam(&c)) return;
    DWORD now = GetTickCount();
    if (t_vehGun && now - lastVehicle > 400) {
        lastVehicle = now;
        const int count = (int)(sizeof g_vehicleSpecs / sizeof g_vehicleSpecs[0]);
        if (g_gunVehicle < 0) for (int i = 0; i < count; ++i) if (!strcmp(g_vehicleSpecs[i], "ganado_base_spec")) g_gunVehicle = i;
        if (g_gunVehicle < 0) g_gunVehicle = 0;
        UINT64 model = invoke<UINT64>(0x745232A5EAF4CDBFull, (DWORD)Joaat(g_vehicleSpecs[g_gunVehicle]));
        if (model) {
            Vector3 me = Coords(ped);
            // in front of the player, on the line the camera looks along
            float x = me.x + c.fwd[0] * 6.0f, y = me.y + c.fwd[1] * 6.0f, z = me.z + 1.0f + c.fwd[2] * 6.0f;
            float vel[3] = { c.fwd[0] * 70.0f, c.fwd[1] * 70.0f, c.fwd[2] * 70.0f };
            int req = SpawnVehicle(model, x, y, z, atan2f(-c.fwd[0], c.fwd[1]));
            if (req > 0) Expect(req, 1, vel);
            else if (req == -100) { Toast(T(S_T_UNKNOWN_BUILD)); t_vehGun = false; }
        }
    }
    if (t_tpGun && edge) {
        if (!shviNativeExists(kProbeStart) || !shviNativeExists(kProbeResult)) { Toast(T(S_T_NOT_MAPPED)); t_tpGun = false; }
        else if (!g_probe) {
            Vector3 from = { c.pos[0] + c.fwd[0], c.pos[1] + c.fwd[1], c.pos[2] + c.fwd[2], 0 };
            Vector3 to = { c.pos[0] + c.fwd[0] * 1500.0f, c.pos[1] + c.fwd[1] * 1500.0f, c.pos[2] + c.fwd[2] * 1500.0f, 0 };
            g_probe = invoke<int>(kProbeStart, from, to, 0x117, ped, 7);       // 0x101 is what the game passes; + vehicles, peds, objects
            g_probeAt = GetTickCount();
            if (!g_probe) Toast(T(S_T_NO_AIM), 2500);
        }
    }
}

// ---- the "infinite" toggles: every 250 ms the value is put back to full.
// Invincibility: "cannot be damaged" (46F179E0F2F92ADD, read from the code) plus all damage proofs
// (9076F4470511F663, recorded: the game clears them at every load, so they are set again each time).
// Stamina: 76405DE098A97F2F(ped, 1.0) is what the game itself calls at load; oxygen 16CA1E254AE061BD(0, 100).
// Armour: six pools on the ped (they exist only while an armour garment is worn), each put back to its maximum.
// Ammo: the ammunition the ped carries is topped up per type; the clip in the weapon is still reloaded.
static const UINT64 kCanBeDamaged = 0x46F179E0F2F92ADDull, kSetProofs = 0x9076F4470511F663ull;
static const UINT64 kRestoreStamina = 0x76405DE098A97F2Full, kSetOxygen = 0x16CA1E254AE061BDull;
static const UINT64 kArmour = 0x8A0D044446E8FB87ull, kArmourMax = 0x9B2B5774602469A3ull, kSetArmour = 0xD4074D363491668Full;
static const UINT64 kAmmo = 0xAA86B93EC62DDFCEull, kSetAmmo = 0xEE189281A02E1E0Full;
static const char* const g_ammoTypes[] = { "ammo_pistol", "ammo_revolver", "ammo_smg", "ammo_rifle", "ammo_marksman", "ammo_shotgun", "ammo_sniper", "ammo_mg",
    "ammo_minigun", "ammo_sporting", "ammo_launched_grenade", "ammo_launched_rpg", "ammo_launched_homing", "ammo_launched_spear", "ammo_thrown_grenade", "ammo_molotov" };
static void CheatsTick(Entity ped)
{
    static bool godWas; static int most[sizeof g_ammoTypes / sizeof g_ammoTypes[0]];
    bool canGod = shviNativeExists(kCanBeDamaged) && shviNativeExists(kSetProofs);
    if (t_god) {
        if (canGod) { invokeVoid(kCanBeDamaged, ped, false); invokeVoid(kSetProofs, ped, 0xFF, false); }
        int hp = invoke<int>(N("GET_ENTITY_HEALTH"), ped), max = MaxHealth(ped, hp);
        if (hp > 0 && hp < max) SetHealth(ped, max);
        godWas = true;
    } else if (godWas) {
        godWas = false;
        if (canGod) { invokeVoid(kCanBeDamaged, ped, true); invokeVoid(kSetProofs, ped, 0, false); }
    }
    // Focus is the ped's special ability in slot 0; this is the refill the game itself makes at every load:
    // (ped, slot, fraction of a full meter to add, 0, false). It adds up to what is missing.
    if (t_focus && shviNativeExists(0x8C63A2329E25363Cull)) invokeVoid(0x8C63A2329E25363Cull, ped, 0, 1.0f, 0, false);
    if (t_stamina) {
        if (shviNativeExists(kRestoreStamina)) invokeVoid(kRestoreStamina, ped, 1.0f);
        if (shviNativeExists(kSetOxygen)) invokeVoid(kSetOxygen, 0, 100.0f);
    }
    if (t_armor && shviNativeExists(kArmour) && shviNativeExists(kArmourMax) && shviNativeExists(kSetArmour)) {
        for (int pool = 0; pool < 6; ++pool) {
            float max = invoke<float>(kArmourMax, ped, pool), cur = invoke<float>(kArmour, ped, pool);
            if (max > 0.0f && max < 100000.0f && cur >= 0.0f && cur < max) invokeVoid(kSetArmour, ped, max, pool, false);
        }
    }
    if (t_ammo && shviNativeExists(kAmmo) && shviNativeExists(kSetAmmo)) {
        for (int i = 0; i < (int)(sizeof g_ammoTypes / sizeof g_ammoTypes[0]); ++i) {
            DWORD type = Joaat(g_ammoTypes[i]);
            int have = invoke<int>(kAmmo, ped, type);
            if (have <= 0 || have > 9999) continue;                      // a type the player does not carry is left alone
            if (have > most[i]) most[i] = have;
            int want = most[i] < 60 ? 60 : most[i];
            if (have < want) invokeVoid(kSetAmmo, ped, type, want, (DWORD)0xBC9403C8);   // reason "Pickup", as the game's own pickups
        }
    }
}

static void ScriptMain()
{
    LoadNatives();
    DWORD lastKeep = 0, lastWanted = 0, lastCheats = 0; bool cheatsWere = false;
    LARGE_INTEGER freq, prev; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&prev);
    for (;;) {
        LARGE_INTEGER nowT; QueryPerformanceCounter(&nowT);
        float dt = (float)((nowT.QuadPart - prev.QuadPart) / (double)freq.QuadPart); prev = nowT;
        if (dt > 0.1f) dt = 0.1f;
        int a = InterlockedExchange(&g_pending, 0);
        if (!g_pedDefsState && N("PLAYER_PED_ID") && Player().valid()) ReadPedDefs();
        if (a) DoAction(a, g_pendingArg);
        if ((t_fly || g_flying || t_tpGun || t_vehGun || g_pedMade.state || g_swapped || g_probe || ArrivalsWaiting()) && N("PLAYER_PED_ID") && N("GET_ENTITY_COORDS") && N("SET_ENTITY_COORDS")) {
            Entity ped = Player();
            if (ped.valid()) { FlyTick(ped, dt); GunTick(ped); ArrivalsTick(ped); if (g_pedMade.state || g_swapped) ModelTick(ped); }
        }
        bool cheats = t_god || t_stamina || t_armor || t_ammo || t_focus;
        if ((cheats || cheatsWere) && GetTickCount() - lastCheats > 250 && N("PLAYER_PED_ID") && N("GET_ENTITY_HEALTH") && N("SET_ENTITY_HEALTH")) {
            lastCheats = GetTickCount(); cheatsWere = cheats;
            Entity ped = Player();
            if (ped.valid()) CheatsTick(ped);
        }
        bool guard = (int)(g_fallGuardUntil - GetTickCount()) > 0;
        if ((t_keepHealth || guard) && GetTickCount() - lastKeep > (guard ? 30u : 250u) && N("PLAYER_PED_ID") && N("GET_ENTITY_HEALTH") && N("SET_ENTITY_HEALTH")) {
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
// A click-through window with per-pixel transparency, laid over the game and drawn in the style of the
// game's own menus: gradient banner, black title bar with a counter, rows with a white highlight, a key
// hint box, and notifications below. Everything scales with the height of the game window (1 = 1080p).
static HWND g_wnd; static HFONT g_fTitle, g_fRow, g_fSmall;
static float g_scale;
static HDC g_mem; static HBITMAP g_dib; static UINT32* g_px; static int g_cw, g_ch;
static const int MENU_W = 432, CANVAS_H = 1300;
static int P(int v) { return (int)(v * g_scale + 0.5f); }
struct Band { int y0, y1; BYTE a; };
static std::vector<Band> g_bands;

static void SetScale(float s)
{
    if (g_dib && fabsf(s - g_scale) < 0.01f) return;
    g_scale = s;
    if (!g_mem) { g_mem = CreateCompatibleDC(nullptr); SetBkMode(g_mem, TRANSPARENT); }
    for (HFONT* f : { &g_fTitle, &g_fRow, &g_fSmall }) if (*f) DeleteObject(*f);
    g_fTitle = CreateFontW(-P(38), 0, 0, 0, FW_HEAVY, TRUE, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    g_fRow = CreateFontW(-P(18), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    g_fSmall = CreateFontW(-P(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    g_cw = P(MENU_W); g_ch = P(CANVAS_H);
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = g_cw; bi.bmiHeader.biHeight = -g_ch;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    HBITMAP old = g_dib;
    g_dib = CreateDIBSection(g_mem, &bi, DIB_RGB_COLORS, (void**)&g_px, nullptr, 0);
    SelectObject(g_mem, g_dib);
    if (old) DeleteObject(old);
}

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

static void Fill(int x0, int y0, int x1, int y1, COLORREF c)
{
    RECT r = { x0, y0, x1, y1 }; HBRUSH b = CreateSolidBrush(c); FillRect(g_mem, &r, b); DeleteObject(b);
}
static void Text(HFONT f, const wchar_t* t, int x0, int y0, int x1, int y1, COLORREF c, UINT fmt)
{
    RECT r = { x0, y0, x1, y1 };
    SelectObject(g_mem, f); SetTextColor(g_mem, c);
    DrawTextW(g_mem, t, -1, &r, fmt | DT_NOPREFIX);
}
static int TextHeight(HFONT f, const wchar_t* t, int width)
{
    RECT r = { 0, 0, width, 0 };
    SelectObject(g_mem, f);
    DrawTextW(g_mem, t, -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    return r.bottom;
}
static void Shape(const POINT* pts, int n, COLORREF c)
{
    HBRUSH b = CreateSolidBrush(c); HGDIOBJ ob = SelectObject(g_mem, b), op = SelectObject(g_mem, GetStockObject(NULL_PEN));
    Polygon(g_mem, pts, n);
    SelectObject(g_mem, ob); SelectObject(g_mem, op); DeleteObject(b);
}

enum { ROW_PLAIN, ROW_SUBMENU, ROW_CHECK, ROW_INFO };
static void Row(int& y, const wchar_t* text, bool sel, bool enabled, int kind, const wchar_t* right, bool on)
{
    const int h = P(38), w = g_cw, pad = P(14);
    const COLORREF fg = sel ? RGB(12, 12, 14) : enabled ? RGB(245, 245, 245) : RGB(150, 150, 158), acc = RGB(255, 92, 168);
    Fill(0, y, w, y + h, sel ? RGB(250, 250, 250) : RGB(0, 0, 0));
    g_bands.push_back({ y, y + h, (BYTE)(sel ? 250 : kind == ROW_INFO ? 205 : 185) });
    int rightEdge = w - pad;
    if (kind == ROW_CHECK && enabled) {
        int s = P(18), x = w - pad - s, t = y + (h - s) / 2, l = P(2) < 1 ? 1 : P(2);
        if (on) {
            Fill(x, t, x + s, t + s, sel ? RGB(12, 12, 14) : acc);
            HPEN pen = CreatePen(PS_SOLID, l, RGB(255, 255, 255)); HGDIOBJ op = SelectObject(g_mem, pen);
            POINT tick[3] = { { x + s * 22 / 100, t + s * 52 / 100 }, { x + s * 42 / 100, t + s * 72 / 100 }, { x + s * 78 / 100, t + s * 28 / 100 } };
            Polyline(g_mem, tick, 3);
            SelectObject(g_mem, op); DeleteObject(pen);
        } else {
            Fill(x, t, x + s, t + s, fg);
            Fill(x + l, t + l, x + s - l, t + s - l, sel ? RGB(250, 250, 250) : RGB(0, 0, 0));
        }
        rightEdge = x - P(8);
    } else if (kind == ROW_SUBMENU) right = L"›";
    if (right && (enabled || kind == ROW_SUBMENU)) {
        Text(g_fRow, right, pad, y, w - pad, y + h, sel ? fg : enabled && kind != ROW_SUBMENU ? acc : fg, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        SIZE sz; SelectObject(g_mem, g_fRow); GetTextExtentPoint32W(g_mem, right, (int)wcslen(right), &sz);
        rightEdge = w - pad - sz.cx - P(8);
    } else if (right) {                                      // a check row that is not available: say why
        Text(g_fSmall, right, pad, y, w - pad, y + h, fg, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        SIZE sz; SelectObject(g_mem, g_fSmall); GetTextExtentPoint32W(g_mem, right, (int)wcslen(right), &sz);
        rightEdge = w - pad - sz.cx - P(8);
    }
    Text(g_fRow, text, pad, y, rightEdge, y + h, fg, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    y += h;
}

// Draws the menu and the notification into the canvas; returns the height used (0 = nothing to show).
static int Render()
{
    bool open = g_open != 0, toast = GetTickCount() < g_toastUntil;
    if (!open && !toast) return 0;
    memset(g_px, 0, (size_t)g_cw * g_ch * 4); g_bands.clear();
    const int w = g_cw, pad = P(14);
    const COLORREF dim = RGB(170, 170, 178), acc = RGB(255, 92, 168);
    int y = 0; wchar_t b[200];
    if (open) {
        // banner: violet at the top through pink to orange, like the game's logo
        const int hb = P(98);
        static const float stop[3][3] = { { 96, 44, 188 }, { 255, 70, 150 }, { 255, 168, 72 } };
        for (int yy = 0; yy < hb; ++yy) for (int xx = 0; xx < w; ++xx) {
            float t = (float)yy / (hb - 1) * 0.78f + (float)xx / (w - 1) * 0.22f; t *= 2.0f;
            int i = t >= 1.0f ? 1 : 0; float f = t - i; if (f > 1.0f) f = 1.0f;
            int r = (int)(stop[i][0] + (stop[i + 1][0] - stop[i][0]) * f), g = (int)(stop[i][1] + (stop[i + 1][1] - stop[i][1]) * f), bl = (int)(stop[i][2] + (stop[i + 1][2] - stop[i][2]) * f);
            g_px[yy * w + xx] = (UINT32)(r << 16 | g << 8 | bl);
        }
        Text(g_fTitle, L"Native Trainer VI", P(3), P(3), w + P(3), hb - P(8) + P(3), RGB(70, 16, 96), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        Text(g_fTitle, L"Native Trainer VI", 0, 0, w, hb - P(8), RGB(255, 255, 255), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        swprintf(b, 200, L"ScriptHookVI %hs", shviVersion());
        Text(g_fSmall, b, pad, hb - P(26), w - pad, hb - P(4), RGB(255, 240, 225), DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        g_bands.push_back({ 0, hb, 255 }); y = hb;

        // title bar: page name and position in the list
        const int ht = P(36);
        int count = g_page < 0 ? (int)g_pages.size() : (int)g_pages[g_page].items.size(), sel = g_sel;
        Fill(0, y, w, y + ht, RGB(0, 0, 0)); g_bands.push_back({ y, y + ht, 245 });
        std::wstring title = g_page < 0 ? T(S_MAIN_MENU) : T(g_pages[g_page].title);
        CharUpperBuffW(&title[0], (DWORD)title.size());
        swprintf(b, 200, L"%d / %d", sel + 1, count);
        Text(g_fRow, b, pad, y, w - pad, y + ht, acc, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        Text(g_fRow, title.c_str(), pad, y, w - pad - P(80), y + ht, acc, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        y += ht;

        int top = count > VISIBLE_ROWS ? std::max(0, std::min(sel - VISIBLE_ROWS / 2, count - VISIBLE_ROWS)) : 0;
        if (g_page < 0) {
            for (int i = 0; i < count; ++i) Row(y, T(g_pages[i].title), i == sel, true, ROW_SUBMENU, nullptr, false);
        } else {
            auto& items = g_pages[g_page].items;
            for (int i = top; i < count && i < top + VISIBLE_ROWS; ++i) {
                const Item& it = items[i]; bool ok = Mapped(it);
                if (!ok) Row(y, Label(it), i == sel, false, it.toggle ? ROW_CHECK : ROW_PLAIN, T(S_NOT_MAPPED), false);
                else if (it.toggle) Row(y, Label(it), i == sel, true, ROW_CHECK, nullptr, *it.toggle);
                else if (it.num) { swprintf(b, 200, L"‹ %.0f ›", *it.num); Row(y, Label(it), i == sel, true, ROW_PLAIN, b, false); }
                else Row(y, Label(it), i == sel, true, ROW_PLAIN, nullptr, false);
            }
            if (IsDiagPage()) {
                ShviStatus s = { sizeof(ShviStatus) }; shviGetStatus(&s);
                int mapped = 0; for (auto& n : g_names) if (n.hash) ++mapped;
                swprintf(b, 200, T(S_DIAG_VERSION), shviVersion(), s.ready ? T(S_CORE_READY) : T(S_CORE_WAITING)); Row(y, b, false, false, ROW_INFO, nullptr, false);
                swprintf(b, 200, T(S_DIAG_FOUND), s.natives); Row(y, b, false, false, ROW_INFO, nullptr, false);
                swprintf(b, 200, T(S_DIAG_SEEN), s.nativesSeen); Row(y, b, false, false, ROW_INFO, nullptr, false);
                swprintf(b, 200, T(S_DIAG_TICK), s.ticks, s.scriptThread); Row(y, b, false, s.ticks != 0, ROW_INFO, nullptr, false);
                swprintf(b, 200, T(S_DIAG_TICK_NATIVE), s.tickNative); Row(y, b, false, false, ROW_INFO, nullptr, false);
                swprintf(b, 200, T(S_DIAG_MAPPED), mapped, (int)(sizeof g_names / sizeof g_names[0])); Row(y, b, false, false, ROW_INFO, nullptr, false);
            }
        }
        if (count > VISIBLE_ROWS) {                           // more rows above / below
            const int hs = P(24), cx = w / 2, cy = y + hs / 2, a = P(5);
            Fill(0, y, w, y + hs, RGB(0, 0, 0)); g_bands.push_back({ y, y + hs, 235 });
            POINT up[3] = { { cx - P(12) - a, cy + a / 2 + 1 }, { cx - P(12) + a, cy + a / 2 + 1 }, { cx - P(12), cy - a / 2 - 1 } };
            POINT dn[3] = { { cx + P(12) - a, cy - a / 2 - 1 }, { cx + P(12) + a, cy - a / 2 - 1 }, { cx + P(12), cy + a / 2 + 1 } };
            Shape(up, 3, top > 0 ? RGB(255, 255, 255) : RGB(90, 90, 96));
            Shape(dn, 3, top + VISIBLE_ROWS < count ? RGB(255, 255, 255) : RGB(90, 90, 96));
            y += hs;
        }
        // key hints
        const wchar_t* help = count > VISIBLE_ROWS ? T(S_HELP_LONG) : T(S_HELP);
        int th = TextHeight(g_fSmall, help, w - 2 * pad), hh = th + P(16);
        y += P(6);
        Fill(0, y, w, y + hh, RGB(0, 0, 0)); Fill(0, y, w, y + P(2), acc); g_bands.push_back({ y, y + hh, 205 });
        Text(g_fSmall, help, pad, y + P(9), w - pad, y + hh, dim, DT_WORDBREAK);
        y += hh;
    }
    if (toast) {
        if (open) y += P(10);
        int th = TextHeight(g_fRow, g_toast, w - 2 * pad - P(6)), hh = th + P(18);
        Fill(0, y, w, y + hh, RGB(0, 0, 0)); Fill(0, y, P(5), y + hh, acc); g_bands.push_back({ y, y + hh, 220 });
        Text(g_fRow, g_toast, pad + P(6), y + P(9), w - pad, y + hh, RGB(245, 245, 245), DT_WORDBREAK);
        y += hh;
    }
    if (y > g_ch) y = g_ch;
    // GDI leaves the alpha byte alone: give every band its opacity and premultiply, as the window needs it
    GdiFlush();
    for (const Band& bd : g_bands) {
        for (int yy = bd.y0; yy < bd.y1 && yy < g_ch; ++yy) {
            UINT32* p = g_px + (size_t)yy * w;
            for (int xx = 0; xx < w; ++xx) {
                UINT32 c = p[xx], a = bd.a;
                UINT32 r = ((c >> 16) & 255) * a / 255, g = ((c >> 8) & 255) * a / 255, bl = (c & 255) * a / 255;
                p[xx] = a << 24 | r << 16 | g << 8 | bl;
            }
        }
    }
    return y;
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }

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
    static bool k[20];
    bool toggle = Pressed(VK_F4, &k[0]);
    static DWORD rep[8];
    bool up = Repeating(VK_NUMPAD8, &rep[0]) | Repeating(VK_UP, &rep[1]);
    bool down = Repeating(VK_NUMPAD2, &rep[2]) | Repeating(VK_DOWN, &rep[3]);
    bool left = Repeating(VK_NUMPAD4, &rep[4]) | Repeating(VK_LEFT, &rep[5]);
    bool right = Repeating(VK_NUMPAD6, &rep[6]) | Repeating(VK_RIGHT, &rep[7]);
    bool pgUp = Pressed(VK_PRIOR, &k[9]) | Pressed(VK_NUMPAD9, &k[10]), pgDown = Pressed(VK_NEXT, &k[11]) | Pressed(VK_NUMPAD3, &k[12]);
    bool ok = Pressed(VK_NUMPAD5, &k[5]) | Pressed(VK_RETURN, &k[6]);
    bool back = Pressed(VK_NUMPAD0, &k[7]) | Pressed(VK_BACK, &k[8]) | Pressed(VK_SUBTRACT, &k[13]);
    if (Pressed(VK_MULTIPLY, &k[14]) && N("PLAYER_PED_ID") && N("GET_ENTITY_COORDS") && N("SET_ENTITY_COORDS")) t_fly = !t_fly;   // fly mode hotkey
    if (toggle) { g_open = !g_open; return; }
    if (!g_open) return;
    int count = g_page < 0 ? (int)g_pages.size() : (int)g_pages[g_page].items.size();
    if (up) g_sel = (g_sel + count - 1) % count;
    if (down) g_sel = (g_sel + 1) % count;
    if (pgUp) g_sel = std::max(0, (int)g_sel - VISIBLE_ROWS);
    if (pgDown) g_sel = std::min(count - 1, (int)g_sel + VISIBLE_ROWS);
    if (back) { if (g_page < 0) g_open = 0; else { g_sel = g_page; g_page = -1; } return; }
    if (g_page >= 0 && (left || right)) {
        Item& it = g_pages[g_page].items[g_sel];
        if (it.num) *it.num = std::max(it.lo, std::min(it.hi, *it.num + (right ? it.step : -it.step)));
    }
    if (ok) {
        if (g_page < 0) { g_page = g_sel; g_sel = 0; return; }
        Item& it = g_pages[g_page].items[g_sel];
        if (it.num) return;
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
        wc.lpszClassName, L"", WS_POPUP, 0, 0, MENU_W, 10, nullptr, nullptr, g_mod, nullptr);
    LoadNatives();
    Toast(T(S_T_LOADED), 12000);
    bool shown = false; DWORD lastDraw = 0;
    for (;;) {
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        Sleep(10);
        DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        bool focus = pid == GetCurrentProcessId();
        g_focus = focus;
        PublishPedDefs();
        if (focus) HandleKeys();
        if (GetTickCount() - lastDraw < 30) continue;
        lastDraw = GetTickCount();
        HWND game = nullptr; if (focus) EnumWindows(FindGameWnd, (LPARAM)&game);
        int h = 0;
        if (game) {
            RECT gc; GetClientRect(game, &gc);
            SetScale(std::max(0.75f, std::min(2.5f, gc.bottom / 1080.0f)));
            if (g_px) h = Render();
        }
        if (h > 0) {
            POINT at = { P(48), P(48) }, src = { 0, 0 }; ClientToScreen(game, &at);
            SIZE size = { g_cw, h };
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            UpdateLayeredWindow(g_wnd, nullptr, &at, &size, g_mem, &src, 0, &bf, ULW_ALPHA);
            if (!shown) { ShowWindow(g_wnd, SW_SHOWNOACTIVATE); shown = true; }
            SetWindowPos(g_wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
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
        BuildModelPage();
        BuildVehiclePage();                                    // after SetLanguage: labels carry translated suffixes
        GetModuleFileNameW(inst, g_dir, MAX_PATH);
        wchar_t* slash = wcsrchr(g_dir, L'\\'); if (slash) *slash = 0;
        scriptRegister(inst, ScriptMain);
        CreateThread(nullptr, 0, OverlayThread, nullptr, 0, nullptr);
    } else if (reason == DLL_PROCESS_DETACH) scriptUnregister(inst);
    return TRUE;
}
