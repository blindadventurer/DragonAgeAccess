# The one installer: decisions, proven facts, pitfalls

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- 2026-11-19/20 (player: "под ключ", "один установщик с выбором игры", "установщик
  проверяет GitHub и обновляет мод"): one installer for both games,
  core\installer\setup.cpp (games_table.h takes both games' names from their game.h),
  built by build_setup.ps1 into DragonAgeAccess-Setup.exe (installer version
  kSetupVersion, 1.4 since 2026-11-20 late evening). It holds no mod files and is rebuilt only when its code
  changes. Steps: finds both games (installer folder, HKLM BioWare keys, GOG keys,
  Steam libraries, EA / Origin / GOG default folders) and asks in a task dialog with
  named command buttons: each game (with its folder or "not found"), both, or a
  folder by hand (the game is told by its exe); waits while the game runs; finds the
  newest release (the 302 of github.com/<repo>/releases/latest gives the tag, the zip
  is .../releases/download/vX/<Mod>-X.zip; fallback: REST API releases list) and
  downloads and unpacks it (WinHTTP, tar.exe) under a progress dialog; when the mod
  is installed it offers "Обновить до версии X" / "Переустановить" and "Удалить мод";
  warns when the exe stamp and size are not a proven build; replaces a foreign
  dinput8.dll only with consent (backup .before-access); copies bin_ship and override,
  then reads every file back (an antivirus removing dinput8.dll is reported with the
  way out); offers LAA (backup <exe>.before-laa, CheckSumMappedFile); offers freeing
  ZoomIn_1 / ZoomOut_1 (backup .before-access), or when the game never wrote
  KeyBindings.ini yet records freekeys=1 for the mod. Writes
  bin_ship\scripts\<Mod>\install.txt (version, setup, source, dinput8 SHA-256, files,
  freekeys). Removal deletes the recorded files (an install without install.txt: the
  known names; dinput8.dll only when its hash is ours or UAL 9.7.4's), restores a
  foreign dinput8.dll, offers to put back the exe (only a backup of the same build) and
  the zoom keys. Runs as administrator (manifest). Log %TEMP%\DragonAgeAccess-setup.log
  and bin_ship\scripts\<Mod>.setup.log. Test switches: /find, /auto with
  /gamekey:dao|da2|all, /uninstall, /game:, /docs:, /source:<zip or folder>,
  /repo:<owner/name>, /check:<Mod>; build_setup.ps1 -AsInvoker makes a test build
  without the UAC window.
- 2026-11-20 (player): the installer does not offer the 4 GB (LAA) flag for an exe
  wrapped by store DRM (entry point outside the first section: PeInfo.wrapped in
  setup.cpp); the report says why. Reason: the code of both Steam exes is encrypted
  on disk, and players report Steam Origins no longer starting (error code 51) after
  the 4GB patch (Steam community / Nexus posts found 2026-11-20). For Origins on
  the player's PC the exe was unwrapped with Steamless and given LAA by hand
  (games\dao\tools\make_laa_exe.py, games\dao\NOTEBOOK.md Game folder changes). Since
  installer 1.2 (2026-11-20 evening, player: "Сделать сейчас") the installer does
  the same for the Steam Origins exe, with a question: setup.cpp SteamUnwrapWork
  downloads Steamless 3.1.0.5 from its GitHub release (zip SHA-256 pinned,
  kSteamlessSha256; CC BY-NC-ND, so never shipped by us), unwraps a copy with
  Steamless.CLI.exe --quiet, clears the security directory past the end, sets LAA
  and the checksum, and writes it only when its SHA-256 is the proven one
  (kSteamUnwrap in games\dao\game.h: Steam exe 400c2c9e...47bd, result
  b74dca7a...8f45); the original stays as .before-laa and removal puts it back.
  Any other wrapped exe (Dragon Age II, a changed Steam build) gets no LAA.
- 2026-11-20 (player), for the next release, in this order: (1) Dragon Age II
  level-up made accessible (attribute points, abilities; "Авто. уровень" is the
  stopgap); (2) installer, Origins on Steam, each with a question: 4 GB memory (DONE
  in installer 1.2, see the LAA decision above) by
  downloading Steamless 3.1.0.5 from github.com/atom0s/Steamless (pinned version and
  SHA-256; CC BY-NC-ND, so never shipped by us) to unwrap a copy of the exe on the
  player's PC, then LAA (as games\dao\tools\make_laa_exe.py), original kept as
  .before-laa; Russian text (DONE in installer 1.3, setup.cpp RussianText) by finding the ENPY files already on the PC
  (Documents\...\override\enpy) and copying the six talk tables into the game folder
  plus Locale=ru-ru (ENPY files are not ours to ship: enpy.net/license/ forbids
  placing them anywhere without the editors' consent; the player chose 2026-11-20
  not to ask for now; without them the installer offers to open
  https://enpy.net/projects/localizations/games/dragon_age_origins/ in the browser
  to download the translation, and to run the installer again afterwards); (3) Steam builds in kProvenBuilds, release, README.
- 2026-11-20 (player: "автоматический пропуск ланчера в первой части"): installer 1.4
  writes the Origins Steam launch option itself (setup.cpp SteamLaunchOption, app id
  in games\dao\game.h kSteamLaunch; Dragon Age II has none). Only for a game in
  <library>\steamapps\common with appmanifest_47810.acf. With a question, it sets
  LaunchOptions = "<game>\bin_ship\DAOrigins.exe" %command% (the player's own options
  kept after it) in userdata\<account>\config\localconfig.vdf, block
  UserLocalConfigStore\Software\Valve\Steam\apps\47810 (made when missing), backup
  localconfig.vdf.before-access. Account: ActiveUser while Steam runs, else accounts
  whose file holds the game, else the newest login in config\loginusers.vdf. Steam
  writes that file when it exits, so a running Steam is closed (steam.exe -shutdown,
  up to 45 s, then "close it yourself, Retry") and started again; both through
  Explorer (ShellRunUnelevated), so Steam never runs as administrator. Record line
  steamlaunch=<account>|<options before>; removal puts the old options back (in the
  "вернуть настройки" question) only where they still start the game exe.
  Proven on the player's PC 2026-11-20 21:50 (test log): Steam closed and reopened,
  option written, game started without the launcher. Published as the installer
  asset of v0.3.0 the same night.
- Downloading, proven 2026-11-20 with the one installer (/repo:blindadventurer/BG3Access
  /check:BG3Access): github.com/<repo>/releases/latest answers 302 to
  .../releases/tag/v0.6.0 without the API, and .../releases/download/v0.6.0/
  BG3Access-0.6.0.zip downloaded (1 374 834 bytes) and unpacked with tar.exe. The REST
  API answered 403 "rate limit exceeded" (60 an hour per address, used up) the same
  night: the reason the web page comes first.
- Installer, proven 2026-11-19/20 by Claude on copies in a scratch folder (no game
  run), both games, per-game installers and the one installer (/source with the
  release zips): fresh install with freekeys=1 when KeyBindings.ini is missing,
  "Переустановить" for the same version, "Обновить до версии 0.2.0" from 0.1.0, removal
  with the exe restored to the original; earlier runs: install, update and removal; the LAA exe is
  byte-identical to the one tools\set_laa.py (pefile) made on the player's PC;
  the freed keys file matches the player's hand edit (Origins); /find found Dragon
  Age II through HKLM\SOFTWARE\WOW6432Node\BioWare\Dragon Age 2\Path and Origins
  through the GOG key; unknown build and missing key file messages. NOT tested: the
  dialogs with NVDA, the folder picker, a Steam or EA app install, a standard user
  elevating with another account (Documents would then be that account's).
- Installer and Steam, proven 2026-11-20 (test build /find and /auto on copies of the
  Steam exes in a scratch folder): /find finds Steam Origins through
  HKLM\SOFTWARE\BioWare\Dragon Age\Path (32-bit view; the key the Steam install
  writes) and Steam Dragon Age II through the Steam libraries
  (F:\SteamLibrary\steamapps\common\Dragon Age II); both exes are logged as
  "wrapped (DRM stub)", the unknown-build question comes up, LAA is not offered and
  the exe stays byte-identical.
- The installer needs administrator rights; a test run from a non-elevated shell
  fails with ERROR_ELEVATION_REQUIRED, so tests use build_setup.ps1 -AsInvoker.
- Never run the test installer from Git Bash: it rewrites arguments that start with
  "/" (/auto becomes a path), so the installer ran without /auto and showed real
  dialogs on the player's screen (2026-11-20 21:40). Run it from PowerShell
  (Start-Process -ArgumentList) and check that the log's first line ends in "auto".
