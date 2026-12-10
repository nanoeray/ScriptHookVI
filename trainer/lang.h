// NativeTrainerVI - user-visible text in every supported language.
//
// One row per string: English, Turkish, German, Spanish, Russian. Rows must stay in the order of the
// enum (checked at compile time). Format strings must keep the same placeholders, in the same order,
// in every language. A nullptr entry falls back to English.
//
// The language comes from ScriptHookVI (shviLanguage(): "language" in mods\ScriptHookVI\ScriptHookVI.ini,
// auto = the Windows display language, English when it is not one of these).
#pragma once
#include <string.h>

enum Lang { LANG_EN, LANG_TR, LANG_DE, LANG_ES, LANG_RU, LANG_COUNT };
static const char* const g_langCodes[LANG_COUNT] = { "en", "tr", "de", "es", "ru" };

enum Str {
    // pages
    S_PAGE_PLAYER, S_PAGE_WANTED, S_PAGE_TELEPORT, S_PAGE_WORLD, S_PAGE_VEHICLE, S_PAGE_RECORD, S_PAGE_DIAG, S_PAGE_PLACES, S_PAGE_WEAPONS,
    // player
    S_HEALTH_INFO, S_HEAL, S_KEEP_HEALTH, S_GOD,
    // wanted level
    S_WANTED_INFO, S_WANTED_CLEAR, S_NEVER_WANTED, S_WANTED_UP, S_WANTED_5,
    // teleport
    S_SHOW_POS, S_SAVE_POS, S_LOAD_POS, S_FORWARD, S_UP,
    // world
    S_SHOW_TIME, S_TIME_0, S_TIME_6, S_TIME_12, S_TIME_18,
    // vehicle list: names come from the game's spec names; these are the suffixes for special variants
    S_VEH_POLICE, S_VEH_TAXI, S_VEH_LIFEGUARD,
    // record markers
    S_MARK1, S_MARK2, S_MARK3, S_MARK4, S_MARK5, S_MARK6, S_MARK7, S_MARK8, S_MARK9, S_MARK10,
    // diagnostics
    S_RELOAD_NATIVES,
    // menu chrome
    S_MAIN_MENU, S_NOT_MAPPED, S_ON, S_OFF, S_HELP, S_HELP_LONG,
    S_DIAG_VERSION, S_CORE_READY, S_CORE_WAITING, S_DIAG_FOUND, S_DIAG_SEEN, S_DIAG_TICK, S_DIAG_TICK_NATIVE, S_DIAG_MAPPED,
    // toasts
    S_T_LOADED, S_T_MARK, S_T_MAPPED, S_T_NO_PLAYER, S_T_HEALTH, S_T_HEAL, S_T_POS, S_T_POS_SAVED, S_T_SAVE_FIRST, S_T_RETURNED,
    S_T_NO_MODEL, S_T_UNKNOWN_BUILD, S_T_REFUSED, S_T_REQUESTED, S_T_WANTED, S_T_WANTED_CLEARED, S_T_WANTED_SET, S_T_TIME,
    S_T_NOT_MAPPED, S_T_NO_TICK, S_T_TELEPORTED, S_T_NO_PLACE, S_T_TIME_SET, S_T_WEAPON_GIVEN, S_T_WEAPON_REFUSED,
    // movement and guns
    S_PAGE_MOVE, S_FLY, S_FLY_SPEED, S_TP_GUN, S_VEH_GUN, S_SIT_SPAWNED, S_T_FLY_ON, S_T_FLY_OFF, S_T_NO_AIM,
    // player model
    S_PAGE_MODEL, S_PAGE_MODEL_PEOPLE, S_PAGE_MODEL_ANIMALS, S_MODEL_LOADING, S_MODEL_BACK, S_T_MODEL_ON, S_T_MODEL_NO, S_T_MODEL_FAIL, S_T_MODEL_BACK, S_T_MODEL_OWN,
    S_INF_STAMINA, S_INF_ARMOR, S_INF_AMMO, S_INF_FOCUS,
    S_COUNT
};

struct StrRow { int id; const wchar_t* t[LANG_COUNT]; };

