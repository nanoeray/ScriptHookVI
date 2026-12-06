// NativeTrainerVI - the classic in-game trainer menu, as the first ScriptHookVI mod.
//
// The menu is drawn in a small click-through window laid over the game (no game drawing natives needed).
// Menu actions are queued and carried out by the script (ScriptMain), which runs on the game's script
// thread. Native hashes come from the shared table mods\\ScriptHookVI\\natives.ini (NAME=HASH): an entry whose natives are not
// listed there yet is shown as "eşlenmedi" and does nothing.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <string>
#include "main.h"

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
enum { ACT_NONE, ACT_HEALTH_INFO, ACT_HEAL, ACT_SHOW_POS, ACT_SAVE_POS, ACT_LOAD_POS, ACT_FORWARD, ACT_UP, ACT_SHOW_TIME, ACT_RELOAD_NATIVES, ACT_WANTED_INFO, ACT_WANTED_CLEAR, ACT_WANTED_UP, ACT_WANTED_5, ACT_MARK1, ACT_MARK2, ACT_MARK3, ACT_MARK4, ACT_MARK5, ACT_MARK6, ACT_SPAWN0, ACT_SPAWN1, ACT_SPAWN2, ACT_SPAWN3, ACT_SPAWN4, ACT_SPAWN5, ACT_SPAWN6, ACT_SPAWN7 };
static const char* g_spawnSpecs[] = { "ganado_base_spec", "banshee_base_spec", "buffalo_base_spec", "cheetah2_base_spec", "infernus2_base_spec", "sanchez_base_spec", "lowline_police_spec", "granger_base_spec" };
struct Item { const wchar_t* label; int action; bool* toggle; const char* needs[4]; };
struct Page { const wchar_t* title; std::vector<Item> items; };
static const int DIAG_PAGE = 6;

