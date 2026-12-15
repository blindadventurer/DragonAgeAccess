# Menus, the Flash agent and speech (shared code, history)

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- 2026-12-04 (two tester complaints from the player: items cannot be thrown away, the tactics
  window is badly adapted; Origins): Delete destroys a backpack item through the game's own
  question, the tactics screen reads a rule as a row with its pickers walked column by
  column (games\dao\NOTEBOOK.md Stages, Item destroy and tactics v1). Shared: agent v43
  (A.DestroyItem, A.Tactic*; kind "tactic" only with the Origins Tactics class), menu.cpp
  (Delete and Backspace in menus, tactics navigation). Built for both games, deployed to
  Origins with the game closed (agent and loader too); NOT tested. Dragon Age II: menus must
  read as before; its tactics screen unchanged unless its classes match Origins'.
- 2026-11-24 (player asleep, gave Claude the game; Origins Fixes v12, agent v42,
  games\dao\NOTEBOOK.md Stages): shared changes built for both games, deployed to
  Origins only, NOT committed. Shared parts to check in Dragon Age II too: a line
  just spoken is not read again when the cursor moves onto it (speech.cpp
  SaidRecently), notifications known by text, Ctrl+Home / Ctrl+End, F5 / F9
  spoken, store quantity slider. Circle Tower Fade hints built from game files,
  not seen in the game.
- 2026-11-22 evening: Origins Fixes v11 deployed with the player's OK, NOT tested: names of received
  items through a hook on the game's item-added handler, no repeated "выберите
  цель" after a cast (games\dao\NOTEBOOK.md, Fixes v9). Shared change: objects.h
  TakeReceivedItems (Dragon Age II stub returns nothing), menu.cpp items alert.
- 2026-11-22 17:30: Origins Fixes v10 deployed and PROVEN, not committed: Shock
  and other aimed abilities go through the game's own click handler (test
  16:19-16:25: the v9 route faulted every time; 17:30 Shock and Lightning hit;
  games\dao\NOTEBOOK.md, Stages, Scanner, Fixes v9 and v10). The engine object list, Враги at a fight's start,
  object verbs and floating texts of Fixes v9 work in that test. Shared code
  changed since 0.3.1 (scanner.cpp, menu.cpp, objects.h, agent v40): Dragon Age
  II built but not deployed; check there when next played: "Предметы получены"
  (falls back to the alert's text if its lists differ), Враги at a fight's
  start, the pause stopping "Не получается достать", object states (act= is
  Origins-only, so likely silent there), floating texts (log "floaty: no
  FloatyLayer class" if its layer differs).

- 2026-11-20 late: agent v38 (Dragon Age II ability trees in chains, see
  games\da2\NOTEBOOK.md test log) deployed to both games on top of v37, NOT tested.
- 2026-11-20 ~22:40: agent v37 and menu.cpp built for both games and deployed to
  both (player approved), NOT tested. Dragon Age II level-up and journal fixes
  (games\da2\NOTEBOOK.md, test log 22:01). Shared changes to check in Origins too:
  a short text with line breaks is read as sentences ("A. B") instead of run
  together; an icon button with no visible text reads its hidden button text
  (ButtonBase.GetButtonText) before "без подписи"; on screens named CharacterRecord
  or abilities the selected character's name is said when no text above the first
  widget holds it.

- 2026-11-20 evening: agent v35 (shared core\agent and menu.cpp) built for both
  games, deployed to both (deploy.ps1, 2026-11-20 evening), NOT tested: Origins codex readable (games\dao\NOTEBOOK.md,
  Stages, Codex, money and pause v1), money alerts in coins, pause from the game's
  state. Also in Dragon Age II, check there: long texts (300+ characters with
  line breaks) now come one paragraph per item, a text shown twice in one clip is
  listed once, the pause line (DAOAccess.PauseLine falls back to the old sign scan
  when Client.Paused cannot be read).
