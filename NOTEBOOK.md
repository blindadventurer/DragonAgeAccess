# Notebook: Dragon Age Access (shared core)

This notebook holds what both games share. Each game has its own notebook with its
exe, addresses, stages and tests: games\dao\NOTEBOOK.md (Dragon Age: Origins) and
games\da2\NOTEBOOK.md (Dragon Age II).

## Project

- One folder and one repository for both mods since 2026-11-19 (see Decisions).
  Before that they were two folders, DragonAgeOriginsAccess and DragonAge2Access
  (kept on the player's PC as a backup until the merged build is proven in both
  games; paths like src\scanner.cpp or tools\erf3.py in the game notebooks mean
  core\src\... or games\<game>\tools\... now).
- Code layout, the loader and hot reload, the dev server, the 2026-11-25 refactor and code audit:
  notes/architecture.md.

- Build: build.ps1 [-Game dao|da2|all] -> build\<game>\<Mod>.asi (loader),
  build\<game>\<Mod>Core.dll and the agent .gfx; deploy.ps1 copies into the player's
  games (paths at its top); with the game running it copies only the .txt data and
  then the core (hot reload); make_release.ps1
  -Version X -> release\DAOAccess-X.zip, release\DA2Access-X.zip and
  release\DragonAgeAccess-Setup.exe (the one installer, no mod files inside).
- Names per game: Origins DAOAccess / daoaccess.gfx / Documents\BioWare\Dragon Age;
  Dragon Age II DA2Access / da2access.gfx / Documents\BioWare\Dragon Age 2.
- testers logs\ (since 2026-11-20, git-ignored: other people's play, names and
  typed text): mod logs the player collects from testers. The game notebooks' test
  logs say which tester log a finding came from.

## Status

Newest first. Older entries are in the notes files by topic (index under "Notes files").

- 2026-12-10, release v0.6.0 (player: "делай релиз"; minor bump: a new feature): feature commit
  fdfe10b (whom enemies attack, Ctrl+Enter defend orders, ally warnings; games\dao\NOTEBOOK.md
  Stages) and changelog commit f796af9 pushed to main; make_release.ps1 -Version 0.6.0 built
  DAOAccess-0.6.0.zip (SHA-256 32BCF77A...A44E, 23 files), DA2Access-0.6.0.zip (E807396D...4A48,
  22 files), installer 1.4 (32B748D1...C15F); no dev.txt, the new changelog inside. Published as a
  normal release "0.6.0 (тестовая версия)", notes = the 0.6.0 changelog. Proven: releases/latest
  redirects to v0.6.0, the three downloaded assets match these hashes. Released while the keys and
  the ally warnings are NOT tested by the player (orders proven through the dev server).

- 2026-12-07 (tester log of 0.5.1, player: "Да, исправляй"; Origins, Redcliffe windmill): the
  path grid is now picked by the hero's room (map key = area object id, from the exe's code)
  and trap doors are never walls (games\dao\NOTEBOOK.md Stages, Windmill fixes 2026-12-07).
  Shared: nav.cpp skips FloorHatch (new in objects.h; Dragon Age II returns false), a clearer
  "walking straight" log line; scan_walk.cpp does not try to open a hatch. Built for both,
  deployed to both with the games closed. Origins proven by the player the same evening (the
  windmill crate opened, the walk out worked, grid keys = room ids); Dragon Age II NOT tested.

## Notes files

Read the notes file of a feature before working on it; search all of notes/ before calling something
unknown. Each game's own stages, facts and tests stay in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- notes/architecture.md: code layout (core, agent, installer, watcher, per-game files), the loader and core
  with hot reload and the dev server (proof of 2026-11-26), the 2026-11-25 refactor and DA2 navigation
  work, the code audit.
- notes/releases.md: every release from v0.2.0 to v0.5.2 (commits, hashes, what was untested) and the
  prism.dll user-name fix of 2026-12-04.
- notes/scanner-nav.md: shared scanner and navigation changes: Navigation v1 and DoorBroken, doors on the
  way, locks and the use watch, tester fixes of 0.5.0.
- notes/guides.md: quest guide, location guide v1-v9 (goals 3-7), live plot steps v1-v2, Задания rebuilt,
  Fade guide v1-v1.4, the hot-reload-guide branch night.
