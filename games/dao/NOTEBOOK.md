# Notebook: Dragon Age: Origins

> Since 2026-11-19 this game is part of the merged project DragonAgeAccess (shared
> core in core\, this game in games\dao\). Shared decisions, the installer and the
> publishing rules are in the root NOTEBOOK.md. Older paths in this notebook such as
> src\scanner.cpp, src\agent\daoaccess.as or tools\x.py now mean core\src\scanner.cpp,
> core\agent\daoaccess.as or games\dao\tools\x.py (shared tools stay in tools\).

## Game

- Name: Dragon Age: Origins - Ultimate Edition
- Store and install folder (since 2026-11-20): Steam app 47810 (build id
  21245176), F:\SteamLibrary\steamapps\common\Dragon Age Ultimate Edition. The
  earlier GOG copy (id 1949616134, F:\games\Dragon Age - Origins) is deleted.
- Main executable: ...\Dragon Age Ultimate Edition\bin_ship\DAOrigins.exe
  (10 594 144 bytes, SHA-256
  400c2c9e97bb1a534121553be66f202429ef6f7320c93c86f9b7a491864647bd).
  DAOriginsLauncher.exe at the root is the launcher ("Launcher Application"
  1.1.0.14, native, does not import or mention dinput8, so the mod cannot touch
  it); Steam starts it. Test 2026-11-20: the player's OCR found no Play button in
  it, and the game did not start (DragonAge.ini not rewritten after 12:33). Way
  round it, from Steam community posts: Steam game properties, launch options
  "F:\SteamLibrary\steamapps\common\Dragon Age Ultimate Edition\bin_ship\DAOrigins.exe" %command%
  (Steam then runs the game exe, the launcher path becomes an argument;
  proven 2026-11-20 13:12: the mod log shows that command line). Set 2026-11-20 13:07 by Claude with the player's
  permission (see Game folder changes, settings). DAOriginsConfig.exe the settings tool; bin_ship\DAUpdater.exe registers the DLC (it ran 2026-11-20,
  Documents\DAO Ultimate Addins Updater.log).
- Steam build: same code as the GOG build, wrapped by SteamStub variant 2.1
  (section .bind, entry point 0x9ED2EE in it, .text encrypted on disk). PE stamp
  0x4eb19d53 (same), SizeOfImage 0xa49000, no LAA (Characteristics 0x102).
  In kProvenBuilds since release v0.3.0, together with the Steamless + LAA copy
  (SizeOfImage 0x9ed000, Characteristics 0x122; both read from the player's files
  2026-11-20 evening).
  Proven same layout 2026-11-20: its sections .text .rdata .data .tls .rsrc .reloc
  have the GOG addresses (.reloc ends at 0x9EC0A2 = the GOG SizeOfImage); the
  Steamless 3.1.0.5 copy (games\dao\work\DAOrigins.unpacked.exe, not in git, SHA-256
  df7af157...e186) is exactly 10 217 312 bytes like the GOG exe (its hash differs,
  header fields only presumably; the GOG file is gone, no byte diff possible); every
  address of the mod checked in it (Proven facts, Steam).
- Earlier build proven on (GOG): DAOrigins.exe FileVersion 1.05.13263.0, PE
  TimeDateStamp 0x4eb19d53, SizeOfImage 0x9ec0a2, SHA-256
  2346caee611002d4dff6ecef68eb315b63a37004dd98b39c11a9c26c0b45bfb3
  (GOG build 2.1.1.5), with the LAA flag set from 2026-11-17.
- 32 or 64 bit: 32-bit (PE Machine 0x14c).
- Engine family (one of: unity-mono, unity-il2cpp, unreal, godot, gamemaker,
  rpgmaker-web-vn, dotnet-custom, native-custom, script-extender-engines,
  emulation, scripted, other): native-custom
- Engine and version: family native-custom, BioWare Eclipse engine 1.05.13263.0.
  UI is Scaleform GFx. Middleware: FMOD Ex, PhysX, SpeedTree, Umbra, Bink.
- Anti-cheat or DRM: no anti-cheat, single-player. The Steam exe carries SteamStub
  (see above); changing the exe (LAA) is reported to stop it starting (error 51),
  so the Steam copy runs without the 4 GB flag. The GOG build was DRM-free.

## Stages

Status is one of: to do, in progress, done, blocked (with the reason).

- Recon (game-recon): done 2026-11-16. Verdict Hard, route dinput8.dll proxy.
- Injection (inject): done 2026-11-16 (one launch through the player's usual
  path; the next test launch counts as the second check).
- Speech (speech): done 2026-11-16 (Prism NVDA backend, both lines Success in
  the log; bundled with the injection test).
- Screen text (screen-text): in progress. Main menu fully read through the
  FocusManager (test 23:45: Russian labels, top-to-bottom order, Enter works).
  Flash agent proven (tests 2026-11-17 00:05 and 00:25). Covered and proven:
  main menu, Options (tabs, pickers with their lists, toggles, sliders,
  OK/Cancel, Restore defaults), New Game campaign choice. Agent v4 deployed
  2026-11-17 00:45, not tested: off-screen test on the bounds centre (drops the
  slid-out login button), plain text fields and input boxes listed as items
  ("text", "edit"), labels from oTarget.sName (chargen icons), disabled sticky
  buttons. Reader: on a new screen it reads the texts above the first widget
  (dialog messages, titles) then that widget; Tab / Shift+Tab jump between
  widgets; after Enter it reads texts that changed (description panels).
  Proven in test 01:07: chargen RaceGender fully (names via GetTlkString,
  choices, descriptions read after Enter, Next), appearance scene reachable
  (voice set choices work), attributes scene reached. Agent v6 + reader
  deployed 2026-11-17 01:25, not tested:
  - "spin" kind (clip with Minus_mc/Plus_mc: AttributeAdjuster), Left/Right;
  - the game's own hover on every cursor move (DAOAccess.Hover calls
    onRollOverHitArea / onRollOutHitArea), texts it changes read after the item;
  - text input: Enter on an "edit" item calls Selection.setFocus + select all,
    typing echoed from the field's text, Enter or Tab ends (Unfocus);
  - order follows the clip tree (containers stay together, so the appearance
    scene's two columns no longer interleave);
  - a scene change inside a movie (current item gone and over half the paths
    new) is announced like a new screen;
  - Scrollbar* clips skipped.
  Proven in test 01:23: scene announcement, appearance columns kept apart,
  hover-driven attribute descriptions, spin items "Сила, 15", name typing.
  Agent v7 deployed 01:40, not tested: the spin +/- press now really in
  DAOAccess.Adjust (v6 put it in Press by mistake, with an undefined dir, so
  Enter pressed Minus and Left/Right did nothing); Enter on a spin or slider
  says to use Left/Right; a changed bare number is read with the text before
  it ("Расходуемых очков, 4").
  Proven in test 01:35: the whole new-game path is playable by ear, from the
  main menu through every chargen step (attribute points spent, skills and
  talents chosen, difficulty popup with its picker) into the first
  conversations (responses read and chosen).
  Agent v8 proven in test 01:56: "Продолжить" loads the last save, ability
  icons named with state ("Силач, изучено", "Запугивание, требования не
  выполнены") and their descriptions read on hover, pause spoken ("Пауза",
  "Пауза снята"), HUD movies no longer take the arrows, in-game Skills
  (abilities.gfx) and Character Record screens read.
  Paused 2026-11-17 by the player's choice to work on navigation first (menus
  are usable; the rest is polish done gradually). Not done: save/load list
  screen, inventory and other in-game screens checked one by one, NPC lines
  (voiced in Russian; subtitles off on this PC), Options two-column order. Options are read row by row (no column
  containers there), so its two columns still interleave.
