# Test log (shared parts)

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

One line per test of the shared parts; in-game tests go in the game's notebook.

- 2026-11-19 (Claude, scratch folder): installers of both games, install / update /
  remove / find / unknown build / missing key file, before and after the merge. All
  as expected.
- 2026-11-20 (Claude, scratch folder): the one installer: real download of a GitHub
  release (BG3Access), install / same version / update from 0.1.0 / removal for both
  games from the 0.2.0 zips, freekeys=1 recorded. All as expected. A bug found and
  fixed: a failed download listed files under an empty path, i.e. the drive root;
  ListFiles and DeleteTree now refuse paths that are not absolute or are a root.
- 2026-11-20 (Claude, scratch folder): installer test build on copies of the Steam
  exes of both games: found, "wrapped (DRM stub)", LAA not offered, exe unchanged.
  As expected.
- 2026-11-20 19:36 (Claude, scratch folder): installer 1.1 test build, /auto with
  /source:DA2Access-0.3.0.zip on a copy of the Steam DragonAge2.exe: no unknown-build
  question (Steam build now proven), global.ini copied, LAA not offered, freekeys
  recorded. The Origins run stopped at "game running: DAOrigins.exe" (the player
  was playing): the running-game check works; the Origins copy was not installed.
- 2026-11-20 ~20:10 (Claude, scratch folder): installer 1.2 test build on a copy of
  the Steam DAOrigins.exe (from .before-laa): real download of Steamless 3.1.0.5
  (610 646 bytes, hash as pinned), Steamless exit 0, security directory
  0xa19000+0x1760 cleared, result 10 217 312 bytes, SHA-256 b74dca7a...8f45 = the
  exe proven in the game; report "4 ГБ включён". Second run: "уже был включён".
  /uninstall: Steam exe restored byte for byte (400c2c9e...47bd). Dragon Age II
  copy: LAA not offered, as before. All as expected.
- 2026-11-20 ~21:00 (Claude, scratch folder): installer 1.3 test build, Origins copy
  with the six ENPY talk tables in docs\...\override\enpy and DragonAge.ini at
  Locale=en-us: six files copied into the game folder, Locale=ru-ru (VOLanguage
  kept), rufile= x6 and locale=en-us recorded; reinstall asked nothing and kept the
  record; /uninstall deleted the six files and wrote Locale=en-us back (the ini then
  byte-identical to its backup). The no-translation question (Russian Windows, not
  /auto) not seen yet; no dialog tried with NVDA.
- 2026-11-20 ~21:50 (Claude, scratch folder, PowerShell): installer 1.4 test build,
  /auto with /steam:<copy> on three copies of Steam settings: (1) the player's
  localconfig.vdf before the hand edit: one LaunchOptions line added in apps\47810,
  exactly like the hand edit; (2) no account with the game: newest login chosen,
  block "47810" made; (3) LaunchOptions "-novid \"x\"": became "<exe>" %command%
  -novid "x". Reinstall: "уже", nothing written. /uninstall: old options back
  ("" in 1 and 2, the line stays empty). Steam closing / reopening not exercised.
  An earlier run from Git Bash lost /auto and showed dialogs to the player; real
  files checked afterwards: unchanged.
- 2026-11-20 21:50-21:52 (player, real Steam, NVDA): installer 1.4 (admin build,
  /gamekey:dao /source: a copy of the mod files already in the game) with Steam open
  and the Origins launch option removed beforehand by Claude: update chosen, launch
  option question answered Yes, Steam closed through Explorer (-shutdown) and started
  again (21:50:31), LaunchOptions written (localconfig.vdf 21:51:39 after Steam's own
  write), record steamlaunch=1588692629|. Game started from Steam without the
  launcher: mod log 21:51:03 cmdline "<exe>" "<launcher>", "Dragon Age Access
  загружен", 4095 MB address space. Player: "все работает".
