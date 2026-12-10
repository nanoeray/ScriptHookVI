# ScriptHookVI

[English](../README.md) · [Türkçe](README.tr.md) · [Deutsch](README.de.md) · **Español** · [Русский](README.ru.md)

[![build](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml/badge.svg)](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml)
[![release](https://img.shields.io/github/v/release/nanoeray/ScriptHookVI?include_prereleases)](https://github.com/nanoeray/ScriptHookVI/releases)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](../LICENSE)

*Esta es una traducción del README en inglés; si hay alguna diferencia, prevalece la versión en inglés.*

ScriptHookVI es un script hook para **GTA VI** (build del título de Xbox **930.048.020**) que funciona en Windows con el
runtime **darner** o **larp** (ambos probados y compatibles). Funciona como ScriptHookV con GTA V: encuentra los natives de script del juego en tiempo de ejecución,
ejecuta tus mods en el propio hilo de scripts del juego y les ofrece una API de C++ al estilo de ScriptHookV
(`scriptRegister`, `WAIT`, `nativeInit` / `nativePush64` / `nativeCall`, `invoke<>` ...).

Incluye un primer mod, **NativeTrainerVI**, un menú de trainer dentro del juego (F4) disponible en inglés, turco,
alemán, español y ruso.

> 👩‍💻 **¿Vas a escribir un mod?** Lee la **[Guía para desarrolladores de mods (docs/DEVELOPING.md)](DEVELOPING.md)**.

---

## Contenido

- [Estado y limitaciones](#estado-y-limitaciones)
- [Instalación](#instalación)
- [Desinstalación](#desinstalación)
- [Instalar otros mods: la regla `mods\<ModName>\`](#instalar-otros-mods-la-regla-modsmodname)
- [El trainer (NativeTrainerVI)](#el-trainer-nativetrainervi)
- [Configuración](#configuración)
- [Solución de problemas](#solución-de-problemas)
- [Compilar desde el código fuente](#compilar-desde-el-código-fuente)
- [Cómo funciona](#cómo-funciona)
- [Créditos y aviso legal](#créditos-y-aviso-legal)

## Estado y limitaciones

Este es un proyecto temprano hecho por la comunidad. Léelo antes de instalarlo.

| Área | Estado |
| --- | --- |
| Búsqueda de natives, script tick, fibers, carga de mods | Funciona. La tabla de natives se lee del código del juego en tiempo de ejecución; no se modifica nada en el disco. |
| Jugador: salud, posición, teletransporte | Funciona. *Teletransporte a un lugar* tiene 7 puntos fijos y 32 lugares con nombre cuya posición resuelve el propio juego en tiempo de ejecución (si el juego no tiene posición para un lugar, se avisa y no pasa nada). |
| Nivel de búsqueda: leer, borrar, "nunca buscado" | Funciona. Subir el nivel (+1 estrella, 5 estrellas) es **experimental**. |
| Reloj del juego | Funciona: leer la hora y ponerla a las 00:00 / 06:00 / 12:00 / 18:00. |
| Generar vehículos | Funciona (confirmado en el juego). La página *Generar vehículo* lista las 319 variantes de vehículos de la build del título 930.048.020 y pone la elegida 6 m delante de ti. Usa la petición interna de creación del juego en direcciones fijas válidas solo para esta build: se comprueban primero y en cualquier otra build no se pide nada. |
| Invencibilidad, resistencia y aire infinitos, concentración infinita, blindaje infinito, munición infinita | Funciona. El blindaje solo puede mantenerse lleno mientras se lleva un chaleco. La munición infinita rellena la munición que llevas (no el cargador); forma parte del inventario, así que acaba en la partida guardada. |
| Movimiento libre (modo vuelo), arma de teletransporte, arma de vehículos | Funciona. Las armas responden al ratón (mantén el botón derecho, clic izquierdo); un mando no las activa. |
| Modelo del jugador | **Experimental, aún no confirmado en el juego.** La lista se lee de las definiciones de peds del propio juego; solo algunas tienen nombre, el resto se muestra por sus etiquetas y su identificador. Mientras juegas con otro modelo el juego no sabe qué personaje de la historia está activo: vuelve a tu personaje antes de guardar o empezar una misión. |
| Dar armas | **Funciona hasta el límite de carga del juego** (confirmado en el juego). La página *Dar arma* lista 95 armas. Las reglas de carga del propio juego siguen aplicándose (por ejemplo, solo dos armas largas): un arma para una ranura ocupada se rechaza y todavía no se conoce forma de evitarlo. Igual que la generación de vehículos, usa funciones internas del juego en direcciones fijas que se comprueban antes y solo funcionan en la build del título 930.048.020. |
| Variables globales de script (`getGlobalPtr`) | No disponible; devuelve `nullptr`. |

Es importante saber:

- **Los nombres de los natives son provisionales.** Los hashes de natives de GTA VI no coinciden con ninguna base de datos pública. Los nombres usados aquí
  (`PLAYER_PED_ID`, `GET_PED_WANTED_LEVEL`, `GET_VEHICLE_MODEL_FROM_SPEC` ...) los puso este proyecto
  tras rastrear lo que llama el juego; algunos pueden ser incorrectos y cambiar de nombre más adelante.
- **Ligado a la build del título 930.048.020.** Los hashes y las pocas direcciones fijas proceden de esa build. Otra
  build puede romper algunas funciones o todas.
- Solo para un jugador. No lo uses en ningún sitio donde pueda afectar a otros jugadores.

## Runtimes compatibles

| Runtime | Estado | Cargador |
| --- | --- | --- |
| **darner** | ✅ probado, funciona | `xinput1_4.dll` en la carpeta del juego |
| **[larp](https://github.com/larpcity/larp)** (probado con v1.2.3) | ✅ probado, funciona | `winmm.dll` junto a `larp.exe` |

El script hook (`ScriptHookVI.dll`), los mods y los ajustes son los mismos en ambos; solo cambia el pequeño
cargador. Los dos cargadores pueden estar instalados a la vez.

## Instalación

1. Descarga `ScriptHookVI-<version>.zip` desde la página de [Releases](https://github.com/nanoeray/ScriptHookVI/releases).
2. Extrae **todo** en la carpeta del juego, la que contiene el `.exe` del juego (con darner, `darner.exe`
   también está ahí). Deberías tener:

   ```
   <game>\xinput1_4.dll                              loader for darner (passes XInput through to Windows)
   <game>\ScriptHookVI.dll                           the script hook
   <game>\mods\ScriptHookVI\ScriptHookVI.ini         settings
   <game>\mods\NativeTrainerVI\NativeTrainerVI.asi   the trainer mod
   <game>\larp\winmm.dll                             loader for larp (see step 3)
   ```

3. **Solo larp:** mueve `<game>\larp\winmm.dll` junto a `larp.exe` (la carpeta `bin` de larp). Con darner,
   sáltate este paso.
4. Inicia el juego como siempre. Tras unos segundos aparece la línea *"ScriptHookVI cargado · menú del trainer: F4"* en
   la esquina superior izquierda. El trainer funciona cuando ya estás en el mundo del juego.

`xinput1_4.dll` es un pequeño sustituto que `darner.exe` carga de todos modos al arrancar; reenvía cada llamada de XInput
al `xinput1_4.dll` propio de Windows y carga `ScriptHookVI.dll`. `winmm.dll` hace lo mismo para larp, que carga
como mod un `winmm.dll` colocado junto a `larp.exe`: reenvía cada llamada al `winmm.dll` propio de Windows y
carga `ScriptHookVI.dll` desde la carpeta del juego. No se sustituye ni se modifica ningún archivo del juego.

## Desinstalación

Borra `<game>\xinput1_4.dll` (darner) o el `winmm.dll` que está junto a `larp.exe` (larp). Solo con eso se desactiva todo. Para quitarlo por completo, borra también
`<game>\ScriptHookVI.dll` y la carpeta `<game>\mods`.

## Instalar otros mods: la regla `mods\<ModName>\`

Cada mod vive en **su propia carpeta** dentro de `mods`:

```
<game>\mods\<ModName>\<ModName>.asi
<game>\mods\<ModName>\(the mod's own settings, logs, data)
```

- Se carga cada `.asi` que esté directamente dentro de la carpeta de un mod.
- **Los archivos `.asi` sueltos se rechazan a propósito**, ya sea en la carpeta del juego o directamente en `mods\`. El log dice
  `NOT loaded: X.asi lies loose ...`. Así los archivos de cada mod quedan juntos y quitar un mod es tan
  sencillo como borrar su carpeta.
- Para desactivar un mod sin borrarlo, cambia el nombre de su carpeta para que empiece por `_` (por ejemplo
  `mods\_NativeTrainerVI`).
- `mods\ScriptHookVI\` pertenece al propio hook (ajustes, log, archivos de traza, `natives.ini`).

## El trainer (NativeTrainerVI)

<p align="center">
  <img src="images/menu-main.png" width="250" alt="NativeTrainerVI: main menu">
  <img src="images/menu-player.png" width="250" alt="NativeTrainerVI: player page">
  <img src="images/menu-vehicles.png" width="250" alt="NativeTrainerVI: vehicle list">
</p>
<p align="center">
  <img src="images/menu-movement.png" width="250" alt="NativeTrainerVI: movement page">
  <img src="images/menu-weapons.png" width="250" alt="NativeTrainerVI: weapon list">
</p>

| Tecla | Acción |
| --- | --- |
| `F4` | abrir / cerrar el menú |
| `Num8` / `Num2` o `↑` / `↓` | moverse |
| `Num5` o `Enter` | elegir |
| `Num-`, `Num0` o `Backspace` | atrás |
| `Num4` / `Num6` o `←` / `→` | cambiar un valor (velocidad de vuelo) |
| `Num*` | modo vuelo sí / no |
| `PgUp` / `PgDn` | página arriba / abajo en listas largas (mantén `↑` / `↓` para desplazarte) |

Páginas: **Jugador** (mostrar salud, recargar salud, mantener la salud al máximo, invencibilidad), **Nivel de búsqueda** (mostrar,
borrar, nunca buscado, +1 estrella, 5 estrellas), **Teletransporte** (mostrar / guardar posición, volver a la posición guardada, 5 metros adelante, 3 metros arriba), **Teletransporte a un lugar** (7 puntos fijos, 32 lugares con nombre),
**Mundo** (mostrar la hora del juego, ponerla a las 00/06/12/18 h), **Generar vehículo** (319 vehículos, lista desplazable), **Dar arma** (95 armas), **Registro** (marcadores numerados del 1 al 10 para encontrar natives,
consulta la [guía para desarrolladores](DEVELOPING.md#discovering-new-natives)) y **Diagnóstico** (estado del núcleo,
recargar asignaciones de natives).

Novedades de 0.9: **Movimiento** (movimiento libre / modo vuelo: `W` `A` `S` `D` según la cámara, `Space` arriba,
`Ctrl` abajo, `Shift` rápido, `Alt` lento; también hace volar el vehículo en el que vas), **Jugador** añade
resistencia y aire infinitos, blindaje infinito y munición infinita, **Dar arma** empieza con el *arma de
teletransporte* (apunta, clic: vas al punto al que apuntas) y el *arma de vehículos* (dispara el último
vehículo que generaste), **Generar vehículo** puede sentarte en el vehículo nuevo y **Modelo del jugador**
(experimental) te deja jugar como otro ped.

Las imágenes de arriba se hacen sin el juego con `tools\preview` (una ventana y una `ScriptHookVI.dll` de sustitución).

Una opción cuyos natives aún no se conocen aparece como *sin asignar* y no hace nada. El menú se dibuja en una
pequeña ventana transparente a los clics sobre el juego; solo se muestra mientras la ventana del juego tiene el foco.

## Configuración

`<game>\mods\ScriptHookVI\ScriptHookVI.ini` (se crea con los valores por defecto si no existe; se lee al iniciar el juego):

| Clave (`[core]`) | Por defecto | Significado |
| --- | --- | --- |
| `language` | `auto` | Idioma del trainer y de los mods que usan `shviLanguage()`: `auto` (idioma de visualización de Windows), `en`, `tr`, `de`, `es`, `ru`. Cualquier otro valor vuelve al inglés. |
| `trace` | `1` | Escribe `ScriptHookVI_trace.tsv` y `ScriptHookVI_events.tsv` (qué natives llaman los scripts del juego, con sus argumentos). |
| `trace_returns` | `1` | Registra también lo que devolvió cada native trazado. |
| `trace_minutes` | `60` | Cuánto tiempo sigue funcionando el sondeo después de instalar el script tick. |
| `tick_native` | `0` | Hash (hex) del native que se engancha para el script tick; `0` = elegir automáticamente. |
| `min_tick_ms` | `4` | Separación mínima entre dos script ticks, en ms. |
| `load_asi` | `1` | `0` = no cargar ningún mod. |

`<game>\mods\ScriptHookVI\natives.ini` contiene la tabla compartida nombre → hash (`[natives]`, `NAME=HASH` en hex).
Se rellena automáticamente con cada nombre que pide un mod (`0` = aún no se conoce). Puedes añadir o corregir
entradas ahí; la opción *Diagnóstico → Recargar asignaciones de natives* del trainer lo vuelve a leer.

## Solución de problemas

Todo lo que hace el hook se escribe en **`<game>\mods\ScriptHookVI\ScriptHookVI.log`** (se vacía cuando
supera 1 MB). Empieza por ahí.

| Síntoma | Qué comprobar |
| --- | --- |
| No hay ningún archivo de log (darner) | `xinput1_4.dll` y `ScriptHookVI.dll` deben estar en la misma carpeta que `darner.exe`. |
| No hay ningún archivo de log (larp) | `winmm.dll` debe estar junto a `larp.exe` y `ScriptHookVI.dll` en la carpeta del juego. El `logs\play.log` de larp empieza con una línea `mods  winmm.dll: ...` cuando ha detectado el cargador. |
| `no game code after 10 minutes` | El proceso no está ejecutando el juego (o una build que esta versión no puede leer). |
| El menú dice *"El tick de scripts aún no funciona"* | Espera a estar en el mundo del juego. El log debería mostrar `tick hook installed on native ...`. Si sigue diciendo `no tick for 15 s`, pon en `tick_native` un native de `ScriptHookVI_trace.tsv` que se llame en cada ronda. |
| Las opciones aparecen como *sin asignar* | Sus natives no se conocen para esta build. Revisa `natives.ini`. |
| Un mod no se carga | Busca `NOT loaded` o `FAILED to load` en el log. Los mods deben estar en `mods\<ModName>\`. |
| Un mod se detuvo | Líneas `crash: ...` y `script ... crashed` en el log: ese script se detuvo y el juego sigue funcionando. Envía esas líneas al autor del mod. |
| El menú no aparece | El overlay solo se muestra mientras la ventana del juego está en primer plano. |

Cuando informes de un problema, adjunta `ScriptHookVI.log` e indica qué build del juego usas.

## Compilar desde el código fuente

Requisitos: Windows 10/11 x64 y **Visual Studio 2022** o **Build Tools for Visual Studio 2022** con
la carga de trabajo *Desktop development with C++*.

```bat
git clone https://github.com/nanoeray/ScriptHookVI.git
cd ScriptHookVI
build.bat test
test\run_selftest.bat
```

`build.bat` encuentra Visual Studio con `vswhere`, o usa el compilador del Developer Prompt actual. El resultado
va a `out\`: `ScriptHookVI.dll`, `ScriptHookVI.lib`, `xinput1_4.dll`, `winmm\winmm.dll`, `NativeTrainerVI.asi`,
`HelloVI.asi` y, con `test`, también `fake_game.exe` y `scan_test.exe`.

`test\run_selftest.bat` carga el núcleo en `fake_game.exe`, un "juego" sustituto con 2000 handlers construidos
exactamente como los del título, y comprueba el escaneo, el sondeo, el tick hook, los fibers y `nativeCall`
(código de salida 0 = correcto). No hace falta ningún archivo del juego. Para crear los zips de la release: `tools\package.ps1 -Version vX.Y.Z`.

Todo se compila con el runtime de C estático (`/MT`); consulta en la
[guía para desarrolladores](DEVELOPING.md#why-mt-is-required) el porqué.

La integración continua compila y ejecuta las autopruebas en cada push y pull request; al subir una etiqueta `v*` se compilan los
zips de la release y se publica una release en GitHub.

Estructura del repositorio:

```
src/          core (ScriptHookVI.dll) and the two loaders (xinput1_4.dll for darner, winmm.dll for larp)
sdk/main.h    the mod SDK header
trainer/      NativeTrainerVI (lang.h holds all its texts)
examples/     HelloVI, a minimal example mod
test/         stand-in game and offline scanner test
tools/        packaging script
docs/         translated READMEs, developer guide, release notes
```

## Cómo funciona

1. `darner.exe` carga `xinput1_4.dll` (el nuestro), o `larp.exe` carga `winmm.dll` (el nuestro); cualquiera de
   los dos carga `ScriptHookVI.dll`.
2. El núcleo espera hasta que el código del título (`darner-image-*.dll` o `larp-image-*.dll`) está mapeado y lo escanea en busca de handlers de natives.
   Cada handler lleva su propio hash de 64 bits, así que la tabla hash → handler se lee directamente del código.
3. Durante un tiempo registra qué natives llaman los scripts del juego (breakpoints de un solo uso en las entradas de los handlers);
   así es como se identifican los natives, y elige uno que se llame en cada frame.
4. Ese native recibe un pequeño desvío: el **script tick**. En cada tick se ejecutan los scripts de mods registrados, cada uno
   en su propio fiber, en el hilo de scripts del juego: el mismo modelo que ScriptHookV.
5. Los mods se cargan desde `mods\<ModName>\` y llaman a los natives a través de la API exportada.

## Créditos y aviso legal

- Inspirado en ScriptHookV de Alexander Blade y en
  [ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet). No se usa código de ninguno de los dos.
- Publicado bajo la [licencia MIT](../LICENSE).

**ScriptHookVI es un proyecto no oficial, hecho por fans.** No está afiliado, respaldado ni vinculado de ninguna forma con
Rockstar Games, Take-Two Interactive ni Microsoft. *Grand Theft Auto* y *GTA* son marcas comerciales de sus
respectivos propietarios. Este repositorio **no contiene código, datos ni recursos del juego**: el hook lee lo que necesita
de la memoria del juego en ejecución, en tiempo de ejecución. Necesitas tu propia copia del juego obtenida legalmente. Úsalo
bajo tu propia responsabilidad; los autores no se hacen responsables de ningún daño, baneo ni partida guardada perdida.