- Scanner (scanner): in progress since 2026-11-17. Game shape: 3D world,
  party-based, real time with pause. F10 catalogue dump proven (test 02:19).
  Scanner v1 proven in test 02:31: src/scanner.cpp, runs in the Minimap movie's
  Advance, sources from agent DAOAccess.World() (map notes, quest
  destinations, quest givers, party members); keys ] next, [ previous, Home
  repeat. Speech "<kind> <name>, N м, <direction>, k из n": 11 entries in
  Castle Cousland (e.g. "Главный зал, 15 м, сзади", "цель задания, Фергюс,
  119 м, сзади слева"). Not covered: ordinary NPCs, doors, containers, items
  (need engine object lists).
  Walk proven in test 02:42 (src/move.cpp, MoveCreatureTo): the leader walked
  to "Главный зал" (9 m in 2 s, then "рядом") and then 105 m to Fergus, where
  his conversation started. Scanner v2 deployed 03:25, not tested: keys moved
  to PageDown next, PageUp previous, Home repeat, End walk, Ctrl+PageDown /
  Ctrl+PageUp category (Все, Места, Задания, Отряд); walk watch says "Пришли"
  within 2.5 m, or "Остановился" with distance and direction after 1.5 s
  without movement.
  Scanner v3 deployed 2026-11-17 04:30, not tested: engine objects added
  (src/objects.cpp: every id 1..8000 through the game's lookup; CCCreature as
  people, usable CCPlaceable as objects, CCTriggerAreaTransition as exits,
  CCItem on the ground as items); names from the catalogue
  "Objects.<id>.Name" (HYPOTHESIS), else from the object's Name attribute in
  memory, else a word from its tag (door, chest...), else the kind. Categories
  Все, Люди, Объекты, Выходы, Места, Задания, Отряд. Enter = the game's default
  action on the selected object (talk, open, use, pick up, attack; the game
  walks there itself), places fall back to walking. F10 now also dumps every
  engine object with class, type, position, usable flag, memory name and tag,
  and the catalogue answer. Proven in tests 03:30 and 03:53: names come from
  the catalogue "Objects.<id>.Name", hostility from "Objects.<id>.IsHostile"
  ("враг, Гигантская крыса"); "IsDead" gave nothing, so dead rats stayed in the
  list (player report).
  Scanner v4 (deployed 04:40, not tested): dead creatures (CCCreature vtable
  slot 0x1D0 = health <= 0) leave the list, lootable bodies (0x6AB100) stay
  as objects "<name>, тело"; category Враги (live hostiles); ] / [ jump to
  the next / previous nearest enemy, re-sorted on every press; Enter on an
  enemy attacks through the combat mode instance when Party.Leader.InCombat
  is 1 ("Атакую: ...").
  Scanner v4 tested 2026-11-17 16:55 (see test log). Scanner v5 deployed
  2026-11-17 17:45, not tested (player: "unclear what to interact with to move
  on"):
  - Delete reads the current quest's journal text ("Задание «Name»: text";
    child plots as "Parent — Child"), again within 15 s the next open quest;
    order = most recently changed first (before any change: journal Updated
    mark, then Journal.ActivePlot). Agent v15 DAOAccess.Quests.
  - While exploring the journal is polled every 2 s; a new or changed open
    quest text is spoken (queued). Silent baseline at load and area change.
  - Empty "Задания" category speaks "отметок на карте нет" plus the quest text.
  - Quest targets carry their quest's name: "цель задания «Поручение отца»,
    Фергюс"; nameless targets are "отметка".
  - Doors (and exits) get the nearest map note within 12 m: "Дверь, возле:
    Комната Фергюса" (HYPOTHESIS that notes sit in their rooms).
  - ] / [ only cycle enemies within 40 m ("Врагов поблизости нет").
  Proven in test 17:45: Delete, quest change read-out ("Задание «Предательство
  Хоу»: ..." after the conversation), door labels ("Дверь, возле: Ваша
  комната"), enemies within 40 m. Flaws fixed in scanner v6.
  Scanner v6 deployed 2026-11-17 18:13, not tested:
  - Quest order for Delete: quests with a marker on this map first, then those
    whose resref starts with the area's module prefix (first 3 letters of the
    map note tags, "bhn"), then most recently changed. Reason: the tracked
    Journal.ActivePlot was the Shale DLC offer "Сулкеров перевал"
    (shl000pt_main, always Updated) while in Castle Cousland. The order and
    prefix are logged ("quest hint prefix ..."); the baseline logs every plot.
  - A quest marker that is a map note takes the note's name (quest:1074 =
    note:1074 "Главный зал").
  - Creature hostility re-read every 4 s (Howe's soldiers turned hostile while
    the cache still said friendly).
  - Combat narration (agent v16 DAOAccess.Combat): "Бой! Врагов рядом: N.
    Ближайший: ..." with the category set to Враги and the nearest selected;
    the target's health spoken at each quarter lost; "Убит: X. Следующий: Y"
    (selected, Enter attacks); own health at each quarter lost ("опасно" at 25%);
    "Бой окончен. Здоровье N%"; Home in a fight = status (own health, target,
    enemies near); Enter attack says the target's health. Enemy health via
    Objects.<id>.Attributes.7 is a HYPOTHESIS (log shows whether a % is spoken).
  Quickbar voice (agent v17, deployed 2026-11-17 18:34, not tested; asked by the
  player): Backspace lists slots 1..0 ("1: Удар щитом, готово. 2: ...,
  перезарядка 40%"); the game's own 1..0 are echoed (name, or "перезарядка N%",
  "недоступно", "ячейка пуста"); polled every 500 ms: "Готово: X" when a
  cooldown ends, "Включено/Выключено: X" for sustained abilities, "X: выберите
  цель, Enter на враге" when the game waits for a target (HYPOTHESIS that our
  Enter on an enemy then uses the pending ability). The first read is logged
  ("quickbar first read").
  Proven in test 19:21: combat narration (start with nearest enemy, enemy
  health 72/43/15%, "Убит: ... Следующий: ...", own health, end), so
  Objects.<id>.Attributes.7 works for enemies; quickbar keys echoed, "Готово",
  "Включено/Выключено" for Расчетливый удар; key 2 Удар щитом went pending and
  Enter on the enemy used it (cooldown 45% right after). Selecting a companion
  (F1..F4) was silent: the quickbar then showed Рык (dog) and Быстрая стрельба
  (Eleanor, "недоступно" without a bow).
  Party v1 (agent v18, deployed 2026-11-17 19:29, not tested): F1..F4 /
  Shift+F1..F4 followed by the selected name and health ("Тэйрна Элеанора,
  здоровье 100%", "Выбраны: ...", "Выбран весь отряд"); the quickbar re-reads
  silently for the new character; Shift+Home = everyone's health; in a fight a
  companion's health is spoken below half ("пупсик, здоровье 40%", "без
  сознания"); Enter on an enemy while an ability waits says "Удар щитом:
  Солдат Хоу, 80%" instead of "Атакую". The log line "party select id ...
  leader ..." shows whether Party.Leader follows the selection (the scanner
  measures from Party.Leader).
  Menus: a pressed button that turns disabled right after (chosen
  conversation reply) no longer says ", недоступно".
  Scanner v7 (2026-11-17 23:40, not tested; from the review of the logs of
  20:47-22:50, player chose "all of it" and asked to hide статисты):
  - categories Все, Персонажи, Статисты, Объекты, Выходы, Места, Задания,
    Отряд, Враги. Friendly creatures split by the engine's own cursor code
    (0x70CAD0, disassembly): +0x7F0 non-zero = no action; byte +0x860
    non-zero = talk. Talkable = Персонажи, the rest = Статисты (not in Все).
    Runtime proof pending: F10 dump now prints "talk" per object.
  - People / статисты with the same name 3+ times fold into one entry at the
    nearest ("Солдат, всего 28, ближайший, 5 м"); End/Enter act on it.
    Ostagar before: Все 114-128, 28 "Солдат", 14 "Пес мабари".
  - Map notes with icon ico_mm_exit are exits (Выходы was empty 5 times).
  - Walk: ends silently on an area change; a stop within 5 m is "Пришли";
    a stop farther repeats the order up to 2 times ("order repeated" in the
    log) before "Остановился".
  - Combat: "Не получается достать: X. Следующий: Y" when an attacked target's
    readable health does not change for 12 s, or, when its health cannot be
    read, it still stands 45 s after our first attack; such enemies leave
    Враги, ] [ and "Следующий" until the area changes (test 20:58: creature
    1714 attacked 53 times). The controlled character at 0% is "<name> без
    сознания". Leaving out every enemy without catalogue health was wrong:
    test 23:32 in the Korcari Wilds had 58 such darkspawn and the fight began
    with a bare "Бой!" (fixed 00:30).
  Proven in test 23:30-00:01 (Korcari Wilds): categories Персонажи 9,
  Статисты, Все shorter (55-105); walks arrived (Умирающий солдат, Генлок 27
  m); menus open in 0-80 ms (agent ready after 0-31 ms, identified after
  62-78 ms).
  Party v2 (agent v22, 2026-11-18 00:30, not tested; player: companions do not
  follow, often alone in fights): the game's click-to-move handler 0x70C9A0
  does exactly what move.cpp does (0x70BE80 for the selected creature, then a
  sound), so following is the companions' own behaviour; the log of 23:44
  shows Джори still at 121 m for 15 s while the player stood, i.e. not
  following at all. Proven in test 00:08: "party first read ... hold "1""
  at load, the player pressed H (hold 0), and companions then stayed within
  1-7 m for the whole session (46-51 m only during the scripted battle).
  Party.HoldPositions 1 = holding (proven).
  Now Party.HoldPositions is read with the party (logged in "party first
  read ... hold") and spoken on change and once after loading when on;
  Shift+Home adds each companion's distance; Shift+End orders every
  companion farther than 4 m to walk to the controlled character.
  - Quest givers: the game marks none in Ostagar or the castle (no giver
    entries in any log; Journal.PlotGivers empty), so no "gives quests"
    category is possible from that data.
- List screens v1 (2026-11-17 19:53, not tested; player: inventory and skills
  lists are inconvenient, chose "everything in one long list" and "noise" as
  the problems and sections on Left/Right as the fix): in inventory (also
  containers), abilities, CharacterRecord, LevelUp and store, Left/Right and
  PageUp/PageDown switch sections (Рюкзак, Экипировка, Характеристики,
  Фильтры, Персонаж, Атрибуты, Описание, skill classes such as "Воин", Прочее),
  landing on the item last visited there and reading the section's texts
  ("Рюкзак 9 / 70", "Персонаж, Айдан, Деньги, 0"); Up/Down stay in the section
  and add "N из M"; Home/End = first/last of the section. Skill icons
  everywhere (chargen too): Up/Down chain to chain keeping the step, Left/Right
  along the chain, "2 из 4". Left/Right on spins and sliders still adjust.
  Noise removed: paperdoll HitArea_mc "без подписи", "Опыт" caption, "Наведите
  мышь..." hint, faded clips (_alpha 0: "Инвентарь заполнен"), HTML in labels;
  a bare number joins the text before it in the same clip ("Сила, 17",
  "Уровень, 2"); slots in body order. The skills screen opens on the first
  skill; a one-time hint "Разделы: стрелки влево и вправо".
  Proven in test 20:03: inventory sections (Рюкзак, Прочее, Персонаж, Фильтры,
  Экипировка in body order, Характеристики) with "N из M", character record
  sections ("Сила, 17"), skills screen chains, level-up attributes spent with
  Right, talents learned; F1..F4 announce the selection and companions' health
  in fights ("Тэйрна Элеанора без сознания"). Party.Leader stays 130 (the hero)
  whatever is selected. Player: switching branches on the level-up screen is
  awkward (Down stopped at the last chain of "Воин", the player used Tab).
  Fixed 20:35, not tested (agent v20): on list screens Up/Down on skills run
  through every chain of the screen and name the branch when crossing
  ("Парное оружие"), "Конец списка" / "Начало списка" at the ends, "Конец
  цепочки" / "Начало цепочки" on Left/Right; the level-up talents scene, which
  is announced before its icons exist, jumps to the first skill within 3 s
  saying the points ("Умения, 1"). The scanner, walk, Enter and combat health
  now use the controlled character (A.Me = GUI.SelectedChar, else the leader).
- Companions and lists v1 (agent v25, deployed 2026-11-18 ~16:00; tested 16:19-17:37,
  see test log; player asked about gifts, approval, the double Морриган in the camp and
  missing list entries):
  - Shift+Delete in the world: every Party.Approval entry spoken ("Одобрение.
    Морриган: +12, Нейтральное. ..."); log line "approval ...".
  - Inventory and record: a companion's approval bar read as a text line
    "Одобрение: +12, Тёплое".
  - Gifts read as "<name>, подарок"; Enter on one in the backpack with a
    companion selected gives it ("Подарено: X, Морриган"), with the hero
    selected says how to pick the companion.
  - Level-up specializations selectable (kind "spec": "Берсерк, специализация,
    можно выбрать / выбрана / не открыта... / недоступна"), Space = description.
  - Store rows are items with price ("цена 2 зол. 5 сер.", "не хватает
    денег", "продать за ..."), Enter buys or sells.
  - Scanner doubles (Dedupe in scanner.cpp): a map note named like a creature,
    a companion camp spot note (tag gen00fl) with a creature within 6 m, and an
    exit note with a same-named object within 25 m are dropped; log "scan doubles
    dropped: ...". Proven 16:19 (camp: 12 entries, notes Пес/Алистер/Морриган and
    the exit note "Карта мира" dropped). The v25 rule "same-named object within
    5 m" hid separate bodies and crates in Lothering and was removed in v26.
  - Proven 16:19-16:39: Shift+Delete "Одобрение. пупсик: +100, Дружелюбно.
    Алистер: +4, Нейтрально. Морриган: +28, Интерес" (Party.Approval holds every
    hired companion, not only the active party); the inventory line "Одобрение:
    +100, Дружелюбно". Store prices, buying and selling proven 17:35-17:36.
    Gifts proven 20:55-21:27 (Enter gave the puppet to Алистер, the Alistair doll
    to Морриган, the lute to Лелиана, +50 each); specializations not tried yet.
  - Feastday keepsakes (agent v28, deployed 2026-11-18 ~21:55, not tested; player:
    "gifts already given are still read in my backpack"): a backpack item whose
    tag starts with val_im_ / val_arm_ (not val_im_gift_) and is no longer base
    109 reads ", праздничный подарок, уже вручён" (+ ", можно применить" for
    val_im_qck_ with an ability). See the proven fact "Feastday gifts".
- Store and quests v2 (agent v26, deployed 2026-11-18 17:50, not tested; player:
  the store is one long list, Sten's quest gives no clue where the revered mother
  is, the camp scanner lists emissaries not there yet, Flemeth listed as enemy):
  - Store sections with Left/Right: "Купить" (StorePage_mc, StoreName_mc),
    "Товары купца по видам" (CategoryTabs_store_mc), "Продать" (PartyItemWindow_mc,
    ProgressBar_mc), "Свои вещи по видам" (CategoryTabs_mc), "Прочее" (money,
    close, sort). Cause: SectionMode checked "store", the movie is "Store".
  - Money fields as words ("Деньги, 3 зол. 29 сер. 21 мед."; popup "25 сер.").
  - The sale/buy quantity popup's Slider_mc is a spin "Количество, 1 из 2",
    Left/Right press its ArrowDown_mc / ArrowUp_mc.
  - Hidden creatures: creatures at a negative position more than 1000 m away
    are left out (Flemeth at -58, -18). The v26 filter on byte +0x23C was
    removed: DISPROVEN, see Proven facts.
  - Inactive creatures (ported from Dragon Age 2's dormant-enemy filter, build
    2026-11-19 ~22:10, deployed, NOT tested in game): living creatures whose
    CCObject byte +0x2C5 ("active", see Proven facts) is 0 are left out of every
    scanner list (Все, categories, Враги, ] [, Следующий), unless the catalogue
    lists them (party). Expected: Lothering's ambush refugees, bears, wolves,
    hurlocks and the outdoor Leliana gone until their scene; companions parked
    outside the party gone; camp emissaries gone until they arrive. Log lines
    "scan inactive left out: N: ids | inactive objects kept: N: ids" (inactive
    usable placeables and exits are only logged, still listed) and "scan woke:
    id:name" when a creature seen inactive becomes active.
  - Raw memory of every live creature once per area per session goes to
    bin_ship\scripts\DAOAccess.objdump.txt (0xC00 bytes each, cap 6 MB).
  - "Задания" also lists people, objects, places and exits whose name matches a
    word of an open quest's text ("по заданию «Узник кунари», Стэн"): each name
    word of 3+ letters must share its first 3-6 letters with a text word; bodies
    and enemies excluded. Enter / End act as on the original entry.
  - Walk cancel (player request 17:55, deployed 18:00): a movement key
    (KeyBindings.ini [Key Bindings] RunCharacterForward/Backward/Left/Right _0/_1,
    here W S Q E; A/D only turn the camera) while the walk watch runs ends it,
    "Автоходьба выключена", log "walk cancelled by movement key ...". Before, the
    watch saw the stop after the player's own steps and repeated the order.
    HYPOTHESIS: the game's keyboard movement drops the click-to-move path itself.
  - Fixes after test 18:10-18:27 (deployed 18:40, not tested):
    - Mentions only for people, objects, exits and notes whose name is unique in
      the area (per kind); a one-word name must appear capitalised inside a
      sentence of the quest text (a name, "Стэна"); multi-word names match every
      word; one entry per name. Before: 40 "Беженец", 3 "Храмовник", "Разбойник",
      "Торговец", "Купец" were listed.
    - A map note goes when an object or exit of the same name is within 25 m
      (note:14813 "Церковь" beside the door object:14895 "Церковь", "Доска
      певчего"); before only exit notes did.
    - Enter on a map note uses the nearest door or exit within 10 m of it ("Вход:
      <name>", log "note ... uses nearby ..."); no door: walk as before.
  - Categories v8 (player 18:55: church found "somewhere", "Купец" in Места,
    loot scattered; deployed ~19:10, not tested): Все, Персонажи, Статисты,
    Добыча (new), Объекты, Выходы, Места, Задания, Отряд, Враги. Usable
    placeables sorted by the game's own action (CCPlaceable slot 0x100 with 0/1,
    see Proven facts): 15 Area Transition -> Выходы; 11 Loot, or 1 Open / 3
    Unlock with a container word in name or tag (сундук, ящик, бочка, мешок,
    chest, crate, barrel, sack...) -> Добыча; lootable bodies -> Добыча; the rest
    Объекты. Rebuild log lines show "act=a/b" per placeable. A shop note
    (ico_mm_store) gives the person within 10 m ", торговец" and goes. Lothering
    18:51 before: Объекты 44 (crates, herbs, the church door "Церковь", "Убежище
    Дейна", body bags "Разбойник", "Мабари"), Места 1 ("Купец"), Выходы 1.
  - Object source (2026-11-22, player's choice "Сканер из списка игры"):
    EnumObjects (games\dao\src\objects.cpp) takes the ids from the engine's own
    object manager (hash map, Proven facts "Object manager") and reads each one
    through the proven lookup 0xA58190; the old id walk (1 upward until 30000
    free ids in a row; 4000 had missed the Lothering chantry's people at
    16927..17018, 8000 the Ostagar darkspawn) is only the fallback, used when the
    code bytes differ (log "engine object list code differs") or the list cannot
    be read ("engine object list unreadable"). Until proven, once a minute both
    run and the log compares them: "objects: list N ids, M read in X ms; walk K
    in Y ms; only in list: ... | only in walk: ...". PROVEN in test 2026-11-22
    15:54-16:25 (Ostagar): "engine object list on", 10 comparisons, list and
    walk read the same objects every time (814..978), "only in" both empty.
    NEXT: drop the once-a-minute walk comparison. Raw dumps wait 5 s after an
    area change.
  - Fixes v9 (player's report 2026-11-22 on the play of 2026-11-21 22:14 - 03:21,
    causes read in that log; player chose "all in one build"; agent v39, built
    and deployed 2026-11-22 14:50 together with the object source above, NOT
    tested):
    - Shock never cast (key 4 20+ times 02:24-02:28, no "выберите цель", Enter
      attacked): Shock (ABI_base 14000, TargetType 126, AOE_Type 2 cone) enters
      the game's targeting state and waits for a mouse click (Proven facts,
      Ability targeting). Now the quickbar poll also reads that state
      (PendingAbility, 0xC35FA0) and says "Шок: выберите цель, Enter на враге";
      Enter on a creature while an ability waits casts it through the game's own
      click code (CastPendingOn: valid-target check 0x70D550, then 0x711680),
      else at the creature's place; speech "Шок: <target>, N%" or "Нельзя
      применить на эту цель". Log "cast pending: ability A on id I mode M -> r".
      Dragon Age II: stubs (returns 0), unchanged behaviour.
      Test 2026-11-22 16:19-16:25 FAILED: "выберите цель" was spoken, but all 24
      Enter presses gave "cast pending ... mode 1A9D0090 (the combat mode) -> -1"
      (a fault caught by __try), the ability stayed pending; Shock 14000,
      Lightning 14001 and 200254 alike; the player heard "Нельзя применить на эту
      цель". Fixes v10 (built 16:36, NOT deployed): read again, the handler
      0x711A00 takes its object with 0x5D5BE0([0xC06794]) and passes target
      [obj+0x10] (0x53CC40 on obj+4) to 0x711680, not the id. The creature case
      now sets 0xC06794 = id, calls mode->0x711A00 itself (bytes checked) and puts
      0xC06794 back; -4 if the ability is still pending afterwards ("Игра не
      приняла цель"). A fault now logs "step S; fault CODE at ADDR, stack <exe
      return addresses>" and says "Сбой мода при применении". GameModeCombat
      derives from GameModeExplore at offset 0 (RTTI, so the explore functions
      are valid on it). The cause of the v9 fault is unknown (HYPOTHESIS: the raw
      id instead of [obj+0x10]). Fixes v10 deployed 16:43 (player's OK) and
      PROVEN 2026-11-22 17:30: "cast pending: ability 14000 on id 4448 (combat)
      -> 1 step 6", "Шок: Гарлок, 100%", floaty "Шок", the Hurlock 60% then 28%
      and killed; Lightning 14001 the same ("Молния: Гарлок, 72%" -> 44%). Left:
      0.2 s after the cast the quickbar poll still said "Шок: выберите цель,
      Enter на враге" once; fixed in scanner.cpp (g_castValue: the cast ability
      is not "pending" for 1.5 s), built 2026-11-22, NOT deployed (game running).
      The player confirmed "шок работает" the same day. Frida could
      not attach to this game (TransportError timeout at 17:28, twice), not
      needed in the end.
    - Enemies missing from Враги: (1) the "Не получается достать" clocks stop
      while Client.Paused (agent Combat 7th field) or when polls are over 2 s
      apart (menus); a marked enemy within 5 m is unmarked ("combat reachable
      again"); before, spiders 1731, 1724, 1727 were marked while the player
      paused (02:28:07) and then fought at 2 m, only in Все; (2) at the fight's
      start every cached hostility answer is aged and in a fight creatures are
      re-asked every 1.5 s (was 4 s): Часовой 1283 was friendly in the cache at
      03:06:41 ("Бой!" with no enemy); "Бой!" with no enemy looks again 5 times
      every 0.7 s and says "Враги: N. Ближайший: ..." (log "combat enemies
      late"); (3) a quest target or giver that is a live hostile creature gets
      Entry::foe: listed in Враги, "враг, цель задания «...», X" (the Sloth demon,
      quest:320, was only in Задания).
    - "Предметы получены" now says "Получено: X, Y, 2 шт." from the backpack and
      plot item lists' NewlyAcquired items (agent NewItems), each item id once per
      session, at most 6 then "и ещё N"; the alert's text when none is found. Log
      "items alert: lists <sizes>; new: id:name xN...; told K". DISPROVED in test
      2026-11-22 16:25:06 and 16:25:12 (herbs Корень смерти, Полевой цветок):
      "lists 0 0", only "Предметы получены" spoken; the game showed the name as a
      style 0 floaty only for the second one. Fixes v11 (player chose "item
      names first", built 2026-11-22, NOT deployed, NOT tested): a hook on the
      game's own item-added handler (Proven facts, Received items): every item
      the party gets is logged "item added: "<name>" xN" and queued; the alert
      says "Получено: X, Y, 2 шт." from the items of the last 4 s (log "items
      alert: hook N items, told K"), else the agent lists, else the alert text.
      Startup log: "objects: mode capture ... items=on". HYPOTHESIS: the name is
      already set when the handler runs, and StackSize +0x5FC holds the count.
      Same build: no "выберите цель" for 1.5 s after the mod cast an ability.
    - Placeables say their state or verb after the name (scanner, from act=):
      doors "закрыта / открыта / заперта" (gates plural), others "заперто",
      "открыть", "использовать", "только осмотреть", "ловушка, обезвредить"...;
      exits and loot say nothing more (locked loot: "заперто"). Enter says
      "Открываю / Закрываю / Обыскиваю / Использую / Осматриваю / Переход: X" and
      "Заперто, пробую открыть: X" for a locked one (was silent: "Вторая дверь",
      7 presses). Counts in that play: doors closed 15, open 20, locked 6; Use 4;
      Examine 21; Loot 54; transitions 6.
    - Ambient lines (player 2026-11-22: subtitles of people talking among
      themselves, or somewhere else, are not read; conversations are): they are
      FloatyLayer floating texts (Proven facts, Floating texts), which the mod
      only scanned for the pause sign. Agent v40 wraps
      FloatyLayer.DisplayFloatyMessage and DisplayStatusMessage (queue in
      FloatyLayer.__daoaccessQ); menu.cpp SpeakFloaties speaks styles 3, 0, 4 and
      the status line, queued, the same text once in 4 s; hit numbers (1, 2) and
      texts without letters only logged. Log "floaty style S id N "text"". The
      speaker is not named (the message floaty's id is not proven to be a
      creature id). Deployed 2026-11-22 15:31 with everything above. PROVEN in
      test 2026-11-22 15:55: 17 ambient lines (style 3, the Ostagar priest's
      sermon, the soldiers) and 52 style 0 texts ("Оглушен!", talents) spoken;
      one "floaty: no FloatyLayer class" was a movie without that layer.
- Health while browsing (2026-11-25, player: on pause the enemies' health was not
  spoken while browsing; SpeakEntry never said it, only Enter and the quarter
  alerts did). core\src\scanner.cpp HealthWord: a live enemy (Враги, or a quest
  foe) reads "враг, Гарлок, 72%, 5 м, ...", a party member ", здоровье 72%", from
  DAOAccess.Combat(id) (Attributes.7 of that id); bodies and entries without
  catalogue health say nothing more. Shared core: Dragon Age II built too (says
  nothing more when its catalogue gives no health). Origins deployed 2026-11-25,
  NOT tested. Test: in a fight, pause, ] and [ through enemies and PageDown in
  Отряд; each line carries the percent.
- Side and backstab walk (2026-11-25, the player's friend: a rogue must hit enemies
  in the back; game texts 238092, 379420 "Движение в бою" widens the flank angle,
  379468 "Удар милосердия": stunned or paralysed targets count as backstabs; floaty
  376629 "Удар в спину!", which our floaty reader should already speak, never seen
  in our logs because no rogue fought yet). Agent Combat's 8th field = the target's
  WorldOrientationY. An enemy within 20 m reads "..., 72%, смотрит на вас / к вам
  боком / к вам спиной" (angle between its forward and the line to the controlled
  character: up to 60, 60-120, from 120; the game's own angle unknown). Log "side
  <id> o= angle=". Shift+Enter on a live enemy: already behind (120+) and within
  3.5 m = attack now ("Уже за спиной, атакую"); else walk to 2 m behind its back
  ("Иду: за спину: X"), the point followed while it turns (re-order when it moved
  1 m, log "behind: point moved"), "Цель убита" if it dies, and on arrival the
  combat-mode attack "Атакую со спины: X". Walks no longer count a stop while
  Client.Paused (an order given on pause runs after it). Deployed 2026-11-25.
  PROVEN 2026-11-25 03:34-03:35 (player, Fade Weisshaupt, two Стражи fighting the
  hero): creatures' WorldOrientationY follows the hero's convention: guard 25115
  o=-163.1 at (102.24,49.56), hero at (104.21,43.05): forward (0.29,-0.96) equals
  the direction to the hero, angle 0; guard 25105 o=-76.4 at (102.35,42.60):
  forward (0.97,0.24), the hero due east-north-east, angle 0. Shift+Enter walked
  9 m to the guard's back, the point followed it twice, "Атакую со спины: Страж"
  (action 4). Whether the game counted backstabs is not known (a warrior).
- Fade map and DLC menu (2026-11-25, player in the Fade at the first pedestal
  "Теневой пьедестал", game running): FadeMap (fademap.gfx) read 10 pins "без
  подписи" plus the hover text PinName_mc ("Кошмарный сон"); the DLC menu
  PRCContentManager read each installed row as "Включено"/"Выключено" without a
  name. FFDec: FadeMap.InitPinIcon primes SharedLibrary.FadeMapPinIcon from
  WorldMap.FadeMap.Locations.N (m_sName, m_nState 1 hidden / 2 active / 3 grayed
  out / 4 unlockable / 5 complete, PinClicked travels on 2 and 5,
  FadeMap.nPlayerLocationIndex = where the party is); StatusListEntry rows read
  ContentManager.PRCInstalledContentList.N.{Name, Status, MeetsRequirements}, their
  StatusCheckbox sends PRCContentManager.AddInEnable / AddInDisable <N>. Agent
  (A.Line): a Fade pin's Button_mc reads "<name>, можно перейти / пройдено, можно
  перейти / закрыто / пока не открыто[, вы здесь]", hidden pins are left out; a
  content row reads "<name>, включено / выключено[, не хватает требований]" and
  Enter on it (A.Press) sends the checkbox's message, returning "addin	<name>	
  <new state>" (menu.cpp speaks "<name>: включено"). The agent was copied into the
  running game 2026-11-25 (both daoaccess.gfx copies, SHA-256 324c43ac...6ce5), so
  new movies load it; the DLL part (speech after Enter in the DLC menu) deployed
  after the game closed, 2026-11-25. Test 2026-11-25 04:02 (player): pins read with
  names and states (PROVEN); content rows read their names but no state ("Крепость
  Стражей, 1 из 24"): menu.cpp ItemText took an "entry" value only as 1 / 0
  (выбрано). Fix 2026-11-25 13:30: any other value word is said (", включено"),
  built for both games, deployed ~13:45. Enter on a row not tried yet.
- Fade forms and army calls (2026-11-25, player in the Fade with the mouse form,
  no way to take it; the game's tutorial: "Меню «Принятие другой формы в Тени»").
  FFDec armycontrol.gfx: the HUD movie ArmyControl shows ArmyStickyButton buttons
  for ArmyControl.ActionSet 2 (Fade forms) or 1 (allied armies, final battle);
  button N reads ArmyControl.Armies.N.{ArmyId (row of plotactiondefines, 2DA table
  142, NameStrRef column hash 846460685), State 1 enabled / 2 disabled / 3 active,
  Health, Updated}, ArmyControl.Enabled; a click sends "ArmyControl.UsePlotAction
  N". The menu reader skips this HUD movie, so only a mouse click worked. Agent
  DAOAccess.PlotActions / UsePlotAction; scanner.cpp: Ctrl+Backspace lists
  ("Облики: Ctrl+1 <name>, принят; Ctrl+2 <name>"), Ctrl+1..9 uses the Nth listed
  ("Облик: <name>"), PlotTick says once when the set or the buttons change
  ("Облики на панели: N. Список: Ctrl+Backspace, выбрать: Ctrl и цифра"); log
  "plot actions ...". Ctrl+digit is bound to nothing in KeyBindings.ini (quick slots
  are bare digits; the game tells modifiers apart: Shift+F1 is its own binding).
  Built for both games 2026-11-25, deployed by a watcher when the game closed. NOT
  tested. A mouse hole is then used with Enter ("Мышиная нора, использовать,
  нужна форма мыши" is already in the scanner).
  PROVEN 2026-11-25 04:22-04:44: Ctrl+1 put on and took off the mouse form ("Облик:
  Мышь", the game then said "Обличье мыши"; state 1 -> 3 -> 1, pressing the worn form
  again takes it off).
- Fade guide v1 (player 2026-11-25: "пошаговое прохождение тени ... куда отправиться в
  первую очередь за обликами и куда двигаться, как в башне круга"; built for both
  games 2026-11-25 ~13:40, deployed to Origins ~13:45, NOT tested). Data games\dao\data\fade.txt by
  games\dao\tools\fadeindex.py (game files extracted into games\dao\work\fade with
  rimx.py from designer*.erf, extradesignerscripts.rim, al_cir3*.rim; shipped as
  scripts\DAOAccess\fade.txt by deploy.ps1 / make_release.ps1; Dragon Age II has none,
  log "fade: no fade.txt"). Code: scanner.cpp section "Fade guide", nav.cpp
  NavSetExtra / NavPlan.
  - Fire walls: 23 polygons of cir300tr_firey_death and cir340tr_fire_blocker closed
    for every walk unless the fire form is worn (cause: two deaths 04:34-04:35, see
    Test log). Doors that need a form (golem doors; the flame doors
    cir330ip_fade_door_quest, cir000ip_fdoor_second_blocker) closed unless it is worn.
  - Passages: 61 destinations (rule in Proven facts, Fade passages).
  - Goals in order (journal texts + GameBanshee, Resources): mouse (Raw Fade, mouse
    apprentice), fire (Burning Tower, templar dreamer), spirit (Darkspawn Invasion,
    templar spirit), golem (Mage Asunder, cursed mage), then the bosses of Darkspawn,
    Burning Tower, Mage Asunder, Templar's Nightmare, Raw Fade, then the Sloth demon.
    A form goal is done when its button is on the panel; a boss when its island quest
    is completed or its journal text holds the DONE flag's words. A goal that needs a
    form not learned yet is put aside until the forms change; islands the last Fade
    map did not offer come after offered ones. HYPOTHESIS: the order (Burning Tower
    before Darkspawn, because fire walls lie on the way to the templar spirit).
  - Keys in the Fade: Delete = guide line (goal, target, distance, passages or the
    form missing; Delete again within 15 s = journal as before); Ctrl+End = walk there:
    plan (NavPlan: grid regions joined by passages the learned forms open, fewest
    passages), walk to the first passage, put on its form (plot action button), use it
    (InteractWith), wait for the jump (4 m) or 2.5 s for a door, plan again; a person
    is met in the usual form (mouse taken off; fire kept, its way may lead through
    flames); another island: walk to the reachable pedestal and use it. A fight stops
    the run ("Бой ... Ctrl+End после боя", and how to take off the mouse form). A new
    goal is announced by itself. The Fade map opens on the guide's island with "Гид:
    выберите «...»".
  - Log lines: "fade: N forms...", "fade area", "fade extra", "fade goal", "fade go ...
    plan: ...", "fade wear", "fade use", "fade run stopped", "fade map advice".
  - Test 2026-11-25 14:05-14:07 (player, Burning Tower, mouse form): Delete and Ctrl+End
    worked ("Спящий храмовник, путь: Мышиная нора", plan 1 passage 26410 at
    (65.7,99.6), route 74 m round the fire walls); a fight began at 28 m and stopped
    the run as built. Then Enter on "Горящий храмовник" killed the hero twice (75% to
    nothing in 1.6 s: the game's own chase into a fire wall, floating damage only 21 and
    28). Fix v1.1 (built ~14:30, deployed ~14:35, NOT tested): in the Fade a melee order (Enter, Shift+Enter) on an
    enemy within 2.5 m of a fire wall or unreachable on foot is refused ("Не атакую: X
    стоит в огне / за огнём или преградой ..."), log "fade attack refused". HYPOTHESIS:
    the game's chase after an accepted attack can still lead into fire.
  - Test 2026-11-25 14:19-14:24 (player, v1.1): PASSED as far as played. Burning
    Tower: the run stopped for fights, "fade attack refused" kept the hero out of the
    fire (enemies came and died), then Ctrl+End: mouse form put on, mouse hole 26410
    used, form taken off, the templar dreamer met; fire form learned 14:22:18, the goal
    moved to the Darkspawn Invasion by itself, pedestal walked to and used, the Fade
    map put the cursor on "Вторжение порождений тьмы". Darkspawn Invasion: plan "сквозь
    огонь, затем сквозь огонь", fire form put on, walls opened ("fade extra ... open"),
    walked through. No watchdog line, no stall.
  - Rewards v1.2 (player 2026-11-25: "гид их не пропустил ... выйти с максимальной
    прибылью"; built and deployed ~15:00, NOT tested). fade.txt R lines: the 21
    attribute essences (templates cir000ip_reward_*: Raw Fade 2, Burning Tower 5,
    Darkspawn 3, Mage Asunder 8, Templar's Nightmare 2, Weisshaupt 1; GameBanshee also
    counts 21). Will and magic essences need the spirit form (their scripts
    cir000ip_will_reward / cir000ip_magic_reward name cir000ip_fade_spirit_fx;
    HYPOTHESIS for the Burning Tower magic one, which GameBanshee does not mark). The
    guide: before leaving an island (goal elsewhere) it takes every essence reachable
    with the forms learned, fewest passages first, wearing the spirit form when needed;
    a goal "rewards" before the Sloth demon sends to every island with essences left
    (Weisshaupt too). An essence counts as taken only when its object is gone or not
    usable (checked every 5 s on the island and 3 s after a use: "Взято: ... Эссенций
    осталось в Тени: N", else "Эссенция не взялась"); kept across sessions in
    scripts\DAOAccess\fade_taken.txt (area|x|y). Not tracked: what the player took
    before v1.2 on islands not visited since (the sweep will look there). Codex books
    and statues are not offered (no lasting reward).
    Test 2026-11-25 15:29-15:33 (player, Burning Tower): fire form gained, the guide
    then headed for the pedestal with 3 essences in Добыча. Correct: all three "не
    дойти" (cunning and constitution behind the spirit door, the font of strength by
    Rhagos behind the golem door, magic needs the spirit form); the int one at
    (-4.0,-28.4) was marked taken. Player could not tell why. v1.3 (~15:45, deployed):
    leaving an island with essences left says "На этом острове остались эссенции: N,
    сейчас до них не дойти, нужен облик ... Гид вернёт сюда позже". Also the watchdog
    printed false "running 4294967295 ms" lines (unsigned clock difference when the
    work began after the thread read the clock); now signed.
  - Templar's Nightmare v1.4 (player 2026-11-25 evening: "в кошмарном сне храмовника
    наш гид отказался работать"; built for both games, deployed to Origins ~18:30, NOT
    tested). Log 17:36-17:37: every plan to the boss (Веревил, cir340cr_succubus_boss)
    said "no chain from region 7 of 19, forms 15" even with all four forms. Causes, from
    the .are (scratch are340.py): (1) the Fade portal to the fourth hub (placeable tagged
    cir340wp_jump_5 at (-28.0,-28.4)) lands at (146.0,-85.9), INSIDE the fire wall
    polygon cir340tr_fire_blocker (checked even-odd), so the planner found no open cell
    at the landing and the portal led nowhere; (2) the boss stands at (97.9,-48.5)
    behind cir340ip_succubus_door (106.2,-49.2), HYPOTHESIS the unusable door 30523
    (appearance 93, act 1, usable 0, SHUT in "nav doors") that only her scene opens
    (trigger cir340tr_ko_found at (122.0,-51.9), unconscious templar at (99.6,-48.2)).
    Fix: NavPassage.toWall (a jump landing in a fire wall needs the fire form and reaches
    every side of that wall); NavPlan(..., &closest) gives the chain to the reachable
    place nearest a goal no form opens (at most 30 m), FadeGo walks there ("дальше
    закрыто, такую дверь открывает только сюжет. Подхожу как можно ближе"), Delete
    says it too. Log "fade go near ...", "plan: ... only near (x,y)". Also seen: every
    Fade portal here stands on a sealed door genip_door_tev_lrg_r (use 0), which the
    nav closes as a disc; the portal 30550 was still walked to and used (17:37:06).
    After the scene the demon flees through the mouse hole cir340wp_pride_demon
    (92.1,-57.2) to (134.6,45.0): whether the guide then follows is NOT checked.
  - Offline test 2026-11-25 (scratch plantest.cpp with nav.cpp on a made-up grid):
    no forms -> no chain; mouse + fire -> hole, jump, fire in order; a closed fire wall
    makes the route unreachable, an opened one does not.
  - Test 2026-11-25 23:12-23:13 (player, v1.4, save in the Templar's Nightmare, hero at
    the second portal landing (25.8,3.0)): FAILED, the same "no chain from region 6 of
    18, forms 15, 27 passages", and the near fallback found no reachable cell within
    30 m of the boss (97.9,-48.5). Island layout from the .are (aredump.py): main part
    x -45..65 y -45..65; fourth hub x 107..155 y -48..-89 (entered only by the portal
    cir340wp_jump_5 at (-28.0,-28.4)); boss arena x 119..152 y 45..76 (pride demon's
    mouse hole). HYPOTHESIS: the game keeps these parts in separate path grids and the
    planner sees only the hero's grid (Circle Tower level 2 had two grids).
    Diagnostic build 2026-11-25 ~23:50 (deployed to Origins, both games built): the log
    lists every grid once ("nav grids: N: *cols x rows x .. y ..;", * the one used), and
    when the last-resort plan fails it logs the region graph ("plan diag ...": grid,
    target in or OUTSIDE the grid, regions with extents, each passage's regions) and
    saves the planner input to scripts\DAOAccess\navplan.bin; scratch plandump.cpp
    re-runs nav.cpp's NavPlan on that file offline.
  - Cause found 2026-11-26 00:00-00:05 (dev server, game running, hero in the second
    hub): the island is ONE grid (447x381, x -54.3..169.2 y -96.3..94.2; the second grid
    52x35 is elsewhere), so the multi-grid HYPOTHESIS above is wrong. "plan diag" showed
    the hub of the third node (region 3) unreachable: the spirit door 30523
    (cir000ip_fade_spirit_portal, tag cir340wp_jump_4, (-24.7,37.9), to (26.7,-29.7))
    was dropped by FadePassages because the game marks it unusable. PROVEN with
    "dev.py dao wear spirit": in the spirit form 30523 reads usable 1, name "Дверь для
    духов"; taken off, usable 0 and no name (template Useable 0). So 30523 is NOT the
    succubus door (v1.4 HYPOTHESIS wrong); the boss (97.9,-48.5) stands in region 2,
    reachable on foot from the fire corridor. Fix v1.5 (hot reloaded 00:02 and 00:05,
    NOT walked yet): a jump passage that needs a form is kept even when unusable, named
    "Дверь для духов" when nameless. Plan now: 6 passages, mouse hole 30543, golem door
    30520, spirit door 30523, golem door 30517, Fade portal 30554 (fire), fire wall at
    (140.9,-70.5). The same bug kept every spirit door out of the guide on the other
    islands (no "fade use" of one in any log).
    Since the dev server (shared NOTEBOOK.md, Loader and core): with the game running
    in the Templar's Nightmare, tools\dev.py dao fade / grids / plan x y give the same
    region graph at once, and a fixed core goes in by deploy.ps1 without a restart.
- Задания rebuilt around the guide v1 (player 2026-11-26: "категорию заданий перестроить
  под наш гид ... сейчас почти бесполезна"; in the Templar's Nightmare it held 12 doors
  tagged by the plot "Заблудившиеся в снах"). Player's choices: one item per quest; Delete
  dropped (Shift+Delete approval stays); essences out of reach listed with why. Code
  core\src\scan_tasks.cpp (TaskList, TaskAct, TaskHome), scan_fade.cpp FadeTasks; Entry has
  quest / lead / note / noPos, Key "task:<quest>". Items: in the Fade "Гид Тени: <FadeLine>"
  (End = Ctrl+End's walk), then "Не взять сейчас, <essence>: <why>"; each open quest (Fade
  quests cir3* skipped in the Fade) with its step here: map marker, else a quest-guide or
  name mention not an exit, else the guide's exit; else "здесь шага нет"; quests with a
  step first; then quest givers and markers of no open quest by distance. Home on a quest:
  QuestText. Hot reloaded 2026-11-26 ~01:05, checked by Claude with "dev.py dao tasks" in
  the pride demon's arena (15 items, right order); NOT tested by the player, not in Dragon
  Age II (shared code: check the list and that Delete is silent there).
  v2 the same night (player: "только когда мы через журнал сделали задание активным"):
  Задания hold only the journal's active quest (Journal.ActivePlot.ResRef, polled with the
  journal every 2 s into g_questActive, log "quest active: ...") and its open sub-quests;
  none: one item "активного задания нет. В журнале выберите задание и нажмите «Сделать
  активным»"; completed: says so. In the Fade any Circle Tower quest (resref cir*) active
  brings the Fade guide items, and quest items with no step there are left out. Journal
  (journal.gfx patch003, FFDec 2026-11-26, scratch): the button MakeActive_mc sends
  "Journal.SetActiveQuest <resref>", disabled unless ClientOptions.GameOptions.PlotAssist
  != 0. Seen live 01:13: active cir000pt_main ("Разорванный Круг"); dev "tasks" gave the
  Fade guide and the dexterity essence. NOT tested by the player.
  Ctrl+End retired the same night (player: Enter, End and Ctrl+End all walked to the
  quest, "слишком много ненужных дублей"; also: the scanner already lists every object of
  the area and the walk reaches any of them, so a walk to unexplored ground is not needed):
  Ctrl+End does nothing; the Fade guide walks from Задания (Enter or End on "Гид Тени");
  spoken hints say "Задания, Enter". WhereNext stays only as that item's walk in the Fade
  (FadeNext); its frontier part outside the Fade is unused. End stays everywhere (walk
  without acting). Hot reloaded ~01:25, NOT tested by the player.
  Raw Fade fix 2026-11-26 ~01:45 (player: "опять проблемы в первозданной тени"; dev server,
  hero at (88.4,126.5)): the guide said for Йевена "дверь открывает только сюжет". Plan diag:
  the Fade portal 25279 (cir300wp_portal_3_a, (68.0,135.3)) had as its nearest region a
  pocket of a few cells beside it (region 20), not the hero's region 12, so 12 never reached
  region 24 and on. Fix (nav.cpp NavPlan): a jump is usable from EVERY region with ground
  within 3 m of its object ("usable from ..." in plan diag). Plan now 3 passages: portal
  25279, portal 25278, spirit door 25254, then on foot to the boss; the dexterity essence
  (151.4,140.7) became reachable too. Also: 25279's raw object name read garbage
  ("re-ntuser-keyboard-l1-1-0ext-ms-") while the scanner said "Теневой портал"; passage
  names now come from the scanner's entry (PassageName), else a word by tag. Dev "plan"
  now prints the region graph whenever the full plan fails. Hot reloaded, NOT walked yet.
  Essences for a form, fix 2026-11-26 ~02:05 (player in Weisshaupt: "гид пишет что в крепости
  есть одна эссенция, но я не могу её забрать"): the will essence 25095 (90.9,40.8) reads
  usable 0 without the spirit form (act 10, like the spirit doors), so NearestReward skipped
  it and the line said "дойти не получается". Worse, ObserveRewards marked any unusable
  essence taken: the log shows three spirit essences "taken (not usable)" the moment their
  island loaded, never used: Darkspawn will (87.3,177.6) 15:40:49, Mage Asunder magic
  (43.9,-10.2) 15:47:56, Raw Fade will (96.6,103.2) 01:33:52 (the two real ones, Mage
  Asunder will 16:37 and Burning Tower magic 17:34, came after "fade wear 2" and an
  interact). Fix: an unusable essence counts as taken only while the form it needs is worn
  (g_fadeWorn from FadeForms); not in play still counts; a form's essence is a target
  although unusable. The three keys were removed from fade_taken.txt (backup in the session
  scratch). Now the guide's line: "Цель: эссенция силы воли, возьму в облике духа ... 26 м".
  Hot reloaded, NOT walked yet. HYPOTHESIS: a taken spirit essence reads unusable even in
  the spirit form (if not, a needless trip, then "Эссенция не взялась").
  Essence taken but not counted, fix 2026-11-26 ~02:12 (player in Weisshaupt: "гид считает что
  я не взял эссенцию воли, хотя я по звуку слышу что она взялась"; "в духа он сам не захотел
  превращаться"). Log: 02:07:01 "fade wear 2" pressed as the walk started, use 0.5 s later
  refused (mode 2, action 0), no "Обличье духа" floaty: the game ignored the press; the player
  wore spirit himself (floaty 02:07:20), the guide's retry at 02:07:23 took it: floaty
  "Постоянная прибавка к силе воли +1". PROVEN after the take: the essence object stays, in
  play, usable 0, act 10/0 (as untaken without the form); its cir000ip_fade_spirit_fx
  (25094) turned not in play. ObserveRewards returned early (Weisshaupt has under 10
  placeables). Fix: an essence that needs a form is walked to first, then stage 7 puts the
  form on there and stage 8 uses it once the panel shows it worn for 1.5 s (6 s at most, log
  "fade essence use"); taken when a floaty "Постоянная прибавка" came after the use
  (FloatySince, menu.cpp keeps the last 32 floaties); ObserveRewards judges essences present
  even on small islands (only "gone" needs 10 placeables), and "unusable while its form is
  worn" counts only after the form was worn 3 s (g_fadeWornAt). Hot reloaded: 02:10:28
  "fade reward taken cir350...|90.9|40.8 (not usable)". Stages 7-8 NOT walked yet.
  Litany step, fix 2026-11-26 ~03:05 (player: "гид врёт, литанию надо забрать с тела мага
  Ниалла ... тело рядом, а гид ведёт в комнату истязаний"). quests.txt has no setter for it
  (the Litany is an item in Niall's body, R areas cir210, cir240, cir300, cir360 only), so
  only AddMentions could find it, and it dropped "Тело Ниалла": a body (creature 24923
  cir230cr_nialls_body, extra тело) and a bodybag (loot 25077 gen_ip_bodybag) stand on one
  spot and the name counted twice (a crowd). Fix: things with one name within 2 m count once;
  the words тело, труп, останки, мешок, сумка need not appear in the quest text (the rest of
  the name must). Now Задания: "Литания Адраллы: Тело Ниалла, 9 м" (the bodybag, Enter
  searches it). Checked with dev "tasks", NOT taken by the player yet.
  Quest guide after the Fade, fix 2026-11-26 ~02:55  Quest guide after the Fade, fix 2026-11-26 ~02:55 (player out of the Fade in "Комнаты
  храмовников": "гид не хочет работать в реальном мире"). Cause: CatalogueArea took
  WorldMap.FadeMap.PlayerLocation.AreaTag, which keeps the last Fade place (cir360ar_sloth_demon)
  after the Fade (Area.ResRef and Area.Tag read empty here), so every quest said "здесь шага
  нет". Fix: the Fade map's place counts only while g_fadeArea is set; the world map's place
  (cir200ar_tower_level_1 for the whole tower) comes after the objects' tag vote (GuideArea).
  Now "guide area cir230ar_tower_level_4", both Broken Circle and its Litany: "выход, Комната
  для Истязаний, 40 м" (cir230ip_to_harrowing -> cir240ar_tower_harrowing). Also: one exit may
  serve several quests (AddQuestGuide no longer gives an exit to the first quest only).
  Checked with "dev.py dao tasks", NOT walked by the player yet.
  Fade map lines fixed 2026-11-26 ~02:25  Fade map lines fixed 2026-11-26 ~02:25 (player: "поправь строки в выборе локаций на
  пьедестале"). Log 02:14: the three companion pins read just "Кошмарный сон, можно перейти";
  the hover caption PinName_mc was an 11th item "Кошмарный сон" (the list jumped); Mage
  Asunder reads "Разрозненные маги" on the map (fade.txt says "Маг на той стороне"), so name
  matching could miss it. Read live (dev "val", 02:22): WorldMap.FadeMap.Locations.N.AreaTag
  = island areas, but all three companion pins AreaTag "Fade_Follower", Name "Кошмарный сон",
  Tag wml_fad_comp_a / _b / _c (pin index = Locations index, pins_mc.pin<N>);
  cir300pt_fade_portal.ncs ties comp_a/b/c to CIR_FADE_FOLLOWER_1/2/3 (a script variable, not
  in the catalogue). Fix (menu.cpp + scan_fade.cpp): the hover caption is dropped; each pin
  carries its AreaTag and Tag; the guide matches pins by tag (FadeMapAdvice(FadePin)); a
  companion pin reads "Кошмарный сон спутника" until the mod learns whose it is: on arriving
  in a cir36x area it reads WorldMap.LastClickedPinIndex -> Locations.N.Tag and saves
  "wml_fad_comp_a|cir361ar_alistair" in scripts\DAOAccessade_pins.txt (log "fade pin ...");
  then the pin reads "Кошмарный сон Алистера". For a companion goal with no learned pin the
  advice is "выберите «Кошмарный сон спутника», курсор на нём..." on the first not-done one.
  The dev server now also answers from an open full screen (DevPump in menu.cpp; the HUD
  stops ticking under the Fade map) and has "val <path> [n]" (with * for the index).
  Hot reloaded with the map open (so the guide state was empty: advice wrong until reopened),
  NOT checked with the map reopened yet. HYPOTHESIS: LastClickedPinIndex still holds the pin
  after the area load.
  Companions' nightmares, goals added 2026-11-26 ~02:10  Companions' nightmares, goals added 2026-11-26 ~02:10 (player: "в тени можно ещё пробудить
  наших сопартийцев до того как идти к демону праздности"). Facts: journal plots
  cir300pt_fade_<companion> "Заблудившиеся в Тени: X" with "<emp>Освободить X</emp>" and a
  RETURNS_TO_PARTY text (workade_plots.txt); open here for Алистер, Лелиана, Винн. GameBanshee
  overview (read by a web-fetch agent): each nightmare opens after the two island demons
  next to it; freed companions help against the Sloth demon; after the Sloth demon there is
  no way back into the Fade. Areas cir361 Alistair, 362 dog, 363 Leliana, 365 Morrigan, 366
  Oghren, 368 Sten, 369 Wynne, 370 Zevran (no file for Shale or Loghain here); Fade map pin
  names from the single player talk table ("Кошмарный сон Алистера" 318279, "...Лелианы"
  319423, "...Винн" 321029...). fadeindex.py: N lines for them and G kind "companion" (done =
  quest completed, or the RETURNS text's first words in the journal, or no such quest in the
  journal = not in the party), after the Raw Fade boss and before the essences sweep; target
  the nightmare's main person (Goldanna, Leliana's mother, the dead apprentices, Flemeth, ...;
  the dog's nightmare has none). Hot reloaded with fade.txt (log "19 goals, 15 islands"), NOT
  tested: whether the pins read these names and whether the RETURNS words appear in the
  journal text (HYPOTHESIS).
  Same night: the dexterity essence "не дойти" in the arena was right (the arena is a dead
  end left only by the pedestal; plan diag reached region 13 only); the guide line now names
  each essence left and why ("отсюда обратной дороги нет, только через теневой пьедестал",
  or the forms) and that the guide brings the party back before the Sloth demon.
- Next / previous character (2026-11-26 ~03:55, player: "когда нажимаем кнопку следующий
  персонаж, сразу звучало его имя, а то читается много лишнего"; Broken Circle finished
  before). Log 03:51:44 (inventory): after "press _level0.charSelect_mc.NextButton_mc" the
  watched texts read the old character's mana first, then "Винн", health, mana, fatigue,
  armour, defence, attack, damage, approval (all queued). Fix (menu.cpp, shared): a press of
  charSelect_mc.NextButton_mc / PreviousButton_mc opens a 2 s window in which only
  charSelect_mc.Name_mc's new text is spoken, at once (interrupt); the other changes are
  only logged. Hot reloaded, NOT tested. Dragon Age II: same paths unknown there (no effect
  unless it has charSelect_mc).
- Party selection v1 (2026-11-18 ~20:00- Party selection v1 (2026-11-18 ~20:00, adding proven 21:37, see test log; player: only "Удалить все"
  and "Принять" readable): the PartyPicker screen now starts with one item per
  candidate from the game mode's own list: "Морриган, уровень 6, в отряде /
  не в отряде, закреплён сюжетом, 2 из 5"; Enter adds or removes ("В отряде:
  X", "Убран из отряда: X", "В отряде уже четверо...", "...сюжет не даёт
  изменить"). Log lines "party picker: N chosen; id=state..." and "party toggle
  id ... -> code". Level from Objects.<id>.Attributes.15.Current is a
  HYPOTHESIS (left out when empty).
- Injuries v1 (agent v27, 2026-11-18 ~20:20, proven 21:40, see test log; player asked to hear
  injuries): A.Party adds each member's injuries (A.Injuries: EffectList entries
  with AbilityID >= 500000, name from 2DA 160 NameStrRef through Get2DAValue and
  GetTlkString). Spoken: after a load "Травмы. Айдан: <name>." once; later "X
  получает травму: <name>", "X: травмы вылечены"; Shift+Home adds ", травмы:
  ...". Log "party injuries ...". Whether Get2DAValue exists in the Minimap
  movie is unproven (fallback "травма N").
- Level-up screen (levelup.gfx) read in test 17:51: header, specialisation
  icons as text, attribute rows, talents with descriptions; a talent was
  learned ("Умения, 0"). Flaws fixed 18:34, not tested: every talent said
  "можно изучить" (the movie carries the CharGen class with CreatureID 0, so
  HasAbility asked creature 0; now LevelUp.CreatureID first); bare numbers
  ("3" points left) read with the text before them ("Характеристики, 3").
- Autowalk (autowalk): in progress. The game's own click-to-move path is
  proven (see Scanner); arrival and stop announcements deployed, not tested.
  Interaction (Enter) proven in test 03:30 (talk to a guard, open a chest).
- Inventory (player request, 2026-11-17): agent v12 deployed, not tested:
  items read as "<name>, N шт., надето: <who>", Enter = the game's own
  double-click action (equip, use, take from a container), equipment slots
  read as "<slot>: <item>" and Enter takes the item off, Space reads the
  item's tooltip (stats and description). Space in a conversation repeats the
  other person's line; unvoiced lines are read automatically.
  Quickbar (agent v13, deployed 2026-11-17 04:10, not tested): Ctrl+1..Ctrl+0
  on an item with an ability (poultices, potions) or on an ability icon sends
  the quickbar's own drop message "GUI.SelectedChar.SetQuickslot <charId>
  <slot0> <abilityId> <itemTag> " (quickbar.gfx QuickBarIconSlot
  .SetQuickslot; items without an ability have AbilityID 200000 =
  ITEM_ABILITY_INVALID). Needed for the quickbar training step. Proven in
  test 03:54 (poultice put on slot 10).
  Inventory v2 (agent v14, deployed 2026-11-17 04:40, not tested): the player
  found the screen disorganised (test 03:54: unlabeled stat numbers, dog and
  Shale slots listed for the hero). Now: slots filtered by
  GUI.SelectedChar.EquipmentLayout (0 default, 1 Shale 14-17, 2 dog 18-19);
  stat numbers prefixed from their clip name (Здоровье, Мана/Выносливость by
  Stats.ClassHasMana, Усталость, Броня, Защита, Атака, Урон, Рюкзак);
  unlabeled buttons named from their instance name (Предыдущий, Следующий...);
  PageUp/PageDown jump between sections (top-level clips: Персонаж,
  Экипировка, Рюкзак, Характеристики, Категории предметов, Содержимое) in any
  screen; list screens open on their first item.
  Off-hand equip (agent v21, proven in test 21:28; player: Enter on
  a dagger always replaced the main hand, dual wielding impossible): Shift+Enter
  on a backpack item = DAOAccess.EquipAlt, sends "GUI.SelectedChar.EquipItem
  <id> <second slot of GetEquipSlotIndices>" (slot 1 off hand, 10 second ring),
  speaks "Во вторую руку: <name>". Refusals spoken: heavy one-hand weapon
  without the dual-wield master talent, single-slot item, container open,
  equipment locked. Log line "equip alt <path> -> <result>".
- Locks and silent objects v1 (core + objects.cpp, 2026-12-04, built for both games;
  Origins proven by a tester 2026-12-06 (Test log), except that "можно вскрыть" ignores
  skill; Dragon Age II NOT tested; tester: "many objects in the Redcliffe church
  do not respond", player chose both fixes):
  - Scanner: a locked object says what the game's lock check allows the controlled
    character (RawObject::lock, objects.cpp LockOf, see Proven facts, Locks): "Сундук,
    заперто, можно вскрыть" (a rogue), ", есть ключ", ", нужен ключ", ", вскрыть может
    разбойник". Log: " lock=N" on scan list lines.
  - Enter on it: "Вскрываю замок: X", "Открываю ключом: X", "Заперто, нужен ключ: X",
    "Заперто, вскрыть может разбойник, выберите его: X" (the order is still sent).
  - Use watch (scanner.cpp UseWatchTick): after Enter on an object (not people, not exits,
    not a lock refused above) the mod waits until the walker (Player id) stood still 1.5 s,
    2.5 s at least after the press; no screen, no floating text with words or passive
    alert (menu.cpp g_noticeAt), no change of the object's actions or usable flag, no
    disappearance -> "Ничего не произошло" (queued). Paused game extends it; 12 s give up;
    any scanner key ends it. Log "use watch <id> "<name>": <why> after N ms".
  - Test (Origins): a save near locked chests (Lothering chantry or Redcliffe chantry).
    With the hero (not a rogue) selected the scanner should say "вскрыть может разбойник";
    select Leliana (F-key), PageUp/PageDown again: "можно вскрыть"; Enter: "Вскрываю
    замок" then "Открыто" or "Недостаточно навыка". Enter on the Redcliffe chantry crate
    or bookshelf: after the verb, "Ничего не произошло" if the game shows nothing.
    Dragon Age II: Enter on a chest still opens it, the scanner says no lock words.
- Whom enemies attack, defend orders, ally warnings 2026-12-10 (player's idea after the tester's
  Redcliffe night log: Murdock died in every try; core scan_combat.cpp, scanner.cpp, scan_dev.cpp,
  scan_internal.h, objects.h; games\dao\src\objects.cpp OrderAttack; DA2 stub returns -2; built
  for both, hot reloaded in Origins; NOT tested by the player):
  - Scanner: an enemy says "атакует: X" / "атакует вас" (Objects.<id>.CombatTarget.ID); in a fight
    a friendly non-party creature says "здоровье N%" and "атакующих: N", a party member
    "атакующих: N". Folded groups ("Ополченец, всего 7") say nothing more.
  - Ctrl+Enter on an ally or party member: each companion (Ctrl+Shift+Enter: the controlled
    character too) gets the game's attack order on one of the ally's attackers, nearest to the
    ally first, spread round-robin; "Защита: X. Атакующих: N. В бой: ...". With no ally
    selected it defends the ally of the last warning (60 s). Ctrl+Enter was free in the game's
    KeyBindings.ini and in the mod.
  - AllyTick (every 1 s in a fight): a named ally (kind person, the only one of that name)
    falling to 50 % and 25 %, or dying, is spoken once with distance, direction and attackers
    ("Союзник тяжело ранен: Мердок, 20%, 96 м, слева, атакующих: 3. Защитить: Ctrl+Enter",
    the hint once per session); neutral words ("Союзник") because names carry no gender.
  - Dev: "targets" (every enemy's target and every ally's attackers, with the spoken words),
    "defend <id> [all]", "order <member> <target>".
  - Kill reports took names from the engine name cache only ("Убит: цель" in Redcliffe):
    SetTarget now uses CreatureName (scanner entry, party, then the cache).
  - Player test plan: the Redcliffe night save. First wave: pause, ] through enemies (each says
    whom it attacks), PageDown to a knight or Perth (health, attackers), Ctrl+Enter, unpause:
    companions go. Second wave: wait for "Союзник ранен: Мердок", pause, Ctrl+Enter.
    Claude reads "defend", "order attack" and "ally" lines in the log.
- Wilhelm's Cellar barrier 2026-12-19 (tester log of 0.6.0; core nav.cpp, objects.h; objects.cpp
  of both games, DA2 a stub; built and deployed to both with the games closed; NOT tested in game):
  - Cause: placeable 50967 shl200ip_puzzle_barrier at (32.6,-45.5), not usable, action 6, has
    appearance 213 "Invisible Object, Small (Examinable)" (placeable_types.gda, BaseType 5, not a
    door). GatherBlockers closed it for the word "barrier" in its tag, so Амалия, Китти, the floor
    plates and Сдерживающее сооружение were "не дойти".
  - The party steps through it: gamepressure.com, The Golem in Honnleath ("Step through the yellow
    barrier" before the last room); it borders the reached region and the plates lie behind it.
  - Fix: WalkThroughBarrier (appearance 213 and that exact tag) skipped by GatherBlockers. By tag
    because shl200ip_barrier (50943-50945 by Matthias) is 213 too and must stay shut: the hero
    passes there only by the conversation (Enter on 50969-50971, appearance 10104).
  - No campaign .utp in the plain archives has appearance 213 with a door word in tag or name.
  - Test: in the cellar, from Wilhelm's study, End on Китти or Амалия must say "Иду" and arrive;
    "nav doors" in the log no longer lists 50967. If the walk stops at (32,-45), the guide is wrong.
  - Open: "Водозабор" (12.7,-35.3) and crystals 50978 (14.9,-26.9) were also "не дойти"; not known
    whether they lie behind the same barrier or have no walkable way.
- Wilhelm's Cellar plates v1 2026-12-19 (player: "Головоломку с плитами"; core scan_puzzle.cpp, tileboard.h,
  tools\tileboard_test.cpp; Origins only; deployed, NOT tested in game):
  - The puzzle is a sliding board, 25 plates "Напольная плита" (50914-50938, action 5 Use), 5 x 5, step
    1.504 m. Cell n (1-25, row by row) stands at x = 57.83 - 1.504 * row, y = -41.94 - 1.504 * column (from 0).
    Proven from the log: plates 50914, 50918, 50919, 50925 = cells 1, 5, 7, 11, error 0.01 m at most.
  - The free cell is 6 at the start: with the hero at the south end only 50914, 50919, 50925 stay in the
    scanner, exactly the neighbours of cell 6; after a load all 25 are listed until the hero comes near.
  - Solution (gamepressure.com, The Golem in Honnleath, "Solving the riddle"): 25 moves; in our numbering
    each is legal from free cell 6 (checked). The free cell goes 6 11 16 17 22 23 18 19 20 25 24 19 18 13 8 9
    14 13 18 17 16 11 12 13 18 17. The guide's "up" is +x, its "left" is +y.
  - The mod, hero within 7 m of the middle: finds the free cell from the plates that can be pressed, puts
    the next plate under Enter (category Объекты) and says "Ход N из 25, Enter". A wrong plate: "Сдвинута не
    та плита. Enter вернёт её на место". After a load it goes back to the last state with that free cell; not
    known: asks for a save made before the first plate.
  - HYPOTHESES: the pressable plates follow the free cell after every move; the starting arrangement is
    the same in every game. Log lines: "plates: cell=id:tag:appearance:actions:usable,in play" on each change
    and "plates free cell N, move M, press K".
  - Test: a save before the plates; End on "Напольная плита", listen for "Ход 1 из 25", press Enter after
    each phrase, at the end "Все плиты на месте".
- Windmill fixes 2026-12-07 (from the tester log of 0.5.1; core nav.cpp, scan_walk.cpp,
  objects.h; games\dao\src\navgrid.cpp, objects.cpp; DA2 objects.cpp stub; built for both
  games, deployed to both with the games closed; Origins proven by the player 2026-12-07
  20:11-20:13 (Test log); Dragon Age II NOT tested):
  - Path grid by room: ReadNavGrid takes the grid whose map key is the hero's area object
    (scan::g_heroArea, Proven facts, Path grid keys) when it holds the hero; else the old
    guess by position. Log "nav grids (by room | by position, hero room N): ... key K ...".
  - Trap doors are never walls: FloorHatch (appearances 107 375 454 475 516) skipped by
    GatherBlockers and by the walk's door opening; 375 and 516 left the DoorHalfWidth table.
  - The "walking straight" log line now says why: "nav: no grid holds the hero" or "nav: no
    free cell within 3 m of the hero on the chosen grid" (the 0.5.1 log called both "no grid").
  - Test (Origins, any save): the log must show "nav grids (by room, hero room N)" with a grid
    "key N" marked "*"; if it says "by position", the key is not the room (HYPOTHESIS falls).
    In the Redcliffe windmill: the crate is reachable ("Иду: Ящик"), Enter opens it; End to
    "Деревня" walks out. Dragon Age II: walks as before (FloorHatch is false there).
- Tester fixes 2026-12-06 (core nav.cpp, scanner.cpp, objects.h + objects.cpp; built for
  both games, hot reloaded in Origins and checked by Claude through the dev server, DA2
  deployed with the game closed; NOT tested by the player; from the tester log of 0.5.0):
  - Navigation: GatherBlockers skips doors of another room of the area list (o.area !=
    scan::g_heroArea, as OtherRoomEntry). Checked: in the village "nav doors" lists only
    village doors, route to chest 64342 "4 blockers" (was 9).
  - Scanner: usable placeables not in play with tag genip_ (generic props set out for a
    later scene) or liteip_ (dead drops and body bags of the rogue side quests, 12 in all
    area files, on until their quest) are left out; log "not in play props left out: N".
    Checked: 15 left out in Redcliffe (the sacks, crates, campfire, fur pile, smith's
    tools, charred bodies, the dead drop "Тайник" liteip_rogue_deaddrop4, which the player
    also met as "только осмотреть" + "Ничего не произошло"), kept: the chanter's board, the
    world-map exit, a trapdoor. Other not-in-play usable families in the area files (own
    area tags 109, cir000ip_fade_pedistal 10, pre420ip_ballista 13, a few more) are kept:
    the board proves an own-area one can work.
  - Locks: lock 5 = a rogue whose pick would fail (scan::LockState, formula in Proven
    facts, Locks): scanner ", не хватает умения", Enter "Заперто, не хватает умения: X"
    (the order is still sent). Cunning from the GUI data (Objects.<id>.Attributes.5.Total,
    asked every 5 s, log "lock: cunning of <id> = N"), rank and level from objects.cpp.
    Not checked live: needs a rogue selected.
  - Test (Origins): select Leliana (her F-key), PageDown to the chest near the smithy
    (level 20) and the far chest by the windmill road (level 40): one should say "можно
    вскрыть" or "не хватает умения" matching what Enter then gets from the game. In
    Kaitlyn's house End to "Деревня" walks out. The scanner no longer lists the sacks and
    the campfire by the chanter's board.
- Item destroy and tactics v1 (agent v43 + menu.cpp, 2026-12-04, built for both games;
  Origins: destroy and the rule rows proven by a tester 2026-12-06 (Test log), the
  condition/action pickers and Ctrl+Up/Down NOT tested; two tester complaints passed on by
  the player: items cannot be thrown away, the tactics window is badly adapted; player chose
  "a rule is a row"):
  - Delete on a backpack item (inventory, also with a container open, and the store's own
    backpack list) = agent A.DestroyItem -> the game's ItemUtils.PromptDestroyItem(null, id):
    the PopupLayer question "Уничтожить предмет?" read as a screen, its "Уничтожить" sends
    GUI.SelectedChar.DropItem <id>. Refusals spoken: indestructible (IsIndestructible not
    exactly false, as the game's radial menu decides), not in the backpack. Log "destroy
    <path> -> <result>". The game has no throw-on-the-ground: destroyed items are gone.
  - Tactics: each rule's ConditionButton_mc, ActionButton_mc, OnOffButton_mc are kind
    "tactic" (value "<rule>|<rules>|<on>|<c a t>"), Number_mc (drag handle) is skipped. The
    screen opens on rule 1's condition with a one-time key hint; Up/Down rule to rule on the
    same part (past the ends: the preset picker above, what follows below), Left/Right along
    the parts, a rule entered from outside is announced "Правило 3 из 8[, выключено]."
    Ctrl+Up/Down = A.TacticMove (the drag's ChangeRowOrder, InvalidateTacticJumps,
    CommitRowStateChanges). Enter on the condition or action: the game's picker; the mod
    waits for it (TacticsTick) and enters its first column ("Выбор условия. Цель" / "Выбор
    действия. Действие") on the chosen entry; Enter in a column = A.TacticPick (on the
    already selected entry it runs its OnButtonAction, a click would do nothing), then the
    next column (Категория, Условие / Вариант) or, when the picker closes, back to the rule
    found by its number and part (PickAction rebuilds every row with new paths). Left/Right
    between shown columns, Home/End in a column, Backspace = Tactics.CancelPick ("Отменено").
    Escape is the game's own key (ToggleMainMenu) and is not caught: its effect with a
    picker open is unknown.
  - Dragon Age II: A.TacticRowOf needs the Origins Tactics class (ShowConditionPicker), so
    its tactics screen reads as before unless it has the same classes (its tactics.gfx is
    not decompiled). Delete works there only if its item clips match (Backpack list,
    _global.ItemUtils.PromptDestroyItem); else "Не получилось". Unchecked.
  Test plan (Origins): inventory, Delete on a cheap item in the backpack: hear the question,
  Enter on "Уничтожить", the item is gone; Delete on an equipped slot or a quest item:
  refusal or silence. Tactics (Backslash): hear the hint and "Правило 1 из N. Условие: ...";
  Down, Right, Left; Enter on a condition, walk Цель -> Категория -> Условие with Enter;
  Backspace in a picker; Enter on an action and pick one; Ctrl+Down on rule 1; Enter on
  "Правило включено". Then read the log lines "tactic pick", "tactics:", "tactic move",
  "destroy".
- Codex, money and pause v1 (agent v35, built 2026-11-20 ~19:30, deployed the same
  evening, NOT tested; player: "странно и неудобно читать кодекс", "деньги: видим только
  цифру"; tester log 18:32-18:46). Shared core, so Dragon Age II gets it too.
  - Codex groups read "<name>, найдено N из M, развёрнуто / свёрнуто[, есть новое]"
    (kind "group"; before: "1 / 69, флажок, не отмечен"); entries by name (before:
    the index number "250", the name was only the tooltip) with ", новое";
    entries not found yet (Locked) are left out (player's choice 2026-11-20).
  - Codex list rows placed as if not scrolled (agent UnscrolledPos): the list
    stays after the tabs and Close, rows scrolled above the screen stay listed.
  - Long texts (300+ characters with line breaks) are listed one paragraph per
    item ("<path>#2"...); the same text under two field names in one clip is
    listed once (codex description was spoken twice).
  - Money alert: "Получено 1 сер. 76 мед." from <Token>.IntegerArg (before:
    "Получено 1 76"). Items alert: still "Предметы получены"; the mod logs its
    catalogue entry ("items alert <token>:") to find the item names.
  - Pause: from Client.Paused (agent PauseLine), the sign's clip only when that
    cannot be read; ends the "Пауза снята" / "Пауза" flicker.
  - Test: journal, Оглавление кодекса: names of groups, Enter opens a group and
    its found entries follow; Enter on an entry reads title then paragraphs,
    arrows step through paragraphs, Up reaches the tabs and Закрыть. Loot a body
    with coins: "Получено ... мед.". Pause with Space and wait 10 s: one "Пауза".
    Pick up an item; Claude then reads the "items alert" lines in the log.

- Fixes v12 (2026-11-24, Claude played the player's save alone with keys sent by a
  script and read the mod log; agent v42; deployed, tested by Claude in the game):
  - Conversations: each line was read again from the start 0.4 s later (the reply
    buttons go and the cursor took the line, 255 times in the logs). Now a text
    just spoken only takes the cursor (log "item replaced quietly"); speech.cpp
    SaidRecently. PROVEN 09:06 (Томас). The chosen reply going "недоступно" is no
    longer read in conversations even when answered with the game's 1..9 keys.
  - Notifications: a new alert re-read every older one (their clips shift); now
    known by text (n-th copy of a text is its own key). Not yet seen in a test.
  - Store quantity popup: Left / Right did nothing (its Slider_mc has SliderValue
    but no UpArrow_mc; the game's arrows only call SliderValue.Increment /
    Decrement). Agent Adjust does the same; "Больше нельзя / Меньше нельзя" at the
    ends. PROVEN 09:16 (Бодан: "Количество, 2 из 2", price re-read).
  - Received items: the game's handler runs twice, with the item that came and
    with the stack it merged into (bought x2 then x16; herb x21 = whole stack). The
    hook keeps each object's last stack size: a known stack counts its growth, a new
    object counts only when the merge echo follows, else the name alone. PROVEN
    09:20 ("Малая целебная припарка" x2 new, then x9 (+2)).
  - World map: after choosing a place it said "<place>, сейчас отсюда не
    отправиться"; now "В пути: <place>". PROVEN 08:48.
  - Death screen: the cursor landed on "Выход"; now on "Загрузить последнюю игру".
    Built, not seen yet.
  - Quick save / load: F5 / F9 said nothing; now "Быстрое сохранение" / "Быстрая
    загрузка" (game in front only). PROVEN 09:05 and 09:21. Note: the game's F9
    loads the newest save of any kind, not the quick save.
  - Level-up: Ctrl+Home / Ctrl+End = first / last item of the whole screen; the
    finish button ("Далее", "Играть", *_nav_mc.next_mc) is the last. One-time hint
    "Ctrl+End: кнопка Далее". Built, not seen yet (before: only through Прочее).
  - Scanner: hired companions parked at camp (not in play, health known) left the
    road lists (Стэн, пупсик at 160-190 m on a random encounter); they are told by
    the approval list. Not yet seen in a test. FloatyLayer "undefined" not spoken.
  - Fade hints (Circle Tower, see Puzzle map): scanner entries of Fade passages say
    the form they need and where the other end of a pair is ("Мышиная нора, нужна
    форма мыши, второй конец: 15 м, слева"). From game files only; NOT seen in the
    game (the party never reached the tower, see Test log).
- Doors on the way (2026-11-24 evening, player chose "доработать мод" after the
  Circle Tower stall, see Pitfalls; shared scanner.cpp HandleBlockingDoor; built
  for both games, deployed to Origins 2026-11-24 ~20:10, NOT tested): when a walk stops (3 s still) with a
  closed door within 4 m (CCPlaceable whose tag or name says door / gate / двер /
  ворот, not open, not the walk's target), a usable door with action 1 Open is
  opened by the game's default action ("Открываю: Дверь"), the retries start again
  and the next stop repeats the order (at most 4 doors a walk, each door once); a
  locked or unusable door ends the walk: "Путь закрыт: Дверь, заперта[, открыть
  нельзя]. Нужен обход. <target>, N м, <direction>". Log "walk blocked by door
  <id> ... usable u act a/b at d m", "walk opens door <id> -> action N". Basis:
  Ghidra shows a grid path search (Pathfinding::MapSearchEnvironment,
  MapAbstractionSearchEnvironment) and the layout ships only room collision
  (.phy) and no door data, so HYPOTHESIS that the planner ignores doors.
  No way round a locked door yet (the planner cannot be told to avoid it).
- Quest navigator (player 2026-11-24: "приходится хаотично тыкать на все объекты,
  маркеры заданий появляются редко"; chose "сюжетные объекты + цепочки", start now):
  - Step 1, built for both games, deployed to Origins 2026-11-24 ~20:10, NOT tested (scanner.cpp
    AddSpecials, AreaOwnTag): people with a conversation, objects and loot whose
    tag belongs to the area's own module ("cir210ip_...", three letters, three
    digits, two letters, underscore; not gen*, zz*) join Задания as "особое,
    <name>"; a name met twice among them is left out (Redcliffe tags its militia
    arl100cr_militia_1..4). Expected on Circle Tower level 2: Овэйн, Годвин (when
    active), the blood mages, the amulet body, Irving's desk, shelf and book, the
    toppled statue, the belcache. Creature tags proven readable (objdump: tag
    arl100cr_isolde name Изольда).
  - Step 2 (player chose "сначала цепочки" before deploying), built for both games,
    deployed to Origins 2026-11-24 ~20:10 with quests.txt, NOT tested in the game: the quest guide (scanner.cpp
    AddQuestGuide, LoadGuide; index games\dao\data\quests.txt, 3505 lines, shipped
    as bin_ship\scripts\DAOAccess\quests.txt by deploy.ps1 and make_release.ps1;
    Dragon Age II has no index, so the guide stays off there, log "guide: no
    quests.txt"). Built by games\dao\tools\questindex.py from the files extracted
    out of modules\single player\data\designer*.erf, extradesignerscripts.rim and
    al_*.rim (rimx.py): 597 plots, 4515 flag setters. In Задания for every open
    quest: people and objects here whose dialogue or script sets a journal step of
    its family ("по заданию «X», Овэйн"), and the exit on the shortest way to the
    nearest area of that quest the mod has not seen yet ("по заданию «X», Третий
    этаж"); Delete adds "Дальше: выход «Третий этаж»". Area = voted from the tags
    of exits and quest objects present (no catalogue field needed); visited areas
    in scripts\DAOAccess\visited.txt; lower-numbered areas of the same module and
    the way back rank last. Log "guide area <resref> (from ...)", "guide in
    <area>: <quest>:<entry> ... <quest>-><exit>-><area>(score)". Simulated on the
    files (scratch guidesim.py): tower level 2 -> cir210ip_to_level_3 (Owain
    listed as a setter of the Litany step he already gave), level 3 -> level 4,
    level 4 -> cir230ip_to_harrowing, level 1 coming from the docks -> level 2 and
    Greagoir; Redcliffe village (arl000pt_contact_eamon) -> Изольда, Теган, the
    chantry door. Known gaps: no runtime plot flags, so steps already done still
    list their people; steps set by plot or cutscene scripts have no setter; the
    Fade is reached by story, not exits.
  - Awakening added 2026-11-25 evening (built, deployed, NOT tested in the game): its
    designer*.erf are plain ERF V2.0; games\dao\tools\rimx.py extracted .plo .dlg .ncs .utc
    .utp .utt .are from addins\dao_prc_ep_1\module\data\*.erf, *.rim and
    module\patch\patch000.erf into games\dao\work\ep1; questindex.py with QI_TLK = the ENPY
    talk table ...\override\enpy\AddIns\dao_prc_ep_1\module\data\talktables\
    dao_prc_ep_1_ru-ru.tlk (the game's own en-us add-in tables and ENPY's _c_ru-ru one do
    not load with tlk.py: another TLK layout). Result: 265 plots, 349 S, 134 P, 723 R, 113 L
    lines (exits with destination "none", Awakening's fire bases, left out), no plot name
    shared with the campaign; merged into games\dao\data\quests.txt (4 821 lines).
  - Coverage check 2026-11-25: quests.txt holds only the main campaign (P lines by
    prefix: lit 53, orz 36, den 30, ntb 27, cir 20, arl 16 ...; none for kcc, gwb,
    shl). The player's open quests "Возвращение в Остагар" (kcc000pt_*), "Пик
    Солдата" (gwb000pt_main) and "Голем в Хоннлите" (shl100pt_main) come from the
    add-ins dao_prc_cp_1, dao_prc_nrx_1 (Warden's Keep) and dao_prc_cp_2, and have
    no guide. Their designerplots.erf / designerscripts.erf are ERF V2.2 with flags
    0x21 (encrypted, BioWare DLC protection); only dao_prc_cp_1_dscripts.rim is a
    plain V2.0. Decision: the mod does not decrypt DLC files; DLC quests rely on
    the game's own markers and the journal (Delete).
    Proven working in the log: tower levels 2, 3, 4 ("guide area ... first visit",
    "Дальше, задание. Иду: ..."). In the Fade (Вейсхаупт) no "guide area" line: its
    objects' tags vote for no single area, so the guide is silent there although the
    index has the Fade areas (cir300-cir370). Candidates for the area: the catalogue's
    Area.ResRef (read by map.gfx) or WorldMap.FadeMap.PlayerLocation.AreaTag
    (fademap.gfx), not yet read.
  - Fix 2026-11-25 (deployed to Origins with the DLL part of the Fade map / DLC menu
    work, Dragon Age II built; NOT tested): AddQuestGuide first asks CatalogueArea:
    Area.ResRef, Area.Tag, WorldMap.FadeMap.PlayerLocation.AreaTag,
    WorldMap.PrimaryMap.PlayerLocation.AreaTag, taking the first answer that is an
    area the index names (Guide.known: every R, S and L area); else the tag vote as
    before. Log "guide catalogue <path>=<value> ... -> <area|none>" once per change,
    which shows which field holds the .are resref. Walks with no path grid now log
    "nav: no grid at x y in "<area>", walking straight".
  - Live steps v1 (player 2026-11-27: "не понимает как выполнять задание в редклифе ...
    научить наш гид постоянно следить за текущим заданием и определять шаг"; chose the
    following guide over a quick fix). In Redcliffe at the gate the guide had listed
    "Банн Теган, не дойти, 485 м": Teagan of the chantry, an interior loaded as another grid
    (Proven facts, Redcliffe village), while the real step was Tomas, 30 m away, whose talk
    sets a flag with no journal text. Built for both games 2026-11-27 ~02:15, hot reloaded
    into Origins, checked by Claude with the dev server: Задания "Задание «Эрл Редклифа»:
    Томас, 30 м впереди". NOT tested by the player.
    - games\dao\tools\stepindex.py -> games\dao\data\steps.txt (1.4 MB, shipped like quests.txt
      by deploy.ps1 and make_release.ps1; sources games\dao\work\sp = the campaign extract,
      copied there from an old scratchpad, and games\dao\work\ep1, with QI_TLK as for
      questindex.py): 862 plots (G idx GUID name journal-flags), 709 conversations that set
      a plot flag (D dialogue owner-tags starts), 81 431 lines (N id E/R cond act kids).
    - core\src\plots.h + games\dao\src\plots.cpp ReadPlotFlags (Proven facts, Live plot
      flags); Dragon Age II stub (false: steps off there).
    - core\src\scan_steps.cpp: StepsRefresh every 2 s from PollQuests (log "steps: flags
      plot:flag+ ..." on every change); StepClass plays the owner's conversation with the
      live flags (first start that holds, every reply that holds, after a reply the first
      NPC line that holds; flags 256+ and unknown plots hold) and ranks what it would set
      and is not set: 0 a journal step of the quest family, 1 another flag of the family, 2
      a flag of a plot of the quest's module (first 3 letters; not gen / lit / mnp; not
      talked_to / ambient / post_plot / autoss plots).
    - AddQuestGuide (now takes the Player): live mentions prio 2*class; a person on another
      path grid (NavGridAt, new per game in navgrid.cpp) is reached through the exit here
      whose L-link destination shares the tag's first 6 letters ("Церковь, там Банн Теган",
      prio +1), else dropped; quests.txt setters (prio 6) only for tags the live steps did
      not judge and steps not set yet; the guide exit prio 8. TaskList: marker, then prio,
      then distance.
    - When a flag of the active quest's family or module gets set, 2.5 s later (back in
      play) the mod says "Шаг задания выполнен. Дальше: <item>, N м, <direction>. Задания,
      Enter" (log "steps: next ..."). NOT heard yet.
    - Journal fill after a load or hot reload (first read 11 plots, next 21, all ten read
      out 02:16:30): more than 3 changed quests in one poll are taken silently.
    - Dev server: steps [prefix] (live flags, * = journal step), step <tag> (class and
      moves for the active quest), tasks (from a fresh world read).
    - Known limits: steps made by scripts, cutscenes and fights are not in steps.txt (the
      quests.txt setters, markers and exits still cover them); conditions on flags 256+
      count as holding, so a person may be listed whose talk is gated by a script check;
      paid DLC conversations are encrypted (no steps there).
  - Live steps v2 (player 2026-11-27 ~03:10: "гид вообще не работает, он сработал
    только на томасе и все, теперь вообще какую-то ерунду показывает"). Log: after Tomas
    and the cutscene the party stood in the chantry, and the guide said "Шаг задания
    выполнен. Дальше: Двин, 3 м", then Оуэн 4 м, a tavern militiaman 20 м: people of other
    houses at the same coordinates (the path grids overlap round (0,0), so NavGridAt
    could not tell them apart), and the guide area stayed the village. Fixes, hot
    reloaded 03:20-03:35, checked with the dev server in the chantry:
    - rooms by the engine's area object (Proven facts, Object rooms): Entry::area,
      g_heroArea / g_heroRoomPrefix (log "room: hero area object N, prefix P"),
      OtherRoom by area ids (grids only as fallback); the scanner's categories leave out
      entries of other rooms; Задания skip markers of other rooms; the guide area is
      the hero's room first (HeroRoomArea, log "guide area arl110ar_chantry").
    - RoomDoor walks the index's exits: from the chantry to Murdock in the village or
      Owen in the smithy it is the chantry's own door ("выход, Деревня, там Мердок").
    - finer order (StepClass): 0 journal step of the active quest family, 1 its other
      flags or a step of an open module quest whose heading names the person ("Поговорить
      с Мердоком." of equip_militia), 2 journal step of an open module quest, 3 its other
      flags, 4 a side quest to take, 5 other module flags; static setters prio 12, the
      guide exit and name mentions 14. Givers and name-mentioned people are judged too
      (Murdock was skipped as both).
    Result in the chantry: Задания "выход, Деревня, там Мердок, 20 м сзади"; Новые
    задания lead through the same door. NOT tested by the player.
  - Новые задания v1 (player 2026-11-27: "анализировать не попавшие к нам в журнал
    задания и показывать в отдельной категории куда пойти чтобы взять сайд квесты"; chose
    "here and other places"). Category 8 after Задания (Отряд 9, Враги 10 = kEnemyCat).
    core\src\scan_steps.cpp NewQuestList: a quest not taken = a plot in memory with a title
    and journal steps, none set, not in the journal, not one of the five origin stories
    not played (b* modules), not prologue / finale (pre, cli, epi) unless there, not a
    sub-quest of a quest not taken (quests.txt P). Givers = conversations that, played with
    the live flags, set one of its journal steps (BuildGivers, cached per flag change: 709
    conversations in 0-16 ms). Here: people and objects of this map, nearest first, a house
    of this map through its door ("выход, Таверна, там Лойд"); other places: only
    conversations that need no unreadable check (strict: flags 256+ fail), one item per
    quest at its first giver, places of this module first, then visited, then the rest:
    "Новое задание «X»: в местности «Y», Z" (Enter / End speak it). steps.txt now also has
    plot titles (G field 6), area names (A lines, .are Name), owner areas and names (D
    fields 5, 6; GFF3 CExoLocString read in stepindex.py locname). Dev: newq. Hot reloaded
    2026-11-27 ~02:50, checked by Claude in Redcliffe: 44 items, here Лойд and Белла (tavern
    door), Перт, Тайник, Теган and Кайтлин (chantry door); then Валена, the castle, the
    Brecilian forest, Denerim, Orzammar. Still in the list though probably gated by the
    story: "Спасти королеву", "Испытание веры", "Наковальня Пустоты". NOT tested by the
    player. The chanter's board quests (a script, no conversation) are not listed.
    v2 the same night (player: "не показывал задания к примеру денерим или орзамар пока мы
    не в данной локации"): other places only of the current location, i.e. areas with the
    same three-letter module as the guide area (arl: the village, its houses, the castle),
    visited ones first; no guide area: none. Hot reloaded ~02:57, dev newq in Redcliffe:
    8 items (the 6 here, Валена in the smithy, the castle's first floor). NOT tested by
    the player.
  - Location guide v1, Redcliffe (player 2026-11-28: "делать проводник по заданиям
    охватывающий всю игру плохая идея, мы получаем массу мусора. давай сосредоточимся на
    локации редклиф"). Built 2026-11-28; it never ran until 2026-11-29 (v2 below).
    - Why: the generic guide (Live steps v1/v2, Новые задания) guessed steps by playing every
      conversation with the live flags; in Redcliffe it named the wrong people (Двин, Оуэн in
      the chantry) and listed cut content (the Shale plot arl100pt_activate_shale: the statue
      is not in any Redcliffe .are, Shale became the Stone Prisoner DLC) and Jetta / widows /
      chanter board noise.
    - Data games\dao\data\locguide.txt (format in its header): 41 steps, main (always in
      Задания) and side (Задания when the plot is in the journal, else Новые задания); each has
      need / done conditions on plot flags (<128 only, read live), area prefixes (@arl190), the
      targets by tag with the area they stand in, and one Russian line. Sources: flag names and
      journal texts (tools\plots.py on work\sp\plt_arl*.plo), who sets each flag (steps.txt N
      lines; scratch setters.py, gate.py), tags and positions (tools\aredump.py on arl*.are),
      siege readiness from arl100pt_siege_prep.ncs (tools\ncsplot.py: READY_FOR_BATTLE 261 reads
      equip_militia 28 and perth_ready 0, so "ready" = both).
    - Story order in the file: Tomas, Teagan (prep:7); Murdock (talked_to:22), Owen
      (equip_militia 2/3/5), Murdock again (28/4/6/7), Perth (perth_ready 0), "tell Perth or
      Murdock you are ready" (prep:21); sides amulet (Hannah, Perth), oil (store barrel, Perth),
      Dwyn, tavern drinks (drunk militia, Lloyd or Bella), Bevin (Kaitlyn, the dresser in her
      house, Kaitlyn); night (Perth, then Murdock after siege:23); Teagan after the battle, the
      mill, the ring (enter_castle 4); the windmill door, the secret passage, the main hall
      (Connor; Jowan, gate lever, Valena as sides); Isolde's choice; Circle (Irving 4, Irving in
      the hall 28) or Jowan; who goes to the Fade; the Fade demon (fade 14); Teagan (eamon 3);
      the Urn outside Redcliffe (Genitivi in Denerim); the cure (eamon 12 -> 1); Eamon for the
      Landsmeet (6); Valena / Owen after.
    - HYPOTHESIS: the night order (first wave at the mill with Perth, then the square), whether
      Teagan stands in the village after the battle, the Fade step's targets.
    - Code core\src\scan_locguide.cpp: LocGuideOn (live flags and the guide area starts with
      "arl"), LocTaskList (target here nearest; in another room or area the first exit on the
      index's way there, "выход, Церковь, там Мать Ханна"; else a line), LocGuideTick (when an
      open main step is done: "Шаг выполнен. Дальше: ..." 2.5 s later), LocHome (step line +
      journal text). AddQuestGuide returns before its mentions while the guide is on.
    - Checked offline (scratch sim.py on locguide.txt with the flags of the player's last play,
      2026-11-27 03:48): Задания "Расскажите Мердоку, как дела с кузнецом Оуэном" and "Поговорите
      с сэром Пертом"; Новые задания oil, tavern drinks, Kaitlyn. Also simulated: after Murdock and
      Perth (ready + amulet), night, windmill, main floor, after Connor.
    - Log lines: "locguide: N steps ...", "locguide: open main steps: ...", "locguide in <area>:
      id=target ...", "locguide: main steps A -> B", "locguide: next ...". Dev: loc.
    - Test plan (player, the Redcliffe save of 2026-11-27): Задания: first Мердок, second Сер Перт;
      End to Murdock, talk; then Задания should name "ready" and Mother Hannah (if Perth asked
      for amulets). Новые задания: масло, ополченцы в таверне, Кайтлин. After a step:
      "Шаг выполнен. Дальше: ...".
  - Location guide v2, 2026-11-29 (player: "в церкви он показывает, что нужно выйти, чтобы
    поговорить с Мердоком ... когда мы выходим, гид упорно пытается ввести нас к кузнецу").
    - Cause: LoadLoc took S lines only with 9 or more fields, they have 8: every step was
      dropped (log "locguide: 0 steps for 1 location(s)", dev loc "guide off"), so Redcliffe ran
      the old generic guide: in the chantry its door to Murdock, outside a name mention of the
      smithy for the active quest "Эрл Редклифа". The offline sim of v1 was a separate Python
      script and never ran the C++ loader. Fixed (>= 8), log now "locguide: 41 steps".
    - The game's own markers join the guide (Proven facts, Plot Assist): an Entry of kind quest
      now carries objTag (the engine object's tag, scanner.cpp, set when a raw object is already
      a catalogue entry), so a step finds its target under the marker (HasTag); a marker here no
      step leads to is listed after the main steps ("Метка задания «X»: ..."); log "locguide
      markers in <area>: id[name]=step|extra" on every change. Outside Redcliffe Задания also
      list markers of open quests other than the active one (scan_tasks.cpp).
    - Spoilers out of the step lines (the player's rule 2026-11-29): no "с ночью начнётся бой",
      "там Коннор", Isolde's three choices, Jowan's name, the gate lever's effect, the Landsmeet,
      Bevin's hiding place, what the drinkers or Kaitlyn will say.
    - Checked against the game: tools\assistcheck.py (every .plo assist that switches a tag on
      has a step needing that flag and leading to that tag) found night2 leading to Murdock where
      the game marks arl100cr_militia_1 (siege:23), and valena1 open in the castle without
      Owen's request (find_valena:0): both fixed; perth_ready:1 / equip_militia:29 are set by the
      Teagan talk that sets prep:7, which the steps need. tools\locsim.py: 25 story stages, each
      opens the expected main step. Every stage flag has its setter in the files (tools\flagsetters.py
      on steps.txt, tools\ncsplot.py on .ncs): prep:0 Tomas; prep:7 Teagan (also Murdock / Perth);
      perth_ready:1 and equip_militia:29 the plot script arl100pt_siege_prep.ncs; talked_to:22 and
      equip_militia:0 / 28 Murdock; equip_militia:2 Owen; perth_ready:0 Perth; prep:21 Perth or
      Murdock; siege:23 knight_1 or militia_1 (night area arl101ar_redcliffe_night); siege:0 the
      village script arl100ar_redcliffe_village.ncs; meet_at_mill:0 / 1, enter_castle:4 Teagan;
      enter_castle:15 Connor; remove_demon:10 Isolde, :4 Irving in the tower (cir240_irving), :28
      Irving in the castle; fade:11 Isolde or Irving; fade:14 the demon; contact_eamon:3 / 1 Teagan,
      :12 urn200pt_temple.ncs, :6 Eamon. Still HYPOTHESIS: where Perth stands during the first wave.
    - Live, hot reloaded 2026-11-29 23:38-23:50, dev server, the player's save outside the chantry
      (prep 0 1 3 5 7 13 25, equip_militia 29, perth_ready 1, talked_to 1): Задания "Поговорите со
      старостой Мердоком ...: цель задания «Деревня в осаде», Мердок, 27 м впереди", then Сер Перт
      106 м; both markers "=step"; routes 29 m and 146 m; Новые задания: масло (лавка), ополченцы
      (таверна), девушка (церковь). NOT tested by the player.
    - The journal's targets of other rooms (GameDestinations, scan_steps.cpp: the tag's areas
      from its conversation owners in steps.txt): a target of this location no open step leads to
      and not loaded here is listed through the door on the way ("Метка задания «X»: выход, Y,
      там Z"); log "dest:<tag>=step|extra" in the markers line. Here both targets are "=step".
    - Outside Redcliffe (scan_tasks.cpp GameTargetDoor): a quest in Задания with no step on this
      map gets the exit toward the area of its journal target ("Задание «X»: выход, Y, там Z").
      NOT seen in play yet.
    - The 25 stages run through the mod's own code in the game (dev "locsim", tools\locsim_live.py,
      2026-11-30 ~00:10): all 25 open the expected main step. Dragon Age II builds (stub readers).
  - Location guide v3, goal 1 of ЦЕЛИ.txt (2026-11-30, game closed the whole time): the Redcliffe
    guide checked against the IGN walkthrough (work\walkthrough 084-101, side quests 244 A Missing
    Child, 265 Last Will and Testament, 267 Lost in the Castle) and the game files. Checks, all in
    games\dao\tools, every one passing (exit code 0) on 2026-11-30:
    - coverage.py arl <pages>: 50 mentions (names written capitalised mid-sentence that are words
      of the location's tags, plus quest objects), all covered or skipped ("Location guide coverage
      skips" below). Found and added 4 side steps: bevinchest (the sword chest upstairs, bevin 10
      = PC_HAS_CHEST_KEY set by Bevin), berwick (arl150pt_loghain_spy, no journal entry, shown in
      Новые задания without his secret), jetta (lite_kor_lastwill 2 cache found -> 1 / 4), dernal
      (lite_fite_conscripts 0 -> his talk sets 5 / 9, Blackstone Irregulars).
    - assistcheck.py arl: 15 Plot Assist markers covered; militia 29 and perth_ready 1 tied to the
      murdock / perth steps by A lines (arl100pt_siege_prep.ncs sets them with prep 7).
    - stagecheck.py arl: the 29 flags of the 25 stages (data\locstages.txt, moved out of
      locsim.py) each have a setter (conversation or .ncs); siege 25 had none and was not needed:
      taken out of the night stage.
    - locsim.py arl: 25 stages open their expected main steps. locsim_live.py: not run (the game
      was closed; it needs the dev build in a running game).
    - reachcheck.py arl: 54 targets; found Dwyn's locked door (now "дверь придётся взломать или
      выбить"), the smithy door locked until Owen's talk (X line), the Fade reached by no exit
      (fade1 now needs @arl300) and two wrong Fade tags (connor_ambient1_1 / 2_1). The live part
      (dev plan to every loaded target) not run: game closed.
    - Built and installed with the game closed (deploy.ps1, 45 steps). Dragon Age II builds.
    - Player test plan: in Redcliffe village with the chanter quest not done: Новые задания list
      "В таверне сидит эльф-лучник..." (Berwick); after Bevin gives the key, Задания (side quest in
      the journal) list the chest "на втором этаже дома Кайтлин", End walks through the house door
      and up the stairs; with Rigby's cache from the Korcari Wilds Jetta is listed in the chantry.
      Claude reads the log ("locguide in ...", "locguide markers in ...") afterwards.
  - Location guide v4, goal 2 of ЦЕЛИ.txt (2026-11-30, game closed): several locations in one file.
    - locguide.txt: an M line starts a location's section, its steps belong to it (LocStep.module;
      scan_locguide.cpp CurModule / Here: Задания, Новые задания and the "Шаг выполнен" news use
      only the steps of the location the party is in; the lead names that location). Step ids are
      unique over the file (o_ Ostagar, l_ Lothering). Python tools take the step's location from
      the same M lines (locsim.load_guide element 8).
    - A target the scanner does not list (a waypoint or map note the game marks: Ostagar's meeting
      place pre100wp_meeting_player, pre100wp_from_tower, Lothering's mn_bears_attack and
      mn_bandits_2_*) is found among the engine objects of the hero's area by tag and listed as a
      place ("отметка"; StepItem, EnumObjects).
    - Ostagar (pre, 27 steps): Alistair, Duncan, the gate to the Wilds (locked until Duncan sends
      you: X line), the blood and the treaties, the hut, Morrigan's escort, Duncan, the meeting, the
      tower, the beacon, the hut after the rescue, the road on; side: the kennel master's mabari
      (talk, muzzle, flower, back), the hungry prisoner (guard's food, the chest), Rigby's sack,
      Jogby's body, Rigby's body, the Chasind signs, the ashes. Lothering (lot, 22 steps): the
      tavern, then the road on; side: Sten (cage, the Revered Mother, key, talk), the chanter's
      board (bears, bandit gangs, the orphan's mother), Miriam, Barlin, Allison, Ser Donall, the
      Blackstone liaison, Patter.
    - Checks, all passing 2026-11-30: coverage.py pre (pages 053-074, 245, 265, 277, 284-286: 45
      mentions) and lot (075-083, 239, 242, 246, 249, 269, 287, 293: 24 mentions), the rest skipped
      with reasons below; assistcheck.py arl / pre / lot 44 markers (A ties for defined flags 259 and
      item-script flags); stagecheck.py pre lot 18 flags with setters; locsim.py 19 new stages;
      reachcheck.py 28 / 24 targets (origins now from the stages and the step's @ conditions, a
      day area's exits lead to its _night variant at night). Redcliffe unchanged: all its checks pass.
    - Live checks not run (game closed): locsim_live.py, dev plan to the loaded targets.
    - Built and installed with the game closed; Dragon Age II builds.
    - Player test plan: a save in Ostagar after the origin (or the Lothering save): Задания name
      Alistair / Duncan with distance; in the night camp after the Joining "Дункан ждёт вас на общем
      собрании ... отметка, N м" and End walks there; in Lothering Задания "Загляните в таверну
      Лотеринга", Новые задания the cage, the chanter's board, Miriam, Allison, the Blackstone
      liaison. Claude reads the log afterwards.
  - Location guide v5, goal 3 of ЦЕЛИ.txt (2026-11-30, game closed): the Circle Tower (module cir:
    the Lake Calenhad docks cir100, the inn cir110, floors cir200-230, the Harrowing chamber cir240).
    - Main steps (16): the templar at the crossing (c_carroll, TO_TOWER 28), the knight-commander
      (talked_to 1), the door inward to the far door (WYNNE_INTRO_COMPLETE 31, door script), the elder
      mage (WYNNE_HELPED 7), her barrier (22), the stairs of floors 1-3 (area steps, done "-"), the room
      on floor 4 (ENTER_FADE cir300pt_fade 0), the Fade (c_fade), Niall's body (litany 0), the stairs to
      the Harrowing chamber (cfade 42/45, the map note cir230mn_to_harrowing_chamber, ULDRED_ATTACKS 15),
      the fight (ULDRED_DEAD 36), the First Enchanter (5 / 13), the knight-commander on floor 1 (2), the
      end. 2 BROKEN_CIRCLE_PLOT_DONE comes from cir000pt_main.ncs when 4 or 5 is set (ncsplot gets).
    - Side (27): the Mages' Collective agent, Sammael the deserter (lite_fite_deserters 7, his
      dialogue), the false witness Frank (lite_rogue_witness, docks), Larana in the inn (condolences:
      HYPOTHESIS flag 5 is hers: lite_fite_condolences.ncs gets / sets 4-7 and names the widows in the
      order Irenia, Larana, Sara, Tania); the closet on floor 2; Summoning Sciences (the torn book, then
      four exercises at the font in the IGN order; rounds 2 and 3 match the flag names TWO_RECITED /
      TWO_STATUE and THREE_BESTIARY / TABLE / SPIRITBOOK / STATUE / PHYLACTORY, round 4 is from IGN
      only: HYPOTHESIS); Watchguard of the Reaching (four apprentice notes, cod_lite_tow_reach 2-5,
      then the statues: statue1..4 scripts set TOW_REACH_STATUE_1..4 in that order and reset all on a
      wrong one, statue4 also sets CREATURE_SPAWNED 1, then the locked basement door on floor 1); the
      five torn pages on floor 3 (cod_lite_tow_pages 0-4). Notes and pages list only on their own floor.
    - The room on floor 4: its door has the tag cir230ip_to_level_3 like the stairs (and the desire
      door on floor 3), so c_door4 leads to the waypoint cir230wp_pc_returns_from_fade in that room.
    - The Fade: a new "G;<area prefix>;<why>" line of locguide.txt hands areas to another guide. G;cir3
      = the Fade guide. scan_locguide.cpp LocHandedOver(); scan_tasks.cpp TaskList gives FadeTasks
      there (the Fade guide's goal, the essences it cannot take now) and the location step only when
      that is empty; "Шаг выполнен" still comes from the location steps on falling asleep (c_door4 ->
      c_fade) and on waking (c_fade -> c_litany). assistcheck.py and coverage.py leave out tags placed
      only in handed-over areas (or tagged cir3*); assistcheck.py also skips the markers of a plot from
      another location whose tag is placed nowhere in the checked one (ELSEWHERE), but only when no
      step covers it. tools\plotinfo.py: a marker with no tag no longer crashes it.
    - Checks, all passing 2026-11-30 (exit code 0): coverage.py cir (pages 154-162, 171-172, 254, 255,
      259, 271, 280, 292: 42 mentions, skips in "Location guide coverage skips"); assistcheck.py cir (2
      markers covered, 14 Fade markers handed over); stagecheck.py cir (14 stage flags with setters);
      locsim.py cir (18 stages); reachcheck.py cir (39 targets). Redcliffe, Ostagar, Lothering: all their
      checks pass again.
    - Live checks not run (game closed): locsim_live.py, dev plan to the loaded targets, the Fade
      handoff in play.
    - Built and installed with the game closed; Dragon Age II builds.
    - Player test plan (when the party reaches Lake Calenhad): at the docks Задания "Башня Круга магов
      стоит на острове ... храмовник на причале", Новые задания the Mages' Collective agent; in the
      tower floor by floor Задания name the next stairs; on floor 4 "Идите по коридору четвёртого
      этажа к одинокой двери ..."; in the Fade Задания start with "Гид Тени" as before; after waking
      "Шаг выполнен. Дальше: Обыщите тело Ниалла ...". Claude reads the log afterwards.
  - Location guide v6, goal 4 of ЦЕЛИ.txt (2026-11-30, game closed): the Brecilian Forest (module
    ntb: the Dalish camp ntb100, the west forest ntb200, the east forest ntb210, the ruins' upper level
    ntb310 and lower level ntb330, the werewolves' lair ntb340).
    - Main steps (21), both endings: the sentry (ntb000pt_main 2), the Keeper (3 TOLD_TO_FIND_HEART),
      the path inward to the barrier (ntb210ip_heart_path; heart_path 0 or the trigger's 10), who knows
      a way through (the hermit, his stump, the Grand Oak), the oak's acorn (grand_oak 0 -> 6/8/10 ->
      5), the hermit's way (hermit 0/14 kill the oak -> grand_oak 4 / hermit 43 -> back to him; or
      hermit 13 the werewolf pelt -> 38), through the barrier (27 HAS_WAY -> 33), the ruins' entrance
      (34), down the upper level, the lower level to the water, into the lair (talked_to 10), then the
      werewolves' way: the Lady's request (lady 1) -> bring the Keeper (lady 8, ntb000pt_main.ncs) ->
      14 sacrifice -> Lanaya in the camp, or 17 -> the heart to Lanaya, or 11/12 -> the camp; the
      elves' way: 32 the white wolf's heart -> the Keeper in the camp; the end (0 / 13 / 16 / 20).
    - Side (26): the storyteller, the halla keeper and the sick halla (elora 1), the craftsman and
      the ironbark (varathorn 3 [+ntb200ip_ironbark], 16/4 [+ntb100cr_varathorn]), Cammen (5
      [+ntb100cr_gheyna], 16/17, 6 the pelt), Athras and Danyla (danyla 7/11 [+ntb220cr_danyla, placed
      in ntb210], 0/4 [+ntb100cr_athras]), Deygan (found, to the sentry), the three gravestones of The
      Mage's Treasure (ntb210ip_tombstone owns ntb210ip_revstart: ENCOUNTER1; ntb210ip_tombstone2 owns
      ntb210ip_tombstone: ENCOUNTER2; ntb200ip_tombstone: ENCOUNTER3; steps.txt D lines), the Mages'
      Collective's maleficars, the Crows' signal arrow (lite_rogue_terms 1 [+liteip_rogue_message],
      west forest), the clay tablet and the ritual (IGN 283 order: HYPOTHESIS), the soul stone.
    - HYPOTHESIS: the hermit (ntb210cr_hermit is not Active in the .are; the step also names his
      stump ntb210ip_tree_stump), the ruins entrance ntb230ip_se_to_ruins (not Active in the .are
      either, opens after the barrier), where the Keeper stands when the Lady asks for him (IGN: in the
      upper ruins; the step names the camp as the fallback target).
    - Story stages may branch now: a stage line's module "ntb/elves" starts a fresh run of flags
      (tools\locsim.py, reachcheck.py), so both endings run through the simulator.
    - tools\plotinfo.py: PLOTINFO_TEXT=<n> prints longer journal texts.
    - Checks, all passing 2026-11-30 (exit code 0): coverage.py ntb (pages 105-107, 109-111, 113-115,
      117-119, 121-123, 125-128, 252, 258, 268, 275, 283, 294: 59 mentions, skips in "Location guide
      coverage skips"); assistcheck.py ntb; stagecheck.py ntb (20 stage flags with setters); locsim.py
      ntb (23 stages, both endings); reachcheck.py ntb (49 targets). Redcliffe, Ostagar, Lothering, the
      Circle Tower: all their checks pass again.
    - Live checks not run (game closed): locsim_live.py, dev plan to the loaded targets.
    - Built and installed with the game closed; Dragon Age II builds.
    - Player test plan (when the party reaches the Dalish camp): at the entrance Задания "У входа в
      лагерь долийцев стоит часовая"; after the Keeper "Хранитель просил найти в лесу Бешеного Клыка
      ..." and End leads out of the camp into the forest; at the barrier Задания name the hermit or the
      Grand Oak; Новые задания in the camp: the storyteller, the halla keeper, the craftsman, the
      young elf, the worried hunter. Claude reads the log afterwards.
  - Location guide v7, goal 5 of ЦЕЛИ.txt (2026-11-30, game closed): Orzammar and the Deep Roads up to
    the Anvil of the Void (module orz: the mountain pass, the Hall of Heroes, the Commons and its
    houses, the Diamond Quarter, Dust Town, the Carta hideout, the Proving, Aeducan thaig, Caridin's
    Cross, Ortan thaig, the Dead Trenches, the Anvil).
    - Built from the game's own markers: tools\marktable.py prints every Plot Assist marker of the
      plots (flag, tag, the areas it stands in, the flags that switch it off, the journal title). A
      marker step is open while its flag holds and none of its "off" flags does, done by them; texts
      follow the journal titles. PITFALL: an "off" flag can come BEFORE the marker's flag (ACCEPTED
      hides Dulin, RETURN marks him again; BRANKA_FOUND hides Branka, CARIDIN_KILLED marks her
      again): such flags were taken out of 15 steps by hand (h_proved, h_carta, b_back1, b_carta,
      b_lorddace*, x_dulin, x_vartag, x_harrow, s_burkel, s_letters, s_orta, s_rogek, s_zburkel,
      a_branka), and a_help closes on the traps (17).
    - Main (49 steps): the gate guards, the guard captain, both sides (Dulin / Vartag) and their
      three tasks each (the Proving; Lord Helmi's and Lady Dace's debts, Lord Dace in Aeducan thaig;
      Jarvia's Carta: ask in Dust Town, the open house, the finger-bone key, the hidden door, Jarvia;
      Branka), playing both sides (the _da plots), the Deep Roads area by area (the Deep Roads areas
      join through the Deep Roads map, not exits: each area has a step to its exit on the way:
      Caridin's Cross east exit waypoint wmw_caridins_east, the Ortan exit to the Trenches, the
      Trenches exit to the Anvil), the Anvil (Branka found, the traps, Caridin or Branka), the crown
      back to the Assembly, the end (orzpt_main 7 / 8).
    - Side (33): Burkel and the Shaper, Dagna (Janar; the tower's half is c_dagna in the Circle
      section), Filda and Ruck, the nug, Baizyl and his letters, Gwiddon, Orta and her records, the
      thief and the folio, the Assembly steward, Rogek (the tower's half c_godwin2), Zerlinda (her
      father, Burkel), the Drifters' cache, the key to Bonammar, the topsider's sword, the golem
      records, the Dead Caste grave, A Key to the City, the Crows' witness and dead drops (also the
      Redcliffe and inn dead drops, added to those sections), Tornas the deserter.
    - X lines: the gate to the Hall of Heroes (opens with orzpt_main 1) and the Carta door (the key).
    - assistcheck.py: a marker whose tag stands in no area of the game (orz200pt_dagna 0 names the
      dialogue cir200_greagoir) is NOWHERE and skipped. P aliases must come before the steps that use
      them (the C++ loader resolves them line by line): checked for the whole file.
    - Checks, all passing 2026-11-30 (exit code 0): coverage.py orz (pages 174-189, 192-199, 201-203,
      205-208, 210-213, 241, 243, 247, 251, 264, 274, 281, 289, 295: 94 mentions); assistcheck.py orz
      (all markers covered); stagecheck.py orz (49 stage flags with setters); locsim.py orz (33 stages,
      Harrowmont and Bhelen); reachcheck.py orz (77 targets). The five earlier locations pass again.
    - HYPOTHESIS: Starrick's flag in Notice of Termination (skipped), the open house holds the key
      fight (IGN), who stands where after the king is chosen.
    - Live checks not run (game closed). Built and installed with the game closed; Dragon Age II builds.
    - Player test plan (when the party reaches the mountain pass): Задания "Идите к воротам Орзаммара
      и поговорите со стражей"; in the Commons "В Торговых рядах поговорите с начальником стражи",
      then both sides with their place; on the Deep Roads each area names its exit. Claude reads the
      log afterwards.
  - Location guide v8, goal 6 of ЦЕЛИ.txt (2026-11-30, game closed): the Urn of Sacred Ashes (module
    urn: Haven, its chantry, the ruined temple, the caverns, the mountain top, the Gauntlet) and Denerim
    before the Landsmeet (module den: the Market and its houses, Genitivi's home, Eamon's estate, Howe's
    estate and Fort Drakon, the alienage; the Landsmeet chamber den600 is left to goal 7).
    - Urn (14 steps): the chantry, Genitivi, the medallion from the Revered Father (urn100pt_haven 11
      [+urn110cr_eirik]), Genitivi again (17 -> 12, his scene takes you to the temple: no exit joins
      them), the temple / caverns / mountain top floor by floor to the Gauntlet, the Guardian, the
      trials (the riddles: answer each spirit; the bridge: party members on the plates on both sides of
      the chasm until the four parts appear, IGN 151: HYPOTHESIS until played), the altar before the
      fire (take off all gear), the Urn (urn200pt_temple 8 PC_HAS_ASHES), the way out, Kolgrim (side).
    - Denerim main (25): Genitivi's home (urnpt_main 35 -> 28 / 17 the inn: c_urninn in the cir
      section -> 21 his notes in the back room's chest, without naming who waits there), Haven by the
      world map; the arrival for the Landsmeet (denpt_main 7), the queen's rescue (Erlina, the
      distraction, inside, Howe's key, the queen free, Cauthrien, Eamon), Fort Drakon if captured
      (denpt_captured 45 / 27), the alienage (slave_trade 0 -> 1 / 2 -> 7 -> 12 / 55 -> 14). Denerim's
      districts are joined by the Denerim map: a step for another district has no target and says so.
    - Denerim side (65): every game marker standing in a Denerim area (marktable.py on plt_den*.plo and
      the lite plots: the chanter's board, the Crows and Master Ignacio, the Crimson Oars, the Pearl,
      Ser Landry, Slim Couldry's eight jobs, Irminric and Oswyn, the orphanage, the beggar, the blood
      mages, the Mages' Collective's doors, the Blackstone liaison in the Gnawed Noble, the bartender's
      Crows jobs, Red Jenny), steps m01-m72 (generated, texts by hand). The queen's two markers whose
      "off" flags come first were split by hand (dn_anora1 / dn_howe / dn_howekey / dn_anora2).
    - X lines: the hospice front door (the quarantine trick or the side door), its inside door (barred:
      leave by the side), Howe's front door (Erlina's distraction).
    - HYPOTHESIS: Slim's first job is done by den200pt_thief_pick1 1 (TAKE_FEE); the private collection's
      marker is the one in the first Franderel area; the Gauntlet's bridge hint (IGN).
    - Checks, all passing 2026-11-30 (exit code 0): coverage.py urn (pages 137-152: 36 mentions) and den
      (129-134, 136, 215-227, 248, 261, 273, 282: 79 mentions); assistcheck.py urn / den (all markers
      covered; NOWHERE: player, nrd100mn_qunari, den300wp_from_blood_mage); stagecheck.py (11 / 27
      stage flags with setters); locsim.py (14 / 22 stages, den with the Fort Drakon branch);
      reachcheck.py (15 / 90 targets). The six earlier locations pass again; the whole file has 363
      steps and no alias used before its P line.
    - Live checks not run (game closed). Built and installed with the game closed; Dragon Age II builds.
    - Player test plan: in Denerim with the Urn quest: Задания "Брат Дженитиви живёт в Торговом
      квартале Денерима ..." and End walks to his door; in Haven "Ищите брата Дженитиви в деревне ...";
      in the Gauntlet the trials' line; in Denerim for the Landsmeet the queen's steps one by one.
      Claude reads the log afterwards.
  - Location guide v9, goal 7 of ЦЕЛИ.txt (2026-11-30, game closed): the Landsmeet and the battle for
    Ferelden. The whole campaign after the origins is now covered: 391 steps in 9 locations.
    - The Landsmeet (den section, 3 steps): to the chamber by the Denerim map (denpt_main 9), Eamon in
      the chamber (the hearing, the fight, the duel and the verdict are scenes), then Redcliffe by the
      world map (clipt_main 0).
    - The battle (module cli, 25 steps): Redcliffe village (the survivor, 24), the courtyard, Eamon in
      the castle, Riordan upstairs (1), the night (4 [+cli310wp_player_room]), Morrigan's ritual
      (clipt_morrigan_ritual 3 / 8 / 7 / 11: Alistair, Loghain, Morrigan), the city gates (3, 23
      Riordan, 5 the march [+wmw_cli_gates_from_alienage]), the market's general (clipt_general_market
      0 / 1), the alienage (cli600pt_elves 11 / 2, Shianni), the second party at the gates
      (cli400pt_city_gates 0 officer / 6 messenger), the palace district, Fort Drakon outside, its two
      floors, the roof (the ballistae; the archdemon named only there), victory (26).
    - reachcheck.py: a companion target (gen00fl_*, no area) travels with the party and stands in no
      .are of its own: not checked for placement.
    - Checks, all passing 2026-11-30 (exit code 0): coverage.py cli (pages 232-237: 26 mentions) and den
      (now with 229-230); assistcheck.py cli / den; stagecheck.py (22 / 30 stage flags with setters);
      locsim.py (cli 27 stages, den with the den/landsmeet branch); reachcheck.py (23 / 91 targets).
      All nine locations pass; no alias is used before its P line.
    - Live checks not run (game closed). Built and installed with the game closed; Dragon Age II builds.
    - Player test plan: after the Landsmeet Задания "Отправляйтесь в Редклиф готовить армию"; in
      Redcliffe village "Поговорите с жителем деревни у моста"; in the castle Riordan, the room; at the
      city gates Riordan; in each Denerim district its own line; on the fort's roof the ballistae.
      Claude reads the log afterwards.
  - Code review fixes, 2026-11-30 (/code-review high on the branch, game closed):
    - Routes go round locked and inactive exits: the first route found could go through a locked door
      while an open one existed (from Dust Town to Janar's shop through the Carta door). New
      tools\exitflags.py writes "V;<area>;<exit tag>;locked|inactive" lines (24 now) into a generated
      block at the top of locguide.txt from the .are files (Active, InitialState, KeyRequired);
      scan_locguide.cpp ExitToward tries a route with only usable exits, then with locked ones, then
      any; an exit of the party's own area is judged by its entry now (missing = not active, HasAct 3
      = locked). reachcheck.py route() does the same from the V lines. Rerun exitflags.py after
      adding a location. X lines still needed: Owen's door, Ostagar's Wilds gate, the Hall of Heroes
      gate, the Carta door (the only way into the hideout), the hospice doors (both locked in the
      .are: which opens is HYPOTHESIS), Howe's front door.
    - One alias for two plots: "ritual" was the Brecilian elven ritual and Morrigan's ritual; the
      game's loader resolves aliases line by line but the Python tools and the dev "locsim" keep one
      map, so they judged the Brecilian steps on the wrong plot. Morrigan's is "mritual" now;
      locsim.load_guide and assistcheck.py stop on an alias redefined with another plot, the game's
      loader logs it among the bad tokens.
    - The journal's markers: a destination is hidden as "later" only while a step for it is not open
      yet; one whose step is already done is listed again (a gap in the guide).
    - All nine locations pass every check again; built and installed with the game closed.
    - Player test 2026-11-30 00:21-00:25: Murdock's talk done, "Шаг выполнен. Дальше: Поговорите с
      кузнецом Оуэном ..." heard, but with "Сейчас дорогу туда не найти": the way into the smithy is
      the door placeable arl100ip_door_owen (index L line), a locked door is kind "object", and
      ExitToward took only "exit" entries. Fixed (exit or object with the exit's tag) and the door
      made the Owen step's first target (Enter on it = the talk through the door). Hot reloaded
      00:31: in the chantry Задания "... выход, Деревня, там Кузница, 33 м", then Мать Ханна (game
      marker, amulet). Walked and talked 00:36-01:16 (Test log): End took the party out of the
      chantry and to the smithy door, Enter started Owen's talk through it, then Murdock, Dwyn's
      locked door (talk through it, then inside), Perth with the amulets, all with "Шаг выполнен".
    - Found in that log: Owen's "Потерянная в замке" (find_valena:0) showed as a raw "Метка задания"
      leading round: in the village "выход, Кузница, там Валена", in the smithy "выход, Деревня" (the
      journal destination lists the smithy too, where Valena stands later; valena1 opens only in the
      castle). Fixed 2026-11-30: step valena0 (text only, outside the castle) and scan_locguide.cpp
      skips a journal destination that a closed step targets (log "dest:<tag>=later"). All arl
      checks pass; built and installed with the game closed. NOT seen in game yet: in the village
      Задания say "Оуэн просил найти его дочь Валену в замке..." with no door and no distance.
  - File formats proven on the files 2026-11-24: .plo (GFF V4 PLTS) PLOT 3 name,
    13007 GUID, 13008 journal title, 13017 / 13025 parent name / GUID, flags 13000
    (13001 number, 13002 name, 13004 journal text, 13005 255 = defined flag);
    .dlg (GFF V4 CONV) lines NTRY / RPLY: 12208 condition and 12209 action
    {12300 plot GUID, 12301 flag}, 12202 speaker; generic fields (type 0xFFFF:
    u16 type, u16 flags, u32 offset) resolved in gff4.py. .ncs: a plot call
    pushes CONSTI value (04 03), CONSTI flag, CONSTS GUID (04 05 00 20 + 32
    chars), then JSR (1E 00 rel32) to the script's own wrapper; "SetPlot [" or
    "GetPlot [" in that wrapper tells set from get (ncsplot.py). Exits: variable
    PLC_AT_DEST_AREA_TAG in the .utp template (cir210ip_to_level_3 ->
    cir220ar_tower_level_3). Creature dialogue: .utc DialogResRef; placeable:
    Conversation; scripts: EventScript.
- Navigation v1 (player 2026-11-24 late: the goal is the whole game by scanner and
  autowalk, never manual walking; chose route A "the game's own path grid" over the
  room graph from files and over a barrier-only patch). Built for both games,
  deployed to Origins ~22:10, tested 2026-11-24 22:12-22:37 (Test log): the hero
  walked round the east barrier side to the shambling door and Godwin's closet, then
  was shut in (broken doors counted as shut). Fix v1.1 2026-11-25: DoorBroken (below),
  built for both games, deployed to Origins 2026-11-25 01:04, NOT tested (Dragon Age II has no grid: ReadNavGrid stub, the
  old walking stays). Offline test on the live level 2 grid (scratch navtest.cpp with
  core\src\nav.cpp): from (-17, 8) Owain 27 m, the east blood mages 68 m by the
  east way, stairs up / west ring / Irving's room unreachable, border blockers the
  locked door 22348 and barriers 22351 / 22328; a full search 0.8 ms.
  - core\src\nav.h / nav.cpp (shared): Dijkstra over the grid with the game's step
    rule (PathMap_CanStep), no corner cutting; doors, gates and barriers that cannot
    be opened (DoorHalfWidth > 0 or door words, not open, not usable-with-Open, not a
    usable exit, not DoorBroken) closed as discs; legs straightened by line of sight,
    at most 20 m. "nav doors: id:appearance:act0/act1:usable:verdict ..." is logged
    whenever the doors weighed or their verdicts change.
  - games\dao\src\navgrid.cpp ReadNavGrid; objects.cpp RawObject.appearance and
    DoorHalfWidth (55 door rows of placeable_types.gda with half widths);
    DoorBroken: an appearance on StateCnt_Door with no action (state Dead / Dead_2).
  - Walking (scanner.cpp StartWalk / WatchWalk): the route is walked leg by leg
    (next leg at 1.5 m); "Сейчас не дойти: X. Путь перекрывает: <blocker>, N м,
    <direction>." when there is no way; ", в обход, путь N м" when the way is much
    longer than the line; a stop with nothing to open: two repeats, then a 0.7 m disc
    1 m ahead is learned as blocked for the area and the way searched again (at most
    3 a walk). Locked doors no longer end a searched walk (they are walls already).
  - Scanner: ", не дойти" in an entry's line when the grid says so.
  - Ctrl+End "Куда дальше": quest targets and quest people / objects, then the
    guide's exit, then other exits, then the nearest unexplored part (4 m bins, 10 m
    around every place the hero stood), skipping what was walked to in this area;
    nothing left: "Здесь всё изведано. Путь перекрывает: ..." plus the nearest
    reachable enemy ("Возможно, проход откроется после боя").
  - Coverage check 2026-11-25 (log since 2026-11-24 22:00): 44 walks, every one on
    a searched route ("route N legs"), in Circle Tower levels 2, 3, 4 and the Fade
    (Вейсхаупт, 65 m to Duncan). Outdoor areas, towns and camp not walked since
    v1: the grid is the engine's own for every area (HYPOTHESIS until a walk there
    shows "nav: route"). A walk with no grid falls back silently (NoGrid is not
    logged).
  - Log lines: "nav: route N legs, M m, ... (x,y)...", "nav: unreachable ...",
    "walk leg i of n", "nav: learned block at", "nav border blockers:", "where next:".
## Location guide coverage skips

Words of the IGN walkthrough that name something in a location the guide leaves out on purpose.
games\dao\tools\coverage.py reads the lines "- skip <module> <word>: <reason>" below; every other
mention must be a target of a step in data\locguide.txt.

Redcliffe (arl):
- skip arl party: arl200ip_party_inventory is the game's hidden storage for the party's gear in the castle, not a place to go
- skip arl corpse: bodies of the dead (villagers, castle guards) and corpse-type enemies; they are loot in Добыча or foes in Враги
- skip arl child: villagers' children and the old in the chantry are ambient people with no quest
- skip arl old: ambient old villagers in the chantry, no quest
- skip arl guard: castle guards and Isolde's guard come with the story scenes; no step leads to them
- skip arl circle: the Circle mages in the main hall come with the circle2 / fade0 steps (Irving is the target)
- skip arl mabari: dogs in the castle are enemies or ambient
- skip arl enraged: enraged corpses are enemies of the night battle and the castle (Враги)
- skip arl lesser: lesser rage demons are enemies in the castle (Враги)
- skip arl archer: skeleton archers are enemies in the castle (Враги)
- skip arl shambling: shambling corpses are enemies (Враги)
- skip arl devouring: devouring corpses are enemies (Враги)
- skip arl skeleton: a codex entry (arl210ip_codex_skeleton), found by the scanner like any codex
- skip arl blight: a codex entry in the castle, found by the scanner
- skip arl pile: piles of bones or junk, loot (Добыча)
- skip arl filth: a pile of filth, loot (Добыча)
- skip arl barrels: arl170ip_barrels are the general store's stacked barrels; the oil to examine is arl170ip_oil_barrel (step oil1)
- skip arl amulet: the holy amulets are the amulet1 / amulet2 steps (Mother Hannah, Ser Perth); arl220ip_desk_amulet is a castle desk with loot
- skip arl trap: Owen's trap door (arl120ip_trap_door) holds his stash; the walkthrough calls it useless, Owen opens it himself in a scene
- skip arl board: the walkthrough's "floor board" is the same trap door in Owen's smithy
- skip arl passage: the secret passage is the castle1 / castle2 steps (the windmill door, the dungeon door); arl210ip_sealed_passage is a sealed one in the dungeon
- skip arl blackstone: the Blackstone Irregulars' errand in Redcliffe is the dernal step; their boxes are in other towns

Ostagar, Korcari Wilds, Tower of Ishal (pre):
- skip pre darkspawn: darkspawn are enemies (Враги); the tower and the Wilds are fights the steps do not lead through one by one
- skip pre hurlock: enemies (Враги)
- skip pre genlock: enemies (Враги)
- skip pre rogue: genlock rogues are enemies (Враги)
- skip pre ogre: the ogre on the tower top is a fight the o_beacon step leads into without naming it
- skip pre emissary: enemies (Враги)
- skip pre alpha: alpha hurlocks / genlocks are enemies (Враги)
- skip pre gazarath: the enemy the ashes call up; the o_ash step leads to the pile of rocks without naming it
- skip pre ballista: tower ballistae and their soldiers, scenery or fights
- skip pre side: g1_far_side / h1_far_side are scene markers, not things to go to
- skip pre point: pre100ip_impact_point* are the battle's scenery
- skip pre army: the darkspawn army and the dead army are battle scenery
- skip pre king: King Cailan meets you in scenes (arrival, the meeting); the o_meeting step leads to the meeting place
- skip pre cailan: see king
- skip pre loghain: Loghain appears in the camp's scenes and the meeting; no step needs him
- skip pre sign: signposts of the kennel, the mages and the quartermaster; the scanner lists them
- skip pre door: the tower's ambush doors and closed Tevinter doors; the tower levels are walked by their stairs (route of o_beacon)
- skip pre warrior: the Ash Warrior leader and the dead warrior: conversations with no quest
- skip pre kennel: the tower's kennel (pre430ip_kennel_*) and its lever let war dogs into a fight; the camp's kennel is the mabari steps (the kennel master)
- skip pre lever: the tower's kennel lever, see kennel
- skip pre quartermaster: a merchant, listed by the scanner
- skip pre wynne: a conversation at Ostagar with no quest
- skip pre statue: the bridge statue, scenery
- skip pre priestess: a blessing conversation with no quest
- skip pre jory: a fellow recruit who comes with the story (the Joining is a scene)
- skip pre templar: templars guarding the mages, ambient
- skip pre trap: grease trap barrels in fights
- skip pre barrel: grease trap barrels and plain barrels, loot or fights
- skip pre note: a loose note, read by the scanner like any object

Circle Tower (cir), goal 3. The Fade areas (cir3*) are the Fade guide's (G line of locguide.txt):
coverage.py and assistcheck.py leave their tags out.
- skip cir templar: templars at the docks and in the tower are ambient, scene people or enemies (possessed / charmed templars: Враги); the knight-commander is c_greagoir
- skip cir demon: demons are enemies (Враги) or come with scenes (the room on floor 4 is c_door4, without naming what waits there)
- skip cir lake: urn200cr_cultist_lake_boss and the cultists are a later Urn-quest ambush at the docks, a fight that comes by itself
- skip cir abomination: abominations are enemies (Враги)
- skip cir calenhad: a codex book (cir230ip_bc_bks_calenhad), found by the scanner like any codex
- skip cir blood: the blood mages of floor 2 attack by themselves and their survivor talks to you in a scene; the Harrowing ones are the c_fight scene
- skip cir desire: the desire demon and her templar on floor 4 meet you in a scene behind a door; enemies or a talk that starts by itself
- skip cir statue: "Маг Горвиш" (cir100ip_lt_statue) is one of the summoning objects named in the c_summ texts (the target is the font); the Reaching statues are c_statue1-4 (tags statue1-4)
- skip cir corpse: bodies to loot (Добыча) or corpse enemies (Враги)
- skip cir uldred: the boss of the Harrowing chamber (c_fight), never named before the scene
- skip cir deserter: the deserter's two thugs come with him (c_deserter leads to Sammael himself)
- skip cir kester: the boatman is an optional talk; the crossing is c_carroll (Kester can also take you, TO_TOWER from his dialogue: c_carroll is done by the same flag)
- skip cir chest: chests are loot (Добыча); Irving's chest is a locked chest in his room
- skip cir book: book piles are loot or codex entries found by the scanner; the torn summoning book is c_summ0
- skip cir arcane: the arcane horror is an enemy (Враги)
- skip cir horror: see arcane
- skip cir owain: the Tranquil on floor 2 speaks by himself as you enter (trigger cir210tr_owain_speaks); no quest step
- skip cir tranquil: the Tranquil on floor 3 is a lesser shade enemy in disguise (cir220cr_tranquil_mon), Враги
- skip cir lesser: lesser rage demons are enemies (Враги)
- skip cir possessed: possessed templars are enemies (Враги)
- skip cir spirit: cir220cr_abom_spirit is an abomination (Враги)
- skip cir petra: Petra and the apprentices on floor 1 are optional talks with no quest
- skip cir cullen: the trapped templar on floor 4 talks by himself when you come near (trigger cir230tr_cullen_conv); c_harrow walks past him, and naming him before would spoil the meeting
- skip cir bestiary: a summoning object named in the c_summ3 / c_summ4 texts (the target is the font)
- skip cir table: a summoning object named in the c_summ texts; genip_table_small is furniture
- skip cir innkeeper: a merchant, listed by the scanner
- skip cir shambling: shambling corpses are enemies (Враги); cir200ip_shambling_door is a scene door
- skip cir rage: rage abominations are enemies (Враги)
- skip cir foreshadow: what the fourth summoning calls up (c_summ4 does not name it)

Brecilian Forest (ntb), goal 4:
- skip ntb forest: the exits between the camp, the forest halves and the ruins; the guide's routes go through them
- skip ntb northeast: an exit between the forest halves, see forest
- skip ntb southeast: an exit between the forest halves, see forest
- skip ntb dragon: the dragon in the upper ruins is a fight (Враги), never named before
- skip ntb door: ruin doors open by themselves or by the steps' routes; the secret doors and trap doors are scenery the scanner lists
- skip ntb skeletons: ntb330ip_door_skeletons is a door the skeletons come out of, a fight
- skip ntb elven: the elven hunters at the wounded hunter's place come with s_deygan2's scene
- skip ntb treasure: the dragon's hoard (gen_ip_treasure_pile) is loot (Добыча)
- skip ntb chest: chests are loot (Добыча); Lanaya's chest is the keeper's own, opening it angers her
- skip ntb elf: the camp's children and adults are ambient
- skip ntb skeleton: skeletons are enemies (Враги)
- skip ntb spider: enemies (Враги)
- skip ntb sylvan: wild sylvans are enemies (Враги); the Grand Oak is n_way / n_acorn2 / n_killoak
- skip ntb trap: fire traps in the ruins; the scanner and the rogue's skills handle them
- skip ntb swiftrunner: the werewolf leader meets you by himself on the forest paths and in the lair (scenes)
- skip ntb fanged: enemies (Враги)
- skip ntb arcane: the arcane horror is an enemy (Враги)
- skip ntb horror: see arcane
- skip ntb sarel: ntb100cr_elf_*_sarel are the listeners at his fire; the storyteller himself is s_sarel
- skip ntb great: great bears are enemies (Враги)
- skip ntb lady: the Lady of the Forest meets you in a scene after the lair's guards (n_lair); she is named only after that (n_bring)
- skip ntb giant: giant spiders are enemies (Враги)
- skip ntb shambling: enemies (Враги)
- skip ntb blight: blight wolves are enemies (Враги)
- skip ntb rabid: rabid werewolves are enemies (Враги)
- skip ntb hurlock: enemies (Враги)
- skip ntb poisonous: poisonous spiders are enemies (Враги)
- skip ntb archers: ntb330ip_door_archers is a door the archers come out of, a fight
- skip ntb shade: the shades of the forest campsite and the ruins are fights that start by themselves
- skip ntb archer: enemies (Враги)
- skip ntb devouring: enemies (Враги)
- skip ntb revenant: the revenants come out of the gravestones (s_rev1-3) and the ruins; fights, never named before
- skip ntb barrel: loot (Добыча)
- skip ntb andraste: Andraste's Grace is a gift flower the scanner lists as loot
- skip ntb black: black bears are enemies (Враги)

Orzammar and the Deep Roads (orz), goal 5:
- skip orz dragon: the dragon in the palace is a codex statue or a fight (orz320cr_lt_dragon), never named before
- skip orz dwarven: furniture and loot (couches, crates, the feast)
- skip orz head: the spirits at the Anvil (orz540cr_spirit_app_head_*) come with its scenes
- skip orz genlock: enemies (Враги)
- skip orz darkspawn: enemies (Враги) or bodies to loot
- skip orz golem: golems are enemies or Caridin's scene at the Anvil; the golem records are s_golem
- skip orz dwarf: bodies to loot; the cage at Caridin's Cross is scenery
- skip orz thug: Jarvia's guards, enemies (Враги)
- skip orz trap: traps; the scanner and the rogue's skills handle them
- skip orz stone: stone chairs and dead golems, scenery or loot
- skip orz stalker: deepstalkers are enemies (Враги)
- skip orz mage: the apprentice Starrick of Notice of Termination: which of its flags 4-6 is his is not proven, the journal names where he is; the mage escort and the mystic site are scenery or the Mages' Collective board
- skip orz alpha: enemies (Враги)
- skip orz stash: Jammer's stash in the Carta hideout has no plot of its own: the scanner lists it (litip_jammer_stash)
- skip orz jammer: see stash
- skip orz scholar: an ambient scholar in the Hall of Heroes
- skip orz book: codex books, found by the scanner
- skip orz broken: broken chests and crates, loot
- skip orz paragon: the Paragon statues are codex entries, found by the scanner
- skip orz broodmother: the boss at the end of the Dead Trenches, never named before
- skip orz garin: a merchant, listed by the scanner
- skip orz assassin: Carta assassins, enemies (Враги)
- skip orz spiders: enemies (Враги)
- skip orz spirit: the spirits at the Anvil come with its scenes
- skip orz corrupted: corrupted spiders are enemies (Враги)
- skip orz metal: the Anvil's trap plates, scenery of a_traps
- skip orz myaja: Baizyl's rival: her room is where s_letters leads
- skip orz piotin: a fighter of the Proving, met in its rounds
- skip orz qunari: enemies in the Carta hideout
- skip orz barrel: loot or fights
- skip orz oghren: Branka's husband joins by talking to you in Tapster's tavern and on the way to the Deep Roads; a companion talk, no step
- skip orz warden: the Grey Warden hunters on the mountain pass attack by themselves
- skip orz faryn: a merchant on the mountain pass, listed by the scanner
- skip orz note: codex notes, found by the scanner
- skip orz blight: a codex entry, found by the scanner
- skip orz spider: enemies (Враги)
- skip orz kardol: the Legion of the Dead commander meets you by himself in the Dead Trenches
- skip orz hall: the Hall of Heroes exits, on the guide's routes
- skip orz heroes: see hall
- skip orz nerav: an optional talk in the Commons (she also points to Dulin: z_dulin)
- skip orz corra: the barmaid of Tapster's, an optional talk
- skip orz helmi: orz300cr_adal_helmi is ambient; Lord Helmi himself is b_helmi
- skip orz nevin: an optional talk in Tapster's
- skip orz legnar: a merchant, listed by the scanner
- skip orz memories: a codex entry in the Shaperate, found by the scanner
- skip orz bronto: enemies or tame beasts in the hideout
- skip orz runner: enemies (Враги)
- skip orz queen: the spider queen of Ortan thaig, a fight never named before
- skip orz deserter: the deserter's two thugs come with him (s_tornas leads to Tornas himself)
- skip orz ahren: an optional talk on the mountain pass
- skip orz statue: Paragon statues, codex entries
- skip orz goon: thieves in the palace, enemies
- skip orz giant: enemies (Враги)

Haven and the Urn (urn), goal 6:
- skip urn cultist: the cultists of Haven are enemies (Враги) once the village turns
- skip urn ash: ash wraiths are enemies of the temple (Враги)
- skip urn dragon: the dragon on the mountain top is an optional fight, never named before
- skip urn drake: enemies (Враги)
- skip urn mage: cultist mages are enemies; the Banastor scroll is loot
- skip urn chest: loot (Добыча)
- skip urn reaver: enemies (Враги)
- skip urn archer: enemies; urn200ip_archer_gate is a gate the archers stand behind
- skip urn trap: trapped containers in the temple; the scanner and the rogue's skills handle them
- skip urn dragonling: enemies (Враги)
- skip urn wraith: enemies (Враги)
- skip urn morrigan: the companions' doubles in the Gauntlet are a fight that comes by itself
- skip urn leliana: see morrigan
- skip urn alistair: see morrigan
- skip urn bronto: a bronto behind a door in the temple, a fight
- skip urn andraste: a codex entry, found by the scanner
- skip urn hessarian: the riddle spirits of the Gauntlet: u_trials says to answer each of them
- skip urn havard: see hessarian
- skip urn maferath: see hessarian
- skip urn vasilia: see hessarian
- skip urn shartan: see hessarian

Denerim before the Landsmeet (den), goal 6:
- skip den royal: the royal guards of the Landsmeet chamber, scenery or the fight after the hearing
- skip den back: den100ip_back_room is a door in the Pearl; the walkthrough's "back" is mostly about back rooms of houses the steps lead into
- skip den side: side doors and guards: the hospice's side door and its guard are ways in that dn_alien2 leaves to the player
- skip den map: map objects and the exit to the Denerim map
- skip den dragon: the dragon egg and codex books are loot or codex entries; the Landsmeet's soldiers are goal 7
- skip den alistair: the companions' storage chests at the estate are the game's party storage
- skip den chantry: codex entries
- skip den loghain: Loghain belongs to the Landsmeet (goal 7)
- skip den house: house doors on the guide's routes (Goldanna's, the alienage homes) and enemies in the orphanage
- skip den elf: ambient elves of the market and the alienage
- skip den sergeant: a Fort Drakon guard, met in the escape (dn_fort)
- skip den city: a codex entry
- skip den genitivi: Genitivi is in Haven (urn section); his Denerim home is dn_genitivi
- skip den zevran: the companions' storage chests
- skip den valendrian: the alienage elder is among the captives in the Tevinter compound; dn_alien3 leads there
- skip den store: Alarith's store, a merchant listed by the scanner (Alarith also tells about the alienage: dn_alien1 leads to Shianni)
- skip den trap: traps; the scanner and the rogue's skills handle them
- skip den key: a guard captain carrying a key in the Franderel estate, part of m27's robbery
- skip den crimson: the Crimson Oars' men come with their leader (m08)
- skip den ash: Ash Warriors of the final battle (goal 7)
- skip den justine: Awakening and Return to Ostagar characters placed in Denerim for later content
- skip den ferelden: a codex entry
- skip den gate: city gates, scenery or goal 7
- skip den wade: Wade's Emporium (Drake scale armour) is a merchant listed by the scanner
- skip den herren: see wade
- skip den redcliffe: Redcliffe soldiers of the final battle (goal 7)
- skip den blight: a codex entry
- skip den crow: the Crows ambush the party on the roads, a fight that comes by itself
- skip den jailor: Fort Drakon and Howe's jailers, met in dn_fort / the estate
- skip den jenny: the Friends of Red Jenny door; their box goes to the marked place (m72)
- skip den book: loot
- skip den wardens: the storage room in the market, a door the scanner lists (m26 leads into it for its quest)
- skip den notice: the alienage notice board, read by the scanner
- skip den sanga: the Pearl's madam, an optional talk
- skip den isabela: a duellist in the Pearl, an optional talk and fight
- skip den cauthrien: Cauthrien stops you after the rescue in a scene (m41 leads back to Eamon after it)
- skip den alarith: see store
- skip den tevinter: Tevinter guards and doors of the alienage, scenes or fights
- skip den broken: loot and scenery
- skip den perpetua: an ambient character of the market
- skip den scroll: loot
- skip den poster: a wanted poster for the Crows' target, part of m02-m03
- skip den barrel: loot or fights
- skip den blackstone: the Denerim liaison is dn_blackstone; the boxes are loot
- skip den cesar: an ambient character of the market
- skip den master: Fort Drakon's kennel master, met in the escape
- skip den liselle: see justine
- skip den torturer: enemies in Howe's dungeon

The battle for Ferelden (cli), goal 7:
- skip cli archdemon: the final enemy on the roof: k_roof names it only once the party stands there (the journal names it before)
- skip cli darkspawn: enemies (Враги) and their bodies
- skip cli dragon: dragon thralls are enemies (Враги)
- skip cli ogre: enemies (Враги)
- skip cli grunt: enemies (Враги)
- skip cli ferelden: allied soldiers at the gates, ambient
- skip cli market: the market's darkspawn leader is the general of k_market; wmt_cli_to_market is an exit on the routes
- skip cli genlock: enemies (Враги)
- skip cli gate: the Redcliffe gate is on k_village's route; the city gate defenders are ambient
- skip cli hurlock: enemies (Враги)
- skip cli alpha: enemies (Враги)
- skip cli arl: Eamon on the roof comes with the final scene
- skip cli emissary: enemies (Враги)
- skip cli thrall: see dragon
- skip cli conjurer: an enemy in Fort Drakon
- skip cli door: plot-locked and blocked doors of the castle and the fort; the steps' routes avoid them
- skip cli corpse: bodies, scenery or loot

Lothering (lot):
- skip lot bandit: the road bandits stop the party by themselves at the entrance (a scene); the three gangs to the north are the l_bandits2 markers
- skip lot human: bandit humans, see bandit
- skip lot templar: Ser Bryant's templars, ambient
- skip lot bryant: Ser Bryant is an optional conversation; his only quest effect (templars sent to the road bandits) is told in it
- skip lot refugee: refugees, ambient
- skip lot farmer: farmers, ambient (Barlin is the poison quest)
- skip lot giant: the giant spider is an enemy (Враги)
- skip lot spider: see giant
- skip lot chest: plain chests, loot (Добыча)
- skip lot small: small crates and sacks, loot (Добыча)
- skip lot door: a small door and the windmill door of Lothering lead nowhere the quests need
- skip lot bodahn: Bodahn the merchant (his camp), listed by the scanner

## Resources

Community, tools, dumps and documentation found for this game, one link each with
what it gives.

- GameBanshee Fade walkthrough (read 2026-11-25 in the built-in browser; the Dragon
  Age fandom wiki answered with a bot check, not bypassed):
  https://www.gamebanshee.com/dragonageorigins/walkthrough/thefade-overview.php and
  thefade-therawfade.php, -thedarkspawninvasion.php, -theburningtower.php,
  -themageasunder.php, -thetemplarsnightmare.php: which island gives which form
  (Raw Fade mouse, Burning Tower burning man, Darkspawn Invasion spirit, Mage Asunder
  golem), each island's boss, essences, flames needing the burning man, massive
  doors needing the golem; three companion nightmares open after the two demons next
  to each; then the Inner Sanctum (Sloth demon).

Accessibility search, 2026-11-16 (nothing found anywhere):

- Molitvan/blind-accessible-games-list README (GitHub API): no Dragon Age entry.
- GitHub repository search "dragon age" plus accessibility, blind, screen reader,
  nvda, access: no accessibility repository. The gh CLI is not logged in on this
  PC; the public REST API was used instead.
- Nexus Mods GraphQL, domain dragonage, names with access, blind, screen reader,
  speech, narrator, tts, voice: only cosmetic and voice-acting mods. "Color Blind
  Portrait" (890) is a portrait, not accessibility.
- Web search in English and Russian: none. A June 2024 r/dragonage thread asking
  for accessibility mods for the DA games found none. A text-scaling mod
  (Nexus 73) helps low vision only.
- forum.audiogames.net (web search): no Dragon Age thread indexed.
- Not done yet: Spanish and Chinese searches, Accessible Gaming Wiki.

Modding tools and community, checked 2026-11-16:

- JPEXS FFDec 26.5.0 (GPL-3),
  https://github.com/jindrapetrik/jpexs-decompiler/releases/tag/version26.5.0 ,
  unpacked in vendor\ffdec-26.5.0 (zip SHA-256
  8d00c2713a724bb3f7e6c9a64994836ce3a953b5ac264f405d98f92e7c266d33). Decompiles
  the .gfx menus to readable AS2 (java -jar ffdec-cli.jar -export script OUT
  FILE) and compiles our agent (-replace). Needs Java; Temurin 21 is installed.

- Dragon Age Toolset, official BioWare editor, wiki http://www.datoolset.net/wiki/Main_Page
  : campaigns, scripts, GDA tables, GUI. Gives the game's script source and the
  data formats.
- Override folder %USERPROFILE%\Documents\BioWare\Dragon Age\packages\core\override
  (exists): the official way to replace game resources without touching F:.
- Background Autosave Mod, https://github.com/IlIHydraIlI/Dragon-Age-Origins-Autosave
  (found through PCGamingWiki): a dinput8.dll proxy dropped in bin_ship. Shows a
  dinput8 proxy loads in this game. Licence not checked yet.
- llamathings/EclipseBinkProxy, https://github.com/llamathings/EclipseBinkProxy
  (last push 2024-11-14): a binkw32 proxy that logs the files DAOrigins.exe
  opens. A second proxy slot and a file-tracing tool. Licence not checked yet.
- Nexus 6981 Lyrium Memory Fix and 6978 Lyrium Memory Handler (2026-08): patch
  daorigins.exe against memory fragmentation.
- Nexus 6435 DXVK performance fix (2024-12): replaces d3d9.dll, so it would take
  the d3d9 proxy slot.
- PCGamingWiki page Dragon_Age:_Origins (MediaWiki API): engine Eclipse
  (BioWare), GOG DRM-free, GOG LAA enabled since 2024-11-13, Logitech GamePanel
  support (shows the selected character's name, health and mana).
- Gameplay mods asked about by the player (Nexus GraphQL descriptions,
  2026-11-17; none installed): Forced Deathblows (220, creatureranks .gda in
  override; All / Lieutenants / Lieutenants Plus / Minimal), Deathblow
  Multipliers (1613, also overrides combat_h.nss), Deathblow (2110, 44 new
  finishing moves plus weapon balance changes), TSM Random Encounters are
  Less Random (4052), Guaranteed Random Encounters (4406), Lemmings Smarter
  Enemies (4065). No mod found that adds more enemies to ordinary fights.
  Nexus pages and downloads are behind a bot check (403 to automated
  fetches and the built-in browser); the GraphQL API still answers.
  All are .gda/.nss in the override folder, so they do not touch our .gfx.
- Player's mod downloads in F:\dragon age\origins (checked 2026-11-25, none
  installed yet): every archive, nested .dazip and ERF listed with 7-Zip and the
  ERF reader of tools\listall.py (scratchpad script modscan.py). Proven: no mod
  ships a .gfx/.swf, .dll, .asi, .exe or .ini, so our Flash agent, dinput8 slot
  and KeyBindings.ini are untouched. Only overlap with our own override files:
  Dain's Fixes "2. Tweaks\Random encounter frequency" (rand_forest/highway/plains
  .gda) against our random_encounters_always folder: never install that module.
  Readme facts: QUDAO Fixpack 3.5 has no language support (its readme: player
  responses turn English in most of the game on other locales) and calls Auto
  Loot (Nexus 28) incompatible (breaks Morrigan's quest); Dain's Fixes 5.0.4 has
  its own autoloot (kills, containers), "Display received items" and "Helpful
  party members" unlock/disarm modules as loose override files. Ser Gilmore NPC
  3.1.1 is recruited in Lothering and needs a save from before that. Skip the
  Fade replaces cir000ip_fade_pedistal.ncs, so it must be in place before the
  Fade. Its own strings.tlk (description, no prompt text): the pedestal sends
  the PC into each companion's nightmare in turn, then to the Sloth demon, and
  grants the attribute points, codex entries and XP of the Fade. ncsplot.py on
  the script: it reads the flags of plt_cir300pt_fade_<companion> for Wynne,
  Alistair, dog, Leliana, Loghain, Morrigan, Oghren, Shale, Sten, Zevran (GUIDs
  matched in an earlier session's extracted .plo files) and sets 24 other plot
  flags (not matched, likely the codex). So the island maze, the forms and Niall
  are skipped, the companion nightmares are not. Connor's Fade in Redcliffe is
  another plot (arl300pt_fade) and is untouched. Ancient Elven Ruins carries its own creature_core.ncs and
  placeable_core.ncs (clash with Dain's core and autoloot). Improved Atmosphere
  shares 159 files with QUDAO. Gift guides (Madd 385, Awakening 882) are .uti with
  inline English descriptions. Most dazips carry only _en-us talk tables, so
  their own strings are English on Locale=ru-ru (HYPOTHESIS from the QUDAO
  report; not seen in our game yet). The Rescue at Ishal plays in Ostagar (the
  player is past it).
- DAUpdater.exe (bin_ship) is a .NET program (imports only mscoree.dll). Proven
  2026-11-25 by the player: NVDA reads it (tabs "Журнал" and "Установить", a
  button to choose a .dazip, the standard Windows open dialog, "Installed"), and
  the player installed a mod with it alone. It always installs a mod enabled and has no
  uninstall; switching mods on and off is the game's DLC menu
  (prccontentmanager.gfx), not yet tried with our reader. On this PC .dazip is
  not associated with DAUpdater (assoc .dazip: none).
- No script extender or hook framework exists: Nexus names with extender, hook,
  dll, loader give 0 results; web search finds none.

## Decisions

Each decision with its reason, so it is not reopened by accident.

- 2026-11-19: publishing on GitHub, the installer and the merge with the other
  Dragon Age game into one project: see the root NOTEBOOK.md (Decisions).

- Object offsets differ between Origins and Dragon Age II and are proven again in
  each exe. (The earlier decision to run the two games as parallel projects is
  superseded by the merge of 2026-11-19, root NOTEBOOK.md.)

- 2026-11-16: project folder %USERPROFILE%\Documents\DragonAgeOriginsAccess,
  chosen by the player. Player profile (non-coder, Russian, NVDA) taken from
  the player's other access projects.
- 2026-11-16: the player chose to start recon right away.
- 2026-11-16 recon verdict: Hard. Native 32-bit engine with no community
  framework, so every hook is ours to find. In our favour: official mod support,
  Scaleform UI, 1539 RTTI class names, named GFx exports, no DRM or anti-cheat.
- 2026-11-16 injection route: a proxy DLL named dinput8.dll in bin_ship
  (Ultimate ASI Loader 32-bit, or our own proxy). Reason: DAOrigins.exe imports
  DINPUT8.dll by name, and the autosave mod already loads that way. Fallbacks:
  binkw32.dll or d3d9.dll proxy.
- 2026-11-16: after hearing the verdict, the player chose to go on with the
  inject stage right away.
- 2026-11-16 hook: vtable slot replacement of GFxMovieRoot::Advance (no
  inline-hook library); our code runs on the game thread right after each
  movie's Advance, wrapped in SEH (a crash disables the reader, not the game).
- 2026-11-16 menus, first way: drive the Flash FocusManager left from the console
  version (FocusManager.Navigate*, <focused>.SimulateButtonPush). Proven on the
  main menu, now only the fallback (FocusManager mode in src/menu.cpp).
- 2026-11-17 menus, Flash agent: most screens register nothing in the
  FocusManager. AddItem/AddContainer calls exist only in characterrecord,
  chargen, conversation, deathscreen, inventory, itemexamine, itemupgrade,
  journal, mainmenu, quickbar, saveload, slideshow, startmenu2, store. GFx 2.x
  gives C++ no object walking, so the mod loads its own AS2 helper into every
  movie: _root.createEmptyMovieClip("__daoaccess", 16001), then
  __daoaccess.loadMovie(url), trying in turn "daoaccess.gfx", the mod folder
  path, file:/// of it, the override path, "daoaccess". The helper defines
  _global.DAOAccess.Scan/Press/Adjust and walks the clip tree with for..in.
  Source src/agent/daoaccess.as, compiled by FFDec through tools/build_agent.py
  into build/daoaccess.gfx. The mod keeps its own cursor over the scanned list,
  sorted by screen row then x. Keys: Up/Down, Home/End, Enter, Left/Right on
  sliders, F11 = dump. Active screen = PopupLayer when it shows widgets, else
  the newest movie with widgets. The player approved the FFDec download and the
  override file.
- 2026-11-17: the player chose to move to navigation (scanner, autowalk)
  before polishing more menus: readable menus matter little if the world cannot
  be walked. Menus go on gradually later.
- 2026-11-17 scanner keys: the player asked for the usual access-mod layout
  (camera zoom is useless blind). PageDown/PageUp next/previous, Home repeat,
  End walk, Ctrl+PageDown/PageUp category. The game had PageUp/PageDown as
  secondary zoom keys (ZoomOut_1/ZoomIn_1); with the player's approval they
  were set to (UNASSIGNED) in KeyBindings.ini (backup
  KeyBindings.ini.before-daoaccess next to it). Mouse wheel zoom unchanged.
- 2026-11-17 quickbar list key: Backspace (unbound in KeyBindings.ini; the
  scanner keys only work in the world, so text editing is not affected).
- 2026-11-17 quest hint key: Delete (unbound in KeyBindings.ini, sits in the
  Home/End/PageUp/PageDown block). Insert was avoided: it is the NVDA key.
- 2026-11-18 movement keys cancel autowalk (player request): read from the
  game's own bindings, so a rebinding keeps working.
- 2026-11-18 approval key: Shift+Delete (Delete is the quest key; same pattern
  as Shift+Home / Shift+End for party info).
- 2026-11-18 gifts are given with Enter on the gift in the inventory (the game's
  own GiftItem message), not through a separate key: the game itself ties the
  gift to the selected companion there.
- 2026-11-25: random encounters stay at "always" (TriggerChance 100). The
  player heard the cost (rare hard fights come early, Tegrin rarer; plot
  events unaffected, see Proven facts, rand_*.gda) and chose to keep it.
- 2026-11-25 key Shift+Enter: walk behind the selected enemy and attack (free in
  KeyBindings.ini; the menu reader's Shift+Enter is only in the inventory).
- 2026-11-25 keys Ctrl+Backspace (list) and Ctrl+1..9 (use): the game's plot
  action buttons (Fade forms, allied armies).
- 2026-11-16: the player said to install each new build of our mod without
  asking every time (deploy.ps1 only; new kinds of game-folder changes are still
  asked).

## Proven facts

- Per-member attack order (capstone over DAOrigins.unpacked.exe, 2026-12-10): the default action
  0x712830 with action 4 (jump table 0x712DC4 entry 1 = 0x712B54) loops over the selected
  characters (0x6360C0 filter 0x80) and for each calls 0x7F6410(ecx = [[app+0x114]+0xAC], member
  id, target id) (ret 8; builds an attack command 0xA59E10 / 0xA5B950, queues it with
  0x73D060(obj, 1, cmd, 1), then 0x7F6370(obj, target)) and writes the target id to
  [[member+0xC60]+4] (member object 0x5D58C0(app, id)); call site 0x712BB2. Other callers 0x6D4473,
  0x7F6592. Proven live 2026-12-10 (player's game, paused, dev "order" / "defend 69029"):
  "order attack ... -> 1 (stage 4)" for Leliana, Alistair, Wynne, no fault; after 7 s unpaused the
  knight's two attackers were dead and the companions had used Калечащий выстрел, Толчок щитом;
  the knight read "attackers 0". While paused the order waits (CombatTarget unchanged).
  The project's Ghidra database (DragonAgeAccess.gpr) failed to open headless the same day
  ("Unrecognized file format"): capstone (scratch x86dis.py on the unpacked exe) was used.
- Every creature's attack target is in the GUI catalogue: Objects.<id>.CombatTarget.ID (the bare
  .CombatTarget is a pointer-like number, 0 when none), for enemies, the party and non-party allies
  alike; Attributes.7.Current / .Total give non-party allies' health too. Proven live 2026-12-10
  (player's game, Redcliffe night first wave, paused, dev "val"): undead 69096 -> knight_1 68997,
  69330 and 69100 -> knight_3 69029, 69094 -> knight_2 69018; Perth 68991 -> 69330; Alistair 3916
  and the thug 69126 -> 69096; Leliana 17807 and a far undead 0; Perth 416/416, knights 227.8,
  undead 255.3 max. Read the same in two samples while paused; also changes while running (2026-12-10 21:12).
  For the feature "кого бьёт враг, приказы спутникам" (player's idea 2026-12-10).

- Path grid keys (capstone over DAOrigins.unpacked.exe, 2026-12-07): the placement function
  0x7E60D0(this = placeable, arg1 = its area object) looks the grid up with
  0xA486A0(key = 0x53CC40(&[area + 4]) = [area + 0x10], the area object's id); esi keeps arg1 up
  to the call (no other write). So the pathfinder map key is the room's area object id, the
  same id COMMAND_GETAREA reads at client object +0x254. Proven live 2026-12-07 (player's log,
  "nav grids (by room"): Redcliffe keys = room ids: village 64143 (1012x1062), chantry 64632
  (101x118, the grid 0.5.1 wrongly took in the windmill), windmill 65082 (48x51 x -8.8..15.2
  y -18.1..7.4); 13 grids in the area list. Ids change per load (the tester's windmill was 20151).
- Trap doors (placeable_types.gda in packages\core\data\2da.erf, read with g2da.py
  2026-12-07): 107 Trap Door, 375 Area Transition Trap Door (plc_secretdoor02_0, the windmill's
  arl190ip_door_dungeon), 454 / 475 small ones, 516 Area Transition Trap Door Small. The
  windmill crate is liteip_rogue_lettercrate (appearance 121, script liteip_rogue_letterchest:
  for its own event it adds a letter by PLC_COUNTER_1, else HandleEvent placeable_core, so a
  plain use opens it as a container).
- Object rooms (Ghidra 2026-11-27, COMMAND_GETAREA 0x655000: the client object +0x254 is
  the id of its area object; read live through the dev server the same night): in the
  chantry the hero, Teagan's waypoints and the chantry's people had 64632, the tavern's
  people 64883, Dwyn's house 64805, the village 64143, effects 0xFFFFFFFF. The area
  object itself is not a client object (the lookup gives nothing), so its resref comes
  from a vote: the six-letter module prefix most area-own tags of that room carry
  ("arl110" -> arl110ar_chantry, 22 tags). objects.cpp RawObject::area.
- Plot Assist, the game's quest markers (2026-11-29, .plo files and the live catalogue):
  every journal flag of a .plo (FLAG struct) has 13018 = an area resref (often empty) and 13019
  = a list of ASSI {13020 tag, 13021 255 = switch the marker on, 0 = off}. Example: equip_militia
  29 "Поговорить с Мердоком" -> arl100cr_murdock 255; equip_militia 0 (Murdock sent you to Owen)
  -> arl100cr_murdock 0 and no marker on Owen. The live result is Journal.PlotDestinations.N
  {Object (the creature's id: 64457 = Murdock), Tooltip = the quest's title, ActiveQuest 0/1}
  with ClientOptions.GameOptions.PlotAssist = 2; it holds markers of every open quest, not only
  the active one (both here belong to "Деревня в осаде", the active quest was "Эрл Редклифа").
  Only objects of the loaded area are listed. Not every step has a marker (Owen, Tomas, the
  castle passage), so it checks and completes a hand-made guide rather than replacing it.
  The journal keeps them for every area (Ghidra 2026-11-29, read live the same night):
  - PartyPlots_SetFlag 0x75F7E0 (guid, flag, value, ...): for a flag below 128 being set it
    walks the flag's assist list (count 0x75C920 = field 13019, tag 0x75C980, on/off 0x75CA20
    = field 13021) and calls Journal_AddDestination 0x6F6130(tag, plot GUID 0x75C390 = field
    13007) or Journal_RemoveDestination 0x6F58E0; the last plot removed clears the marker of
    every object with the tag (vtable +0x184 = 0x69F1E0, byte object +0x259; +0x25A plot giver,
    0x6979A0 names them "PlotDestination" / "PlotGiver").
  - The journal: GetJournal 0x5D5810, called by the game with ECX = *(0xC327EC) (0x75F824),
    = *(module + 0x490). Journal_Refresh 0x6F20E0 walks the map at journal + 0x118
    (std::map<wstring tag, vector<wstring GUID>>: +4 head, +8 size; node +0 left, +4 parent,
    +8 right, +0xC key, +0x28 vector with +4 first, +8 last, 0x1C a wstring; wstring +4
    buffer inline while capacity +0x18 < 8, +0x14 length) and switches on the marker of every
    loaded object with each tag; PlotDestinations (catalogue, journal + 0x16C) lists those of
    this area.
  - Read by the mod (games\dao\src\plots.cpp ReadPlotDestinations, game thread; dev "dest"),
    2026-11-29 ~00:00 in the player's save: 5 targets, arl100cr_murdock (equip_militia),
    arl100cr_perth (perth_ready), bhn000mn_pantry (bhn100pt_mother, left from the origin),
    mn_bandits_2_1 (lot100pt_bandits2), orz100cr_entguard (orzpt_main). No crash, the game kept
    answering.
- Live plot flags (Ghidra 2026-11-27, read from outside the running game with
  ReadProcessMemory the same night, scratch plotmem.py / plotnames.py): party =
  *(*(0xC327EC)+0xD0)+0x58 (FUN_006a2cc0); PartyPlots = *(party+0x210); it is a
  stdext::hash_map<wstring GUID, entry>: +8 list head (sentinel), +0xC count (973 in
  the player's save, 597 match a campaign .plo GUID), +0x14 bucket vector, +0x20 mask.
  List node: +0 next, +8 wstring key = the plot GUID in upper-case hex (buffer +0xC,
  inline while capacity +0x20 < 8, length +0x1C), +0x24 index, +0x28 resource, +0x2C
  four dwords = flags 0..127 as bits (FUN_0075bc70). Flags >= 256 are "defined" flags
  computed by the plot's script (PartyPlots_GetFlag 0x75EA60 runs it through
  0x75BEA0): not in memory. Proof: in Redcliffe before Tomas's talk the read gave
  arl000pt_contact_eamon = TOLD_TO_CONTACT_EAMON, ENTERED_REDCLIFFE and
  arl100pt_siege_prep empty; cir000pt_main matched the player's Circle Tower ending
  (ALL_MAGES_DEAD, TEMPLARS_IN_ARMY, ULDRED_DEAD).
- Redcliffe village (dev server 2026-11-27): the area list keeps its interiors
  loaded as separate path grids round (0,0) (13 grids; the village 1012 x 1062 at
  x 22..528), so the scanner lists the chantry's Teagan (arl110cr_teagan, (0.1,2.8))
  and the tavern's people 480 m away, "не дойти". Arrival step: Tomas
  (arl100cr_tomas, about 30 m from the arrival point; bridge trigger
  arl100tr_tomas_bridge runs gen00tr_talk) talks and sets
  arl100pt_siege_prep PC_BROUGHT_TO_TEAGAN (no journal text, so quests.txt has no
  setter for it).
- Fade passages (game files 2026-11-25, proven in the game the same day): a mouse hole,
  spirit door, Fade portal, stairs or jump door tagged X puts the party at the
  waypoint tagged X of the same area (.are WaypointList), not at the object of the
  other end. Proof: 04:39:23 mouse hole 26405 cir310wp_mouse_1_a at (8.2,-33.6) used
  in mouse form (action 8), the hero then stood at (1.56,-33.52); waypoint
  cir310wp_mouse_1_a is at (1.6,-33.5). The grid does not join the two ends (the far
  end "не дойти" from each side). Golem doors and the flame doors are crossed in place.
- Fade fire walls: the triggers cir300tr_firey_death (22 in the islands) are thin
  polygons across passages (Darkspawn Invasion: (35.8,44.3)-(35.8,51.8)); the path grid
  is open under them. Walking through without the fire form burns the party (floating
  damage every second) and killed the hero: 04:34:42 route of 17 legs to the templar
  spirit with its 2nd leg ending on (36.4,48.7), death 04:34:55; again 04:35:41.
  cir340tr_fire_blocker is a 17 x 13 m room in the Templar's Nightmare.
- Fade form names on the panel (core talk table 338179-338182): Голем, Дух,
  Огненное создание, Мышь. Island names (single player talk table): Первозданная
  Тень, Горящая Башня, Вторжение порождений тьмы, Маг на той стороне, Кошмарный сон
  храмовника, Крепость Вейсхаупт, Святая святых; companions' pins "Кошмарный сон
  <name>". Area.Name in the game: "Вейсхаупт", "Первозданная Тень", "Вторжение
  порождений тьмы", "Горящая Башня" (log 2026-11-25). The Fade map offered on
  2026-11-25 04:38 (mouse form only, Weisshaupt done): Вейсхаупт, Первозданная Тень,
  Вторжение, Горящая Башня, Святая святых (закрыто), Кошмарный сон (закрыто); Mage
  Asunder and the Templar's Nightmare pins hidden.

- Path grid (Ghidra 2026-11-24, functions renamed in DragonAgeAccess.gpr; read live
  from outside with games\dao\tools\pathmap.py, pathreach.py, objnear.py,
  memdump.py, same evening, Circle Tower level 2):
  - pathfinder singleton *(0xC4C0AC) (Pathfinder_CreateSingleton_C4C0AC 0xA454D0,
    size 0xE4; the client app keeps &0xC4C0AC at +0x118). +0: std::map {?, head +4,
    size +8}, node +0 left, +4 parent, +8 right, +0xC key, +0x10 holder; grid =
    [holder] (0xA486A0 looks it up). Level 2 had two: key 0x5713 218 x 218 (the floor)
    and key 0x5916 52 x 35.
  - grid: +0 originX, +4 originY, +0x20 cols, +0x24 rows, +0x30 cell 0.5 m, +0x38
    offset 0.25, +0x3C u8 cells, +0x40 s16 heights in 1/16 m.
    PathMap_WorldToRow 0xA49410 / ToCol 0xA49440: (v - off - origin) / cell + 0.5,
    truncated. PathMap_GetTerrain 0xA49070: cell & 0xF (9 outside the grid);
    PathMap_GetOccupancy 0xA49240: bits 6-7; PathMap_CanStep 0xA455C0: from terrain
    < 9 to terrain < 8 with PathMap_HeightDiff 0xA49320 <= 0.5 m. Terrain seen: 1 floor,
    6 / 7 near objects and closed doors, 8 placeable footprint, 9 and 10 walls.
  - Proven against the minimap and the .are: the picture of the grid matches the
    tower ring; the locked door's centre cell is 8 with open cells beside it (the leak
    the game planned through); the blood mage barriers' cells are 1 (not marked).
  - Placed placeables write their footprint into the grid (0x7E60D0 calls 0xA490B0
    over the object's width / length when a flag at [obj+0x129*4] is set).
  - The game does not call PathMap_GetTerrain while the party stands still (a Frida
    hook for 3 and 10 minutes saw 0 calls, nobody walked).
- Placeable appearance: u16 at obj+0x4F0 = the catalogue Appearance (233 both
  barriers, 93 the locked door, 94 a plain door, as in their .utp; 2026-11-24).
  placeable_types.gda: 233 "Area Transition, Invisible, Small", BaseType 1 Door.
- Placeable state (Ghidra 2026-11-25, 0x74C720 the action reader; 2da.erf tables):
  state u16 at placeable +0x658, state controller at +0x654; 0xA3BAE0(state, i)
  reads action i from the controller's rows (0x14 bytes each, actions at +4 and +0xA).
  placeable_types.gda column StateController names the table. statecnt_door.gda:
  0 Closed_Unlocked (actions 1 Open), 1 Closed_Locked (3 Unlock), 2 Open (2 Close),
  3 Dead (none), 4 Open_2 (2), 5 Dead_2 (none). statecnt_areatransition.gda:
  0 Unlocked (15), 1 Locked (3). Of the 55 door rows, 26 run on StateCnt_Door (all
  "Door, ...", 217 Fence Gate, 251 Jail, 397 Portcullis, 476, 524), 27 on
  StateCnt_AreaTransition (all "Area Transition, ...", incl. the invisible 159, 162,
  233, 272), 471 on StateCnt_Static. The .are InitialState is this state number
  (22348 locked: 1; 22302 at (-8.6,28.8): 5 Dead_2). The shambling door 22301 is
  template genip_door_tev_lrg (appearance 94). HYPOTHESIS until a "nav doors" line
  shows it: after its scene 22301 is in a Dead state (it left the scanner: not usable).
- Object manager list from outside: node +0xC is a handle, the object is
  [handle+0xC] (objnear.py).

Each fact with how it was proven (file and line, log line, in-game test).

- Object manager (2026-11-22, disassembly of games\dao\work\DAOrigins.unpacked.exe with
  capstone, scratch script; also named in the Ghidra project DragonAgeAccess.gpr):
  GetObjectManager 0x4C5380 = mov eax,[0xC2BE24]; ret. LookupObjectById 0xA58190
  calls ObjMgr_FindAndAddRef 0x4D5EB0(id, 1) on it, which finds through 0x8170B0
  -> IdHashMap_LowerBound 0x6FE370 and adds a reference (value vtable slot 2 via
  0x4D5950); 0xA58190 releases it again (0x4D68B0). The manager begins with a
  Visual C++ 2008 stdext::hash_map: list +4 (head node pointer +8, size +0xC),
  buckets +0x14..+0x18 (8 bytes each), mask +0x20, bucket limit +0x24. Node: +0
  next, +4 prev, +8 key (object id, compared unsigned), +0xC value.
  ObjMgr_CollectAllObjects 0x4D5F00 walks this list from [m+8] to the head again
  and pushes every value's vtable slot 0x18 result into a vector: so the list is
  the full set the lookup knows. Reading it in the running game: NOT yet proven
  (first test pending, see Stages, Scanner, Object source).

- Ability targeting (2026-11-22, static: Ghidra headless tools\ghidra_cli.py and
  capstone on games\dao\work\DAOrigins.unpacked.exe, handlers from
  games\dao\tools\handlers.py, table ABI_base.gda of packages\core\data\2da.erf
  through g2da.py; named in DragonAgeAccess.gpr as GME_*). quickbar.gfx
  QuickBarAbilityIcon.OnButtonAction sends GameModeController.PerformAbility
  (ability, caster, source item). GameModeExplore handlers: PerformAbilityMessage
  0x711B50, ...OnTargetUnderCursor 0x7116C0, ...OnSelectedTarget 0x711A00,
  ...OnPlayer 0x711940, CancelAbilityTargeting 0x711AC0 (GameModeGUI has its own
  PerformAbility 0x718110). 0x711B50 reads ability columns by CRC32 name
  (0xA2CCC0(1, id, hash, &out)): TargetType 0x0F642429, UseType 0xACEFC4C2,
  0x1C7CA631 (name unknown: 1 for Lightning, Drain Life, Arcane Bolt, 0 for
  Shock, Flame Blast), AOE_Type 0x2EB7565C, Range 0x81F2A384. It casts at once
  for TargetType 1 (self), or on the caster's current attack target when column
  0x1C7CA631 is 1 (why Lightning "worked" with Enter); else 0x70BA30 enters the
  targeting state: struct 0xC35F60 (vtable), +0x40 ability (0xC35FA0), +0x44
  column 0xE1A8F4EA, +0x48 item, +0x4C TargetType mask, +0x50 caster, +0x54
  mask used with no ability; 0xC35F74 = AOE_Type (2 cone: the ground click is
  clamped to Range). 0x711A00: mask = 0x70ABE0 (ecx = 0xC35F60), valid =
  mode->0x70D550(obj, mask) (thiscall ret 8: bits 1 self, 2/4/0x80 creatures
  by hostility, 0x40 dead, 8 placeable, 0x10 type 12), then
  mode->0x711680(ability, caster, item, target id, &vec3 zero) (thiscall ret 0x14)
  = 0x7F6690 cast + 0x7113F0 leave targeting. 0x7116C0 on the ground passes
  target -1 and the picked point. ABI_base rows: 14000 SHOCK TargetType 126
  Range 2 AOE_Type 2 (35, 10), 10001 FLAME_BLAST the same, 14001 LIGHTNING
  TargetType 4 AOE 0. Calling these from the mod: NOT yet proven in a game
  (Fixes v9).
- Received items (2026-11-22, static: Ghidra MCP and capstone on
  games\dao\work\DAOrigins.unpacked.exe; named in DragonAgeAccess.gpr): class
  Alert (RTTI .?AVAlert@@), constructor Alert_ctor 0x627DD0, alloc 0x180, type
  attribute at alert+0x58 (types seen: 1, 2, 3 items, 4, 5, 6, 7, 8, 9, 10, 0xB,
  0xC). Alerts_AddItemsReceived 0x629620 (type 3, once until shown) is called
  only by CCParty_OnItemAdded 0x6313A0 = slot 7 of CCParty's secondary vtable
  0xB05DBC (thiscall, ret 4, argument = the item object; skips the alert when
  byte 0xC371B4 has bit 2 or 4; sets NewlyAcquired unless bit 0x40). Item
  attributes (CCItem_RegisterAttributes 0x7546F0, name then lea ecx,[edi+off]):
  MaterialType 0x4FC, MaterialProgression 0x50C, Description 0x51C, SizeX 0x550,
  SizeY 0x560, Icon 0x570, EquippableSlots 0x598, Cost 0x5A8, StoreFlag 0x5C0,
  DefaultAmmo 0x5D0, Damaged 0x5E0, StackSize 0x5F0, StackingGroupID 0x600,
  Unique 0x610, NewlyAcquired 0x620, Irremovable 0x630, Indestructible 0x640,
  InfiniteStock 0x650, AbilityID 0x660 (the handler skips its last step for
  AbilityID 200000), Properties 0x680, PropertyPowers 0x69C, RuneSlots 0x4BC,
  RuneSlotMask 0x4D8; an attribute's value is at +0xC (0x53CC40). CCObject
  (0x699670) registers Tag +0x78, Name +0xD4, WorldPositionX +0x88, Y +0x98,
  WorldOrientationY +0xA8, MapNoteVisible +0x25C. Hooked in Fixes v11: NOT yet
  proven in a game.
- Floating texts (floatylayer.gfx, FFDec 2026-11-22: FloatyLayer.as,
  FloatyMessage.as): the engine fills FloatyLayer.BatchUpdateMessageIDs / Strings /
  Styles / Colours / Durations and ProcessBatchMessageFloaties calls
  DisplayFloatyMessage(floatyID, text, style, colour, duration) for each; styles
  (FloatyMessage): 0 default, 1 hit, 2 critical hit, 3 ambient dialog, 4
  description. Floaties are created by id (BatchCreateIDs, symbol 1 = message);
  their relation to object ids: unknown. DisplayStatusMessage(text, colour) feeds
  StatusMessageRoller. DragonAge.ini [GameOptions] SubtitlesLevel=2 on the
  player's PC.
- Inventory lists (inventory.gfx patch003, FFDec 2026-11-22): PlayerItemList
  lists GUIInventory.PartyBackpackView and GUIInventory.PartyPlotItemsView;
  entry N's item token is <list>.N.Item (ItemEntry.TokenName) with ID, Name,
  StackSize, NewlyAcquired (SharedLibrary.Item); viewing it sends
  GUIInventory.ClearNewlyAcquiredFlag <ID>. An items alert (Type 3,
  Party.Alerts.3) holds only WasUber, IntegerArg, ObjectID 4294967295, Type and
  empty quest fields (log 2026-11-22 00:07:22).

- Store (since 2026-11-20): Steam app 47810, appmanifest_47810.acf in
  F:\SteamLibrary\steamapps (installdir "Dragon Age Ultimate Edition", buildid
  21245176). Install folder holds bin_ship, data, modules, packages, Addins, Offers,
  Bonus, docs, redist. Until 2026-11-19: GOG 1949616134 in F:\games\Dragon Age -
  Origins (deleted).
- Steam exe addresses, proven 2026-11-20 without a game run (scratchpad scripts
  vcheck.py / xrefs.py over the Steam file and its Steamless copy):
  - .rdata (plain in the Steam file): GFxMovieRoot vtable 0xB4CA6C slots 12 / 18 /
    30 = 0x954AD0 / 0x956E80 / 0x959590 (GetVariable / Invoke / Advance), as in
    gfx.cpp.
  - Decrypted code: 0x70BE80 calls 0x5D58C0, 0x764020, 0x7F6370 and reads
    0xC327EC; 0x70C9A0 reads 0xC35E77 and calls 0x70BE80; 0x713350 calls 0x70CAD0
    and 0x712830; 0x5D5BE0 calls 0xA58190; 0x70CAD0 calls 0x838210 and 0x6AB100;
    0x768AE0 calls 0x7675B0, 0x766040, 0x7661B0, 0x7658E0; byte 0xB59409 is used
    in the lookup code; every function the mod calls starts right after int3 / ret
    padding. 17 of 17 checks matched move.cpp / objects.cpp.
  - Vtable lengths (decrypted copy): GameModeExplore 0xB16374 has 32 function
    slots, then the UTF-16 string "Target Required"; GameModeCombat 0xB1D89C 32,
    then floats; GameModePartyPicker 0xB1D31C 30, then "LockedPartyMembers". The
    mod hooked 39 / 32 / 39 until 2026-11-20 (fixed to 32 / 32 / 30).
- HKLM\SOFTWARE\BioWare\Dragon Age, value Path (32-bit view) points to the Steam
  install: the installer's /find found it there 2026-11-20 (was a HYPOTHESIS).
  The same key also holds Flavour=steam, language=en.
- Language of the Steam copy (2026-11-20): English only. Steam store API
  (store.steampowered.com/api/appdetails?appids=47810): English (full audio),
  Italian, Spanish, German; no Russian. appmanifest_47810.acf language "english";
  packages\core\data\talktables holds only core_en-us.tlk; only some DLC folders
  (Addins\dao_prc_cp_1 / _2) carry ru-ru talk tables and voice.
  Documents\BioWare\Dragon Age\Settings\DragonAge.ini [GameOptions] has
  Locale=en-us (text) and VOLanguage=en-us (voice), so text and voice are set
  apart. The GOG copy played in Russian. The Russian text is already on the PC:
  Documents\BioWare\Dragon Age\packages\core\override\enpy (71 MB, files dated
  2018-12) holds the ENPY Studio / IMK fan text translation ("Русификатор для
  Dragon Age: Origins (+ Awakening, + DLC) от 29.01.2019", playground.ru, text only,
  English voice; its page says for Steam: game language English, then install):
  packages\core\data\talktables\core_ru-ru.tlk (+ _f), packages\core_ep1 (Awakening),
  modules\single player talk tables, AddIns\<every DLC> and Offers\<promo> ru-ru
  talk tables, ru-ru world map textures and intro videos. Since the override folder
  is loaded whatever the install, Locale=ru-ru alone was tried 2026-11-20: the game
  wrote Locale=en-us back at its 14:01 start. Why, from the decrypted exe's strings:
  it checks for packages\core\data\talktables\core_<Locale>.tlk in the install
  folder ("Could not find a valid file for the Locale language (Talk Tables)
  setting %s (as specified in DragonAge.ini) in path %s", fallback core_en-us.tlk),
  and it reads HKLM\SOFTWARE\BioWare\Dragon Age\Language with a table ru, pl, hu,
  cz, es, it, de, fr, en -> ru-ru ... en-us (Steam's 47810_install.vdf writes "en";
  its languages are en, es, it, de only). Done 2026-11-20 (player approved): the six
  ENPY talk tables copied into the install folder (Game folder changes) and
  Locale=ru-ru set again. Proven 2026-11-20 14:54: that is enough, the registry
  (still language=en) is not needed; menus and options are Russian, the copyright
  line ends "© ENPY Studio", Locale=ru-ru stays after the game exits. Other patches found
  2026-11-20: the 2009 "звук + текст, официальная локализация" archive (no version
  stated) and a 2025 fix for the EA app edition (says not for Steam).
  Official source (read 2026-11-20; the site's TLS certificate has expired, read
  with curl -k): https://enpy.net/projects/localizations/games/dragon_age_origins/
  ("Статус: Закончен", a support topic and a download page on the site's forum,
  /forum/index.php?app=downloads&module=downloads&controller=view&id=74, which shows
  nothing without a login). Terms, https://enpy.net/license/: free, no commercial
  use; no warranty; no hosting anywhere and no changes to it or any part without
  the consent of the ENPY.NET editors; only for licensed copies of games. Age does
  not lift copyright, so the project may not ship these files or a modified copy
  without ENPY's written permission; copying the player's own installed files on
  the player's PC, or a link to ENPY's page, is fine.
- DLC in the Steam copy (game log Documents\BioWare\Dragon Age\Logs\DragonAge_1.log,
  session 13:12): all 20 add-ins enabled (DAO_PRC_*, PC_GAMER_TALE,
  DAO_PRC_PROMO_ME, DAO_PRC_NRX_1) without any EA sign-in; online features
  "Connection failed", harmless.
- Memory without LAA (Steam, log 13:13-13:22 in camp): used 1965 of 2047 MB
  address space, largest free block 33 MB, i.e. at the edge where the GOG copy
  crashed before LAA (2026-11-17). Hence the LAA exe (Game folder changes): from
  13:43 the address space is 4095 MB with 2046 MB free in one block.
- 32-bit, native, no CLR: pefile on bin_ship\DAOrigins.exe, Machine 0x14c, COM
  descriptor 0. Sections .text .rdata .data .tls .rsrc .reloc (no SteamStub).
- Engine Eclipse: 38 "Eclipse" strings in DAOrigins.exe plus the PCGamingWiki
  engine row. Version 1.05.13263.0 from the exe version resource.
- UI is Scaleform GFx: packages\core\data\guiexport.erf holds 67 .gfx files
  (abilities.gfx starts with "CFX", compressed GFx version 8). The exe exports
  153 Scaleform functions (GBufferedFile, GFxLoader, GImage and more) and holds
  271 "GFx" strings and 1539 MSVC RTTI class names.
- Imports by name (proxy candidates): DINPUT8.dll, d3d9.dll, WINMM.dll,
  VERSION.dll, binkw32.dll (a game-folder DLL). Read with pefile.
- Game archives: .erf (ERF V2.0, UTF-16 names), .rim, .tlk talk tables (all game
  strings), .gda tables. Russian strings:
  packages\core\data\talktables\core_ru-ru.tlk and core_ru-ru_f.tlk.
- The player's game runs in Russian with Russian voice: Documents\BioWare\Dragon
  Age\Settings\DragonAge.ini has Locale=ru-ru and VOLanguage=ru-ru.
- The game writes its own log: Documents\BioWare\Dragon Age\Logs\DragonAge_1.log
  (UTF-16, init and shutdown steps; last written 2026-11-16 21:53, so the game
  starts on this PC).

- Loader: Ultimate ASI Loader v9.7.4 (MIT), x86 build, copied from the player's
  AgeOfTheRingAccess project (vendor\ual-9.7.4, SHA-256
  D5A059AA467A7A7127C8F6169F79FA63FF0F55986EE9EB2FD9A281BEBF2AA2E6, proven there
  2026-10-31). Release: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v9.7.4
- Proxy checks (2026-11-16): DAOrigins.exe imports DINPUT8.dll by name (pefile);
  dinput8.dll is not in KnownDLLs (registry read); bin_ship had no dinput8.dll and
  no scripts folder before our deploy (Test-Path).
- Probe: src\main.cpp, built by build.ps1 (vcvars32, cl /LD /MT) into
  build\DAOAccess.asi, PE Machine 0x14c, exports InitializeASI. DllMain only
  starts a worker thread; the worker logs exe path, version and PE stamp,
  command line, which dinput8.dll is loaded, then speaks through Prism and waits
  up to 2 minutes for the first visible window.
- Speech is bundled in the same test: Prism 0.18.2 hand-built 32-bit
  (lib\prism-x86\prism.dll, copied from AgeOfTheRingAccess, SHA-256
  DA99650E809F4767CD14173A6BBF3CF31E3AEDAB09C9781D62B66EF6D74590DE; NVDA backend on,
  JAWS and SAPI off). src\speech.cpp loads it by full path from
  bin_ship\scripts\DAOAccess\.
- Mod log: F:\games\Dragon Age - Origins\bin_ship\scripts\DAOAccess.log.
  Deploy: deploy.ps1 (builds, refuses while DAOrigins runs, copies).
- Proof of injection and speech (launch 2026-11-16 22:19, build Nov 16 2026
  22:16:27): "DAOAccess probe loaded | bits=32 | exe=...\bin_ship\DAOrigins.exe
  (1.5.13263.0, ts=0x4eb19d53 size=0x9ec0a2)", loader
  "dinput8.dll=...\bin_ship\DINPUT8.dll (9.7.4.0)", "speech: backend NVDA",
  both speak lines "-> Success", first visible window "DragonAge" 0.1 s after
  load, system d3d9.dll. The command line had no arguments.
- UI architecture (RTTI names and strings in DAOrigins.exe, 2026-11-16):
  - Scaleform GFx with ActionScript 2 classes: GFxMovieRoot, GFxMovieView,
    GFxSprite, GFxButtonCharacter, GFxEditTextCharacter, GASExternalInterface.
  - Flash talks to the game through EclipseGFxExternalInterface and
    EclipseGFxFSCommandHandler; the game answers with typed messages handled by
    named C++ classes, for example ConversationData / SelectResponseMessage,
    GUICharGen / CharGenSelectRaceMessage, CClientExoApp / GUIDialogResultMessage,
    DragonAgeGUISystem / PushGUIScreenMessage and PopGUIScreenMessage,
    CClientOptions / SetClientOptionMessage.
  - Screen data is bound through a reflective layer "SmartData" (Attribute,
    ObserverNotification) holding typed lists: Response, ConversationLine,
    SaveFileInfo, ModuleInfo, Inventory, JournalEntry, CodexEntry,
    PartyPickerEntry, AbilityGUIInfo, MapLocation and more.
  - Mouse input reaches Flash as GUI messages to GUI::ScaleformManager
    (GUICursorLeftButtonDown, Up, DblClick...). The exe imports DINPUT8, so the
    cursor is likely read through DirectInput. HYPOTHESIS: this is why NVDA's
    mouse routing (SetCursorPos) does not move the game cursor.

- Scaleform version is GFx 2.x, not 3.x: GBufferedFile/GThread exports, no
  Direct Access API strings (GetDisplayInfo, VisitMembers absent), InvokeParsed and
  GetVariableRaw error strings present. So C++ cannot walk Flash objects; it can
  read any ActionScript path (GetVariable) and call any function by path (Invoke).
- GFxMovieRoot vtable 0xB4CA6C (RTTI COL scan, 52 slots). Slots proven by which
  error strings each reaches (capstone call graph) and by ret sizes:
  - 11 SetVariable 0x95A3B0 (ret 0xC)
  - 12 GetVariable(GFxValue*, path) 0x954AD0 (ret 8, reaches "GetVariable failed")
  - 17 Invoke(name, result, fmt, ...) cdecl 0x9570E0
  - 18 Invoke(name, result, const GFxValue* args, UInt n) 0x956E80 (ret 0x10)
  - 19 InvokeArgs(va_list) 0x9571D0 (reaches "InvokeParsed", "Can't find method")
  - 30 Advance(Float, UInt) -> Float 0x959590 (ret 8, returns 1/framerate)
  - 31 Display 0x9525C0
- GFxValue layout (converter 0x954910): int type at +0, value at +8, 16 bytes.
  Types 0 undefined, 1 null, 2 bool (byte), 3 number (double), 4 UTF-8 char*,
  5 wchar_t*. Bit 0x10 on the input type asks for conversion. Objects come back as
  type 4 through ToString: a movie clip gives its target path, for example
  "_level0.StartButtons_mc.StartMenuButtons_mc.NewGameButton" (log, test 23:37). Strings live in a movie pool: copy at once.
- The game uses path names for Invoke itself: "_root.PlayScene",
  "_root.Filename", "TokenManager.PerformBatchTokenReplacements" (exe strings), and
  "InvokeCallbackMessage conversation FocusManager.NavigateUp" (Flash).
- Flash menus (extracted from packages\core\data\guiexport.erf, CFX = zlib SWF 8,
  disassembled with tools/erfx.py + tools/as2dis.py; tools/methods.py lists
  class methods; tools/rtti.py finds vtables):
  - Every movie embeds the same BioWare AS2 library: GUISystem, FocusManager,
    ContextSystem, ExternalCommands, Localization, SharedLibrary.* buttons.
  - FocusManager (console navigation) is still alive on PC: NavigateUp/Down/
    Left/Right, OnAction, SetCurrentFocus, m_CurrentFocus, sm_CurrentRootContainer.
  - startmenu2.gfx: every main menu button init calls FocusManager.AddItem(this)
    on every platform; only SetCurrentFocus is skipped when GUISystem.Platform is
    "PC". Labels come from Localization.Strings.LOC_* through ButtonBase.SetText,
    which writes the button's TextField.
  - Behaviour.PushButton.SimulateButtonPush() presses a button (onPress +
    onRelease) without the mouse.
  - GUISystem.InConsoleMode() = Platform != "PC" or
    ExternalCommands.GetValue("DebugOptions.EnableController") == 1. DebugOptions
    is a C++ options class (RTTI) and "DebugOptions" sits among the UTF-16 ini
    names in the exe. HYPOTHESIS: a [DebugOptions] EnableController=1 section in
    DragonAge.ini turns on the console menus; not tried, kept as a fallback.

- In game (log, test 2026-11-16 23:37): the Advance hook fires on the game thread
  for every movie; movies seen at the title screen are Tooltips, PopupLayer,
  startmenu2 (each has _root.Filename), then Credits when pushed. Only startmenu2
  has a FocusManager root. FocusManager.NavigateDown/Up/Left/Right via Invoke
  move the focus (one log line per press, path changes each time) and
  <focus>.SimulateButtonPush pressed Credits (the Credits movie opened).
- Main menu (test 23:45, no saves on this PC): screen y NewGame 54, Module 122
  ("Другие кампании"), DLC 156, Screenshots 190 ("Профиль игрока"), Options 224,
  Credits 258, Quit 292. FocusManager Down goes top to bottom and wraps; with no
  focus yet, the first press lands on Quit.
- Button label: the readable text is <button>.RollOver_mc.ButtonText_MC
  .TextField.text (test 23:45, Russian). <button>.ButtonText_MC.TextField.text
  and <button>.TextField.text give nothing.
- Screens (test 23:45): Options opens a separate movie "OptionsMenu"
  (optionsmenu.gfx); New Game opens a movie "NewGame" while the start menu stays
  visible; neither has a FocusManager root. "Другие кампании" switches
  startmenu2 to its module list (6 DLC campaigns plus Назад, Играть).
- Flash agent works (log, test 2026-11-17 00:05): _root.__daoaccess.loadMovie
  ("daoaccess.gfx") loads our file from the override folder by bare name, ready
  1000 ms later (first check), in PopupLayer, Tooltips, startmenu2, OptionsMenu
  and NewGame. Scan returned 10 items on the main menu (Load Game reported
  disabled: no saves), 21 on the Options Game tab (5 tabs, pickers with values,
  toggles with state). Press on a tab selected it; Press on a picker opened its
  PickerEntry list.
- The game loads its menus from the patch archives:
  packages\core\patch\patch003.erf holds 57 .gfx (startmenu2, optionsmenu,
  newgame...), patch002.erf 68. Study those copies, not guiexport.erf.
- newgame.gfx (patch003, FFDec): campaign choice. GameButton0_mc /
  GameButton1_mc have no text; their names sit in sibling clips GameLabel0_mc /
  GameLabel1_mc (from ExternalInterface GetMainModuleName). CloseButton_mc has
  only TooltipSource = LOC_CLOSE.
- chargen.gfx (patch003, FFDec, 2026-11-17): scenes RaceGender, Class
  Specialization, AppearanceSoundSet, Attributes, Skills, SpellsTalents, Review,
  Import. On "Начало" it first shows Popups.ShowDialogBox(LOC_BACKGROUNDS_MESSAGE,
  LOC_CLOSE). RaceGender: groups gender_mc, race_mc, class_mc, background_mc,
  each with HeaderText_mc and icons.iconN (CharGenButton, a StickyButton with
  no text; name in oTarget.sName and TooltipSource; disabled via
  m_bStickyButtonEnabled = false). The chosen item's description goes to
  race_description_mc.description_header_mc and
  scrolling_description_mc.Scrollable_mc (SetDescriptionText). Next/Previous
  are race_nav_mc.next_mc / previous_mc. The game ends chargen with a
  difficulty picker popup (Popups.ShowDialogBoxWithPicker).
- Chargen in game (log, test 2026-11-17 00:39): "Dragon Age: Начало" goes
  through movies load_town and conversation (about 3 minutes) to CharGen. The
  backgrounds message comes as a PopupLayer dialog (message text, then
  _level0.null.Buttons_mc.Button1_mc "Закрыть"; the dialog clip has no name, so
  its path holds "null"). CharGen RaceGender listed 25 items: header texts
  "Создание персонажа", "Пол", "Раса", "Класс", "Биография", the chosen
  gender text, 2 gender + 3 race + 3 class + 6 background icons (class and
  background disabled until a race is chosen), description header and text,
  "Назад", "Далее" (disabled). Icons had no label: CharGenButton.oTarget has no
  sName on this build; the name is oTarget.nNameStrRef (talk table), and
  ExternalCommands.GetTlkString(id, "") resolves it inside the movie.
- Chargen later scenes (log, test 2026-11-17 01:07; chargen.gfx FFDec):
  - Appearance: SliderGroupNames_mc.SliderGroup0..9 (Набор установок, Кожа,
    Волосы, Глаза, Нос, Рот, Челюсть и щеки, Шея и уши, Портрет, Голос) and
    SoundSetList_mc.SoundSetButtonN (voice sets: Мудрый, Дерзкий...), both sticky
    choices; name field Portrait_mc.name_name_mc.TextField is an input field
    (default "Айдан", maxChars, restrict "^ /t", onSetFocus calls
    FilterKeyboardInput), last name text "Кусланд"; play_mc "Быстрая загрузка".
  - Attributes: AttributeList_mc.AttributeAdjusterN with Label_mc (Сила...),
    PointsLabel_mc (value), Minus_mc / Plus_mc (ActionOnPress buttons whose
    onRollOverHitArea calls AttributesScene.SetDescriptionText); points left in
    attribute_points_mc.top_frame_mc.pointsleft_mc. The description panel says
    "hover with the mouse", so descriptions need the game's hover.
- Text input works (log, test 2026-11-17 01:25): DAOAccess.Focus
  (Selection.setFocus + setSelection) on the chargen name field returned "ok",
  the game passed typed Russian letters into the field ("г", "га" ... "галар"),
  and the field kept the name after Unfocus. Typing replaced the selected
  default name.
- In game (log, test 2026-11-17 01:35):
  - Skills and talents icons: content_skills_mc.ScrollingSkills_mc
    .Scrollable_mc.AbilityChainN.iconK and content_spellstalents_mc...
    AbilityChainContainer_mc.AbilityChainN.iconK. AbilityChain.AddAbility puts
    the SharedLibrary.Ability on the icon as m_oAbility (sNameStrRef is the
    resolved name after LoadDeferredAbilityInfo, nID, nDisplayState 1 have /
    2 available / 3 unlockable). DAExternalCommands.HasAbility(creature, id)
    and HasAbilityPreRequisites give the live state. Pressing an icon spent a
    point.
  - The end of chargen is a PopupLayer dialog "Пожалуйста, выберите уровень
    сложности." with _level0.null.Picker_mc and Buttons_mc.Button1_mc.
  - Conversation: movie "conversation", responses
    _level0.ButtonContainer_mc.Buttons_mc.ResponseN_mc, labels "1. ..." read and
    pressed by the agent; the movie disappears between lines ("screen none").
  - In the world the HUD movies appear: ArmyControl, Minimap, Portraits,
    NavBar, Quickbar, SaveScreen, FloatyLayer (floating names, "Пауза" in
    PauseIndicator_mc), Notifications (NotificationActivateN buttons such as
    "Предметы получены", "Задание обновлено"). Tutorials come as PopupLayer
    texts (TrainingTutorial_mc, TutorialContainer_mc with "Далее"/"Закрыть").
    Esc opens the movie "MainMenu" (mainmenu.gfx), first item "Возобновить
    игру".
- Catalogue dump (F10, test 2026-11-17 02:19, Castle Cousland, 886 nodes in
  about 220 ms from the Minimap movie):
  - roots include Party, SelectedChar, Area, MapNoteList, Journal,
    Conversation (HasVO, Responses, NPCLine...), GameMode / GameModeExplore,
    Objects (value 0, no members: maybe an id lookup, untested), GUI, SaveLoad.
  - Party.Leader / Party.Hero / SelectedChar = object 130 ("Айдан", Tag
    "player") with WorldPositionX, WorldPositionY, WorldOrientationY, Name, ID,
    IsHostile, InCombat... Party.Members has 4 slots.
  - MapNoteList.MapNotes: 10 entries with Tag, Name, MapNote, Icon, ID,
    WorldPositionX/Y, WorldOrientationY, MapNoteVisible.
  - Journal.PlotDestinations: 1 entry (Object, ActiveQuest, Tooltip);
    Journal.PlotGivers: 0 here. Area.Name "Замок Кусланд".
  - Unit: the leader moved 17.5 units during about 3 s of W (running), so the
    unit is about a metre (HYPOTHESIS, to confirm with an object next to the
    player).
  - Direction: camera minus pivot points behind the leader; with orientation o
    (degrees, GameMode.CameraOrientationY = SelectedChar.WorldOrientationY
    after running) forward = (-sin o, cos o): proven on two dumps (o = -29.85
    gives forward (0.50, 0.87); o = -164.69 gives (0.26, -0.96), both matching
    the camera offset).
  - The minimap batch holds only the camera (id 0) and the player (130) here;
    its positions are minimap pixels (367, 224), not world units.
- Scanner and autowalk candidates (2026-11-17, static study):
  - The game's data catalogue ("SmartData"), read from any movie through
    ExternalCommands: GetValue(path) (ExternalInterface "GetValue"),
    GetNumMembers(path) and ListMemberNames(path) (fscommands answered in
    _root.fsc_retval). The map code reads Journal.PlotGivers.N.{Name,
    WorldPositionX, WorldPositionY, MapNoteVisible}, Journal.PlotDestinations.N
    .Object.{Name, WorldPositionX/Y}, .ActiveQuest, MapNoteList.MapNotes.N
    .{MapNote, Icon, WorldPositionX/Y}, Area.{Name, ResRef, North, Minimap*},
    GameModeExplore.CameraPivotPositionX/Y, GUIMain.MinimapDistance (map.gfx,
    minimap.gfx patch003, SharedMap.as). HYPOTHESIS: the catalogue holds more
    world data; the F10 dump lists it.
  - Minimap creature batch: the game writes arrays into
    SharedLibrary.SharedMap.BatchCreatureIDs, BatchCreaturePositionsOrientations
    (x, y, orientation per creature) and BatchCreatureFlags (bits IS_HOSTILE,
    IS_IN_PARTY, SHOW_AS_ALLY, IS_PLAYER, IS_WITHIN_MAP_RADIUS; CreatureMapIcon.as)
    of the Minimap movie (exe strings at file 0x7036d4, 0x703710).
  - Client object classes (RTTI): CCObject, CCCreature, CCPlaceable,
    CCTrigger, CCTriggerAreaTransition, CCTriggerTrap, CCWayPoint, CCItem,
    CCArea, CCModule, CCParty, CCPlayer; CClientVirtualMachineCommands and
    script command names COMMAND_COMMANDMOVETOOBJECT, ...MOVETOLOCATION.
  - Movement (disassembly, 2026-11-17): the two messages carry no data (their
    factories allocate 4 bytes, just the vtable). GameModeExplore's
    PreMoveCharacterToLocationMessage handler (0x70AAF0) only sets byte
    0xC35E77 = 1 (button down). The MoveCharacterToLocationMessage handler
    (0x70C9A0, registered at 0x70DEC2) plays "Click" and stops when that byte is
    0 (this is what the three SendMessage forms hit in test 02:31: no
    movement); else it takes the selected creature (0x694990), and when the
    picked point is valid ([this+0xD4], pointer [this+0xD0] to a 16-byte
    x,y,z,w vector) calls 0x70BE80(this, creatureId, &point, -1). That one
    stores the point at [this+0xA0], gets the object (0x5D58C0, thiscall on
    *(0xC327EC), ret 4), skips it when vtable slot 0x1D0 returns non-zero, then
    calls 0x764020 (thiscall on [obj+0x764], args &point and -1, ret 8,
    returns a byte) and 0x7F6370(obj, -1) (cdecl). The creature id is
    [obj+0x10] (0x53CC40 on obj+4 returns [+0xC]).
  - Pathfinding namespace (MapSearchEnvironment, MapAbstractionSearch...)
    exists in the exe.
- Pitfall (2026-11-17): a scripted find-and-replace inserted the spin code into
  the first matching function end (A.Press) instead of A.Adjust. After any
  scripted edit of the agent, check the decompiled result function by function.
- Engine objects (disassembly, 2026-11-17; runtime proof pending in the F10
  dump):
  - 0xA58190(id, &out), __stdcall ret 8, looks an object up by id through the
    manager at *(0xC2BE24) (0x4C5380 returns it); al == 0 means found (byte
    0xB59409 is 0). 0x5D5BE0 (thiscall on the client app *(0xC327EC), ret 4)
    wraps it and returns out->vtable[6]() but returns garbage (1) when the id is
    free, so call 0xA58190 directly.
  - Class layout: CCObject derives from CGameObject at offset 0 (RTTI; client
    classes CCCreature, CCPlaceable, CCItem, CCTrigger,
    CCTriggerAreaTransition, CCWayPoint all start with a CCObject vtable).
    vtable slot 4 = AsCreature (this or 0: 0x79AF30 / 0x4137B0), slot 6 =
    AsClientObject, slot 9 = AsPlaceable. Slot 4 of the secondary vtable at
    +0x18 is the deleting destructor: never call it.
  - byte +0x14 = object type (cursor code 0x70CAD0: 6 creature, 7 item, 10
    placeable; placeable byte +0x42C = usable). +0x120 = x, y, z.
  - The CCObject constructor (0x699670) registers its catalogue attributes
    inside the object: Tag at +0x78 (its value pointer at +0x84 points to
    +0xB8), Name at +0xD4, WorldPositionX +0x88, WorldPositionY +0x98,
    WorldOrientationY +0xA8, MapNoteVisible +0x25C, ID before them. Strings are
    Visual C++ 2008 std::wstring (capacity at +0x18, inline under 8).
  - GameModeExplore handles, among others, SelectNextUsableObjectMessage
    (0x70F500), SelectNextCreatureTargetMessage (0x70EE10),
    PerformDefaultActionOnTargetMessage (0x713350), PerformUseObjectMessage
    (0x70BC60), CenterOnObjectMessage (0x70C140), TeleportPlayerMessage
    (0x70EF10) (tools/handlers.py). 0x713350 takes the target id from global
    0xC06794, looks the object up, gets the cursor action 0x70CAD0(obj) and
    calls this->0x712830(obj, action, 0) (thiscall, ret 0xC).
  - GameModeExplore vtable 0xB16374 (32 slots; 39 before 2026-11-20, see Proven facts, Steam), GameModeCombat (derived)
    0xB1D89C (32 slots); modes live in GameModeController's array. The mod
    captures the instances with per-slot thunks (mov [g], ecx; jmp [orig]).
- Journal quests (journal.gfx patch003, FFDec QuestList.as / QuestEntry.as,
  2026-11-17): the journal lists Journal.PlotList.N with ResRef, ParentPlot,
  Name, Description (current text, a heading in <emp>..</emp>), Completed,
  Updated (cleared by the journal when viewed); Journal.ActivePlot.ResRef is
  the tracked quest. Journal.PlotDestinations.N.Tooltip is the quest's name
  (log, test 17:07: "Поручение отца", "Отыскать снаряжение").
- Party catalogue (F10 dump 02:19): Party.SelectedCount, Party.MemberSelected.N
  (0..3), Party.Members.N (same fields as SelectedChar), Party.HoldPositions,
  Party.Leader. KeyBindings.ini: F1..F4 SelectPartyMemberN, Shift+F1..F4
  ...Inclusive, F5 QuickSave, Backslash ToggleTactics.
- Quickbar (quickbar.gfx FFDec, 2026-11-17): slot N of the selected character
  is the ability instance GUI.SelectedChar.Stats.QuickSlots.N (value 0 =
  empty) with CooldownPercentage (0 ready, up to 1; PieCooldown.as), Status
  ("1" = active highlight, sustained on), PendingActivation, IsError (icon
  disabled), IsWarning (prerequisite missing), AbilityTemplate.{ID, Name,
  NameStrRef, AbilityType, Cooldown, Cost}, SourceItemName,
  SourceItem.StackSize. A click sends "GameModeController.PerformAbility
  <abilityId> <playerId> <sourceItemId>".
- Level-up (levelup.gfx FFDec): LevelUp.CreatureID = CharGenCreature.ID; the
  movie also defines CharGen with CreatureID 0. Learning sends
  "GUILevelUp.CharGenAssignAbility <creature> <id> 1".
- Health and game mode (portraits.gfx, inventory.gfx, GUISystem.as, FFDec
  2026-11-17): a creature's health is <token>.Attributes.7.Current / .Total,
  mana or stamina Attributes.8, level 15, experience 19, attack 9, defence 10,
  armour 11; GameModeController.CurrentGameMode is 0 explore, 1 combat.
- Inventory screen (inventory.gfx patch003, FFDec): SharedLibrary.Item clips
  carry TokenName, ObjectID, Name, Description, StackSize, EquippedBy,
  EquippableSlots, AbilityID and DoubleClickAction (container: Container
  .AcquireItem; backpack: GUI.SelectedChar.EquipItem id 255, or
  GameModeController.PerformAbility for usable items). EquipSlot clips:
  m_nSlotID, m_sSlotToken "GUI.SelectedChar.Equipment.<slot>", m_nItemID,
  GetContainedItemID(); unequip = SendMessage "GUI.SelectedChar.UnequipItem
  <id>". Slot ids: 0 main hand, 1 off hand, 2 ammo, 4 armour, 5 helm, 6 boots,
  7 gloves, 9 and 10 rings, 11 amulet, 12 belt, 14-17 Shale, 18-19 dog.
- GDA tables are GFF V4.0 "G2DA V0.2": column names stored as CRC32 of the
  lowercase name in UTF-16LE (matched "id", "label", "fdeathblow", "color" in
  creatureranks.gda, 2026-11-17); rows list at data+0x5C, 40-byte rows.
  creatureranks fDeathblow is column 4 (float, row offset +16). tools\g2da.py
  reads any table (python tools/g2da.py <erf> <name.gda>). Random encounter
  tables rand_*.gda: ID, Label, TriggerChance (percent), Repeat, a plot
  name, plot flag, Area; values match the Nexus 4052 description
  (AXE_IN_STUMP 1, WILD_SYLVANS 20, WEREWOLF_1 30, SP_SUPERMETAL 2).
  Who rolls them (2026-11-25, strings of sp_module_travel.ncs from
  modules\single player\patch\patch003.erf in code order, plus the Nexus 5874
  and 4406 descriptions): EVENT_TYPE_BEGIN_TRAVEL checks the plot events of
  map_events_h first ("Plot transition - avoiding normal travel": dog, Zevran
  ambush, Leliana's assassins, Archdemon dream, Crows, Landry, Loghain
  cutscenes...) and only then "Random Encounter - avoiding normal travel".
  WM_CheckRandomEncounter: terrain_types gives RandTable/RandChance, a trip
  table (TripsCounterTable, WORLD_MAP_TRIPS_COUNT, EncounterChance; enc_trips_sp,
  about 3 trips in 4 eligible, repeating every 20) decides whether this trip may
  have one; then rows in table order: roll TriggerChance, reject a used
  non-repeatable row (bitfield var), check TriggerCondPlot/TriggerPlotFlag/
  TriggerFlagSet, CanRunForPRC; first row passing all wins. So with our 100 %
  the first eligible row in table order always wins: nothing plot-gated is
  missed (it fires at its first chance), rare and hard rows come early, and
  Tegrin (repeatable, 10-35 %, listed mid-table) comes only when earlier rows
  are used up. "Вероломный путь" = SP_LOTR ran900ar_sp_lotr (2 % in vanilla,
  Nexus 4052 "Treacherous Path/Shades 2%"): it wiped the level 6 party
  2026-11-24. The saves of 2026-11-25 (Hero Slot_2, AutoSave_1) hold
  ran900 and ran270 (Twisted Path ambush), so both were entered and, being
  non-repeatable, will not come again. Plot-event order is read from string
  order, not a full disassembly.
  (Nexus 1613 description): combat_h halves the chance when more than two
  enemies surround the attacker, so 1.0 may still miss some deathblows.
- Quest markers: the game's option "Сюжетные подсказки" (GameOptions.PlotAssist,
  optionsmenu.gfx: 0 Выкл, 1 Только в исследованных областях, 2 Всегда;
  DragonAge.ini PlotAssist=1 on this PC, 2026-11-18). Its help text: markers on
  the current area map showing where to go next for the current quest. They
  are Journal.PlotDestinations (the scanner's "Задания"); the world map marks
  the tracked quest's area pin (WorldMap.m_nActiveQuestIndex, only with
  PlotAssist 1). Only steps the designers marked have one: 18 different markers
  in the logs (castle, Ostagar, tower, wilds), none in the camp.
- Scrolling lists (inventory.gfx SharedLibrary.OptimizedList, FFDec
  2026-11-18): only the rows that fit the viewport exist (pool of
  viewport/pitch + 2 ItemEntryN clips, reused); entry.List = the list,
  entry.ListItemIndex = place in the whole list, List.m_nNumVisibleEntries =
  the full count, pitch = ItemHeight (38) + 2, scroll = List.YPosition
  (DataType.ConstrainedInteger; SetWithConstraints notifies OnScroll ->
  SynchronizeList, which re-fills rows), List.m_aVisibleEntries = rows on
  screen. Agent v24: item lines carry "index/total"; DAOAccess.ListGo(path,
  index) scrolls and returns the row's path. Up/Down/Home/End on such rows go
  through the whole list ("15 из 40"); "Начало/Конец списка" at the ends.
  Proven in test 2026-11-18 15:10 ("Кожаные перчатки, 1 из 53"; player: the
  inventory shows many more items). OptimizedList is used only by inventory,
  saveload and store (grep of all 67 decompiled menus, 2026-11-18); every other
  list (ListGenerator, Scrollable) creates one clip per row, so nothing is cut.
- World map (worldmap.gfx WorldMap.as, SharedLibrary/MapPinIcon.as, FFDec
  2026-11-18): pins carry m_sPinToken = "WorldMap.PrimaryMap.Locations.N"
  with Name, Tooltip, State (1 not active = hidden, 2 active, 3 grayed out,
  4 unlockable, 5 completed, 6 destroyed), AreaTag, Type, X, Y; travel =
  "GameModeController.AreaTransition <player area tag> <index>" only when
  State 2 and not WorldMap.m_bReadOnly (WorldMap.GUIStatus 1 = read only);
  WorldMap.m_nCurrentLocIndex = player's pin, m_nActiveQuestIndex = tracked
  quest's pin. Agent v24 reads pins as "<name>, можно отправиться / закрыто /
  пока не открыто / пройдено / разрушено ..., вы здесь, цель задания"; Space
  gives the description. Proven in test 2026-11-18 15:12 (opened from the
  area map in the camp: "Стоянка отряда, сейчас отсюда не отправиться, вы
  здесь", "Денерим, закрыто"); travel not tried yet.
- Companion approval (inventory.gfx / characterrecord.gfx SharedLibrary
  .ApprovalBar, CreatureUtils.GetApprovalInfo, FFDec 2026-11-18): the catalogue
  list Party.Approval.N.{ObjectID, Approval (-100..100), Desc (word such as
  "Тёплое")}; the bar hides itself when the selected character has no entry
  (the hero). Approval changes come as Notifications alerts (ALERT_APPROVAL,
  LOC_APPROVAL_INCREASED): "Морриган одобряет (+4)" was already spoken by the
  passive Notifications reader (log 15:16:41).
- Gifts (inventory.gfx Item.as, ItemEntry.as, RadialMenu.as, PaperDoll.as):
  gift items have BaseItemID 109; their tooltip says LOC_GIFTABLE. Double click
  does nothing for them; the radial "gift" button and a drop on the paperdoll
  send "GameModeController.GiftItem <GUI.SelectedChar.ID> <item ObjectID>", only
  when the selected character has an approval entry. So a gift is given in the
  inventory with the companion selected (Персонаж, Следующий).
- Feastday gifts (addins dao_prc_cp_3 "Feastday Gifts", dao_prc_cp_7 "Feastday
  Pranks", designeritems.erf template names; mod log 2026-11-18 20:55-21:28): the
  DLC gifts are val_im_gift_X (base 109); after GiftItem the item stays in the
  backpack under the same name, moved to the top, without base 109, and the
  backpack count does not drop (puppet, Alistair doll, lute, stick). The DLC has
  matching keepsakes val_im_qck_X (amulet, ball, brandy, doll, flask, horse, lute,
  prayer, rock, soap) and wearables (val_im_arm_shd_twr_mrc, val_im_arm_bot_lgt_ugl,
  val_im_wep_mag_sta_cat, val_im_spc_dog_col_shame, val_arm_shl_pigeon). So this is
  the game's own swap, not a mod fault. Approval +50 per Feastday gift. Item clips
  have no tag field filled in ItemEntry; the agent reads <TokenName>.Tag
  (Item.as reads the same key). HYPOTHESIS: qck items are usable (companion plays
  the lute: val_leliana_music audio in cp_3).
- Specializations (levelup.gfx LevelUp.as, ClassButton.as): attributes scene,
  specializations_mc.Scrollable_mc.iconN (ClassButton: sName, sDescription,
  bSelected, bGrey, sAchievement, nSpecializationAbilityID); click =
  onPressHitArea (spends LevelUp.nSpecializationPoints =
  CharGenCreature.Attributes.38.Total). Grey when not unlocked
  (DAExternalCommands.HasAchievement(sAchievement) false: a trainer or a manual
  opens it), no point, or requirements missing. Before agent v25 these were
  read as plain text and could not be chosen (log 2026-11-17 20:08).
- Store rows (store.gfx StoreItemEntry): no DoubleClickAction; onPressHitArea(
  true) calls Store.StartBuyTransaction / StartSellTransaction; OwnedByStore,
  GetCost() (copper, mark-up applied), IsTooExpensive() (Party.Money.Total).
  Before agent v25 store rows were not recognised as items.
- Active flag (2026-11-19): CCObject byte +0x2C5 = the object is active (in
  play). Proof: (1) the CCObject constructor 0x699670 writes 1 there (0x699BA4);
  (2) 0x698CD0 thiscall(obj, bool) stores its argument there and, when it
  changed, updates the object (vtable 0x154, 0x13C with 1/0): the SetActive
  setter; (3) the script event dispatcher 0x6976B0 returns at once when it is
  0 (inactive objects run no scripts, as the toolset documents); (4) data: the
  area file lot100ar_lothering.are (designerareas.erf, GFF V3.2, CreatureList
  field Active) against the Lothering objdump: all 26 creatures with Active=0
  (outdoor Leliana, refugee ambushers, bears, wolves, hurlocks) read 0, 63 of
  66 with Active=1 read 1; the ones at 0 later are explained by the plot
  (villagers after their scene, Sten's cage copy after hiring, the dog and
  companions parked outside the party at 125,124). Reader:
  tools\gff3.py (GFF V3.2 .are files). DA2 has another mark (see its notebook):
  the analogous CCObject +0x3D4 (0x80000000 from the constructor, DA2 +0x2E4)
  is 0x80000000 for every creature here, so it does not port.
- Target flag (disassembly 2026-11-18): CCObject byte +0x23C, set by vtable slot
  0x134 (0x69B640; CCPlaceable 0x74BDC0) and read by slot 0x138 (0x6951C0;
  CCCreature 0x6A0E70 adds: hostile or +0x7F0 == 0). The Tab target filter
  0x70BFA0 (SelectNextCreatureTargetMessage 0x70EE10) needs it non-zero; the
  constructor 0x699670 sets +0x23C = 0, +0x23D = 1; 0x67CA60 clears it for a list
  of objects and 0x67CB40 sets it back (a scene state). It is NOT a hidden mark
  (log 18:51:54, chantry: 20 of 42 creatures at 0 right after entering, the
  revered mother, priests and guards among them; 0 of 42 at 18:56; Lothering
  89-101 of 111 at 0 at load, 0 seconds later). Interiors use negative world
  coordinates (chantry -37..4).
- Party picker (partypicker.gfx PartyPicker.as, PartyPickerPortrait.as;
  disassembly 2026-11-18): Flash holds only PortraitGroup_mc.Portrait1..4_mc
  (PartyPicker.SelectedPartyMember.N; a click sends
  "GameModeController.UnselectPartyMember N"), CancelButton_mc "Удалить все"
  (ClearPartyPicker), ConfirmButton_mc "Принять" (SubmitPartyChanges), and a
  hover tooltip (PartyPicker.MouseOverName / MouseOverDescription). Candidates
  are chosen in the 3D scene: GameModePartyPicker (vtable 0xB1D31C, 30 slots)
  handler SelectPartyMemberUnderCursorMessage 0x768AE0 raycasts (0x7675B0) into
  the entry array at mode +0x8C..+0x90, 0x34 bytes per entry: +0 creature id, +4
  creature object, +8 state (2 free, 1 chosen), +0x10 locked byte, +0x24 slot;
  skipped while bytes +0xA0/+0xA1 are set; state 2 -> 0x766040(mode, entry)
  thiscall ret 4 (refuses at word +0xA2 >= 4 = chosen count), state 1 ->
  0x7661B0(mode, entry) ret 4; then 0x7658E0(entry). The mod captures the mode
  with vtable thunks like explore/combat ("partypicker=on" in the start log).
- Injuries (portraits.gfx SharedLibrary/CoreStats.as, EffectIcon.as; F10 dump
  2026-11-17): every creature token (GUI.SelectedChar, Party.Members.N,
  Party.PoolMembers.N) has EffectList.N.{AbilityID, RemainingPercent,
  RemainingTime, IsConsideredHostile}; an injury is AbilityID >= 500000
  (EffectIcon.INJURY_ABILITY_ID), row AbilityID - 500000 of table 160
  (_2DA.TABLE_INJURIES), columns NameStrRef hash 846460685, TooltipStrRef
  3395304241, Label 3030163814, Icon 3168647281.
- Placeable actions (disassembly 2026-11-18, cursor code 0x70CAD0 at 0x70CBE3):
  for a placeable (byte +0x14 = 10) the cursor gives action 8 when +0x42C is set
  and CCPlaceable vtable slot 0x100 (0x74C720, thiscall, arg 0 or 1, returns a
  word from the state table at +0x654 with state +0x658) gives a non-zero action
  for 0 or 1. Ids are rows of placeable_interactions.gda (core 2da.erf): 0
  Invalid, 1 Open, 2 Close, 3 Unlock, 4 Destroy, 5 Use, 6 Examine, 7 Disarm, 8
  Flip Cover, 10 Dialog, 11 Loot, 12 Trigger Trap, 13 Topple, 15 Area
  Transition, 16/17 Turn, 18 Repair. Which objects carry which ids: runtime
  proof pending (act= in the log).
- Store screen (store.gfx Store.as, log 17:35): movie file "Store"; tabs All,
  Weapon, Armor, Accessories, Other, Crafting, BuyBack/SellBack (category 7),
  PlotItems; stacks open a PopupLayer "Сколько предметов продать?" with
  Money_mc, Slider_mc (ArrowDown_mc, ArrowUp_mc, SliderNumber_mc "2 / 2"),
  Buttons_mc.Button1_mc "Продать", Button2_mc "Отмена".
- Quest without a marker (log 17:08): lot100pt_sten "Узник кунари" ("talk to the
  revered mother") had no PlotDestination in Lothering (PlotAssist 1 marks only
  explored areas); Lothering's Задания held only "Большой мир" and Доска певчего.
- Equipping into a chosen slot (inventory.gfx patch003, FFDec 2026-11-17):
  double-click sends EquipItem <id> 255 (the game picks the slot, the main
  hand for weapons); a drop on a slot (EquipSlot.EquipItem) and the radial
  "equip alt" send EquipItem <id> <slotId>. Item.EquippableSlots is a bit mask
  (3 = either hand); Item.as lowers it to 1 for a heavy one-hand weapon when
  CreatureUtils.IsDualWieldMaster is false. Backpack items have
  _parent.ListAttributeName containing "Backpack".
- Test design (player, 2026-11-17): the player is blind and cannot walk to a
  place, a person or outdoors without navigation. Ask only for actions done
  on the spot or with features the mod already has.
- Pitfalls met in test 00:05: a clip listed twice under two member names
  (login_mc; the Options tab group also keeps its selected tab in a field), which
  froze Down on a duplicate; the login widget sits off screen at x = -182; open
  picker entries mixed into the rows around them.
- optionsmenu widgets (FFDec decompile of OptionsMenu.as, OptionsUtils.as):
  tabs are StickyButtons; toggles are Behaviour.ToggleButton (state
  SI_ItemSelected, label Label_mc); sliders have SliderValue, UpArrow_mc,
  DownArrow_mc, Value_mc; pickers have PickerButton_mc and build PickerEntry
  buttons when opened. Closing Options calls StartMenu.ShowContents.
- Hidden screens keep their items in the FocusManager: after Credits opened,
  Down moved to the hidden module list (ModuleListAndDescription_mc). StartMenu
  .HideContents calls MovieUtils.HideMovie, which sets _visible = false,
  hitTestDisable and MovieHidden on the parent clip.
- Codex (journal.gfx and notifications.gfx of packages\core\patch\patch003.erf,
  Steam copy, FFDec 2026-11-20, CodexGroup.as / CodexEntry.as /
  CodexGroupButton.as): rows live in _level0.ScrollingCodexList_mc.Scrollable_mc
  .CodexGroupN. A CodexGroup has m_sEntryData (<list>.N), m_nCodexGroup,
  m_bShowingChildren, ShowChildren / HideChildren; its name is <entry>.Name (shown
  in its Entry clip), its progress text "found / total" counts
  <entry>.CodexList.K.Locked == 0; <entry>.Updated marks news. Button_mc is a
  Behaviour.ToggleButton: a push opens (OnButtonAction) or closes
  (OnSecondaryButtonAction). Children_mc holds CodexEntry sticky buttons (rows of
  6, WrapSize 300) with m_sEntryData, m_sResRef, UpdateDescription; they show only
  <entry>.Index as text, the name <entry>.Name is the tooltip; Locked entries are
  Disable()d. Selecting one fills _root.CodexTitle and
  _root.CodexDescription_mc.Scrollable_mc (its TextField is also reachable as
  m_mcTextField: both names were listed, tester log 18:32).
- Notifications (notifications.gfx Alert.as): each alert is an Alert button with
  Type (0 custom, 1 quest, 2 codex, 3 items, 4 level up, 5 money, 6 tactics,
  7 ability, 8 approval, 9 new content, 10 world map, 11 specialization, 12
  connection lost) and Token (catalogue path). Money: <Token>.IntegerArg in copper,
  text LOC_RECEIVED / LOC_LOST + ItemUtils.FormatMoneyString, which puts the
  coins as <img src='ico_gold|ico_silver|ico_copper'> pictures, so the text read
  is "Получено  1  76". Items: only LOC_ITEMS_RECEIVED, no names in the movie
  (what the token holds: HYPOTHESIS until the "items alert" log line).
- Pause sign (floatylayer.gfx FloatyLayer.as): PauseIndicator_mc and
  PauseBorder_mc follow the catalogue value Client.Paused through a token observer
  (intro / outro animations; Client.UserPaused picks outro). Reading
  Client.Paused with GetValue is a HYPOTHESIS until the v35 test.

- Item destroy (inventory.gfx and store.gfx patch003, FFDec 2026-12-04): the radial
  "destroy" (SharedLibrary.ItemEntry: only for a list whose ListAttributeName holds
  "Backpack", disabled unless IsIndestructible is false; Item.as reads <token>.Indestructible)
  and a drop on IconDestroyDropTarget_mc call ItemUtils.PromptDestroyItem(mcItem, id): a
  Popups.ShowDialogBox (LOC_ITEM_DESTROY, LOC_DESTROY / LOC_CANCEL); "Уничтожить" sends
  SendMessageArgs("GUI.SelectedChar.DropItem", id) and plays ST_INV_DESTROY_ITEM.
- Tactics screen (tactics.gfx patch003, FFDec 2026-12-04): Tactics.as (static class),
  TacticRow.as, ConditionPicker.as, ActionPicker.as. Catalogue GUI.SelectedChar.Tactics
  .TacticsList.N.{Enabled, Target, TargetID, Condition, ConditionID, Command, CommandParam,
  CommandItem, ItemName}, .Enabled (whole AI), .PresetType, .PresetIndex, .NumCustomSlots,
  .Dirty; messages RefreshTacticsData, DirtyPreset, ValidateAction, SavePreset, SetBehaviour.
  A row (TacticRow, m_nListOrder, TacticState) holds Number_mc (drag handle), OnOffButton_mc
  (toggle: select = Enabled 1, unselect = 0), ConditionButton_mc (disabled while the rule is
  off), ActionButton_mc (disabled while no target). Rows sit in
  ScrollingTacticsList_mc.Scrollable_mc (ListLayout, GetListChildren sorted by list order;
  masked, never hidden). Condition picker (attached at _root): TargetCategoryTabs_mc
  (first entry "Очистить", then DAExternalCommands.ListTacticTargets), then
  ConditionCategoryTabs_mc (ListTacticBaseConditions; an AutoSelect one sets the condition
  at once), then ConditionsWindow_mc (ListTacticConditions); a choice ends in
  Tactics.PickCondition (row refreshed in place). Action picker: ActionCategoryTabs_mc, then
  ActionsWindow_mc (abilities, modes, items or a rule to jump to); Tactics.PickAction ends in
  TacticList.RefreshList (every row rebuilt, new clip names). Entries are PickerEntry sticky
  buttons: a click on the selected one calls only OnSecondaryButtonAction (unset). Overlay_mc
  click = Tactics.CancelPick. Drag of a row: ChangeRowOrder(row, newIndex) per step, then
  InvalidateTacticJumps(start, stop) and CommitRowStateChanges. Mod log 2026-11-24 18:35
  (DAOAccess.old.log): the screen read 28 items, a rule as "1", "Свое: Атакован
  дальнобойным оружием", "Включить/выключить это правило, флажок, отмечен", "Активировать:
  Укрытие щитом"; the condition and action pickers were never opened.

- Locks (2026-12-04, Ghidra on DAOrigins.unpacked.exe, 2da.erf, placeable_core.ncs from
  designerscripts.rim): the cursor code 0x70CDA0 asks 0x6A8860(creature, placeable) and
  shows disabled_unlock.cur (cursor table 0x4158C0 index 14; unlock.cur 64) with the
  placeable_interactions.gda DisabledStrRef 380377 "Can't unlock" when it says no (tooltip
  builder 0x74C760 picks StrRef or DisabledStrRef / DisabledLabel by that flag). Its
  creature: 0x5D5CC0 = 0x5D58C0(app, [[0xC327EC]+0xD0]+0x5C), the controlled character.
  For a first action other than 3 Unlock it says yes. For Unlock: yes when placeable +0x5E4
  (KeyRequired, COMMAND_GETPLACEABLEKEYREQUIRED 0x65F080) is 0, +0x5E0 (PickLockLevel,
  0x65F1C0) < 10000 and 0x71BEC0([creature+0x7D0], 4020, 0) (ability 4020 HIDDEN_ROGUE,
  ABI_base.gda; GetHasAbility 0x669AB0 makes the same call); else yes when
  0x7613A0([creature+0xBFC], placeable+0x574) finds an inventory item with the key tag.
  The script then decides: placeable_core.ncs calls GETPLACEABLEPICKLOCKLEVEL,
  GETPLACEABLEKEYREQUIRED, GETPLACEABLEKEYTAG, logs "nLockLevel = " / "Final Value = ",
  shows UI message 18 "Unlocked" + sound PickLockSuccess, 30 "Key Required", or 29
  "Insufficient Skill" + PickLockFailure (ui_messages.gda; Russian 376642 "Открыто",
  376653 "Нужен ключ"). In the tester's log 7 picks by Leliana each gave the floating text
  "Открыто" (style 4) and the key commodes "Вы воспользовались ключом."; the 8 Redcliffe
  failures of 0.4.0 gave no floating text in the log. Proven 2026-12-06 (tester log, 0.5.0):
  a failed pick shows the floating text "Не хватает умения" (style 0), for the hero and for
  Leliana alike, while the scanner said "можно вскрыть": the cursor check above does not
  weigh skill against PickLockLevel.
- Pick formula (2026-12-06, placeable_core.ncs from designerscripts.rim disassembled with
  games\dao\tools\ncsdis.py, offsets 22680-23003 and 45465-45991): the script tries a
  pick only with PickLockLevel < 1000, no key required and ability 4020; "Final Value" =
  max(Cunning total - 10, 0) + 10 * rank; success when it is >= PickLockLevel. Cunning =
  property 5 (properties.gda row 5 Cunning), read by engine routine 738 with value type
  1; type 1 = total (scripts use 7/8 health and mana with 1, 2, 3 and willpower and
  constitution only with 2 when rebuilding maximums, level 15 only with 1). Rank = 4..1
  for the highest of abilities 100004..100001 (ABI_base.gda: IMPROVED_LOCKPICKING,
  IMPROVED_DISARM_TRAP, MASTER_LOCKPICKING, MASTER_DISARM_TRAP, the Lockpicking skill's
  four ranks), via the same HasAbility call as 4020. Helper 12704 = max of two floats.
  The GUI gives the same value: Objects.<id>.Attributes.5.Total (Leliana 21, base 17,
  dev server val, 2026-12-06). Redcliffe lock levels (area files): village chests 20 and
  40, cottage arl180 40, Wilhelm's 30, general store 50, Dwyn's and Kaitlyn's upstairs
  chests 10000 (key or story only).

## Game folder changes

Added (deleting them returns the game to normal; nothing was replaced):

- Steam folder F:\SteamLibrary\steamapps\common\Dragon Age Ultimate Edition,
  added 2026-11-20 by deploy.ps1 (player approved): bin_ship\dinput8.dll
  (Ultimate ASI Loader 9.7.4 x86) and bin_ship\scripts\ with DAOAccess.asi and
  DAOAccess\ (prism.dll, daoaccess.gfx, third-party\prism\mpl-2.0.txt, NOTICE);
  DAOAccess.log appears at the first start. The mod files and the LAA exe of the
  old GOG folder went away with that folder.
- The Documents files below stay from the GOG time and are used by the Steam
  copy too (same Documents\BioWare\Dragon Age folder; the game ran there
  2026-11-20 and rewrote DragonAge.ini, addins.xml, offers.xml).
- %USERPROFILE%\Documents\BioWare\Dragon Age\packages\core\override\daoaccess.gfx
  (our Flash agent; the folder already held the player's own "enpy" folder,
  left untouched)
- ...\packages\core\override\deathblow_all\creatureranks.gda (2026-11-17,
  player asked for "deathblow always"): the game's own creatureranks.gda
  (core\data\2da.erf) with fDeathblow set to 1.0 for Critter, Normal,
  Lieutenant, One-Hit Kill, Weak normal (were 0.2, 0.2, 0.75, 0.2, 0.2).
  Same idea as Nexus mod 220 "Deathblow All", which could not be downloaded
  (Nexus bot check; Chrome extension not connected). Copy kept in
  tools\creatureranks_deathblow_all.gda. Delete the folder to undo.
- ...\packages\core\override\random_encounters_always\ (2026-11-17, player
  chose "always" and Denerim too): rand_forest, rand_highway, rand_plains,
  rand_denerim .gda from core\data\2da.erf with TriggerChance 100 for every
  non-repeatable row (Repeat 0); MERCHANT (Repeat 1, Tegrin) and Denerim
  STEALING_2 left as they were. Plot conditions untouched. Copies in
  tools\random_encounters_always\. Delete the folder to undo.

- Skip the Fade 1.5 (Nexus 816), added 2026-11-25 DISABLED (player's choice:
  play the Fade, switch it on only if stuck). Installed by hand the way
  DAUpdater does (no window for the player): Contents of the .dazip copied to
  ...\Dragon Age\AddIns\Skip_Fade\ (core\data\Skip_Fade_modcore.erf,
  module\data\Skip_Fade_module.erf) and ...\packages\core\data\Skip_Fade_package.erf
  (SHA-256 equal to the dazip's), and its Manifest AddInItem appended to
  Settings\addins.xml with Enabled="0" and a Russian ru-ru title "Пропуск Тени"
  and description. Switch on: Enabled="1" in that item (game closed) or the
  game's DLC menu (prccontentmanager.gfx: checkbox EnableStatus_Checkbox and
  button bu_Enable; NOT yet tried with our reader). Then load a save. Undo:
  delete the AddInItem and the files. Backup before it: Documents\BioWare\
  Dragon Age backup 2026-11-25 before mods (Characters, addins.xml).
- Expanded Inventory 1.1 (jwv_expandinv, Nexus 23), installed 2026-11-25 02:18
  by the player himself with DAUpdater (bin_ship\DAUpdater.exe) under NVDA:
  AddIns\jwv_expandinv\ and packages\core\data\jwv_expandinv_package.erf, entry
  in addins.xml Enabled="1". DAUpdater kept the Skip_Fade entry (still
  Enabled="0", Russian title intact). Copy of addins.xml from just before:
  backup folder above, addins.with-skipfade.xml.
- 2026-11-25, player said "ставь" for the rest of the safe list (game closed):
  - ...\override\dains_fixes\ (58 files, flat): Dain's Fixes 5.0.4 "0. Core"
    without the .xls templates, plus QoL modules Autoloot kills, Autoloot
    containers (placeable_core.ncs), Display received items (floaty text,
    rcvitem_opts: colour 65280, 2.0 s), Helpful party members - unlock and -
    disarm. Files shared by modules are byte-identical (engineevents_use.gda,
    eventmanager_use.gda), checked before copying; no name clash with the rest
    of override. Options in dfopts_*.gda are on (1). Only English text in them:
    "Inventory Full" (autoloot_handler.ncs). Not installed: "1. Fixes", Tweaks
    (Random encounter frequency would undo random_encounters_always), Cosmetic.
    Undo: delete the folder.
  - Summoning Portal (denl_partyportal) and Character Respec 1.6
    (WRK_RESPEC_MOD), installed the DAUpdater way by Claude: Contents into
    Documents\...\AddIns and packages\core\data, Manifest items appended to
    addins.xml Enabled="1" (24 items now). Portal: item denl_portal added to the
    inventory on module load (its name and description are inline English in
    the .uti). Respec: a creature "Ворон" (wrk_respec_vendor_npc) spawned by
    script in the party camp (next to the fallen tree), the King's Camp at
    Ostagar, Flemeth's hut, Lothering, Redcliffe square, Denerim market, the
    Dalish camp, the Circle docks and the Frostback pass; it gives one
    wrk_potion_respec at a time; drinking asks a yes/no popup.
  - ...\override\mods_ru\: Russian talk tables made by
    games\dao\data\mods_ru\translate.py with games\dao\tools\tlkwrite.py (keeps
    the source file's layout; round trip of all three tables proven equal):
    denl_partyportal, wrk_respec_mod_c, wrk_respec_mod, each _ru-ru and
    _ru-ru_f. HYPOTHESIS until seen in the game: the game finds addin talk
    tables in override the way it finds ENPY's DLC ones.
- Russian text, added 2026-11-20 (player approved), copies of the ENPY files in
  Documents\...\override\enpy: ...\Dragon Age Ultimate Edition\packages\core\data\
  talktables\core_ru-ru.tlk and core_ru-ru_f.tlk, packages\core_ep1\data\talktables\
  core_ep1_ru-ru.tlk and _f, modules\single player\data\talktables\
  singleplayer_ru-ru.tlk and _f. Nothing replaced; delete them to undo.
  Player's personal backup (2026-11-20 evening, on request): %USERPROFILE%\Documents\
  Русификация Dragon Age Origins (ENPY).zip, 62 MB, 221 files: 1-Dokumenty-override\enpy
  (the whole override\enpy folder), 2-Papka-igry (these six talk tables) and
  Инструкция.txt (steps, Locale=ru-ru, ENPY link and terms). Never publish or ship
  it (ENPY terms, root NOTEBOOK.md Decisions).

Changed:

- ...\Dragon Age Ultimate Edition\bin_ship\DAOrigins.exe replaced 2026-11-20 (player
  approved, after the camp test showed 1965 of 2047 MB used) by the Steamless copy
  with LAA: games\dao\tools\make_laa_exe.py on games\dao\work\DAOrigins.unpacked.exe
  (security directory that pointed past the end cleared, Characteristics 0x102 ->
  0x122, checksum 0x9cae6d; 8 bytes differ from the Steamless copy), 10 217 312
  bytes, SHA-256 b74dca7a1b1b69f9242d94afb47b2f67e8c655df89914352cca7d31f76dd8f45,
  entry 0x4e3024 in .text (so the installer sees it as not wrapped, LAA on). The
  Steam original is bin_ship\DAOrigins.exe.before-laa (SHA-256 400c2c9e...47bd).
  Undo: copy it back, or Steam "Verify integrity of game files"; a Steam update
  also brings the wrapped exe back (the mod still works, only 2 GB again).
  Since installer 1.2 the installer makes this same file (byte for byte, SHA-256
  b74dca7a...8f45) for any Steam player who agrees: root NOTEBOOK.md, Decisions, LAA.
  Proven 2026-11-20 13:43: it starts from the Steam launch option, the mod loads,
  memory line "used 1973 of 4095 MB address space, largest free 2046 MB".

Changed (settings, not game files):

- %USERPROFILE%\Documents\BioWare\Dragon Age\Settings\DragonAge.ini: Locale=en-us
  -> Locale=ru-ru (2026-11-20, player approved; VOLanguage=en-us kept), to use the
  ENPY Russian text in override\enpy. Backup DragonAge.ini.before-ru next to it.
  Undo: set Locale=en-us again.

- Steam launch options of app 47810 (2026-11-20 13:07, player approved): Steam
  closed with steam.exe -shutdown, then "LaunchOptions" added to the block
  UserLocalConfigStore\Software\valve\Steam\apps\47810 of
  C:\Program Files (x86)\Steam\userdata\<the player's Steam id>\config\localconfig.vdf
  (value: the bin_ship\DAOrigins.exe path in quotes, then %command%), Steam
  started again. Backup localconfig.vdf.before-access next to it. Undo: clear the
  field in Steam, game properties, General, Launch options.
  Since installer 1.4 the installer does the same for any Steam player who agrees
  (root NOTEBOOK.md, Decisions, launch option).
  Proven with the real Steam 2026-11-20 21:50 (Claude had removed the line
  first; installer 1.4 wrote it back, closing and reopening Steam; root NOTEBOOK.md
  Test log).

- %USERPROFILE%\Documents\BioWare\Dragon Age\Settings\KeyBindings.ini:
  ZoomIn_1 and ZoomOut_1 (were Keyboard::Button_Next / Button_Prior) set to
  (UNASSIGNED) on 2026-11-17. Original kept as KeyBindings.ini.before-daoaccess.

## Puzzle map

Places that are not walk / talk / fight, found 2026-11-20 by listing every
resource name in every .erf/.rim of the install (tools\listall.py, ERF V2.0 and V3.0 names)
and reading the flag names of the plot files (.plo, GFF V4.0, UTF-16 strings).
Plot flags are proven; how each puzzle plays is from memory of the game, a
HYPOTHESIS until seen in a log or a video. Area codes are .are names.

- Main campaign, mandatory:
  - Circle Tower Fade, cir300-cir362 (Broken Circle): plt_cir300pt_shapeshifting
    (forms mouse, spirit, burning man, golem) and plt_cir300pt_fade_portal (islands
    Raw Fade, Burning Tower, Darkspawn Invasion, Mage Asunder, Templar's Nightmare,
    Weisshaupt, three green portals, Sloth Demon). The biggest risk: a maze of
    islands, each passage needs a given form. Needs scanner names for portals,
    mouse holes, burning doors and a "current form" line.
    Read from the files 2026-11-24 (scratch tools tlk.py, gff4.py, aredump.py,
    names.py: .are placed objects, .utp templates, .plo journal texts, Russian talk
    tables): islands cir300 Глубокая Тень (Raw Fade, hub), cir310 Горящая Башня,
    cir320 Нашествие порождений тьмы, cir330 Маг на той стороне, cir340 Кошмар
    храмовника, cir350 Вейсхаупт, cir360 the Sloth demon, cir361-370 companions'
    dreams. Forms and where they come from (plot texts): mouse from the mouse
    (cir300pt_raw_fade RAW_FADE_MOUSE_FORM_ACQUIRED), spirit from the templar spirit
    of the Darkspawn Invasion, "огненное создание" (fire) from the templar of the
    Burning Tower, golem from the cursed mage of Mage Asunder. Abilities "Принятие
    формы: дух / огненное создание / голем" (core talk table 337477-337482).
    Passages: 35 "Мышиная нора" (cir000ip_fade_mouse_hole), 9 "Дверь для духов"
    (spirit_portal), 11 "Тяжелая дверь" (golem_door), 21 "Теневой пьедестал"
    (island travel), 18 "Теневой портал" (Raw Fade), 91 fire bases (not usable,
    no name); pairs by tag _a / _b (3 ends without a partner in the same area).
    The journal texts of these plots already say what to do ("Преодолеть
    укрепленную дверь ... не боитесь огня"), and the mod reads the journal (Delete).
    Still to check in the game: names and usable flags live, whether the quickbar
    poll says the form ("Включено: Принятие формы: ..."), the pedestal's menu.
- Gauntlet, urn230ar_the_gauntlet (Urn of Sacred Ashes): riddles in dialogue
    (RIDDLE_OPEN_RIGHT_DOOR / WRONG_DOOR, wrong answer = a fight), the bridge
    (plt_urn230pt_bridge: GHOST_TILE_APPEARS, SOLID_TILE_APPEARS, PLAYER_FELL;
    12 triggers urn230tr_bridge_switch_01-12, urn230ip_bridge_puzzle.dlg,
    urn230_party_bridge_help.dlg), the fire (EQUIPMENT_REMOVED, PC_PAST_THE_FIRE:
    take off all gear). The bridge is the second biggest risk.
  - Haven temple, urn200: plt_urn200pt_brazier (use a pearl or a taper on a
    brazier): an item use, low risk.
  - Ortan Thaig, orz530: plt_orz530pt_statpuzzle (3 doors, 3 traps, solved):
    medium risk, layout unknown.
- Origin stories (only one runs): Dwarf Noble, bdn210ar_thaig_chamber:
  plt_bdn210pt_shield_puzzle (3 floor plates, CAN_USE_RING). Dalish Elf,
  bed110ar_elven_ruins: mirror, pressure plate, statue room (traps, low risk).
- Awakening: Blackmarsh Fade stb200: plt_stb200pt_stone_puzzle (6 stones in a
  sequence, STB_PUZZLE_SEQUENCE_STONE_1-6_CORRECT): high risk if the order is shown
  only by visuals. Vigil's Keep deep roads vgk320/vgk330: puzzle pieces a-d, Korth
  statue, runestone, barrier switch. Wending Wood trp100: 8 statues to find
  (plt_trp100pt_statues). Silverite mine trp200, Kal'Hirol ltl*: levers.
- DLC: Golems of Amgarrak (gib: phased creatures, fin switch, levers), Witch Hunt
  (str: mirror shards, str510 mirror, door switch, statue), Leliana's Song (lel220:
  three gate levers). Not checked inside yet.
- Next: the plan is in NOTEBOOK.md, Puzzle plan (prepare from files, check on the
  spot, Circle Tower Fade first).

## Pitfalls

- Location guide routes: the shortest route by the index's exits may cross a locked or story-inactive door; ExitToward and reachcheck.py now go round the exits in the V lines (tools\exitflags.py), so rerun exitflags.py whenever a location is added (2026-11-30 review).
- locguide.txt aliases are one map for the Python tools: never give one alias two plots (the tools now stop on it).

What went wrong and how to avoid it.

- The engine detector picked redist\PhysX_...exe as the main exe. The real game
  is bin_ship\DAOrigins.exe.

- Scripted play (2026-11-24): never send Shift+Tab to a Steam game (opens the
  Steam overlay; the mod's "previous widget" key has the same conflict for the
  player); a key script must check the game window is in front before every key
  (an Escape that reached Claude's window stopped the session for 5 hours).
- Autowalk stuck at a locked door (player's report 2026-11-24, Circle Tower level
  2, cir210ar_tower_level_2, log 18:58-19:00): every walk out of the inner hall
  (stairs up, Маг крови, Записка ученика, Сундук Ирвинга, a rage abomination)
  ended beside the door at (-19.9, 6.2) and the party stood still ("Остановился",
  order repeated). From the .are file: that door is genip_door_tev_lrg_r, Plot=1,
  not Useable, PickLock 10000, InitialState 1 (a story door locked for good), so
  the scanner never lists it. HYPOTHESIS: the game's path planner routes through
  doors (it opens closed ones on the way) and so also through this locked one.
  Doors of the level (RoomID1/RoomID2 of the .are): ring west/south 3298 has the
  locked door to the inner hall, 22318 (-28.8,-8.5) open, 22300 (-21.9,20.6)
  closed, 22327 (-7,-29.2) closed to Irving's room 9535; ring north/east 3297 has
  22303 (28.8,9) open, 22301 shambling door (20.6,21.7) closed, 22302 (-8.6,28.8)
  InitialState 5, not in the scanner. Stairs up: cir210ip_to_level_3 (5.2,-16.4),
  arrival point (5.9,-24.4). Route (walkthrough gamerguides.com "second floor"
  matched against the .are, 2026-11-24 late; not yet walked in our game): from
  the inner hall (arrival (-3.1,8.1), Owain (-6,-8.6)) the ONLY way out is EAST,
  where two cir210ip_barrier placeables stand at (25.1..26.3, 0.1); the
  encounter trigger is at (20.6,-5.7) and the three blood mages at (40,-7) must
  die to lift it. Then the ring in order: east (Bel's cache, Banastor scroll),
  north-east shambling corpses, north Godwin's closet, north-west blood mages and
  abomination, west, south-west toppled statue, south Irving's office, stairs up.
  The scanner lists neither barrier, so the player had nothing to walk to and
  every target routed through the locked west door.
- "Путь закрыт" can come with no movement at all (log 2026-11-24 20:42-20:43:
  "Иду" then "Путь закрыт" 3.5 s later, the hero already beside the locked door):
  the message is right that the way is shut but hides that the real exit is
  elsewhere.

## Backlog (not urgent)

- Found 2026-11-24 while playing (not fixed):
  - Steam overlay: Shift+Tab (the mod's previous widget) opens the Steam overlay
    when it is on; offer another key or tell players to turn the overlay off.
  - Camp: two exits "Карта мира" (14440 works, 14442 at 9 m: the hero walks there
    and nothing happens); the same pair on the road encounters.
  - Combat: style 0 floaties (every enemy ability: "Вытягивание жизни",
    "Отводящая порча") queue up and delay health and kill news.
  - "Отряд держит позицию" / "снова следует" spoken in a burst when the game
    window loses and regains focus; hold is on in the saves (H every load).
  - Home in a fight after the hero falls still says "Моё здоровье 0%" for him.
  - Level-up: branch headings ("Воин") take a key press of their own.
  - Random encounter "Вероломный путь" (ghosts, Большой призрак) on the way to
    Lake Calenhad wiped the level 6 party four times on easy (DifficultyLevel=0),
    from Redcliffe and from camp; the tower could not be reached.

- Found in the log of 2026-11-21/22 (test log), offered to the player 2026-11-22,
  not chosen yet:
  - item tooltips (describe, inventory and containers) run name, type and
    properties together: "Серебряное кольцоКольцо", "Клобук ученикаМатерчатый
    шлем  +5 к психической устойчивости" (14 of 31 describe lines);
  - the achievement popup GUIAchievementUnlocked reads "без подписи" (radio item
    _level0.Achievement_mc.AchievementWindow_mc);
  - chargen appearance: slider arrows ...SliderGroup_mc.subentry_mN.ArrowDown_mc
    read "без подписи".

- Menu opening delay (player, 2026-11-17: about a second on every menu). Log:
  movie new -> screen took 2 s (identity check waited 1 s, agent readiness
  checked 1 s after loadMovie). Fixed 23:00, proven in test 23:30: identity checked
  every 50 ms until _root.Filename is known (or 1 s), agent readiness polled
  every frame (next URL still after 1 s), young movies (< 1.5 s) scanned
  every 100 ms and announced when two scans give the same count; log line
  "movie ... identified after N ms". Check "movie new" -> "screen" times.

- Reinforcements (player idea, 2026-11-17: the war should feel big, many
  enemies, not smarter ones): when a fight starts, spawn extra hostile
  creatures of the same kinds near the enemies, through the engine's own
  create-object path. Needs research (the creation function, templates of the
  creatures in the fight). Only after the crashes are settled: more creatures
  means more memory. No ready Nexus mod does this (search 2026-11-17); the
  nearest are Climax Army Enhanced (5513, final battle) and Redcliffe Better
  Siege (510).

## Open questions

- Gift kinds in the inventory (player 2026-11-26: "позже сделаем"). Facts read that night:
  gift templates in designeritems.erf (core and single player) carry VarTable
  APP_ITEM_MOTIVATION = motivations.gda row (1 животные, 2 вера, 3 слава, 4 добро, 5 жадность,
  6 честь, 7 знания, 8 удовольствие, 9 власть); "Роза Орлея" (core tlk 359242) is
  gen_im_gift_book2, BaseItem 109, motivation 4, Plot 0: an ordinary gift. Special gifts with
  their own scene have motivation 0 (gen_im_gift_alistair_amulet, _alistair_rose (Plot 1,
  base 50), armband, bracer, brclet, cake, dalish_gloves, dogbone...). Which motivations each
  companion values lives in the scripts (no table found: follower .utc have no such var).
  Plan: an offline index (tag -> motivation or "особый для X") read into the inventory line
  ("Роза Орлея, подарок, добро"). Leliana gave +6 for "Амулет Церкви" then +1 for the rose
  (04:07): diminishing returns or a weaker motivation, NOT settled.

- Crashes (2026-11-17, Windows event log, all access violations inside
  DAOrigins.exe on a null pointer): 20:33 at 0x53CC40 (getter mov eax,[ecx+0xC],
  level-up screen), 20:45 and 20:46 at 0x86883C (right after "Продолжить", save
  loading; the third try loaded), 21:54 at 0x874AB7 (render-state setter,
  mov edx,[ecx] with ecx = [this+0x48]; walking 284 m across Ostagar, 114
  objects). Cause proven by the memory log of the session 22:21-22:50 (LAA
  on): the game used 2035-2069 MB of address space (private about 1450 MB) in
  Ostagar and the Korcari Wilds, above the old 2048 MB limit; no crash. LAA
  set 22:20; the mod now logs "memory: used X of Y MB address space, largest
  free, private" every 30 s and "CRASH ..." lines (address, registers, exe and
  MOD+offset words on the stack) from an unhandled-exception filter. Next crash:
  read those lines first; a MOD+ word near the top means our code is involved.
- Logitech GamePanel support (PCGamingWiki): the game may already push the
  selected character's name, health and mana to an outside API. HYPOTHESIS, a
  possible cheap data source; settle by finding the LCD code in the exe.
- Plain screen text (titles, descriptions, dialogue) is not read yet; the agent
  lists only widgets.

## Test log

One line per in-game test: date, what was tested, result.

- 2026-12-19, tester log (testers logs\DAOAccess-2026-12-19-honnleath.log, 5.1 MB, 2026-12-18 23:17 -
  12-19 02:06, build Dec 10 21:35, party Алистер / Винн / Зевран, hero Келарриан). Complaint: a quest
  in the place where Shale is woken. 01:51-02:06 in Погреб Вильгельма every walk to Китти, Амалия and
  the plates said "Сейчас не дойти ... магический барьер"; about 15 minutes of searching, then saved
  and quit. Fixed (Stages, Wilhelm's Cellar barrier).

- 2026-12-10 20:56-21:12 (Claude through the dev server in the player's running game, Redcliffe night
  first wave, build of 20:55 hot reloaded): "targets" read every enemy's target and allies'
  attackers (knight 69029 "атакующих: 2"); "defend 69029" ordered Alistair, Wynne, Leliana; the
  player unpaused 7 s: both attackers died, no crash. Ally warnings and the keys NOT tested yet.

- 2026-12-10, tester log (Desktop\soft\123\test\DAOAccess.log, 11.6 MB, 2026-12-04..12-10, release
  0.5.2 = build Dec 7 20:15, party Morrigan / Alistair / Келарриан). Complaint: cannot save every key
  person in the Redcliffe night battle. No crash, no exception; only 2 "Scan failed" (inventory,
  abilities). Night area arl101ar_redcliffe_night entered 12 times, party wiped 5 times. Murdock
  died in all 5 runs that reached it (arl100pt_siege:5 MURDOCK_DIED_IN_SIEGE, set by
  arl100cr_village_defender.ncs on death: a real combat death, no immortality); also Tomas (8),
  Lloyd (10), militia 1-5, drunks, once Perth (6). Run 2026-12-10 17:00: second wave (siege:23)
  17:00:38, "Шаг выполнен" 17:00:42, walk started 17:01:08, arrived at militia_1 (the game's marker)
  17:01:29 with Murdock still 34 m further down; militia_3 died 17:01:48, Murdock 17:02:04, the hero
  reached his body 17:02:22. Cause: the night2 step leads to the marked militiaman, not to the square
  where Murdock and Tomas fight, and nothing tells the player an ally is hurt. Offered to the player:
  night2 to Murdock, ally health in the scanner and a warning when a named ally is badly hurt.
  The same folder holds A11y.zip: a Baldur's Gate 3 mod (Script Extender Lua), not this project.

- 2026-12-07 20:11-20:13 (player, build Dec 7 20:05, Windmill fixes): Redcliffe village, End to
  the windmill: "nav grids (by room, hero room 64143)", route 19 legs ("в обход, путь 188 м"),
  arrived and entered. Windmill: "by room, hero room 65082", the hatch no longer in "nav doors";
  crate 11 m, route 3 legs, arrived, "Обыскиваю", the container opened (a love letter, the
  codex entry "Незавершенная переписка"); End to "Деревня" 3 legs, arrived, went out. No
  "не дойти", no "Ничего не произошло", no "by position", no exception. Proven.

- 2026-12-07, tester log (same file, now 1.3 MB; new parts: 2026-12-06 13:46-16:28 idle in
  the main menu, then 2026-12-07 13:51-13:54 on release 0.5.1, build Dec 6 20:11, agent v43,
  a save in the Redcliffe windmill arl190ar_windmill, layout lak109d). No crash, no exception,
  no "без подписи", no "undefined". Proven working: "not in play props left out: 15" in
  Redcliffe (the 0.5.1 scanner fix). Wrong:
  - The crate loot:20157 (tag liteip_rogue_lettercrate, .utp EventScript
    liteip_rogue_letterchest, PickLock 30, Plot 1) "не дойти, путь перекрывает: дверь" 10 times;
    the blocker is 20156 arl190ip_door_dungeon, SHUT, in the windmill itself (.are: door at
    -0.4 -1.8, waypoint arl190wp_from_dungeon at -2.2 -5.1, so HYPOTHESIS: a floor hatch).
    The tester walked past it by hand to 9 m and Enter sent action 8 three times: "Обыскиваю",
    then "Ничего не произошло" each time. Why the game did nothing: unsettled (HYPOTHESIS: the
    crate is for a rogue side quest not taken yet, or the game's own walk could not reach it).
  - End to the exit "Деревня" 20155 (the village door, 3.9 -15.0): 1-leg route, the hero stood
    still ("walk stopped at 12.424780 m" repeated); a 2-leg route via (1.8,-0.7) took the hero
    from 15 m to 22.6 m at (5.3,7.6), repeat orders went out with z 0.000 (first 0.696), then
    "Дальше не пройти"; later the hero stood at (-2.8,15.0) and (-11.0,24.1), "no grid ... walking
    straight", stopped at 31 and 42 m with the companions 28-30 m away. Settled the same day
    from the code: the grid was picked by position (biggest grid with ground), and the
    windmill shares coordinates with other houses of the area list, so routes were planned
    on another room's grid; the "no grid" lines were "no free cell near the hero" on that
    grid. The hatch was a wall in the mod only. Fixed: Stages, Windmill fixes 2026-12-07.
- 2026-12-06, tester log (player's copy, not in git: Desktop\soft\123\test\DAOAccess.log,
  1 MB, release 0.5.0 build Dec 4 21:12, agent v43; play 2026-12-04 23:35-23:50 and
  2026-12-06 13:12-13:46, Redcliffe chantry, village, Kaitlyn's house, a cottage, the
  windmill). No crash, no exception, no "без подписи", no "undefined"; "agent: lost ...
  reloading" 5 times, each recovered at once.
  - Proven working: item destroy (Delete, the game's question, "Уничтожить", the item
    gone: "Маленький треснувший ледяной кристалл"); tactics read as rows ("Правило 1 из 4.
    Условие: ...", Up/Down rule to rule, Left/Right to the action, "Тактика персонажа
    включена", preset picker changed to "Лучник"; condition/action pickers NOT opened);
    lock words in the scanner ("можно вскрыть" / "вскрыть может разбойник" / "нужен ключ",
    changing with the selected character); chest 19304 opened by Leliana ("Открыто");
    use watch: "notice", "screen", "object changed" ended it correctly; Navigation v1 routes
    up to 16 legs arrived; "far: walk first" then use on arrival.
  - Wrong: (1) the cottage chest loot:20134 said "заперто, можно вскрыть" with Leliana, 3
    picks each gave "Не хватает умения" (see Proven facts, Locks); (2) Kaitlyn's house
    arl140: the exit "Деревня" 14 m "Сейчас не дойти ... Путь перекрывает: дверь" twice;
    the blocker was 20156 arl190ip_door_dungeon, a door of the windmill (another room of the
    area list at the same local coordinates). nav.cpp GatherBlockers takes shut doors of
    every room (the same 9 everywhere: 19256 19258 19263 19283 19284 19285 19780 19959
    20156), the scanner's OtherRoomEntry filter is not applied there; the tester walked
    closer by hand and Enter worked. Windmill crate loot:20157 unreachable twice, border
    blockers 20156 (its own room) and 19780 (Denerim, foreign): unsettled until (2) is fixed.
    (3) Redcliffe village props: "Мешок" 19270 19268 19269, "Деревянный ящик" 19267 19274,
    "Кузнечный молот" 19272, "Гора шкур" 19271, "Костер" 19266: Enter, "Ничего не
    произошло" each (the watch did its job); 19274 tried 4 times, 19270 twice. Settled the
    same day: all are not in play (+0x2C5 0, area file Active 0); the scanner kept usable
    objects not in play. Fixed for all three (Stages, Tester fixes 2026-12-06).
- 2026-12-04, tester log (player's copy, not in git: Desktop\soft\123\test\DAOAccess.log,
  29 MB, play 2026-11-22..12-04, release 0.3.1 then 0.4.0, agent v38/v41; the setup.log
  beside it belongs to another game's installer). No crash, no exception, no stall over 3 s.
  Compared with the current branch:
  - Still wrong before today, fixed today (agent v43, built, deployed, NOT tested):
    tactics AIOnOffButton_mc read "без подписи, флажок" 314 times (now "Тактика персонажа
    включена / выключена"); after Enter on a rule's action the cursor stayed in the rules,
    the action picker's second column (ActionsWindow_mc) was never reached (35 lines of the
    first column, 0 of the second); the tester pressed a rule number (drag handle) and left
    a DraggedRow proxy pressed 5 times (Number_mc now skipped); journal QuestGroup Button_mc
    "без подписи, флажок" 38 times (now kind group "<name>, развёрнуто / свёрнуто"); world map
    Nav_mc.ToggleMapButton_mc "без подписи" 10 (now "Другая карта: <name>"); store
    PlotItemsTab_mc "без подписи, вкладка, недоступно" 7 (now skipped); floating texts
    "undefined" spoken 13 times (now not spoken). Tactics picker clips are named "null"
    (attachMovie with no name): paths _level0.null.<column>; eval and the column match work.
  - Already fixed in the branch before today: a conversation line spoken twice (queue, then
    "replaced" with interrupt) 837 times (SaidRecently, Fixes v12); the death screen cursor
    on "Выход" 8 times (Resume_mc); world map "сейчас отсюда не отправиться" after a press 2
    (В пути); the passive FloatyLayer "undefined" 4; walks: 485 orders, 349 arrivals, 72
    stops, no path routes at all ("nav: route" 0: Navigation v1 came after 0.4.0).
  - Not a mod fault: Down pressed on a one-item conversation line (voiced line still
    playing) repeated it 56 times; "<ability>: недоступно" on the quickbar (cooldowns).
  - Not handled yet: GUIAchievementUnlocked "без подписи" (6).
  - Redcliffe village chantry ("Деревенская церковь", 2026-12-04 00:42-00:47; the tester
    said many objects there would not respond). Walks arrived each time (old navigation, short
    distances). What failed: locked chests loot:20134 (5 presses) and loot:19878 (3), all
    "Заперто, пробую открыть" with Leliana selected 4 times and the hero 1, no floating text
    and no screen after any of them; the crate loot:19776 (act 11, "Обыскиваю", 3 presses)
    opened no container screen; the bookshelf object:20135 (act 6, "Осматриваю", 5 presses)
    gave nothing; two "Потайной люк" are locked. In Lothering the same steps worked: Leliana
    selected, 7 chests opened on the first press with the floating text "Открыто"; two commodes
    took a key ("Вы воспользовались ключом."). So the fault is silence, not navigation: when
    the game does nothing the mod says nothing after its own verb. HYPOTHESIS: those locks are
    above Leliana's skill (the game has "Недостаточно навыка"/"Нужен ключ" texts, but none was
    shown); the crate may be empty or not usable now. Answered by Locks and silent objects v1 (Stages), NOT tested.
- 2026-11-18 20:53-21:41: camp inventory with agent v27. Gifts given by Enter
  worked (Алистер, Морриган, Лелиана +50 each). Player: given gifts still read in
  the backpack; the log shows the Feastday DLC swapping each one for a same-named
  keepsake. Marked in agent v28. Party picker proven 21:37 (Enter added 7330,
  15166, 17807: "4 chosen", hero 130 locked). Injuries proven 21:40 ("Айдан
  получает травму: Треснувший череп", then "Айдан: травмы вылечены"; the name
  came from 2DA 160 NameStrRef in the Minimap movie).

- 2026-11-18 19:24: save loaded inside the Lothering chantry, categories v8.
  Scanner showed only the two companions and the exit: the object walk stopped
  at the id gap (party up to 7330, chantry 16927+). Earlier visit 18:51 had also
  hidden the revered mother and priests through the +0x23C filter. Both fixed
  19:35 (see Store and quests v2).

- 2026-11-18 18:50-18:52: Lothering, categories browsed. Задания now 7 useful
  entries (Певчий Девонс, Доска певчего, Старейшина Мириам, Стэн, two board
  markers, Баннорны). Player: the church door hides among objects, "Купец" in
  Места, loot scattered. Fixed in categories v8.

- 2026-11-18 18:10-18:27: Lothering with agent v26. Player: "Задания" full of
  useless people (40 refugees etc.), Enter at the church did not enter: he used
  the map note "Церковь" (Enter on a note only walks) while the door was the
  object "Церковь". Fixed 18:40 (see Store and quests v2). No walk cancel tried.

- 2026-11-18 16:19-17:37: camp and Lothering. Doubles gone in the camp, approval
  of all three companions, approval line in the inventory, Morrigan approval
  notifications (each spoken twice), store prices, buy, sell with the quantity
  popup. Player: store is one long list (section mode was off: movie "Store"),
  could not find the revered mother (no marker), camp lists four "Эмиссар ..."
  not there yet, Flemeth listed earlier in the Korcari Wilds. Log: Dedupe hid
  same-named bodies and crates in Lothering. Fixed in agent v26.

- 2026-11-18 15:05-15:18: inventory full list proven (1 из 53), level-up
  (attributes, talents in all five warrior branches), character record with
  companions, camp scanner, conversation with Морриган, approval notification
  spoken. Player: two "Морриган" in the camp (map note + person; also "Пес",
  "Алистер", three "Карта мира"), asked about gifts, approval and missed list
  entries. Found by review: specializations unselectable, store rows not items.
  Fixed in agent v25 (see Companions and lists v1).

- 2026-11-16 22:19: probe + speech, launched the usual way. Loaded in
  DAOrigins.exe, NVDA lines Success, window up. Player reports: arrow keys do
  nothing in the menus, and NVDA OCR mouse routing does not move the game
  cursor.
- 2026-11-16 23:37: menu reader v1, main menu. Arrows move the focus and each
  press logs one new item; Enter pressed Credits. All spoken as "без подписи"
  (wrong label path). Arrows also walked hidden module-list items behind
  Credits. Holding a key moved only once (no repeat yet).
- 2026-11-16 23:45: menu reader v2 (FocusManager). Main menu read in Russian,
  order top to bottom, hold repeats, module list and Назад work, Enter opened
  Options and New Game. Options and New Game screens silent (no FocusManager).
- 2026-11-17 00:05: Flash agent v1. Loads everywhere via "daoaccess.gfx". Main
  menu and Options Game tab spoken with kinds and values; tab switch and picker
  open work; Down stuck on a duplicated Audio tab; New Game buttons unlabeled;
  picker entries mixed with other rows.
- 2026-11-17 00:25: Flash agent v2. All fixed: picker opens onto its entries
  ("Легко, 1 из 4"), picking returns to the picker with the new value, toggles
  flip and speak the new state, sliders step 1.00 with Left/Right (music 10 to 5
  and back), tab switch rereads the tab, Cancel returns to the main menu, New
  Game reads "Закрыть", "Dragon Age: Начало", "Dragon Age: Пробуждение", Quit
  works. Only flaw: off-screen login button still listed.
- 2026-11-17 00:39: agent v4, character creation reached. Popup message and
  button read, chargen header and description texts read, Tab skips texts,
  disabled icons marked. All 14 chargen icons "без подписи"; an unlabeled
  CharGenDragArea_mc first in the list. Nothing chosen yet.
- 2026-11-17 01:07: agent v5. Chargen icons named ("Человек", "Воин", "Знатный
  человек"), choosing works and reads the description; class and background
  unlock after race; Next leads to appearance, voice sets chosen, Next leads to
  attributes. Flaws: Next announced the last item instead of the new scene,
  then a flood of 15 changed texts; appearance columns interleaved; -/+
  attribute buttons "без подписи"; name field not editable; scrollbar arrow
  "без подписи".
- 2026-11-17 01:23: agent v6. New chargen steps announced as scenes, the two
  appearance columns read one after the other, name typed and kept ("галар"),
  attribute rows "Сила, 15" with descriptions read on each move. Player: points
  cannot be spent (Left/Right gave "none", Enter pressed Minus: code misplaced).
  Player: the menu structure keeps getting more comfortable.
- 2026-11-17 01:35: agent v7. Attribute points spent with Right (5 to 0, each
  step read with "Расходуемых очков"), skills and talents chosen by Enter (icons
  "без подписи"), difficulty popup and picker, first conversations answered,
  tutorials read, in-game Esc menu read. HUD movies (Quickbar, FloatyLayer,
  Notifications) took the arrows in the world.
- 2026-11-17 01:56: agent v8. Save loaded through "Продолжить", pause spoken,
  K opened Skills with every ability named and described, a talent learned,
  Character Record and tutorial popups read; the HUD stayed silent on arrows.
- 2026-11-17 02:19: F10 catalogue dump three times (start, after about 3 s of
  W, after more W). Dumps fine, no freeze reported; positions changed as
  expected.
- 2026-11-17 02:31: scanner v1. Player: objects are found ("объекты мы
  видим"); ], [, Home spoke the 11 entries with distance and direction. End
  (three SendMessage forms of MoveCharacterToLocationMessage, twice each):
  leader did not move (0.00 m every time).
- 2026-11-17 02:42: direct move call. End on "Главный зал" (15 m): moved 9 m
  in 2 s, arrived ("рядом"); End on "цель задания, Фергюс" (105 m): walked,
  conversation with Fergus started. Object position found at object +0x120
  (x, y, z). Two tutorial popups closed with Enter on "Закрыть"; the journal
  tutorial then opened the journal itself, which the player took for a
  popup that would not close. Player asked for PageUp/PageDown keys,
  categories, and inventory work.
- 2026-11-17 (player away): built without testing: scanner keys and
  categories, walk watch, engine objects, Enter interaction, inventory items
  and slots, Space descriptions, conversation lines.
- 2026-11-17 03:30: big test, part 1. Mode capture on (explore and combat).
  Engine objects with real names (275 in Castle Cousland: about 19 people
  ("Стражник", "Дункан", "Тэйрн Брайс Кусланд", "Гигантская крыса"), about 70
  doors, chests, books, sacks...). End to "Стражник" arrived (0.64 m). Enter on
  a guard: action 3 (talk); Enter on "Сундук": action 8 (use), the leader
  walked there and the locked-item tutorial came up. "Выходы" empty in the
  castle. CCItem entries were worn gear with false positions (dozens of guard
  shields "23 m"). Walk to the cook said "stopped" after 1.5 s while the game
  was still starting. Then the inventory training tutorial (text only, waits
  for the player to drag an item) took the keys and could not be closed.
  Fixed: text-only popups are read passively and never take the keys; CCItem
  dropped from the scanner; stop detection 3 s.
- 2026-11-17 03:53: big test, part 2. First fight (giant rats in the cellar),
  poultice put on quickbar slot 10 with Ctrl+0, a crate opened with Enter
  (container screen read), walk to the cook arrived. Player: the inventory is
  hard to move around, enemies must be quick to target in combat, killed
  enemies stay in the scanner. Fixes deployed 04:40 (see Scanner and
  Inventory).
- 2026-11-17 16:55: scanner v4, Human Noble prologue. Quest walks worked (cook,
  Fergus 112 m, chest), conversations read, inventory equip worked (armour put
  on), dead archer looted, save over a slot, quit to menu. Problems: after the
  chest the quest marker vanished and the player did not know where to go
  (tried locked doors, chests, Деррен and Айона with no result, one door four
  times with no feedback); "Пришли: " with an empty name (quest:218); [ jumped
  to an enemy 115 m away (55 soldiers listed over the castle); Enter on an
  enemy pressed about 15 times with only "Атакую" each time (no combat
  feedback). Fixes in scanner v5.
- 2026-11-17 17:45: scanner v5. Quest texts read, quest change announced after
  the conversation, door labels work. Player: the quest key picks unrelated
  quests (Delete gave the Shale DLC quest each time, the castle quest only after
  it changed), and combat is chaos (Enter pressed about 30 times per soldier
  with only "Атакую"; the cached friendly flag left hostile soldiers unmarked).
  Walk to the quest marker "Главный зал" 71 m: order accepted, the leader did
  not move (3 times; enemies 15 m away; cause unknown).
- 2026-11-17 19:21: scanner v6 + quickbar. Combat narration, quickbar echo,
  cooldown end, sustained on/off and target-pending ability all worked (see
  Scanner). Player asked for the selected party member to be spoken (F1..F4).
  Level-up not reached this time.
- 2026-11-17 20:03: list screens v1, party v1. Inventory, record, skills and
  level-up navigable by sections; party selection spoken. Player: switching
  skill branches on level-up is awkward (fixed 20:35).
- 2026-11-18 01:30-02:01: perf probe session (Tower of Ishal, Flemeth's hut,
  random encounter, camp, world map). No stall over 150 ms except loads; mod
  time 120-490 ms per 10 s while exploring (1-5 %), 730-890 ms on the world
  map (7-9 %); single calls of 30-80 ms in Minimap (scanner keys) while
  "scan timing" showed refreshes under 30 ms. Suspect found: LogLine opened,
  wrote, FlushFileBuffers and closed the 9 MB log on the game thread for
  every line. Fixed 02:30 (not tested): log.cpp queues lines, one background
  thread writes through one open handle, no flush (written data survives a
  process crash); LogLineNow writes at once for the crash filter; a log over
  20 MB moves to DAOAccess.old.log at start. Idle screens (no key for 3 s)
  rescan every 1000 ms instead of 400. Player also reported: the inventory
  reads only about 12 items, and asked for open / closed world map places.
- 2026-11-18 01:06-01:24: Ostagar, Tower of Ishal floors 1-3. Player: heavy
  lag of the whole game and the scanner. Log: memory steady (2.0-2.1 GB of
  4), no crash, no "objects ... read in" line (object walk under 40 ms), 88
  movies created (inventory/book screens), nothing repeating abnormally. No
  timing existed, so the cause is not proven. Changes 01:40 (not tested):
  - "perf: ..." every 10 s when a frame stall (> 150 ms between Advance calls)
    happened or the mod spent > 30 ms: mod time, worst call and its movie,
    game Advance time, stalls and the worst one (gfx.cpp AdvanceHook);
  - "scan timing: ..." when a scanner refresh takes > 30 ms (world, objects,
    names and how many asked);
  - HUD movies (Tooltips, Quickbar, Portraits, Minimap, NavBar, ArmyControl,
    SaveScreen) are no longer scanned every 400 ms (never read); FloatyLayer
    (a clip per creature) only under _level0.PauseIndicator_mc (agent v23
    DAOAccess.ScanUnder); Notifications still fully;
  - catalogue names asked once per object; only creatures within 60 m are
    re-asked every 4 s (before: every creature of the area on every press).
- 2026-11-18 00:08-01:00: party v2 + scanner fixes, Ostagar. Hold position
  was on at load, spoken, turned off with H; companions followed after that.
  The battle of Ostagar showed no enemies at all ("Враги 0" while being hit;
  "Айдан без сознания" spoken): every object id there was above 8000 (party
  mage 8644), the old fixed limit of EnumObjects. Fixed 01:10, not tested: the
  walk goes past the highest id ever seen until 4000 free ids in a row; a slow
  walk (> 40 ms) logs "objects: N read in X ms, highest id".
- 2026-11-17 23:30-00:01: scanner v7 in the Korcari Wilds. Works (player:
  "все вроде бы работает"); companions stayed behind (up to 121 m) and the
  player fought alone; enemy filter dropped 58 darkspawn (fixed).
- 2026-11-17 22:21-22:50: first session with LAA (Ostagar, Korcari Wilds,
  quit to menu): no crash, address space peaked at 2069 MB.
- 2026-11-17 21:54: game crashed while walking across Ostagar (no test of a
  feature; see Open questions, crashes). Earlier unreported crashes at 20:33
  and 20:45-20:46.
- 2026-11-17 21:28: off-hand equip (Shift+Enter). A heavy weapon gave "heavy"
  (refusal spoken), then "Кинжал" went to slot 1; player confirmed the dagger
  is in the off hand.
- 2026-11-20 (Claude, no game run): Steam copy checked from files: same build
  as GOG under SteamStub, all mod addresses found (Proven facts, Steam); vtable
  slot counts fixed to 32 / 32 / 30. In-game test of the Steam copy pending.
- 2026-11-20 ~12:55 (player): Steam copy started from Steam: the launcher showed
  no Play button to OCR, the game never started (no DAOAccess.log). Next: Steam
  launch options with bin_ship\DAOrigins.exe %command%.
- 2026-11-20 13:12-13:22 (player): Steam copy with the launch option: started
  without the launcher, mod loaded (ts=0x4eb19d53 size=0xa49000), scanner in camp,
  Действие on Morrigan, conversation replies, approval, pause menu, save screen,
  start menu, all spoken. Game text English (Steam has no Russian). Memory at
  1965 of 2047 MB. Launch option proven.
- 2026-11-20 13:43-13:48 (player): Steamless + LAA exe started from Steam, mod
  loaded, 4095 MB address space, played and saved, no crash. LAA exe proven.
- 2026-11-20 14:01 (player): Locale=ru-ru only: text stayed English, the game
  wrote Locale=en-us back (no core_ru-ru.tlk in the install folder). Talk tables
  copied, Locale=ru-ru set again; test pending.
- 2026-11-20 14:54 (player): Russian text works (start menu, options tabs and
  lists in Russian); 4095 MB address space. One English tutorial popup at start
  ("Shops & Merchants" / "Tutorial Body Text", likely an untranslated DLC
  string). Russian text proven.
- 2026-11-20 (a tester on another PC, release 0.2.0, store unknown, via the
  player): after creating a new character a training tutorial about the camera
  could not be dismissed, and from then on "nothing could be done". No log yet:
  asked for that PC's bin_ship\scripts\DAOAccess.log (and DAOAccess.old.log).
  Origins tutorials known so far: TutorialContainer_mc.Fade_mc.Tutorial_mc with
  TutorialNextOKButton_mc ("Next" / "Далее"), and text-only training popups read
  passively since 2026-11-17.
- 2026-11-20 15:56-15:57 (player): "cannot choose the campaign" on New Game. The
  log shows the buttons GameButton0_mc / GameButton1_mc ("Dragon Age: Начало",
  "Dragon Age: Пробуждение") and then the same names again as text items
  (GameLabel0_mc / GameLabel1_mc); Enter landed on the label text (reread), the
  buttons were never pressed. Agent v34: a "...Label..." clip beside a visible
  "...Button..." widget is not listed (A.IsButtonLabel). Deployed, not tested.
- 2026-11-20 16:01-16:18 (player): new game, city elf, area "Дом" (home in the
  alienage). Scanner Задания: "цель задания «Праздничный день», Цирион, 8 м" (a
  plot destination; the player had set Сюжетные подсказки to all areas) and
  "по заданию «Праздничный день», Сорис, 117 м". Enter on Цирион: talk, the
  conversation opened. Enter on Сорис (3 times, 117-127 m, outside the house,
  exit "Эльфинаж" 5 m away): interact result 1, action 3, but the leader never
  moved. Fix (core scanner.cpp kUseFar): out of a fight, Enter on a target farther
  than 10 m walks there first (StartWalk) and runs the default action on arrival
  ("use on arrival" in the log); a stop short or an area change drops it.
  Proven 16:25-18:08 (next line).
- 2026-11-20 16:24-18:10 (player, Steam, agent v34): walk then use proven: "use on
  arrival" for the exit Эльфинаж, Сорис and Дункан (talk), Валендриан, barrels and
  racks (loot). Problems: codex groups read "N / M, флажок", found entries by
  number only; money alert "Получено 6" (coins are pictures); "Предметы получены"
  without names. Fixed in agent v35 (Stages, Codex, money and pause v1).
- 2026-11-20 13:22-18:46 (tester, GOG build, release 0.2.0 agent v30; log in
  testers logs\, not in git): the same codex problems, plus: after opening a group
  the list jumped before the tabs and Up stuck on its first row (20 presses), the
  codex text was spoken twice and could only be heard again from the start, and
  "Пауза снята" / "Пауза" every 1-4 s while paused. Fixed in agent v35.
- 2026-11-21 00:20-00:41 (player, Steam, release 0.3.1 agent v38): end of the city
  elf origin (Эльфинаж, Лавка Аларита, Дом). Worked; the achievement popup read
  "без подписи" (Backlog).
- 2026-11-21 22:14 - 2026-11-22 02:59 (player, Steam, agent v38, log read by
  Claude 2026-11-22): new mage character, chargen, the Harrowing in the Fade, the
  Circle Tower (Комнаты учеников, Комнаты старших магов, Пещерные кладовые,
  Башня магов, подвал). No crash, memory up to 2115 of 4095 MB. Worked: fights
  with spells (quickbar, "Атакую", kills, "Бой окончен"), walk then use on chests
  and bodies, Take all, quests, codex alerts, conversations, level-up with the
  ability chains of agent v38 ("Начало цепочки"; the shared v37/v38 change works
  in Origins too). Problems in Backlog (2026-11-21/22): joined item tooltips,
  unlabeled achievement and chargen arrows, the silent locked door "Вторая дверь"
  (walks behind it stopped at 20 m, "Остановился"). The player's own report of
  this play (2026-11-22): Shock never worked, enemies dropped out of Враги when
  fights began (Sloth demon only in Задания), received items unnamed, door state
  and what can be used unclear; causes and fixes in Stages, Scanner, Fixes v9.
- 2026-11-22 15:54-16:25 (player, Steam, agent v40, Fixes v9 and the engine
  object list; log read by Claude): Ostagar, the Korcari Wilds fights (wolves,
  genlocks, hurlocks). No crash, memory up to 2240 of 4095 MB, 4 stalls (area
  loads). Worked: the engine object list, "Бой! Врагов рядом: N" at each fight,
  ambient lines and floating texts, "Обыскиваю: X", herbs picked after a walk.
  Failed: Shock and every aimed ability (fault -1, player heard "Нельзя применить
  на эту цель"), received item names (lists empty). Fixes v10 built for both.
- 2026-11-22 17:28-17:31 (player, Steam, Fixes v10): Shock and Lightning cast
  with Enter on a Hurlock in combat, both hit (cast pending -> 1). PASSED.
- 2026-11-24 02:35-09:21 (Claude alone, player asleep; Айдан warrior, level 6,
  camp -> Redcliffe): world map travel, party picker, store, conversations, level-up
  of Алистер, scanner and walk worked. Fixes v12 found and proven as listed under
  Stages (Fixes v12). Frida reached the game only through Frida Gadget (see
  NOTEBOOK.md). Lost: 03:13-08:39 (session stopped by a scripted Escape). The road
  to the Circle Tower was blocked by the "Вероломный путь" ambush (4 wipes). Story
  left as before Томас in Redcliffe (QuickSave at camp 09:21; AutoSave_2 09:10 is
  after the talk with банн Теган, made while testing).
- 2026-11-24 20:37-20:43 (player, Fixes v12 + doors + quest guide, Circle Tower
  level 2 from level 1): guide picked cir210ar and listed "Третий этаж"; the hero
  stood at about (-17,8) beside the locked west door 22348, and nine walks (corpse,
  statue, diary, door 22300, shelf, scrolls, blood mage, rage abomination, stairs
  up) all ended "Путь закрыт" at that door. Doors-on-the-way works as built; the
  missing piece is the east barrier (not in the scanner). Player: "не понятно
  куда идти".
- 2026-11-24 22:12-22:37 (player, Navigation v1, Circle Tower level 2): routes
  worked: Owain 15 m (3 legs, arrived), the shambling door 22301 by the east way
  43.5 m (6 legs, arrived 2.5 m; a fight followed), Godwin's closet 14 m (arrived,
  talk), four Ctrl+End "неизведанное место" walks, all arrived. Then "where next:
  none; no frontier", and every target outside (Записка ученика, door 22300, Маг
  крови, the open door 22303 at 12 m) "unreachable", border blocker 22301: the
  door had left the scanner (not usable) after its scene, and the nav kept it shut
  although the party had walked through it. Offline test without it from (34,24.3):
  the north-west blood mage 58 m, Записка ученика 59 m, door 22303 30 m. Player:
  "дальше опять нас никуда не пускает". Fix: DoorBroken (2026-11-25).
- 2026-11-25 04:02-04:45 (player, Fade, log read by Claude 13:15): DLC menu: names
  read, states missing (fixed, Stages, Fade map and DLC menu). Fade: Weisshaupt done,
  Raw Fade (Niall, mouse form), then Darkspawn Invasion: walks to the templar spirit
  through a fire wall killed the hero twice (Proven facts, Fade fire walls); mouse
  holes used by hand; moved to the Burning Tower (hole proven, essence taken), died
  again 04:45. Player: names in DLC menu but no state; asked for a full step-by-step
  Fade guide (Fade guide v1).
- 2026-11-25 14:05-14:07 (player, Fade guide v1, Burning Tower): guide line and the
  walk to the mouse hole worked; two deaths from melee attacks into fire (Stages, Fade
  guide v1). Then on the death screen, right after moving to "Загрузить игру", one
  piece of mod work in the DeathScreen movie ran 24.3 s (perf line 14:07:06: mod 24576
  ms, game advance 13 ms); no press was logged, the player closed the game (orderly
  shutdown in DragonAge_1.log). Cause unknown; a watchdog now logs the agent call
  running when mod work passes 3 s (games\dao\src\gfx.cpp, line "watchdog: ...").
- 2026-11-25 14:19-14:24 (player, Fade v1.1): Burning Tower fire form gained with the
  guide, then the Darkspawn Invasion through fire in the fire form; no death into fire,
  no stall (Stages, Fade guide v1). Player: "стало сильно лучше"; asked for every
  reward (Rewards v1.2).
- 2026-11-25 15:33-17:37 (player, Fade v1.2-v1.3, log read by Claude ~18:00): Darkspawn
  Invasion ogre boss, Burning Tower (Рагос), Mage Asunder (Славрен) reached through golem
  doors, mouse holes and stairs by Ctrl+End; essences taken. Templar's Nightmare: the guide
  said "Сейчас не дойти: Веревил. Путь перекрывает: дверь" from the first second (Stages,
  Fade guide v1, Templar's Nightmare v1.4). Player: "гид отказался работать".
- 2026-11-25 23:12-23:13 (player, v1.4, Templar's Nightmare save, log read by Claude
  23:15): the guide still found no way to the pride demon from the second portal's
  landing (Stages, Fade guide v1, Templar's Nightmare). Player: "все равно во сне не
  работает гид по квестам".
- 2026-11-26 00:00-00:05 (player loaded the Templar's Nightmare save; Claude through
  the dev server, no other player action): new loader and core started, dev server
  answered; two hot reloads of the core (0.26 s stop, "Мод перезагружен" spoken); the
  spirit door cause found and fixed (Stages, Fade guide v1, Templar's Nightmare).
- 2026-11-27 01:50-02:20 (player in Redcliffe at the gate, then Claude with the dev
  server): Задания said "Банн Теган, не дойти, 485 м" (the chantry's Teagan). Live plot
  flags read from outside, then inside the mod; after Live steps v1 (hot reloads 1 and 2):
  Задания "Томас, 30 м впереди", step arl100cr_perth class 2. Player test of the walk to
  Tomas and of "Шаг задания выполнен. Дальше" pending.
- 2026-11-27 03:06-03:10 (player, Redcliffe): Tomas's talk worked; the guide announced
  "Шаг задания выполнен. Дальше: Двин, 3 м" in the chantry and then named people of other
  houses (Оуэн, a tavern militiaman). Player: "гид вообще не работает ... ерунду
  показывает". Fixed as Live steps v2; in the chantry the dev server now gives "выход,
  Деревня, там Мердок". Player test pending.
- 2026-11-28 (Claude, offline, game closed): location guide v1 simulated on the flags of the
  play above (Stages, Quest navigator, Location guide v1): Мердок and Сер Перт in Задания; no
  in-game test yet.
- 2026-11-29 23:26-23:50 (player left the game running outside the chantry; Claude with the dev
  server): the location guide had loaded 0 steps; after the fix and three hot reloads Задания name
  Murdock and Perth, matching the game's two markers (Stages, Location guide v2).
- 2026-11-30 00:21-00:25 (player, Redcliffe, location guide v2): talked to Murdock; "Шаг выполнен.
  Дальше: ... Оуэн" heard, with a wrong "дорогу туда не найти" (locked smithy door taken for no exit,
  fixed 00:31); Perth talked to as well (perth_ready done).
- 2026-11-30 00:31-01:17 (player, Redcliffe, hot reloaded guide): End to the locked smithy door and
  the talk through it worked; Murdock, Dwyn (locked door, talk, his house), Perth's amulets: every
  step reached by End, "Шаг выполнен" each time. Valena's marker led round (fixed after, not tested).
