# Releases (history, newest first) and release hygiene

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- 2026-12-19, release v0.6.1 (player: "думаю релиз можно и тут выпустить"): changelog commit d57f602 pushed to
  main; make_release.ps1 -Version 0.6.1 built DAOAccess-0.6.1.zip (SHA-256 D9C9CFCC...32C4),
  DA2Access-0.6.1.zip (96009F8B...CDC1), installer 1.4 (5FEB4111...7427); same entries as 0.6.0, no dev.txt,
  no user name (ASCII and UTF-16). Normal release "0.6.1 (тестовая версия)", notes = the changelog. Proven:
  releases/latest redirects to v0.6.1, the three downloaded assets match these hashes. Released while the
  barrier fix and the plate help are NOT tested in the game (the notes say so for the plates).
- 2026-12-10, release v0.6.0: make_release.ps1 -Version 0.6.0 built DAOAccess-0.6.0.zip (SHA-256
  32BCF77A...A44E, 23 files), DA2Access-0.6.0.zip (E807396D...4A48, 22 files), installer 1.4
  (32B748D1...C15F); no dev.txt, the new changelog inside. Published as a normal release "0.6.0
  (тестовая версия)", notes = the 0.6.0 changelog. Proven: releases/latest redirects to v0.6.0, the
  three downloaded assets match these hashes.
- 2026-12-07, release v0.5.2 (player: "закоммить и выпусти новый релиз"): fix commit 80db24d and
  changelog commit 32e2b63 pushed to main; make_release.ps1 -Version 0.5.2 built
  DAOAccess-0.5.2.zip (SHA-256 51094338...9966, 23 files), DA2Access-0.5.2.zip (CF8D0F47...7498,
  22 files), installer 1.4 (19BA2947...DBF1); no dev.txt, the new changelog inside. Published
  as a normal release "0.5.2 (тестовая версия)", notes = the 0.5.2 changelog. Proven:
  releases/latest redirects to v0.5.2, the three downloaded assets match these hashes.

- 2026-12-06, release v0.5.1 (player: "выпусти новый релиз, пускай качают фикс"): changelog
  commit 3b9af7d pushed to main; make_release.ps1 -Version 0.5.1 built DAOAccess-0.5.1.zip
  (SHA-256 EBEE229F...0B50), DA2Access-0.5.1.zip (019E083D...87E9), installer 1.4 (8E036A0D...
  2D30); zip checked: 23 files, no dev.txt, new changelog inside. Published the same
  evening as a normal release "0.5.1 (тестовая версия)", notes = the 0.5.1 changelog. GitHub
  CLI had been signed out; the player signed it in (gh auth login --web, device code in his
  browser; Claude ran the command and opened the page). Proven: releases/latest redirects
  to v0.5.1, the three downloaded assets match the hashes above.
- 2026-12-04, release v0.5.0 (player: "пора выпустить новый релиз"; chose 0.5.0 and
  "release at once" over testing first): branch hot-reload-guide fast-forwarded into main
  and pushed (changelog commit d86c3c8), DAOAccess-0.5.0.zip (SHA-256 c26e1cfc...3951),
  DA2Access-0.5.0.zip (96096e25...392b), installer 1.4 rebuilt (ed8ce0c7...f9c9), normal
  release, title "0.5.0 (тестовая версия)". Proven the same evening: releases/latest
  redirects to v0.5.0 and the three downloaded assets match these hashes. Released while
  navigation in Dragon Age II, the location guides after Redcliffe, tactics, item destroy,
  lock states and the use watch are NOT tested in a game.
- 2026-12-04 lib\prism-x86\prism.dll held a build path with the Windows user name (the
  highway targets.cc source path at file offset 0x8CBB0, 107 bytes). Patched in place:
  the string is now "third_party/highway/hwy/targets.cc" padded with zeros, same file
  size, PE checksum recomputed (the file is not signed). Proven working: loaded in a
  32-bit process, Prism 0.18.2 picked NVDA and spoke a line (result 0); deployed to both
  games. Our own builds hold no such path. The v0.2.0-v0.5.0 release files and the git
  history still hold the old prism.dll.