static constexpr StrRow g_strings[] = {
    // ---------------------------------------------------------------------------------------------- pages
    { S_PAGE_PLAYER,   { L"PLAYER", L"OYUNCU", L"SPIELER", L"JUGADOR", L"ИГРОК" } },
    { S_PAGE_WANTED,   { L"WANTED LEVEL", L"ARANMA", L"FAHNDUNGSLEVEL", L"NIVEL DE BÚSQUEDA", L"РОЗЫСК" } },
    { S_PAGE_TELEPORT, { L"TELEPORT", L"IŞINLANMA", L"TELEPORT", L"TELETRANSPORTE", L"ТЕЛЕПОРТ" } },
    { S_PAGE_WORLD,    { L"WORLD", L"DÜNYA", L"WELT", L"MUNDO", L"МИР" } },
    { S_PAGE_VEHICLE,  { L"SPAWN VEHICLE", L"ARAÇ ÇAĞIR", L"FAHRZEUG RUFEN", L"GENERAR VEHÍCULO", L"ВЫЗОВ ТРАНСПОРТА" } },
    { S_PAGE_RECORD,   { L"RECORD (for finding natives)", L"KAYIT (native bulmak için)", L"AUFZEICHNUNG (Natives finden)", L"REGISTRO (para encontrar natives)", L"ЗАПИСЬ (для поиска нативов)" } },
    { S_PAGE_DIAG,     { L"DIAGNOSTICS", L"TANILAMA", L"DIAGNOSE", L"DIAGNÓSTICO", L"ДИАГНОСТИКА" } },
    { S_PAGE_PLACES,   { L"TELEPORT TO PLACE", L"YERE IŞINLAN", L"ZU EINEM ORT TELEPORTIEREN", L"TELETRANSPORTE A UN LUGAR", L"ТЕЛЕПОРТ В МЕСТО" } },
    { S_PAGE_WEAPONS,  { L"GIVE WEAPON", L"SİLAH VER", L"WAFFE GEBEN", L"DAR ARMA", L"ВЫДАТЬ ОРУЖИЕ" } },
    // ---------------------------------------------------------------------------------------------- player
    { S_HEALTH_INFO,   { L"Show health", L"Can bilgisini göster", L"Gesundheit anzeigen", L"Mostrar salud", L"Показать здоровье" } },
    { S_HEAL,          { L"Refill health", L"Canı doldur", L"Gesundheit auffüllen", L"Recargar salud", L"Восстановить здоровье" } },
    { S_KEEP_HEALTH,   { L"Keep health full", L"Canı sürekli dolu tut", L"Gesundheit immer voll", L"Mantener la salud al máximo", L"Всегда полное здоровье" } },
    { S_GOD,           { L"Invincibility", L"Ölümsüzlük", L"Unverwundbarkeit", L"Invencibilidad", L"Бессмертие" } },
    // ---------------------------------------------------------------------------------------------- wanted
    { S_WANTED_INFO,   { L"Show wanted level", L"Aranma seviyesini göster", L"Fahndungslevel anzeigen", L"Mostrar nivel de búsqueda", L"Показать уровень розыска" } },
    { S_WANTED_CLEAR,  { L"Clear wanted level", L"Aranmayı sıfırla", L"Fahndungslevel löschen", L"Borrar nivel de búsqueda", L"Сбросить розыск" } },
    { S_NEVER_WANTED,  { L"Never wanted", L"Hiç aranma", L"Nie gesucht", L"Nunca buscado", L"Никогда не в розыске" } },
    { S_WANTED_UP,     { L"Wanted level +1 star (experimental)", L"Aranma +1 yıldız (deneysel)", L"Fahndungslevel +1 Stern (experimentell)", L"Búsqueda +1 estrella (experimental)", L"Розыск +1 звезда (экспериментально)" } },
    { S_WANTED_5,      { L"5 stars (experimental)", L"5 yıldız (deneysel)", L"5 Sterne (experimentell)", L"5 estrellas (experimental)", L"5 звёзд (экспериментально)" } },
    // ---------------------------------------------------------------------------------------------- teleport
    { S_SHOW_POS,      { L"Show position", L"Konumu göster", L"Position anzeigen", L"Mostrar posición", L"Показать позицию" } },
    { S_SAVE_POS,      { L"Save position", L"Konumu kaydet", L"Position speichern", L"Guardar posición", L"Сохранить позицию" } },
    { S_LOAD_POS,      { L"Go back to saved position", L"Kayıtlı konuma dön", L"Zur gespeicherten Position", L"Volver a la posición guardada", L"Вернуться к сохранённой позиции" } },
    { S_FORWARD,       { L"5 metres forward", L"5 metre ileri", L"5 Meter vorwärts", L"5 metros adelante", L"5 метров вперёд" } },
    { S_UP,            { L"3 metres up", L"3 metre yukarı", L"3 Meter nach oben", L"3 metros arriba", L"3 метра вверх" } },
    // ---------------------------------------------------------------------------------------------- world
    { S_SHOW_TIME,     { L"Show game time", L"Oyun saatini göster", L"Spielzeit anzeigen", L"Mostrar hora del juego", L"Показать игровое время" } },
    { S_TIME_0, { L"Set time to 00:00", L"Saati 00:00 yap", L"Zeit auf 00:00 stellen", L"Poner la hora a las 00:00", L"Установить время 00:00" } },
    { S_TIME_6, { L"Set time to 06:00", L"Saati 06:00 yap", L"Zeit auf 06:00 stellen", L"Poner la hora a las 06:00", L"Установить время 06:00" } },
    { S_TIME_12, { L"Set time to 12:00", L"Saati 12:00 yap", L"Zeit auf 12:00 stellen", L"Poner la hora a las 12:00", L"Установить время 12:00" } },
    { S_TIME_18, { L"Set time to 18:00", L"Saati 18:00 yap", L"Zeit auf 18:00 stellen", L"Poner la hora a las 18:00", L"Установить время 18:00" } },
    // ---------------------------------------------------------------------------------------------- vehicles
    { S_VEH_POLICE,    { L" (police)", L" (polis)", L" (Polizei)", L" (policía)", L" (полиция)" } },
    { S_VEH_TAXI,      { L" (taxi)", L" (taksi)", L" (Taxi)", L" (taxi)", L" (такси)" } },
    { S_VEH_LIFEGUARD, { L" (lifeguard)", L" (cankurtaran)", L" (Rettungsschwimmer)", L" (socorrista)", L" (спасатели)" } },
    // ---------------------------------------------------------------------------------------------- record markers
    { S_MARK1, { L"1: picking up / picked up a weapon now", L"1: şimdi silah alacağım / aldım", L"1: nehme jetzt eine Waffe auf / habe sie",
                 L"1: voy a coger / he cogido un arma", L"1: сейчас подберу / подобрал оружие" } },
    { S_MARK2, { L"2: picking up / picked up ammo now", L"2: şimdi mermi alacağım / aldım", L"2: nehme jetzt Munition auf / habe sie",
                 L"2: voy a coger / he cogido munición", L"2: сейчас подберу / подобрал патроны" } },
    { S_MARK3, { L"3: my weapon was taken / I dropped it", L"3: silahım elimden alındı / bıraktım", L"3: Waffe wurde mir abgenommen / fallen gelassen",
                 L"3: me quitaron el arma / la solté", L"3: оружие отобрали / я его выбросил" } },
    { S_MARK4, { L"4: police know my description (icon shown)", L"4: polis eşgalimi biliyor (ikon çıktı)", L"4: Polizei kennt meine Beschreibung (Symbol da)",
                 L"4: la policía conoce mi descripción (icono visible)", L"4: полиция знает мои приметы (значок появился)" } },
    { S_MARK5, { L"5: changed outfit / vehicle, description cleared", L"5: kıyafet / araç değiştirdim, eşgal silindi", L"5: Kleidung / Fahrzeug gewechselt, Beschreibung weg",
                 L"5: cambié de ropa / vehículo, descripción borrada", L"5: сменил одежду / транспорт, приметы сброшены" } },
    { S_MARK6, { L"6: a vehicle arrived (garage, call-in, mission)", L"6: araç geldi (garaj, çağırma, görev aracı)", L"6: Fahrzeug ist da (Garage, Anruf, Mission)",
                 L"6: llegó un vehículo (garaje, llamada, misión)", L"6: прибыл транспорт (гараж, вызов, миссия)" } },
    { S_MARK7, { L"7: switched character", L"7: karakter değiştirdim", L"7: Charakter gewechselt", L"7: cambié de personaje", L"7: сменил персонажа" } },
    { S_MARK8, { L"8: the weather changed", L"8: hava değişti", L"8: das Wetter hat sich geändert", L"8: cambió el clima", L"8: погода изменилась" } },
    { S_MARK9, { L"9: set / moved / removed a map waypoint", L"9: haritaya işaret koydum / taşıdım / kaldırdım", L"9: Wegpunkt gesetzt / verschoben / entfernt",
                 L"9: puse / moví / quité un punto en el mapa", L"9: поставил / передвинул / убрал метку на карте" } },
    { S_MARK10, { L"10: a person / animal appeared", L"10: bir kişi / hayvan belirdi", L"10: eine Person / ein Tier ist erschienen", L"10: apareció una persona / un animal", L"10: появился человек или животное" } },
    // ---------------------------------------------------------------------------------------------- diagnostics
    { S_RELOAD_NATIVES, { L"Reload native mappings", L"Native eşlemelerini yeniden oku", L"Native-Zuordnungen neu laden", L"Recargar asignaciones de natives", L"Перечитать сопоставления нативов" } },
    // ---------------------------------------------------------------------------------------------- menu chrome
    { S_MAIN_MENU,     { L"Main menu", L"Ana menü", L"Hauptmenü", L"Menú principal", L"Главное меню" } },
    { S_NOT_MAPPED,    { L"not mapped", L"eşlenmedi", L"nicht zugeordnet", L"sin asignar", L"не сопоставлен" } },
    { S_ON,            { L"ON", L"AÇIK", L"AN", L"SÍ", L"ВКЛ" } },
    { S_OFF,           { L"off", L"kapalı", L"aus", L"no", L"выкл" } },
    { S_HELP,          { L"Num8/2 or ↑↓ move · Num5/Enter select · Num-/Num0/Backspace back · F4 close",
                         L"Num8/2 ya da ↑↓ gez · Num5/Enter seç · Num-/Num0/Backspace geri · F4 kapat",
                         L"Num8/2 oder ↑↓ bewegen · Num5/Enter wählen · Num-/Num0/Rücktaste zurück · F4 schließen",
                         L"Num8/2 o ↑↓ mover · Num5/Intro elegir · Num-/Num0/Retroceso atrás · F4 cerrar",
                         L"Num8/2 или ↑↓ выбор · Num5/Enter ОК · Num-/Num0/Backspace назад · F4 закрыть" } },
    { S_HELP_LONG,     { L"↑↓ move (hold) · PgUp/PgDn page · Enter select · Num-/Backspace back",
                         L"↑↓ gez (basılı tut) · PgUp/PgDn sayfa · Enter seç · Num-/Backspace geri",
                         L"↑↓ bewegen (halten) · Bild↑/Bild↓ Seite · Enter wählen · Num-/Rücktaste zurück",
                         L"↑↓ mover (mantener) · RePág/AvPág página · Intro elegir · Num-/Retroceso atrás",
                         L"↑↓ выбор (удерживать) · PgUp/PgDn страница · Enter ОК · Num-/Backspace назад" } },
    { S_DIAG_VERSION,  { L"Version %hs · core %ls", L"Sürüm %hs · çekirdek %ls", L"Version %hs · Kern %ls", L"Versión %hs · núcleo %ls", L"Версия %hs · ядро %ls" } },
    { S_CORE_READY,    { L"ready", L"hazır", L"bereit", L"listo", L"готово" } },
    { S_CORE_WAITING,  { L"waiting for game code", L"oyun kodu bekleniyor", L"wartet auf Spielcode", L"esperando el código del juego", L"ожидание кода игры" } },
    { S_DIAG_FOUND,    { L"Natives found: %d", L"Bulunan native: %d", L"Gefundene Natives: %d", L"Natives encontrados: %d", L"Найдено нативов: %d" } },
    { S_DIAG_SEEN,     { L"Seen called by the game: %d", L"Oyunun çağırdığı görülen: %d", L"Vom Spiel aufgerufen gesehen: %d", L"Vistos llamados por el juego: %d", L"Замечено вызовов игрой: %d" } },
    { S_DIAG_TICK,     { L"Script tick: %d  (thread %u)", L"Script tick: %d  (iş parçacığı %u)", L"Script-Tick: %d  (Thread %u)", L"Tick de script: %d  (hilo %u)", L"Тик скриптов: %d  (поток %u)" } },
    { S_DIAG_TICK_NATIVE, { L"Tick native: %016llX", nullptr, L"Tick-Native: %016llX", L"Native del tick: %016llX", L"Нативный тик: %016llX" } },
    { S_DIAG_MAPPED,   { L"Natives mapped by name: %d / %d", L"Adı eşlenen native: %d / %d", L"Per Name zugeordnete Natives: %d / %d", L"Natives asignados por nombre: %d / %d", L"Сопоставлено по имени: %d / %d" } },
    // ---------------------------------------------------------------------------------------------- toasts
    { S_T_LOADED,      { L"ScriptHookVI loaded · trainer menu: F4", L"ScriptHookVI yüklendi · trainer menüsü: F4", L"ScriptHookVI geladen · Trainer-Menü: F4",
                         L"ScriptHookVI cargado · menú del trainer: F4", L"ScriptHookVI загружен · меню трейнера: F4" } },
    { S_T_MARK,        { L"Marker %d recorded", L"İşaret %d kaydedildi", L"Markierung %d gespeichert", L"Marcador %d registrado", L"Метка %d записана" } },
    { S_T_MAPPED,      { L"%d natives mapped", L"%d native eşlendi", L"%d Natives zugeordnet", L"%d natives asignados", L"Сопоставлено нативов: %d" } },
    { S_T_NO_PLAYER,   { L"Player character not found", L"Oyuncu karakteri bulunamadı", L"Spielfigur nicht gefunden", L"No se encontró el personaje del jugador", L"Персонаж игрока не найден" } },
    { S_T_HEALTH,      { L"Health: %d · max (candidate native): %d", L"Can: %d · azami (aday native): %d", L"Gesundheit: %d · max. (Kandidat-Native): %d",
                         L"Salud: %d · máx. (native candidato): %d", L"Здоровье: %d · максимум (кандидат): %d" } },
    { S_T_HEAL,        { L"Health: %d → %d (read back: %d)", L"Can: %d → %d (şimdi okunan: %d)", L"Gesundheit: %d → %d (jetzt gelesen: %d)",
                         L"Salud: %d → %d (leído ahora: %d)", L"Здоровье: %d → %d (сейчас прочитано: %d)" } },
    { S_T_POS,         { L"Position: %.1f  %.1f  %.1f", L"Konum: %.1f  %.1f  %.1f", L"Position: %.1f  %.1f  %.1f", L"Posición: %.1f  %.1f  %.1f", L"Позиция: %.1f  %.1f  %.1f" } },
    { S_T_POS_SAVED,   { L"Position saved: %.1f  %.1f  %.1f", L"Konum kaydedildi: %.1f  %.1f  %.1f", L"Position gespeichert: %.1f  %.1f  %.1f",
                         L"Posición guardada: %.1f  %.1f  %.1f", L"Позиция сохранена: %.1f  %.1f  %.1f" } },
    { S_T_SAVE_FIRST,  { L"Save a position first", L"Önce bir konum kaydet", L"Zuerst eine Position speichern", L"Guarda primero una posición", L"Сначала сохраните позицию" } },
    { S_T_RETURNED,    { L"Back at the saved position", L"Kayıtlı konuma dönüldü", L"Zur gespeicherten Position zurückgekehrt", L"De vuelta en la posición guardada", L"Возврат к сохранённой позиции" } },
    { S_T_NO_MODEL,    { L"%ls: this game has no such vehicle", L"%ls: bu oyunda böyle bir araç yok", L"%ls: dieses Fahrzeug gibt es in diesem Spiel nicht",
                         L"%ls: este juego no tiene ese vehículo", L"%ls: такого транспорта в этой игре нет" } },
    { S_T_UNKNOWN_BUILD, { L"This game build is not recognised; no vehicle requested", L"Bu oyun sürümü tanınmıyor; araç istenmedi",
                           L"Dieser Spiel-Build ist unbekannt; kein Fahrzeug angefordert", L"Versión del juego no reconocida; no se pidió ningún vehículo",
                           L"Эта сборка игры не распознана; транспорт не запрошен" } },
    { S_T_REFUSED,     { L"%ls: the game refused the request (step %d)", L"%ls: oyun isteği reddetti (adım %d)", L"%ls: das Spiel hat die Anfrage abgelehnt (Schritt %d)",
                         L"%ls: el juego rechazó la petición (paso %d)", L"%ls: игра отклонила запрос (шаг %d)" } },
    { S_T_REQUESTED,   { L"%ls is on its way", L"%ls çağrıldı", L"%ls ist unterwegs", L"%ls en camino", L"%ls вызван" } },
    { S_T_WANTED,      { L"Wanted level: %d", L"Aranma seviyesi: %d", L"Fahndungslevel: %d", L"Nivel de búsqueda: %d", L"Уровень розыска: %d" } },
    { S_T_WANTED_CLEARED, { L"Wanted level cleared (read back: %d)", L"Aranma sıfırlandı (şimdi okunan: %d)", L"Fahndungslevel gelöscht (jetzt gelesen: %d)",
                            L"Nivel de búsqueda borrado (leído ahora: %d)", L"Розыск сброшен (сейчас прочитано: %d)" } },
    { S_T_WANTED_SET,  { L"Wanted level: %d → requested %d (read back: %d)", L"Aranma: %d → istenen %d (şimdi okunan: %d)", L"Fahndungslevel: %d → angefordert %d (jetzt gelesen: %d)",
                         L"Búsqueda: %d → pedido %d (leído ahora: %d)", L"Розыск: %d → запрошено %d (сейчас прочитано: %d)" } },
    { S_T_TIME,        { L"Game time %02d:%02d:%02d · %d.%d.%d", L"Oyun saati %02d:%02d:%02d · %d.%d.%d", L"Spielzeit %02d:%02d:%02d · %d.%d.%d",
                         L"Hora del juego %02d:%02d:%02d · %d.%d.%d", L"Игровое время %02d:%02d:%02d · %d.%d.%d" } },
    { S_T_NOT_MAPPED,  { L"The natives for this function are not mapped yet (mods\\ScriptHookVI\\natives.ini)", L"Bu işlevin native'i henüz eşlenmedi (mods\\ScriptHookVI\\natives.ini)",
                         L"Die Natives dieser Funktion sind noch nicht zugeordnet (mods\\ScriptHookVI\\natives.ini)",
                         L"Los natives de esta función aún no están asignados (mods\\ScriptHookVI\\natives.ini)",
                         L"Нативы этой функции ещё не сопоставлены (mods\\ScriptHookVI\\natives.ini)" } },
    { S_T_NO_TICK,     { L"The script tick is not running yet; try again once in the game", L"Script tick henüz çalışmıyor; oyuna girince dene",
                         L"Der Script-Tick läuft noch nicht; im Spiel erneut versuchen", L"El tick de scripts aún no funciona; inténtalo ya dentro del juego",
                         L"Тик скриптов ещё не работает; попробуйте уже в игре" } },
    { S_T_TELEPORTED,  { L"Teleported: %s", L"Işınlanıldı: %s", L"Teleportiert: %s", L"Teletransportado: %s", L"Телепорт: %s" } },
    { S_T_NO_PLACE,    { L"%s: the game has no position for this place", L"%s: oyunda bu yerin konumu yok", L"%s: das Spiel kennt keine Position für diesen Ort",
                         L"%s: el juego no tiene posición para este lugar", L"%s: в игре нет координат этого места" } },
    { S_T_TIME_SET,    { L"Time set to %02d:00 (now reads %02d:%02d)", L"Saat %02d:00 yapıldı (şimdi okunan: %02d:%02d)", L"Zeit auf %02d:00 gesetzt (jetzt: %02d:%02d)",
                         L"Hora puesta a las %02d:00 (ahora: %02d:%02d)", L"Время установлено: %02d:00 (сейчас: %02d:%02d)" } },
    { S_T_WEAPON_GIVEN,   { L"%s given", L"%s verildi", L"%s erhalten", L"Arma entregada: %s", L"Выдано: %s" } },
    { S_T_WEAPON_REFUSED, { L"%s: not added (carry slot full or unknown weapon, step %d)", L"%s: eklenmedi (taşıma slotu dolu ya da silah bilinmiyor, adım %d)", L"%s: nicht hinzugefügt (kein freier Waffenplatz oder Waffe unbekannt, Schritt %d)",
                            L"%s: no se añadió (ranura ocupada o arma desconocida, paso %d)", L"%s: не выдано (слот занят или оружие неизвестно, шаг %d)" } },
    // ---------------------------------------------------------------------------------------------- movement and guns
    { S_PAGE_MOVE,     { L"MOVEMENT", L"HAREKET", L"BEWEGUNG", L"MOVIMIENTO", L"ДВИЖЕНИЕ" } },
    { S_FLY,           { L"Free move (fly mode)", L"Serbest hareket (uçuş modu)", L"Frei bewegen (Flugmodus)", L"Movimiento libre (modo vuelo)", L"Свободное перемещение (полёт)" } },
    { S_FLY_SPEED,     { L"Fly speed (m/s)", L"Uçuş hızı (m/sn)", L"Fluggeschwindigkeit (m/s)", L"Velocidad de vuelo (m/s)", L"Скорость полёта (м/с)" } },
    { S_TP_GUN,        { L"Teleport gun", L"Işınlanma silahı", L"Teleport-Waffe", L"Arma de teletransporte", L"Телепорт-пушка" } },
    { S_VEH_GUN,       { L"Vehicle gun", L"Araç silahı", L"Fahrzeug-Waffe", L"Arma de vehículos", L"Пушка, стреляющая транспортом" } },
    { S_SIT_SPAWNED,   { L"Sit in the spawned vehicle", L"Çağrılan araca otur", L"In das gerufene Fahrzeug setzen", L"Sentarse en el vehículo generado", L"Садиться в вызванный транспорт" } },
    { S_T_FLY_ON,      { L"Fly mode ON · W A S D move · Space up · Ctrl down · Shift fast · Alt slow · Num* off",
                         L"Uçuş modu AÇIK · W A S D hareket · Space yukarı · Ctrl aşağı · Shift hızlı · Alt yavaş · Num* kapat",
                         L"Flugmodus AN · W A S D bewegen · Leertaste hoch · Strg runter · Umschalt schnell · Alt langsam · Num* aus",
                         L"Modo vuelo ACTIVADO · W A S D mover · Espacio subir · Ctrl bajar · Mayús rápido · Alt lento · Num* apagar",
                         L"Полёт ВКЛ · W A S D движение · Пробел вверх · Ctrl вниз · Shift быстро · Alt медленно · Num* выкл" } },
    { S_T_FLY_OFF,     { L"Fly mode off", L"Uçuş modu kapalı", L"Flugmodus aus", L"Modo vuelo desactivado", L"Полёт выключен" } },
    { S_T_NO_AIM,      { L"Nothing to teleport to there", L"Orada ışınlanacak bir yer yok", L"Dort gibt es kein Ziel zum Teleportieren", L"No hay dónde teletransportarse ahí", L"Там некуда телепортироваться" } },
    // ---------------------------------------------------------------------------------------------- player model
    { S_PAGE_MODEL,    { L"PLAYER MODEL (experimental)", L"OYUNCU MODELİ (deneysel)", L"SPIELERMODELL (experimentell)", L"MODELO DEL JUGADOR (experimental)", L"МОДЕЛЬ ИГРОКА (экспериментально)" } },
    { S_PAGE_MODEL_PEOPLE,  { L"PLAYER MODEL: PEOPLE", L"OYUNCU MODELİ: İNSANLAR", L"SPIELERMODELL: MENSCHEN", L"MODELO: PERSONAS", L"МОДЕЛЬ: ЛЮДИ" } },
    { S_PAGE_MODEL_ANIMALS, { L"PLAYER MODEL: ANIMALS", L"OYUNCU MODELİ: HAYVANLAR", L"SPIELERMODELL: TIERE", L"MODELO: ANIMALES", L"МОДЕЛЬ: ЖИВОТНЫЕ" } },
    { S_MODEL_LOADING, { L"The list is read from the game once you are in the world", L"Liste, oyun dünyasına girince oyundan okunur", L"Die Liste wird aus dem Spiel gelesen, sobald du in der Welt bist",
                         L"La lista se lee del juego al entrar en el mundo", L"Список читается из игры после входа в мир" } },
    { S_MODEL_BACK,    { L"Back to my own character", L"Kendi karakterime dön", L"Zurück zu meiner Figur", L"Volver a mi personaje", L"Вернуться к своему персонажу" } },
    { S_T_MODEL_ON,    { L"Playing as %s. Go back to your own character before saving or starting a mission.",
                         L"%s olarak oynuyorsun. Kaydetmeden ya da göreve başlamadan önce kendi karakterine dön.",
                         L"Du spielst als %s. Wechsle vor dem Speichern oder einer Mission zurück zu deiner Figur.",
                         L"Juegas como %s. Vuelve a tu personaje antes de guardar o empezar una misión.",
                         L"Вы играете за %s. Вернитесь к своему персонажу перед сохранением или миссией." } },
    { S_T_MODEL_NO,    { L"%s: the game cannot make this model here (step %d)", L"%s: oyun bu modeli burada oluşturamıyor (adım %d)", L"%s: das Spiel kann dieses Modell hier nicht erzeugen (Schritt %d)",
                         L"%s: el juego no puede crear este modelo aquí (paso %d)", L"%s: игра не может создать эту модель здесь (шаг %d)" } },
    { S_T_MODEL_FAIL,  { L"The game did not make the switch", L"Oyun değişimi yapmadı", L"Das Spiel hat den Wechsel nicht durchgeführt", L"El juego no hizo el cambio", L"Игра не выполнила смену" } },
    { S_T_MODEL_BACK,  { L"Back as your own character", L"Kendi karakterine döndün", L"Wieder deine eigene Figur", L"De vuelta con tu personaje", L"Вы снова свой персонаж" } },
    { S_T_MODEL_OWN,   { L"You are your own character", L"Zaten kendi karakterinsin", L"Du bist deine eigene Figur", L"Ya eres tu personaje", L"Вы и так свой персонаж" } },
    { S_INF_STAMINA,   { L"Infinite stamina and breath", L"Sınırsız dayanıklılık ve nefes", L"Unendliche Ausdauer und Atem", L"Resistencia y aire infinitos", L"Бесконечная выносливость и дыхание" } },
    { S_INF_ARMOR,     { L"Infinite armour (while armour is worn)", L"Sınırsız zırh (zırh giyiliyken)", L"Unendliche Panzerung (mit getragener Weste)", L"Blindaje infinito (con chaleco puesto)", L"Бесконечная броня (пока надет бронежилет)" } },
    { S_INF_AMMO,      { L"Infinite ammo (carried ammo stays full)", L"Sınırsız mermi (taşınan mermi dolu kalır)", L"Unendliche Munition (Vorrat bleibt voll)", L"Munición infinita (la reserva sigue llena)", L"Бесконечные патроны (запас остаётся полным)" } },
    { S_INF_FOCUS,     { L"Infinite focus", L"Sınırsız focus", L"Unendlicher Fokus", L"Concentración infinita", L"Бесконечный фокус" } },
};

// Every enum value has exactly one row, in enum order.
static constexpr bool StringTableInOrder()
{
    for (int i = 0; i < (int)(sizeof g_strings / sizeof g_strings[0]); ++i) if (g_strings[i].id != i) return false;
    return true;
}
static_assert(sizeof g_strings / sizeof g_strings[0] == S_COUNT, "lang.h: one row per string id");
static_assert(StringTableInOrder(), "lang.h: rows must follow the order of enum Str");

static int g_lang = LANG_EN;

static inline void SetLanguage(const char* code)
{
    g_lang = LANG_EN;
    for (int i = 0; i < LANG_COUNT; ++i) if (code && !_stricmp(code, g_langCodes[i])) g_lang = i;
}

// T(S_...) - the string in the current language, English if it has no translation.
static inline const wchar_t* T(int id)
{
    if (id < 0 || id >= S_COUNT) return L"?";
    const wchar_t* s = g_strings[id].t[g_lang];
    return s ? s : g_strings[id].t[LANG_EN];
}