static bool t_god, t_neverWanted, t_keepHealth;
static std::vector<Page> g_pages = {
    { L"OYUNCU", {
        { L"Can bilgisini göster", ACT_HEALTH_INFO, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH" } },
        { L"Canı doldur", ACT_HEAL, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH", "SET_ENTITY_HEALTH" } },
        { L"Canı sürekli dolu tut", ACT_NONE, &t_keepHealth, { "PLAYER_PED_ID", "GET_ENTITY_HEALTH", "SET_ENTITY_HEALTH" } },
        { L"Ölümsüzlük", ACT_NONE, &t_god, { "PLAYER_PED_ID", "SET_ENTITY_INVINCIBLE" } } } },
    { L"ARANMA", {
        { L"Aranma seviyesini göster", ACT_WANTED_INFO, nullptr, { "PLAYER_PED_ID", "GET_PED_WANTED_LEVEL" } },
        { L"Aranmayı sıfırla", ACT_WANTED_CLEAR, nullptr, { "PLAYER_PED_ID", "SET_PED_WANTED_LEVEL" } },
        { L"Hiç aranma", ACT_NONE, &t_neverWanted, { "PLAYER_PED_ID", "GET_PED_WANTED_LEVEL", "SET_PED_WANTED_LEVEL" } },
        { L"Aranma +1 yıldız (deneysel)", ACT_WANTED_UP, nullptr, { "PLAYER_PED_ID", "GET_PED_WANTED_LEVEL", "SET_PED_WANTED_LEVEL" } },
        { L"5 yıldız (deneysel)", ACT_WANTED_5, nullptr, { "PLAYER_PED_ID", "SET_PED_WANTED_LEVEL" } } } },
    { L"IŞINLANMA", {
        { L"Konumu göster", ACT_SHOW_POS, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS" } },
        { L"Konumu kaydet", ACT_SAVE_POS, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS" } },
        { L"Kayıtlı konuma dön", ACT_LOAD_POS, nullptr, { "PLAYER_PED_ID", "SET_ENTITY_COORDS" } },
        { L"5 metre ileri", ACT_FORWARD, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "SET_ENTITY_COORDS" } },
        { L"3 metre yukarı", ACT_UP, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "SET_ENTITY_COORDS" } } } },
    { L"DÜNYA", {
        { L"Oyun saatini göster", ACT_SHOW_TIME, nullptr, { "GET_CLOCK_HOURS", "GET_CLOCK_MINUTES", "GET_CLOCK_SECONDS" } } } },
    { L"ARAÇ (deneysel)", {
        { L"Ganado", ACT_SPAWN0, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } },
        { L"Banshee", ACT_SPAWN1, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } },
        { L"Buffalo", ACT_SPAWN2, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } },
        { L"Cheetah", ACT_SPAWN3, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } },
        { L"Infernus", ACT_SPAWN4, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } },
        { L"Sanchez (motor)", ACT_SPAWN5, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } },
        { L"Lowline (polis)", ACT_SPAWN6, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } },
        { L"Granger", ACT_SPAWN7, nullptr, { "PLAYER_PED_ID", "GET_ENTITY_COORDS", "GET_ENTITY_HEADING", "GET_VEHICLE_MODEL_FROM_SPEC" } } } },
    { L"KAYIT (native bulmak için)", {
        { L"1: şimdi silah alacağım / aldım", ACT_MARK1, nullptr, {} },
        { L"2: şimdi mermi alacağım / aldım", ACT_MARK2, nullptr, {} },
        { L"3: silahım elimden alındı / bıraktım", ACT_MARK3, nullptr, {} },
        { L"4: polis eşgalimi biliyor (ikon çıktı)", ACT_MARK4, nullptr, {} },
        { L"5: kıyafet / araç değiştirdim, eşgal silindi", ACT_MARK5, nullptr, {} },
        { L"6: araç geldi (garaj, çağırma, görev aracı)", ACT_MARK6, nullptr, {} } } },
    { L"TANILAMA", {
        { L"Native eşlemelerini yeniden oku", ACT_RELOAD_NATIVES, nullptr, {} } } },
};
static volatile LONG g_open, g_page = -1, g_sel, g_pending;      // g_page -1 = page list
static wchar_t g_toast[160]; static DWORD g_toastUntil;
static void Toast(const wchar_t* t, DWORD ms = 4000) { wcsncpy(g_toast, t, 159); g_toastUntil = GetTickCount() + ms; }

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
static int SpawnVehicle(UINT32 model, float x, float y, float z, float heading)
{
    ShviStatus st = { sizeof(ShviStatus) }; shviGetStatus(&st);
    UINT8* base = (UINT8*)st.gameBase;
    static const UINT8 sigNative[] = { 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xB0, 0x08, 0x00, 0x00 };   // 4ab82c0
    static const UINT8 sigRequest[] = { 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0xC4, 0xC1, 0x7C, 0x10, 0x01 };           // 7920b0
    if (!base || memcmp(base + 0x4ab82c0, sigNative, sizeof sigNative) || memcmp(base + 0x7920b0, sigRequest, sizeof sigRequest)) return -100;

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
    memcpy(p.raw + 0x00, &model, 4);                               // model hash, used directly (0x46/0x47 = 0)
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
        Closure A = { &ctxA, base + 0x4ab8fc0, base + 0x4ab91c0, base + 0x4380 };
        Closure B = { &dummy, base + 0x4ab8e60, base + 0x4380, base + 0x4380 };
        Closure C = { &ctxC, base + 0x4ab8e10, base + 0x2533cd0, base + 0x4380 };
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

static void DoAction(int a)
{
    wchar_t b[160];
    if (a >= ACT_MARK1 && a <= ACT_MARK6) { shviMark(a - ACT_MARK1 + 1); swprintf(b, 160, L"İşaret %d kaydedildi", a - ACT_MARK1 + 1); Toast(b); return; }
    if (a == ACT_RELOAD_NATIVES) { swprintf(b, 160, L"%d native eşlendi", LoadNatives()); Toast(b); return; }
    Entity ped = N("PLAYER_PED_ID") ? Player() : Entity{ 0, 0 };
    if (a != ACT_SHOW_TIME && !ped.valid()) { Toast(L"Oyuncu karakteri bulunamadı"); return; }
    switch (a) {
    case ACT_HEALTH_INFO: {
        int hp = invoke<int>(N("GET_ENTITY_HEALTH"), ped);
        int raw = N("GET_ENTITY_MAX_HEALTH") ? invoke<int>(N("GET_ENTITY_MAX_HEALTH"), ped) : -1;
        swprintf(b, 160, L"Can: %d · azami (aday native): %d", hp, raw); Toast(b, 6000); break; }
    case ACT_HEAL: {
        int hp = invoke<int>(N("GET_ENTITY_HEALTH"), ped), max = MaxHealth(ped, hp);
        SetHealth(ped, max);
        swprintf(b, 160, L"Can: %d → %d (şimdi okunan: %d)", hp, max, invoke<int>(N("GET_ENTITY_HEALTH"), ped)); Toast(b, 6000); break; }
    case ACT_SHOW_POS: {
        Vector3 v = Coords(ped);
        swprintf(b, 160, L"Konum: %.1f  %.1f  %.1f", v.x, v.y, v.z); Toast(b, 6000); break; }
    case ACT_SAVE_POS:
        g_saved = Coords(ped); g_haveSaved = true;
        swprintf(b, 160, L"Konum kaydedildi: %.1f  %.1f  %.1f", g_saved.x, g_saved.y, g_saved.z); Toast(b, 5000); break;
    case ACT_LOAD_POS:
        if (!g_haveSaved) { Toast(L"Önce bir konum kaydet"); break; }
        SetCoords(ped, g_saved.x, g_saved.y, g_saved.z);
        Toast(L"Kayıtlı konuma dönüldü"); break;
    case ACT_SPAWN0: case ACT_SPAWN1: case ACT_SPAWN2: case ACT_SPAWN3: case ACT_SPAWN4: case ACT_SPAWN5: case ACT_SPAWN6: case ACT_SPAWN7: {
        const char* spec = g_spawnSpecs[a - ACT_SPAWN0];
        UINT32 model = (UINT32)invoke<int>(N("GET_VEHICLE_MODEL_FROM_SPEC"), (DWORD)Joaat(spec));
        if (!model) { swprintf(b, 160, L"%hs: model bulunamadı", spec); Toast(b); break; }
        Vector3 v = Coords(ped);
        float h = invoke<float>(N("GET_ENTITY_HEADING"), ped) * 3.14159265f / 180.0f;
        int req = SpawnVehicle(model, v.x - sinf(h) * 6.0f, v.y + cosf(h) * 6.0f, v.z + 0.5f, h);
        if (req == -100) swprintf(b, 160, L"Bu oyun sürümü tanınmıyor; araç istenmedi");
        else if (req <= -10) swprintf(b, 160, L"%hs: oyun isteği reddetti (adım %d)", spec, -req - 10);
        else swprintf(b, 160, L"%hs istendi (model %08X, istek %d)", spec, model, req);
        Toast(b, 6000);
        char line[200]; sprintf(line, "spawn %s model %08X -> %d", spec, model, req); shviLog(line);
        break; }
    case ACT_FORWARD: {
        Vector3 v = Coords(ped);
        float h = invoke<float>(N("GET_ENTITY_HEADING"), ped) * 3.14159265f / 180.0f;
        SetCoords(ped, v.x - sinf(h) * 5.0f, v.y + cosf(h) * 5.0f, v.z);
        Toast(L"5 metre ileri"); break; }
    case ACT_UP: {
        Vector3 v = Coords(ped);
        SetCoords(ped, v.x, v.y, v.z + 3.0f);
        Toast(L"3 metre yukarı"); break; }
    case ACT_WANTED_INFO:
        swprintf(b, 160, L"Aranma seviyesi: %d", invoke<int>(N("GET_PED_WANTED_LEVEL"), ped)); Toast(b); break;
    case ACT_WANTED_CLEAR:
        invokeVoid(N("SET_PED_WANTED_LEVEL"), ped, 0);
        swprintf(b, 160, L"Aranma sıfırlandı (şimdi okunan: %d)", N("GET_PED_WANTED_LEVEL") ? invoke<int>(N("GET_PED_WANTED_LEVEL"), ped) : -1); Toast(b); break;
    case ACT_WANTED_UP: case ACT_WANTED_5: {
        int now = N("GET_PED_WANTED_LEVEL") ? invoke<int>(N("GET_PED_WANTED_LEVEL"), ped) : 0, want = a == ACT_WANTED_5 ? 5 : (now < 5 ? now + 1 : 5);
        invokeVoid(N("SET_PED_WANTED_LEVEL"), ped, want);
        swprintf(b, 160, L"Aranma: %d → istenen %d (şimdi okunan: %d)", now, want, N("GET_PED_WANTED_LEVEL") ? invoke<int>(N("GET_PED_WANTED_LEVEL"), ped) : -1); Toast(b, 6000); break; }
    case ACT_SHOW_TIME:
        swprintf(b, 160, L"Oyun saati %02d:%02d:%02d · %d.%d.%d", invoke<int>(N("GET_CLOCK_HOURS")), invoke<int>(N("GET_CLOCK_MINUTES")), invoke<int>(N("GET_CLOCK_SECONDS")),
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
        if (a) DoAction(a);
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
        if (open) rows = 2 + (g_page < 0 ? (int)g_pages.size() : (int)g_pages[g_page].items.size()) + (g_page == DIAG_PAGE ? 6 : 0) + 1;
        if (toast) rows += 1;
        return rows * ROW;
    }
    SetBkMode(dc, TRANSPARENT);
    if (open) {
        SelectObject(dc, g_fontBold);
        Line(dc, y, L"NATIVE TRAINER VI", acc, false, L"ScriptHookVI");
        SelectObject(dc, g_font);
        Line(dc, y, g_page < 0 ? L"Ana menü" : g_pages[g_page].title, dim);
        if (g_page < 0) {
            for (int i = 0; i < (int)g_pages.size(); ++i) Line(dc, y, g_pages[i].title, text, i == g_sel, L"›");
        } else {
            auto& items = g_pages[g_page].items;
            for (int i = 0; i < (int)items.size(); ++i) {
                const wchar_t* right = !Mapped(items[i]) ? L"eşlenmedi" : items[i].toggle ? (*items[i].toggle ? L"AÇIK" : L"kapalı") : nullptr;
                Line(dc, y, items[i].label, Mapped(items[i]) ? text : dim, i == g_sel, right);
            }
            if (g_page == DIAG_PAGE) {
                ShviStatus s = { sizeof(ShviStatus) }; shviGetStatus(&s);
                int mapped = 0; for (auto& n : g_names) if (n.hash) ++mapped;
                swprintf(b, 200, L"Sürüm %hs · çekirdek %s", shviVersion(), s.ready ? L"hazır" : L"oyun kodu bekleniyor"); Line(dc, y, b, dim);
                swprintf(b, 200, L"Bulunan native: %d", s.natives); Line(dc, y, b, dim);
                swprintf(b, 200, L"Oyunun çağırdığı görülen: %d", s.nativesSeen); Line(dc, y, b, dim);
                swprintf(b, 200, L"Script tick: %d  (iş parçacığı %u)", s.ticks, s.scriptThread); Line(dc, y, b, s.ticks ? RGB(88, 196, 138) : RGB(238, 107, 107));
                swprintf(b, 200, L"Tick native: %016llX", s.tickNative); Line(dc, y, b, dim);
                swprintf(b, 200, L"Adı eşlenen native: %d / %d", mapped, (int)(sizeof g_names / sizeof g_names[0])); Line(dc, y, b, dim);
            }
        }
        Line(dc, y, L"Num8/2 ya da ↑↓ gez · Num5/Enter seç · Num0/Backspace geri · F4 kapat", dim);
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

static void HandleKeys()
{
    static bool k[16];
    bool toggle = Pressed(VK_F4, &k[0]);
    bool up = Pressed(VK_NUMPAD8, &k[1]) | Pressed(VK_UP, &k[2]);
    bool down = Pressed(VK_NUMPAD2, &k[3]) | Pressed(VK_DOWN, &k[4]);
    bool ok = Pressed(VK_NUMPAD5, &k[5]) | Pressed(VK_RETURN, &k[6]);
    bool back = Pressed(VK_NUMPAD0, &k[7]) | Pressed(VK_BACK, &k[8]);
    if (toggle) { g_open = !g_open; return; }
    if (!g_open) return;
    int count = g_page < 0 ? (int)g_pages.size() : (int)g_pages[g_page].items.size();
    if (up) g_sel = (g_sel + count - 1) % count;
    if (down) g_sel = (g_sel + 1) % count;
    if (back) { if (g_page < 0) g_open = 0; else { g_sel = g_page; g_page = -1; } }
    if (ok) {
        if (g_page < 0) { g_page = g_sel; g_sel = 0; return; }
        Item& it = g_pages[g_page].items[g_sel];
        if (!Mapped(it)) { Toast(L"Bu işlevin native'i henüz eşlenmedi (mods\\ScriptHookVI\\natives.ini)"); return; }
        ShviStatus s = { sizeof(ShviStatus) }; shviGetStatus(&s);
        if (!s.ticks && it.action != ACT_RELOAD_NATIVES) { Toast(L"Script tick henüz çalışmıyor; oyuna girince dene"); return; }
        if (it.toggle) *it.toggle = !*it.toggle;
        else if ((it.action == ACT_RELOAD_NATIVES && !s.ticks) || (it.action >= ACT_MARK1 && it.action <= ACT_MARK6)) DoAction(it.action);
        else InterlockedExchange(&g_pending, it.action);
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
    Toast(L"ScriptHookVI yüklendi · trainer menüsü: F4", 12000);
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
        GetModuleFileNameW(inst, g_dir, MAX_PATH);
        wchar_t* slash = wcsrchr(g_dir, L'\\'); if (slash) *slash = 0;
        scriptRegister(inst, ScriptMain);
        CreateThread(nullptr, 0, OverlayThread, nullptr, 0, nullptr);
    } else if (reason == DLL_PROCESS_DETACH) scriptUnregister(inst);
    return TRUE;
}
