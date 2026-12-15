# Code layout, loader and hot reload, dev server, refactor and code audit

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- Layout:
  - core\src: main (probe, crash filter, memory line), log, speech (Prism), menu
    reader, nav (routes on the game's path grid), the scanner, the shared interfaces
    objects.h, move.h and nav.h. The scanner is split by topic since 2026-11-25 (all in
    namespace scan, shared types, constants, extern globals and prototypes in
    scan_internal.h): scanner.cpp (entries, categories, speech, "where next", the key
    handling ScannerTick, F10 dump), scan_walk.cpp, scan_quests.cpp (journal and quest
    guide), scan_combat.cpp, scan_party.cpp (quickbar, party, plot actions, approval),
    scan_fade.cpp (Origins' Fade guide), scan_steps.cpp (live plot flags, Новые задания),
    scan_locguide.cpp (the location guide, locguide.txt). A new function used in two files gets its
    prototype in scan_internal.h; a new global is defined in its topic file and declared
    extern there.
  - core\agent\daoaccess.as: the Flash agent (AS2), the same for both games; its
    global is still called DAOAccess in both.
  - core\installer: setup.cpp and build_setup.ps1 (the installer).
  - core\watcher\watcher.cpp: <Mod>Watch.exe, closes programs left behind after the
    game exits (Dragon Age II: the EA app; games\da2\NOTEBOOK.md, Decisions).
  - games\<game>\game.h: names, folders, process names, proven builds, registry keys;
    read by the mod and the installer. Origins also sets PARTY_PICKER_LIST.
  - games\<game>\src: gfx.cpp / gfx.h (Scaleform GFx 2.x in Origins, 3.x in Dragon
    Age II), objects.cpp (world objects at that exe's addresses), move.cpp.
  - games\<game>\tools: that game's research scripts; tools\: shared scripts
    (build_agent.py, as2dis.py, methods.py) and games.ps1 (names for the scripts).
- Loader and core (since 2026-11-25 late, hot reload): bin_ship\scripts\<Mod>.asi is
  only the loader (core\loader\loader.cpp); the mod itself is
  scripts\<Mod>\<Mod>Core.dll, loaded from a copy in scripts\<Mod>\run and started by
  its export ModStart(modDir, generation). Every game patch goes through
  modlife.h PatchPointer, every thread through StartModThread, every hook function
  holds a HookGuard; ModStop undoes the patches, waits for the hooks to go idle and
  ends the threads. With scripts\<Mod>\dev.txt (deploy.ps1 writes it, releases do not)
  the loader reloads when a new core file lands or the dev server says "reload", and
  the dev server (core\src\devserver.cpp, scan_dev.cpp) listens on 127.0.0.1:27071
  (Origins) / 27072 (Dragon Age II). Claude's client: python tools\dev.py dao|da2
  <command> (help, pos, scan, objects, grids, plan x y, plan id N, fade, say, ping,
  reload). The mod folder comes from ModStart (ModDir()), never from the module path
  (the core runs from a copy). Not covered by reload: the loader itself, dinput8.dll,
  prism.dll and the Flash agent (a game restart).
- 2026-11-25 ~23:55 (player, passing on Alex's advice: "возможность перезагружать мод,
  не выключая саму игру ... вместе с сервером разработки", for all projects; player
  chose to build it now, before the Templar's Nightmare fix): hot reload and the dev
  server built for both games (Project, Loader and core), deployed to Origins with
  dev.txt, NOT tested. The rule is in the player's global CLAUDE.md. Test plan,
  Origins: start the game, the log shows "loader: core 0 loaded", "development mode",
  "dev server: listening on 127.0.0.1:27071"; tools\dev.py dao ping / pos / fade answer;
  then a deploy with the game running: "loader: reload (new build)", "mod stop: hot
  reload", "core reloaded (1)", spoken "Мод перезагружен", the scanner and menus work
  as before. Dragon Age II: built only; check the same at its next start.
  PROVEN in Origins 2026-11-26 00:00-00:05: "loader: core 0 loaded", dev server on
  27071, ping / pos / objects / plan / fade / wear answered; deploy with the game running
  reloaded the core twice (stop 0.26 s, no crash, "Мод перезагружен"). deploy.ps1 now
  compares the loader's version line ("DragonAgeAccessLoader vN" in loader.cpp, raise it
  with every loader change), since builds are not byte-identical; the loader in the
  game is still the first one (no version line) until the next deploy with the game
  closed.
- 2026-11-25 ~19:30 (player: "составь план наиболее эффективной реализации и запускай
  большую работу", testing later): built for both games and deployed to both (both
  closed), NOT tested in either game, NOT committed. Done (Improvement plan below):
  - stage 1 refactor: scanner.cpp split into six files + scan_internal.h by a script
    (scratchpad split_scanner.py): no code line changed except default arguments
    moved to the prototypes; a line-by-line multiset check of old vs new showed only
    those and the new declarations; both games build.
  - stage 2 Dragon Age II navigation: games\da2\src\navgrid.cpp reads the proven grid;
    EnumObjects reads the engine object list (the id walk is the fallback; the first
    three lists are compared with the walk in the log); doors have no broken state
    there (DoorBroken stays false, proven from its tables).
  - stage 4 part: Awakening in quests.txt (games\dao\NOTEBOOK.md Stages, Quest navigator).
  Test plan, Origins: the Templar's Nightmare (Fade v1.4), then any normal walk with End
  and Ctrl+End, Delete in a quest area, one fight (the split touched every feature);
  in Awakening (if a save is there): Delete and Задания list "по заданию «...»".
  Dragon Age II: load a save, PageDown list as before, End walks (log "nav: route N
  legs"), Ctrl+End "куда дальше", the log lines "objects: engine object list on" and
  "objects: list N ids, M read ...; walk K ..." with M close to K.

Code audit (2026-11-25, sizes and structure read, not a line-by-line review):
- core\src\scanner.cpp 4 100 lines, about 70 globals: scanner, walking, quests, quest
  guide, combat, quickbar, party, plot actions, Fade guide, "where next" and the key
  handling in one file. Hard to change one part safely; the Fade code alone calls
  EnumObjects 6 times per Ctrl+End (cheap now: 0 ms with the engine list).
- core\src\menu.cpp 2 060 lines (menu reader, sections, typing, party chooser);
  core\agent\daoaccess.as 1 750 lines (AS2, both games).
- games\<game>\src\objects.cpp: the same functions twice with other addresses (fine by
  the project rule), but Dragon Age II still walks ids where Origins reads the list.
- Shared code is built for both games but only Origins gets tested; Dragon Age II has
  not been played since 2026-11-20 (many "check in Dragon Age II" items in Status).
- Pitfall met again: windows.h macros near / far (renamed to closest).