- notes/menus.md: Flash agent v35-v43 and menu.cpp changes (codex, money, pause, level-up, item destroy,
  tactics, received items, aimed abilities, Fixes v10-v12) and what to check in each game.
- notes/steam-and-merge.md: the switch of both games to Steam and the first-test checklist of the merged build.
- notes/reverse-engineering.md: Ghidra (project, ghidra_cli.py, the 2026-12-10 failure), capstone, Frida
  through the gadget, SafetyHook, Inquisition and other BioWare games, facts found for the improvement plan
  (script command table, plot flags, ERF formats, path grids, Dragon Age II dump).
- notes/puzzles.md: the puzzle plan (open question, not chosen by the player).
- notes/installer.md: the one installer (how it works, LAA and Steamless, Russian text, Steam launch option,
  the 2026-11-20 release order), its proven runs and its pitfalls.
- notes/test-log.md: one line per test of the shared parts (installer runs in a scratch folder and with NVDA).

## Improvement plan (2026-11-25, offered to the player, order not chosen)

Plan, in stages; each ends with one test run by the player (Status names what to check):
0. Origins, now: test the Templar's Nightmare fix (v1.4), then finish the Fade.
1. Refactor without behaviour change: DONE 2026-11-25 (split by topic, Status). Left:
   one object snapshot per tick shared by the topics; nav picks the grid by the area key.
2. Dragon Age II navigation: DONE 2026-11-25 except door widths (appearance offset of
   its placeables unknown; door words in tags and names stand in, half width 1.6 m).
   Waits for the in-game test.
3. Script bridge (Origins first): one Frida capture of a real GetPartyPlotFlag call, then
   the mod calls engine commands itself on the game thread; the quest guide drops steps
   already done and names the next one. Then Dragon Age II with its own ids.
4. Quest guide coverage: Awakening (plain files, questindex.py; DONE 2026-11-25); Dragon Age II
   campaign_base (compressed ERF V3, erf3.py; check its .plo / .dlg format); Origins
   paid DLC and Dragon Age II DLC from the journal, markers and live flags only.
5. Backlog and polish (games\dao\NOTEBOOK.md Backlog: tooltips run together, the
   achievement popup, Shift+Tab and the Steam overlay, camp double exits, floaty queue).

## Mods to install (player's wish, not done yet)

- 2026-11-22: player asked for links to the most popular content and improvement
  mods of both games (no UI, no textures), to download and then install with
  Claude: MODS.md (Nexus API v2 GraphQL, top 320 per game by endorsements, name
  filter op WILDCARD finds Russian translations). Not installed yet. Install one
  group at a time and check the access mod after each (gfx overrides, Russian
  text in override\enpy against Qwinn's Fixpack, party picker with Extra Dog
  Slot, autowalk with Faster Runspeed).

## Walkthroughs (player 2026-11-30: "вот тебе полное прохождение", task not given yet)

- IGN wiki walkthroughs saved as plain text, one file per page in the wiki's order, by
  tools\walkthrough.py (curl-like download of each page's __NEXT_DATA__ text; WebFetch is refused
  for ign.com, plain HTTP works): games\dao\work\walkthrough (327 pages, 1.5 MB: origins, main
  story, side quests, Awakening; the DLC pages Warden's Keep, Darkspawn Chronicles, Leliana's Song,
  Golems of Amgarrak, Witch Hunt are 404 on IGN) and games\da2\work\walkthrough (134 pages:
  prologue, acts 1-3 main / secondary / side / companion quests, DLC; 3 links 404). index.txt lists
  the order. IGN's text: git-ignored, never shipped or published.

## Decisions

- 2026-11-25 (player: "всегда когда игра закрыта ставь новые сборки сам"): a new build
  is deployed to the game without asking whenever the game is not running.
