# Quest guide, location guide, live plot steps, Fade guide, Задания (shared code, history)

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- 2026-11-30 code review of the branch (high): shared core change in core\src\scan_locguide.cpp:
  ExitToward goes round locked and inactive exits (V lines of locguide.txt, tools\exitflags.py),
  an alias given two plots is logged, markers of done steps are listed again. Dragon Age II has no
  locguide.txt, so it is unaffected; both games build. NOT tested in the game.
- 2026-11-30 (goal 7 of ЦЕЛИ.txt, game closed): the location guide covers the Landsmeet and the
  final battle (games\dao\NOTEBOOK.md Stages, Location guide v9): Origins' campaign after the
  origin stories is covered end to end, 391 steps in 9 locations. Data and Python tools only. NOT
  tested in the game.
- 2026-11-30 (goal 6 of ЦЕЛИ.txt, game closed): the location guide covers the Urn of Sacred Ashes
  and Denerim before the Landsmeet (games\dao\NOTEBOOK.md Stages, Location guide v8). Data only.
  NOT tested in the game.
- 2026-11-30 (goal 5 of ЦЕЛИ.txt, game closed): the location guide covers Orzammar and the Deep
  Roads (games\dao\NOTEBOOK.md Stages, Location guide v7), built from the game's own quest markers
  (games\dao\tools\marktable.py). Data and Python tools only. NOT tested in the game.
- 2026-11-30 (goal 4 of ЦЕЛИ.txt, game closed): the location guide covers the Brecilian Forest
  (games\dao\NOTEBOOK.md Stages, Location guide v6). Data and Python tools only; no shared code
  changed. NOT tested in the game.
- 2026-11-30 (goal 3 of ЦЕЛИ.txt, game closed): the location guide covers the Circle Tower
  (games\dao\NOTEBOOK.md Stages, Location guide v5). Shared change: locguide.txt may hold
  "G;<area prefix>;<why>" lines that hand areas to another guide; scan_locguide.cpp
  LocHandedOver(), and TaskList (scan_tasks.cpp) gives the Fade guide's items there. Built for both
  games; Dragon Age II has no locguide.txt, so nothing changes there. NOT tested in the game.
- 2026-11-28 (player: "делать проводник по заданиям охватывающий всю игру плохая идея, мы
  получаем массу мусора. давай сосредоточимся на локации редклиф"): location guide v1, a
  hand-made Redcliffe walkthrough by the game's live plot flags (games\dao\NOTEBOOK.md Stages,
  Location guide v1). Shared: core\src\scan_locguide.cpp, data file locguide.txt (deploy.ps1,
  make_release.ps1), hooks in TaskList, NewQuestList, TaskHome, PollQuests, AddQuestGuide (skips
  its guessed mentions while the guide is on), dev command loc. Built for both games, deployed
  to Origins (game closed), checked offline on the player's last flags; NOT tested in the game.
  Dragon Age II: no locguide.txt, log "locguide: no locguide.txt" once, nothing else changes.
  Outside Redcliffe the old guide is unchanged.
- 2026-11-27 ~03:35: Live steps v2 after the player's "гид ... ерунду показывает": rooms of
  an area list by the engine's area object (RawObject::area, Entry::area; Dragon Age II: 0,
  the old grid check), the scanner hides other rooms, finer step order (games\dao\NOTEBOOK.md
  Stages, Live steps v2). Hot reloaded in Origins, checked by Claude; NOT tested by the player.
- 2026-11-27 ~02:20 (player in Redcliffe): the quest guide follows the game's own plot flags
  (games\dao\NOTEBOOK.md Stages, Quest navigator, Live steps v1; Proven facts, Live plot
  flags). Shared: core\src\plots.h, scan_steps.cpp, nav.h NavGridAt (both navgrid.cpp),
  AddQuestGuide(movie, Player, all), Entry::prio, BuildWorld / AnnounceNextStep in
  scanner.cpp, quiet journal fill. Built for both, hot reloaded in Origins, checked by
  Claude; NOT tested by the player. Dragon Age II at its next start: "steps: no steps.txt"
  once, Задания as before. Then the category Новые задания (shared kCats: Отряд and Враги
  moved to 9 and 10; Dragon Age II: the category says "флаги сюжета не читаются"). The
  player also asked whether the guide covers the whole game:
  Origins and Awakening yes, paid DLC only flags (their conversations are encrypted),
  Dragon Age II needs its own plot table proof.
- 2026-11-26 ~04:15, end of the night (player): Circle Tower finished in Origins. Work is
  on branch hot-reload-guide (not merged into main). Since the first commit there: Fade
  guide fixes (jumps usable from every nearby region, essences for a form, floaty proof of
  a taken essence, companions' nightmares, Fade map pins named by area), quest guide after
  the Fade (stale Fade place ignored), "Тело Ниалла" style names, next/previous character
  reads only the name (details in games\dao\NOTEBOOK.md Stages and Open questions). All hot
  reloaded and checked by Claude through the dev server where possible; the player played
  through most of it. Next time: the gift kinds idea (Open questions), Dragon Age II check
  of the shared changes, merge the branch.
- 2026-11-26 ~01:05 (player): Задания rebuilt around the guide in the shared scanner
  (core\src\scan_tasks.cpp; games\dao\NOTEBOOK.md Stages, Задания rebuilt): one item per
  open quest with its next step, Delete alone now silent, README keys updated. Hot reloaded
  in Origins, checked by Claude through the dev server; NOT tested by the player. Dragon
  Age II at its next start: Задания list one item per journal quest, Home reads it, Delete
  silent. New dev commands: tasks, fadeline, wear. Later: Задания hold only the journal's
  active quest; Ctrl+End retired (does nothing, in both games).
- 2026-11-25 evening (player: Ghidra analysis of both games, a full audit, a plan to
  fix and extend; the Templar's Nightmare guide failed; can navigation and the quest
  guide cover both games and their DLC): Templar's Nightmare fix v1.4 in nav.h / nav.cpp
  / scanner.cpp, built for both games, deployed to Origins, NOT tested
  (games\dao\NOTEBOOK.md Stages, Fade guide v1). Dragon Age II: NavPlan has a new
  optional argument only; no behaviour change there. The plan is under "Improvement
  plan (2026-11-25)" below; the player has not chosen the order yet.

- 2026-11-25 ~13:40 (player in the Fade, Origins): Fade guide v1 and the DLC menu
  state fix built for both games, deployed to Origins ~13:45 (player OK), NOT tested, NOT committed (games\dao\NOTEBOOK.md
  Stages, Fade guide v1; Fade map and DLC menu). Shared parts: menu.cpp says an
  "entry" value other than 1 / 0; nav.cpp NavSetExtra / NavPlan (unused without data);
  scanner.cpp Fade guide (off without fade.txt). In Dragon Age II check: the log says
  "fade: no fade.txt, Fade guide off" once, Delete and Ctrl+End behave as before,
  list rows still say ", выбрано" where they did.
  14:30: Fade fix v1.1 (no melee into fire) and an Origins-only watchdog in
  games\dao\src\gfx.cpp (logs the mod call running over 3 s), after a 24 s freeze on
  the death screen (games\dao\NOTEBOOK.md Test log). Deployed to Origins ~14:35,
  tested 14:19-14:24 (worked). ~15:00: Fade rewards v1.2 (all 21 essences), built for
  both games, deployed to Origins, NOT tested.