- 2026-11-22 late, release v0.4.0 (player: fix the Dragon Age II level-up, then a
  release with all new changes; chose "release at once" over testing first): agent
  v41 (Dragon Age II attribute values, ability upgrades in their chains, tree opens on
  a learnable ability; games\da2\NOTEBOOK.md test log 2026-11-22 20:38) on top of the
  Origins Fixes v9-v11 and the engine object list. Deployed to both games the same
  evening. DAOAccess-0.4.0.zip (SHA-256 836a6036...e1f6), DA2Access-0.4.0.zip
  (ce853da5...bdd8), installer 1.4 rebuilt (8a895f12...9645), normal release, title
  "0.4.0 (тестовая версия)", commit ea2831c. Proven the same evening: releases/latest
  redirects to v0.4.0 and the three downloaded assets match these hashes. Released while v41 and Fixes v11 are NOT tested in a game, and the shared
  v39/v40 changes NOT tested in Dragon Age II.
- 2026-11-21, release v0.3.1 (player asked whether everything was pushed for the
  testers, then chose commit, push and a new release): commit 1e254b2 (agent v37
  and v38, menu.cpp), DAOAccess-0.3.1.zip (SHA-256 ca627cd7...3ebe),
  DA2Access-0.3.1.zip (224f6bc1...3a86), installer 1.4 rebuilt (884efef8...7927),
  normal release, title "0.3.1 (тестовая версия)". Proven the same evening:
  releases/latest redirects to v0.3.1 and the three downloaded assets match these
  hashes. Released while v37/v38 are still NOT tested in a game (as with 0.3.0).
- 2026-11-20 evening, release v0.3.0 (player: "собрать новый релиз и новый
  установщик ... запушить, дальше дорабатывать по отзывам тестировщиков"): installer
  1.1 (Steam builds proven, no LAA on wrapped exes), DAOAccess-0.3.0.zip and
  DA2Access-0.3.0.zip with agent v35 and everything under Status above, global.ini
  in the Dragon Age II zip. The same evening the installer asset of v0.3.0 was
  replaced by installer 1.2 (Steam Origins 4 GB through Steamless; the mod zips
  unchanged, so no new mod version), then by installer 1.3 (Origins Russian text: a
  translation in override\ or one folder below it holding core_ru-ru.tlk is found,
  the missing talk tables of kRuText (games\dao\game.h) are copied into the game
  folder, never over a file, and Locale=ru-ru set in DragonAge.ini with a
  .before-access backup; record lines rufile= / locale=<old>, kept across updates;
  removal offers the former language back; a game with its own different
  core_ru-ru.tlk is left alone; with no translation, on a Russian Windows only, it
  offers to open ENPY's page). Released while the agent v33-v35 changes were still
  untested in a game (player's choice: testers and the player test the release).
  Published as a normal release (commit 3df691d, title "0.3.0 (тестовая
  версия)"); proven the same evening: the installer test build found v0.3.0 through
  releases/latest and downloaded and unpacked both zips (/check:DAOAccess,
  /check:DA2Access). Later that night (player: "Да, и опубликовать") the asset was
  replaced by installer 1.4 (Origins Steam launch option, see Decisions; 373 760
  bytes, SHA-256 77aa1491...6a1, the downloaded asset checked against it), release
  notes and README updated. Next: fixes from tester reports and the player's play.
- Published 2026-11-20: https://github.com/blindadventurer/DragonAgeAccess (public,
  branch main) and the normal release v0.2.0 (title "тестовая версия") with
  DragonAgeAccess-Setup.exe, DAOAccess-0.2.0.zip, DA2Access-0.2.0.zip (player's choice:
  publish, then test, since the installer needs a release to download). Proven the
  same night: the test build found v0.2.0 through releases/latest and downloaded and
  unpacked both zips (/check:DAOAccess, /check:DA2Access). Waiting for the player's
  test of the installer with NVDA and of both games. After it passes: archive
  blindadventurer/DragonAgeOriginsAccess and blindadventurer/DragonAge2Access with a
  link to the new repository (README note, then gh repo archive).