- 2026-11-19 (player, on a friend's advice): one project and one repository for both
  games with a shared core, instead of two parallel projects. Reason: about 90% of
  the code was the same (log, speech, installer identical; main, scanner, agent a few
  dozen lines apart), so every fix had to be ported by hand. Supersedes the earlier
  decision to port fixes between the two projects only on request.
- 2026-11-19 (player): the new public repository DragonAgeAccess replaces
  blindadventurer/DragonAgeOriginsAccess and blindadventurer/DragonAge2Access, which
  are archived (read-only) with a link to the new one, not deleted.
- 2026-11-19 (player): installers are released only after the merge, from the new
  repository; the player tries an installer with NVDA before the release.
- Publishing rules (player, 2026-11-19, from the Age of the Ring project): public
  repository; MIT licence (LICENSE); README.md in Russian then English; notebooks and
  CLAUDE.md published; commits use the GitHub noreply address
  301905384+blindadventurer@users.noreply.github.com, never the player's mail; no
  Windows user name in published files (%USERPROFILE% instead); nothing about how a
  game copy was obtained. Not in git (.gitignore): build, release, games\*\work (game
  extracts), FFDec, zips, edited copies of game tables. core.autocrlf false.
- Releases: one tag vX per release with DAOAccess-X.zip, DA2Access-X.zip and
  DragonAgeAccess-Setup.exe (versions move together, the core is shared). Published
  as a NORMAL release, not a prerelease (the title may say "тестовая версия"): the
  installer reads github.com/<repo>/releases/latest, and a prerelease is never
  "latest". The zip name must be <Mod>-X.zip for tag vX. Steps: make_release.ps1
  -Version X, then gh release create vX with the three files of release\.
- Changelog (player, 2026-11-21: "когда выпускаем релиз писать небольшой чейнджлог"):
  every release first gets a section at the top of CHANGELOG.md (Russian, newest
  first, short player-facing bullets: what changed or got better, in which game), and
  the same bullets go into the release notes under "Что нового". make_release.ps1
  packs CHANGELOG.md into both zips next to README.md (the installer copies only
  bin_ship\ and override\, so testers read it on GitHub or in the zip).
- The installer's decisions (one installer, LAA and Steamless, Russian text, the 2026-11-20 release
  order, Steam launch option): notes/installer.md.

- 2026-11-20 (after a password reached the log): what is typed into input fields is
  never logged. SpeakPrivate (speech.cpp) speaks but logs "<скрыто>"; item lines of
  a non-empty "edit" field log "<скрыто>"; edit start / text / end log only the
  length. Password fields (TextField.password, agent v31 kind "password") are never
  spoken either: "звёздочка" per character, the field says "N симв.". Typing focus
  follows the cursor (menu.cpp StartTyping / StopTyping): arriving on a field
  focuses it with the caret at the end, Up / Down / Tab leave it, Enter finishes
  (and the game gets that Enter), Enter on a finished field types again with the
  old text selected. Built, deployed 2026-11-20, NOT tested in a game yet; check in
  Origins too (character name, save name).
- Nothing else is needed on a tester's PC: the mod and prism.dll import only Windows
  DLLs (pefile 2026-11-20: no Visual C++ runtime; Prism delay-loads the PC-Talker,
  ZDSR and BoyPC client DLLs only for those readers).
- Both copies of the agent ship (bin_ship\scripts\<Mod>\ and the override folder)
  because only the override folder is proven; loading from the mod folder is a
  HYPOTHESIS.

## Proven facts

- Log size (core\src\log.cpp, scanner.cpp; checked 2026-11-20): at game start a
  log over 20 MB becomes <Mod>.old.log (replacing the older one), so at most two
  logs stay; the objdump file is capped at 6 MB. Growth seen: about 1.1-1.6 MB for
  5 hours of play (player and tester logs 2026-11-20), mostly the perf line every
  10 s and the memory line every 30 s.
- KeyBindings.ini of both games (Documents\BioWare\<game>\Settings, ASCII, CRLF):
  ZoomIn_1=Keyboard::Button_Next and ZoomOut_1=Keyboard::Button_Prior by default
  (both files read 2026-11-19).
- Merged build: both games compile from core + games\<game>; the merged sources were
  compared line by line with both old projects (only the changes listed under Status).

## Pitfalls

- Right after a hot reload the Flash agent answers "undefined" for one poll: the party watcher
  said "Травмы. undefined: undefined ..." and "Отряд держит позицию" / "снова следует" after every
  reload (2026-11-29/30). core\src\scan_party.cpp ReadParty now refuses such a read; checked by
  a reload 2026-11-30 00:04 (first read "selected 130 Айдан, hold 0", nothing spoken). Other
  watchers that speak on their first read may need the same guard.
