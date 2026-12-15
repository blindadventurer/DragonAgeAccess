# The move to Steam and the merge of both mods (2026-11-19/20)

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- 2026-11-20 14:55: both Steam games work with the mod on the player's PC (menus,
  scanner, conversations in Origins; menus, EA sign-in, DLC, a save loaded in
  Dragon Age II), Origins with LAA (Steamless exe) and Russian text (ENPY talk
  tables). Done 2026-11-20 evening: the Steam builds in kProvenBuilds (Origins
  0xa49000 wrapped / 0x9ed000 Steamless, Dragon Age II 0xbd2000, re-read from the
  player's exes with pe.py that evening), README notes for Steam players, release
  v0.3.0 (next item).
- 2026-11-20: the player switched both games to Steam (F:\SteamLibrary; the old GOG
  Origins and the old Dragon Age II folders in F:\games are deleted, together with
  the mod files in them). Both Steam exes are the same builds (same PE stamp) wrapped
  by store DRM; the mod's addresses were re-proven from the files (game notebooks,
  Game and Proven facts). Changes for Steam, built, NOT yet tested in a game: the
  installer leaves a DRM-wrapped exe alone (no LAA offer), deploy.ps1 and the
  research tools point to the Steam folders. The new build is in both Steam games
  (deploy.ps1, 2026-11-20 12:53). First test 12:55: neither mod started. Origins:
  the Steam launcher hides its Play button from OCR, so the game never ran; way
  round it is a Steam launch option (games\dao\NOTEBOOK.md, Game), set for the
  player 13:07, Origins test pending. Dragon Age II: the game ran, the mod did not
  load; with bin_ship\scripts\global.ini (DontLoadFromDllMain=0, Dragon Age II only,
  games\da2\loader\global.ini, shipped by deploy.ps1 and make_release.ps1) it
  loaded and read the menus (13:03). The README needs the Steam launch option for
  Origins players once it is proven. Found on the way and fixed in both games:
  the mode vtable hooks patched past the end of the vtables (see Pitfalls). The
  Steam builds go into kProvenBuilds only after the in-game test (player's choice).
  The release v0.2.0 still has the old installer and the old slot counts: a new
  release follows the test.
- Merge done 2026-11-19 and built for both games; NOT tested in either game yet.
  Dragon Age II code is unchanged apart from names (diff review of every file);
  Origins now also runs what was added for Dragon Age II. Check in the first test of
  each game:
  - Both: start phrase, menus, scanner (PageDown), walking (End), a fight (Enter on
    an enemy, ] [), quickbar (Backspace, 1-0). Log lines renamed: "scan not in play
    left out: N | flag contradicted by health | not in play objects kept" replaces
    "scan inactive left out" (Origins) and "scan dormant left out" (Dragon Age II).
  - Origins, new from Dragon Age II: Left / Right on a picker (options, difficulty)
    steps its entries when the picker has SelectNextEntry, else switches sections as
    before; a picker without a label reads "список, <value>"; unlabeled party
    portraits read the member's name; quickbar slots are read through
    .AbilityTemplate.ID and .Cooldown.CooldownPercentage first (falling back to the
    old fields); the combat target through .CombatTarget.ID first; in a fight Enter
    goes through the combat mode also when the narration (not the catalogue) says
    combat; a repeated Enter on the same target is silent (no second "Атакую");
    a creature not in play is kept when the catalogue shows its health.
  - Origins party selection at camp still uses its own candidate list
    (PARTY_PICKER_LIST); Dragon Age II keeps the cursor chooser.
  - Both, new 2026-11-20: FreeZoomKeysOnce at start (main.cpp); with install.txt
    freekeys=1 and no KeyBindings.ini.before-access it frees ZoomIn_1 / ZoomOut_1 once
    (log "keys: ..."). Not yet seen in a game.
