# Scanner, navigation, doors and locks (shared code, history)

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- 2026-12-19 (tester log, Wilhelm's Cellar; games\dao\NOTEBOOK.md Stages): nav.cpp skips
  WalkThroughBarrier (new in objects.h; Dragon Age II returns false). A barrier is closed for its tag
  word alone, so a light-only one can be a false wall. Built for and deployed to both; NOT tested.
- 2026-12-07 (Redcliffe windmill fixes, summary in NOTEBOOK.md Status): Shared: nav.cpp skips
  FloorHatch (new in objects.h; Dragon Age II returns false), a clearer "walking straight" log line;
  scan_walk.cpp does not try to open a hatch.
- 2026-12-06 (tester log of 0.5.0, player: "исправляй все"; Origins): three fixes, games\dao\
  NOTEBOOK.md Stages, Tester fixes 2026-12-06. Shared: nav.cpp GatherBlockers skips doors of
  other rooms (scan::g_heroArea; Dragon Age II objects carry no area, unaffected); scanner.cpp
  leaves out generic props not in play (tag genip_; Dragon Age II placeables are always in
  play, unaffected) and weighs the pick skill (scan::LockState, lock 5; Dragon Age II lock is
  always 0). RawObject gained pickLevel, pickRank, lockBy. New tool games\dao\tools\ncsdis.py
  (.ncs disassembler). Built for both, hot reloaded in Origins and checked through the dev
  server; Dragon Age II deployed with the game closed. NOT tested by the player in either game.
- 2026-12-04 (tester: objects in the Redcliffe chantry would not respond; Origins): the
  tester's log showed walks arriving and locked chests, a crate and a bookshelf answering
  nothing. Now the scanner tells what the game's lock check allows ("заперто, можно вскрыть /
  нужен ключ / вскрыть может разбойник") and a use watch says "Ничего не произошло" when the
  game shows nothing after Enter (games\dao\NOTEBOOK.md Stages, Locks and silent objects v1).
  Shared: RawObject::lock (Origins reads it, Dragon Age II leaves 0), scanner.cpp UseVerb,
  StartUseWatch, UseWatchTick, menu.cpp g_noticeAt / LastNoticeAt. Built for both games,
  deployed with the games closed; NOT tested. Dragon Age II: Enter on objects as before, a
  "Ничего не произошло" may now follow an object use that changes nothing visible.
- 2026-11-24 late (player: "пройти всю игру сканером и автоходом", no manual walking;
  chose the game's own path grid): Navigation v1 built for both games, deployed to
  Origins only (~22:10), tested 22:12-22:37 (good up to Godwin's closet, then shut in
  by a broken door it counted as shut); fix v1.1 (DoorBroken) built for both games
  2026-11-25, deployed to Origins 01:04, NOT tested (games\dao\NOTEBOOK.md Stages, Navigation v1;
  Proven facts, Path grid and Placeable state).
  New shared files core\src\nav.h / nav.cpp, per game navgrid.cpp; objects.h gains
  RawObject.appearance, DoorHalfWidth and DoorBroken. Dragon Age II: ReadNavGrid,
  DoorHalfWidth and DoorBroken are stubs, so its walking must behave exactly as before; check that
  End still walks, no ", не дойти" ever appears, Ctrl+End says "новых целей
  поблизости нет" or walks to an exit by straight distance.
- 2026-11-24 evening (player in the Circle Tower, Origins): shared scanner.cpp
  changes built for both games, deployed to Origins ~20:10 (Dragon Age II not
  deployed), NOT committed: autowalk opens a closed door it stopped at
  and says "Путь закрыт" at a locked one; Задания lists "особое, <name>" for objects
  and people with the area's own tag; the quest guide (Origins only: index
  games\dao\data\quests.txt from the game files, people who move a quest on and
  the exit towards its next area, "Дальше:" after Delete) (games\dao\NOTEBOOK.md
  Stages, Doors on the way, Quest navigator). In Dragon Age II check: no false
  "Путь закрыт" at stops, what "особое" lists (its tags are unproven for this
  rule), "guide: no quests.txt" and nothing else from the guide.