- A data file parsed by the mod must be checked by the mod itself, not only by an offline copy
  of its rules: the Redcliffe location guide expected 9 fields where its lines have 8 and
  dropped every step for a day (2026-11-28/29) while the Python simulation said all was fine.
  Log how many records were loaded and read that line after the first load.
- %TEMP% (the Windows user's temp folder) holds a stray types.py that crashes any Python
  script started from there (it imports frida inside the standard library's import of types).
  Keep scripts in the session scratchpad or the project.
- Binaries built on this PC can carry the Windows user name in source or PDB paths (prism.dll
  did, 2026-12-04). Before a release, search every file going into it for the user name, in
  ASCII and UTF-16.
- Playing the game by script (2026-11-24): a key sent while Claude's own window had
  the focus (Escape) interrupted Claude's running command, and the session waited
  from 03:13 to 08:39 while the player slept. Every key now goes only when
  GetForegroundWindow is the game (scratch keys.py aborts otherwise). Never send
  Shift+Tab to a Steam game: it opens the Steam overlay.

- Bash heredocs here lose backslashes inside Python string literals; write such
  scripts to a file with the Write tool and run them from there.
- Python string literals with Windows paths: "\f" in "data\fade.txt" became a form
  feed (0x0C) in deploy.ps1 and make_release.ps1 (2026-11-25, caught by grep). Use raw
  strings or the Edit tool for paths. "python3" here is the Microsoft Store stub (prints
  "Python", runs nothing): use "python".
- python -I ignores PYTHONIOENCODING and the user site-packages (capstone is
  installed there): use python -I -X utf8 for logs with Russian text, plain python
  for capstone scripts. Never name a scratch script like a standard module (dis.py
  broke capstone's import of inspect, 2026-11-22).
- windows.h defines near and far as macros: a C++ variable named near fails with
  C2513 (scanner.cpp, 2026-11-22).
- The mod logs every spoken line and every item it reads: anything private shown
  or typed on screen ends up in the log unless it goes through SpeakPrivate and
  the masked item line. 2026-11-20 13:05 an EA password typed into the e-mail box
  was logged in plain text; Claude masked the typed values in DA2Access.log the
  same day (scratchpad scrub.py) and told the player.
- Scaleform's ActionScript is slow at building strings one character at a time
  (each += copies the string): the agent's Clean did that and froze Dragon Age II
  for 45 s on its privacy policy (2026-11-20). Use split/join and substring in the
  agent, never a character loop over screen text; texts over A.maxText (3000) are
  cut. The perf line ("worst call N ms in <movie>") is where such stalls show.
- sed -i in Git Bash rewrites CRLF files with LF (the whole file shows as changed in
  git diff), and heredoc appends add LF lines. The repository mixes both (the game
  notebooks and objects.cpp are CRLF; NOTEBOOK.md, menu.cpp, speech.cpp, the agent
  are LF): keep each file's own endings. Prefer the Edit tool.
- Compress-Archive of PowerShell 5.1 writes zip entries with backslashes, which some
  extractors do not take as folders: make_release.ps1 uses tar.exe -a instead.
- Vtable slot counts (both games' objects.cpp, PatchVtable): a vtable in .rdata is
  followed by other data, often UTF-16 strings, whose dwords (0x6E0049 for "In")
  fall inside the exe's address range, so the InExe check passes them. A count that
  is too high silently overwrites game strings. Count the slots by reading the
  vtable up to the first entry that is not a function (proven counts: Origins
  explore 32, combat 32, party picker 30; Dragon Age II explore 36, combat 36; the
  old 39 / 39 / 42 overwrote "Target Required", "LockedPartyMembers", "InCombatMode").
- Store copies of both games encrypt the exe's code on disk (Steam SteamStub in
  Origins, EA's wrapper in Dragon Age II): reading .text from the file gives noise
  (entropy 8.0). .rdata and .data are plain. Origins can be decrypted with Steamless
  (games\dao\work\DAOrigins.unpacked.exe); Dragon Age II has no decrypted copy.
