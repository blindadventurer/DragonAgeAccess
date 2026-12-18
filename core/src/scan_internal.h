#pragma once
// Shared state and helpers of the world scanner (scanner.cpp and its topic files
// scan_walk, scan_quests, scan_combat, scan_party, scan_fade). Split out of one
// 4 100-line scanner.cpp on 2026-11-25 without changing any code: types and
// constants live here, globals are defined in the file of their topic.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "game.h"
#include "gfx.h"
#include "log.h"
#include "modlife.h"
#include "move.h"
#include "nav.h"
#include "objects.h"
#include "scanner.h"
#include "speech.h"

namespace scan {


constexpr double kMetresPerUnit = 1.0;  // proven: "Главный зал, рядом" after walking onto it
constexpr DWORD kStaleMs = 3000;
constexpr double kStaleMove = 5.0;
constexpr double kArrive = 2.5;         // metres: arrival
constexpr DWORD kStuckMs = 3000;        // no movement this long while walking: stopped
                                        // (1.5 s was too short: the path to the cook was
                                        // still being found, test 2026-11-17 03:33)

// Kinds: note (map note), exit (area transition, or a map note with the exit
// icon), quest, giver, party, creature (hostile), person (friendly, has a
// conversation), extra (friendly, nothing to say: a статист), object.
struct Entry {
    std::wstring kind, id, name, extra, tag;
    // Catalogue entries (quest markers, givers): the engine object's own tag, which `tag`
    // does not hold for them (a marker's tag is its quest's name). The location guide finds
    // its targets by it (2026-11-29: Murdock was only a marker, so his step found no one).
    std::wstring objTag;
    std::wstring origin;  // "mention" entries: the kind of the entry they copy
    unsigned short act0 = 0, act1 = 0;  // placeables: the game's two actions now
    signed char lock = 0;               // placeables: RawObject::lock
    double x = 0, y = 0;
    bool hpKnown = true;  // creatures: the catalogue gives a health total
    // A catalogue entry (quest target, quest giver) that is a live hostile creature:
    // it belongs in Враги too (test 2026-11-21 23:46: the Sloth demon was quest:320
    // and could only be attacked from Задания).
    bool foe = false;
    int count = 1;        // > 1: a folded group of this many with the same name (nearest kept)
    // Задания (scan_tasks.cpp, player 2026-11-26: one item per open quest, the guide's
    // goal first): the item's own key ("fade", a quest resref, "reward:<key>"...), the
    // lead spoken before the target ("Задание «...»"), a note spoken after it, and
    // noPos for an item with no place (its note says why).
    std::wstring quest, lead, note;
    bool noPos = false;
    // Quest guide mentions (AddQuestGuide): lower comes first in Задания. 0..11 a person
    // or object whose conversation moves the quest on now (scan_steps.cpp, StepClass * 2)
    // or the door to the room it stands in (+1); 12 a static setter from quests.txt; 14
    // the exit on the way to an unvisited area of the quest (and name mentions).
    int prio = 14;
    // The area object it belongs to (RawObject::area; 0 unknown, catalogue entries get it
    // from their engine object). Rooms of an area list differ by it.
    unsigned area = 0;
    std::wstring Key() const {
        if (!quest.empty()) return L"task:" + quest;
        if (count > 1) return kind + L":g:" + name;
        return kind + L":" + (id.empty() ? name : id);
    }
};

struct Category { const wchar_t* name; const wchar_t* kinds; };
const Category kCats[] = {
    {L"Все", L"note quest giver party creature person object exit loot"},  // статисты only in their own
    {L"Персонажи", L"person giver party"},
    {L"Статисты", L"extra"},
    {L"Добыча", L"loot"},  // bodies and containers to search (player request 2026-11-18)
    {L"Объекты", L"object"},
    {L"Выходы", L"exit"},
    {L"Места", L"note"},
    {L"Задания", L"quest giver mention"},
    {L"Новые задания", L""},  // quests not in the journal yet: who gives them (scan_steps.cpp)
    {L"Отряд", L"party"},
    {L"Враги", L"enemy"},  // live hostile creatures: ] and [ jump here
};
constexpr int kCatCount = sizeof(kCats) / sizeof(kCats[0]);
// The same name this many times or more in one list folds into one entry.
constexpr int kFoldMin = 3;

struct KeyState { bool down = false; };
extern std::vector<Entry> g_list;
extern std::vector<Entry> g_all;
extern size_t g_sel;
extern int g_cat;
extern std::wstring g_selKey;
extern std::wstring g_area;
extern DWORD g_snapAt;
extern double g_snapX;
extern double g_snapY;
extern KeyState g_next;
extern KeyState g_prev;
extern KeyState g_repeat;
extern KeyState g_walk;
extern KeyState g_use;
extern KeyState g_enemyNext;
extern KeyState g_enemyPrev;
extern std::unordered_map<unsigned, std::wstring> g_objNames;
extern std::unordered_map<unsigned, DWORD> g_objNamesAt;
extern std::unordered_map<unsigned, double> g_objHp;
extern std::unordered_set<unsigned> g_unreachable;
extern std::unordered_set<unsigned> g_dormantSeen;
constexpr DWORD kCreatureNameMs = 4000;
extern bool g_inFight;
constexpr DWORD kFightNameMs = 1500;
constexpr double kRecheckRange = 60.0;
extern double g_tEnum;
extern double g_tNames;
extern size_t g_tAsked;
constexpr unsigned kMaxObjectId = 8000;

constexpr int kQuestCat = 7;           // "Задания"
constexpr int kNewCat = 8;             // "Новые задания"
constexpr double kEnemyRange = 40.0;   // ] / [ : enemies this close only (test 17:23: 55 soldiers
                                       // over the whole castle, [ jumped to one 115 m away)
constexpr double kDoorNoteRange = 12.0;  // a door is labelled with the nearest map note this close

// Journal quests (agent DAOAccess.Quests), polled while exploring so a changed
// quest text is read out, and read on demand with Delete.
struct Quest {
    std::wstring resref, parent, name, desc;
    bool completed = false, updated = false;
    unsigned stamp = 0;  // higher = changed more recently
};
extern std::vector<Quest> g_quests;
extern std::wstring g_questActive;
// A floating text holding word shown at or after tick since (menu.cpp).
bool FloatySince(DWORD since, const std::wstring& word);
// Tick of the last floating text with words or passive alert the game showed (menu.cpp).
DWORD LastNoticeAt();
extern std::unordered_map<std::wstring, std::wstring> g_questSeen;
extern bool g_questBaseline;
extern unsigned g_questStampNext;
extern DWORD g_questPollAt;
extern DWORD g_questKeyAt;
extern size_t g_questCycle;
extern KeyState g_questKey;
extern KeyState g_quickSave;
extern KeyState g_quickLoad;
extern bool g_walking;
extern Entry g_target;
extern DWORD g_walkNextCheck;
extern DWORD g_lastMoveAt;
extern double g_lastX;
extern double g_lastY;
extern std::wstring g_walkArea;
extern unsigned g_walkerId;
extern int g_walkRetries;
                             // stopped at 111 m)
constexpr int kWalkRetries = 2;
constexpr double kNear = 5.0;  // a stop this close counts as arrived (people and
                               // objects cannot be stood on: 3.2 m, 4.1 m in test 22:23)
// Enter on a target farther than this (out of a fight): walk there first, then the
// game's default action on arrival. The default action alone accepted "talk" on Сорис
// 117 m away (result 1) but the leader never moved (Origins city elf home, test
// 2026-11-20 16:18); 8 m away (Цирион) it worked.
constexpr double kUseFar = 10.0;
extern unsigned g_useOnArrive;
extern unsigned g_behindId;
constexpr double kBehindDist = 2.0;     // metres behind the enemy's back
constexpr double kBehindFollow = 1.0;   // re-order when the point moved this far
// Doors on the way (player's report 2026-11-24, Circle Tower level 2): the game's
// path search is built from the level's static collision and does not know doors,
// so a closed door stops the walker in front of it, and a door locked for good
// (cir210 genip_door_tev_lrg_r: Plot, not usable) stopped every walk out of the
// hall. A stop with a closed door this close opens it (the game's default action)
// and walks on; a locked one ends the walk with "Путь закрыт".
constexpr double kDoorBlockRange = 4.0;
constexpr int kDoorOpensPerWalk = 4;
extern std::unordered_set<unsigned> g_walkDoorsTried;
extern int g_walkDoorOpens;
extern bool g_navWalk;
extern std::vector<NavPoint> g_legs;
extern size_t g_leg;
extern int g_walkLearns;
constexpr int kWalkLearns = 3;
constexpr double kLegReach = 1.5;  // metres: a leg's end this close counts as reached
extern std::unordered_set<std::wstring> g_reached;
extern bool g_fadeLeg;

constexpr int kEnemyCat = 10;

struct Player { std::wstring id, name; double x = 0, y = 0, orient = 0; bool ok = false; };
extern bool g_dumpPending;
extern DWORD g_dumpAt;
extern std::unordered_set<std::wstring> g_dumpedAreas;

// What ties a quest to where the player is: quest names with a marker on this
// map (PlotDestinations tooltips), and the area's module prefix, the first three
// letters of its map note tags ("bhn000mn_your_room" -> "bhn"; quest resrefs
// share it: "bhn100pt_mother"). HYPOTHESIS from the resource naming seen in tests.
struct QuestContext { std::vector<std::wstring> marked; std::wstring prefix; };

// ---------------------------------------------------------------- quest guide
// Player 2026-11-24: "очень неочевидно как проходятся задания ... хаотично тыкать на
// все объекты". The index games\dao\data\quests.txt (games\dao\tools\questindex.py,
// from the game's plot, dialogue, script and area files; Origins only, so the guide
// is silent in a game without it) says:
//   P plot parent        - quest families (cir000pt_litany is part of cir000pt_main);
//   R plot area          - areas where a person, object or trigger of the plot stands;
//   S plot flag tag area - who sets a journal step (a dialogue owner, a scripted object);
//   L area tag dest      - exits between areas (PLC_AT_DEST_AREA_TAG).
// In Задания: people and objects here that set a step of an open quest ("по заданию
// «X», Овэйн"), and the exit on the way to the nearest area of that quest not visited
// yet ("по заданию «X», выход, Третий этаж"). Areas count as visited once the mod saw
// them (scripts\<Mod>\visited.txt); among unvisited ones a lower area number of the
// same module (cir200 below cir210) and the way back where the party came from rank
// last, since DAO numbers a module's areas in story order (HYPOTHESIS from the names).
struct Guide {
    bool loaded = false, ok = false;
    std::wstring dir;
    std::unordered_map<std::wstring, std::wstring> parent;
    std::unordered_map<std::wstring, std::vector<std::wstring>> kids;
    std::unordered_map<std::wstring, std::unordered_set<std::wstring>> areas;
    struct Setter { std::wstring tag, area; int flag = -1; };
    std::unordered_map<std::wstring, std::vector<Setter>> setters;  // plot -> (tag, area, flag)
    std::unordered_map<std::wstring, std::vector<std::pair<std::wstring, std::wstring>>> links;    // area -> (tag, dest)
    std::unordered_map<std::wstring, std::vector<std::wstring>> tagAreas;  // exit / setter tag -> areas
    std::unordered_set<std::wstring> known;  // every area resref the index names
};
extern Guide g_guide;
extern std::unordered_set<std::wstring> g_visited;
extern std::wstring g_guideArea;
extern std::wstring g_guideFrom;
extern std::unordered_map<std::wstring, std::wstring> g_guideHints;

// ---------------------------------------------------------------- combat
// Test 17:47: the player pressed Enter about 30 times on one soldier hearing only
// "Атакую" each time. Now the fight is narrated: its start (nearest enemy chosen,
// so Enter attacks it), the target's health in quarters, its death and the next
// nearest enemy, the leader's own health falling, and the end of the fight.
// Health = Attributes.7 Current/Total (portraits.gfx, inventory.gfx); combat =
// GameModeController.CurrentGameMode 1 (GUISystem.GM_COMBAT).

struct CombatState {
    bool in = false;
    int prevCat = 0;
    unsigned target = 0;
    std::wstring targetName;
    int targetBucket = -1, hpBucket = -1;
    DWORD pollAt = 0;
    // Our attack order (Enter) and the target's health since: no change for
    // kNoHarmMs means the target cannot be reached.
    DWORD attackAt = 0, hpChangeAt = 0;
    double lastThp = -1;
    // "Бой!" with no enemy yet (they turn hostile or wake a moment later): look
    // again a few times and say them when they show.
    int foeRetry = 0;
    DWORD foeRetryAt = 0;
};
extern CombatState g_cb;
constexpr DWORD kNoHarmMs = 12000, kNoHarmBlindMs = 45000;

// Named allies watched in a fight (AllyTick): health level per creature id (2 above
// half, 1 up to half, 0 up to a quarter, -1 dead), and the last one warned about,
// which Ctrl+Enter defends when no ally is selected.
struct AllyWatch {
    DWORD pollAt = 0;
    std::unordered_map<unsigned, int> level;
    unsigned lastWarned = 0;
    std::wstring lastWarnedName;
    DWORD lastWarnedAt = 0;
    bool hinted = false;  // "Защитить: Ctrl+Enter" said once per session
};
extern AllyWatch g_ally;

struct CombatRead {
    bool ok = false;
    int mode = 0;
    double hp = 0, hpMax = 0, thp = 0, thpMax = 0;
    unsigned ctarget = 0;
    bool paused = false;  // Client.Paused (agent v39)
    double torient = 0;    // the target's WorldOrientationY (degrees)
    bool orientOk = false;
};

// The game's own backstab angle is not known (the talent "Движение в бою" widens
// it), so these bounds are a first guess to tune from play.
constexpr double kFrontAngle = 60.0;    // up to this: "смотрит на вас"
constexpr double kBehindAngle = 120.0;  // from this: "к вам спиной"
constexpr double kSideRange = 20.0;     // metres: the side is said for enemies this near

// ---------------------------------------------------------------- quickbar
// The game's own keys 1..0 use quickbar slots 0..9 (proven with Ctrl+0 -> slot
// index 9, test 03:54). Polled every 500 ms in the world: an ability whose
// cooldown ends is announced ("Готово: ..."), a sustained one switching on or
// off, and one waiting for a target. Backspace lists the slots.

struct Slot {
    std::wstring value, name, stack;
    double cd = 0;
    bool on = false, pending = false, error = false, warning = false;
};
extern Slot g_slots[10];
extern std::wstring g_castValue;
extern ULONGLONG g_castAt;
extern bool g_slotsRead;
extern DWORD g_slotsPollAt;
extern KeyState g_slotKeys[10];
extern KeyState g_listKey;

// ---------------------------------------------------------------- party
// F1..F4 select a party member (Shift adds to the selection; KeyBindings.ini
// SelectPartyMemberN / ...Inclusive). The game shows it only on the portraits,
// so the change is spoken: "Тэйрна Элеанора, здоровье 100%", or the selected
// group. In a fight a companion's health is spoken when it falls below half.

struct Member {
    std::wstring id, name;
    bool sel = false;
    double hp = 0, hpMax = 0;
    int bucket = -1;
    std::wstring injuries;  // names joined by "; " (agent A.Injuries), empty = none
};
extern std::vector<Member> g_party;
extern std::wstring g_selId;
extern std::wstring g_leaderId;
extern int g_selCount;
extern bool g_partyRead;
extern bool g_partyForce;
extern DWORD g_partyPollAt;
extern DWORD g_partyForceAt;
extern KeyState g_fKeys[4];
extern KeyState g_partyKey;
extern std::wstring g_holdRaw;
extern std::wstring g_hold;
extern KeyState g_gatherKey;

// ---------------------------------------------------------------- plot actions
// The HUD buttons the game shows for the Fade forms and, in the final battle, for
// calling the allied armies (armycontrol.gfx; agent DAOAccess.PlotActions). The
// ArmyControl movie is a HUD movie the menu reader skips, so a mouse click was the
// only way (player 2026-11-25: given the mouse form, no way to take it).
//   Ctrl+Backspace  list them ("Облики: Ctrl+1 Человек, принят; Ctrl+2 Мышь")
//   Ctrl+1..Ctrl+9  use the Nth listed (ArmyControl.UsePlotAction <button index>)
// The game binds no Ctrl+digit (KeyBindings.ini: quick slots are the bare digits).
struct PlotAction { int index = 0; std::wstring name; int state = 0; };
// ---------------------------------------------------------------- Fade guide
// Origins' Circle Tower Fade (player 2026-11-25: "создать пошаговое прохождение тени
// ... куда отправиться в первую очередь за обликами и куда двигаться"). Data from
// bin_ship\scripts\<Mod>\fade.txt (games\dao\tools\fadeindex.py, from the game files);
// a game without the file (Dragon Age II) never enters this code.
//   - Fire walls the grid does not show close the walk (two deaths on 2026-11-25).
//   - Doors that need a form stay closed until the party wears it.
//   - Ctrl+End in the Fade walks to the guide's goal: through mouse holes, spirit doors,
//     heavy doors and fire, taking the form each needs (the game's own plot action
//     buttons) and using the passage; across islands to the Fade pedestal.
//   - Delete in the Fade says the goal and the way; a goal reached or a form learned
//     is announced by itself.
struct FadeGoal { std::wstring area, kind, arg, done, tag, text; };
struct FadeData {
    bool loaded = false, ok = false;
    std::vector<std::wstring> formWord, formName;        // bit i = 1 << i
    std::unordered_map<std::wstring, int> inPlaceNeed;   // door tag -> form bits
    std::vector<std::pair<std::wstring, std::wstring>> islands;  // area, pin name
    std::vector<FadeGoal> goals;
    std::unordered_map<std::wstring, std::vector<std::vector<NavPoint>>> walls;
    struct Dest { NavPoint to; int need = 0; };
    std::unordered_map<std::wstring, std::unordered_map<std::wstring, Dest>> dest;  // area -> tag -> where
    // Attribute essences: once used they are gone for good (player 2026-11-25: leave the
    // Fade with every reward).
    struct Reward { std::wstring area, tag; double x = 0, y = 0; int need = 0; std::wstring key; };
    std::vector<Reward> rewards;
};
extern FadeData g_fd;
extern std::unordered_set<std::wstring> g_fadeTaken;
extern std::wstring g_fadeArea;
extern std::unordered_set<std::wstring> g_fadeAvail;
extern std::unordered_set<size_t> g_fadeSkip;
extern int g_fadeSkipHave;
extern int g_fadeHave;
extern size_t g_fadeLastGoal;
extern DWORD g_fadeHintAt;

// The walk through passages (Ctrl+End in the Fade).
struct FadeRun {
    int stage = 0;  // 0 off, 1 to a passage, 2 form, 3 use, 4 after use, 5 last leg, 6 essence check,
                    // 7 essence's form, 8 use the essence once the form took
    DWORD usedAt = 0;  // when the essence was used (its bonus text comes after)
    Entry goal;
    bool useGoal = false;   // act on the goal on arrival (pedestal, essence)
    int goalNeed = 0;       // the form to wear for that (an essence the spirit sees)
    std::wstring rewardKey; // the essence walked to
    bool nearOnly = false;  // the goal is out of reach: walking to nearPt instead
    NavPoint nearPt;
    NavPassage cur;
    std::wstring curName;
    NavPoint enter;
    DWORD at = 0;
    double sx = 0, sy = 0;
    int hops = 0;
};
extern FadeRun g_fr;


// ---- functions (defined in the topic files)
DWORD CreatureNameMs();
void AgeCreatureNames();
double NowMs();
bool Pressed(KeyState& ks, int vk);
std::vector<std::wstring> SplitW(const std::wstring& s, wchar_t sep);
double Num(const std::wstring& s);
bool InCategory(const Entry& e);
std::wstring TagWord(const std::wstring& tag);
void DumpCreatures(const std::vector<RawObject>& objs, const std::wstring& area);
bool HiddenCreature(const RawObject& o, const Player& pl, bool);
bool ContainerWord(const Entry& e);
std::wstring PlaceableKind(const Entry& e);
void AddEngineObjects(void* movie, const Player& pl, std::vector<Entry>& out);
void LabelDoors(std::vector<Entry>& all);
std::wstring Lower(std::wstring s);
bool Letter(wchar_t c);
std::vector<std::wstring> Words(const std::wstring& text);
bool IsBeing(const Entry& e);
void Dedupe(std::vector<Entry>& all);
bool ReadWorld(void* movie, Player& pl, std::vector<Entry>& out);
double Dist(const Player& p, const Entry& e);
void Fold(const Player& p, std::vector<Entry>& list);
std::wstring Direction(const Player& p, const Entry& e);
std::wstring KindWord(const Entry& e);
bool HasAct(const Entry& e, unsigned short a);
bool DoorLike(const Entry& e);
std::wstring ActState(const Entry& e);
std::wstring LockWord(signed char lock);
signed char LockState(const RawObject& o);  // RawObject::lock with the pick skill weighed (5 = too low)
// Enter on an object: the verb to say before its name, and the watch that says
// "Ничего не произошло" when the game then does nothing (scanner.cpp).
std::wstring UseVerb(const Entry& e, unsigned id);
void StartUseWatch(const Entry& e, unsigned id, const std::wstring& playerId, DWORD now);
std::wstring NameWithState(const Entry& e);
std::wstring DistText(double d);
std::wstring FadeNeed(const Entry& e);
std::wstring FadePartner(const Player& p, const Entry& e);
void SpeakEntry(const Player& p, const wchar_t* why, void* movie = nullptr);
bool WordMatch(const std::wstring& w, const std::wstring& t);
std::vector<std::wstring> NameWords(const std::wstring& text);
void AddMentions(std::vector<Entry>& all);
bool AreaOwnTag(const std::wstring& tag);
void AddSpecials(std::vector<Entry>& all);
bool Refresh(void* movie, DWORD now, Player& p, bool force);
bool BuildWorld(void* movie, Player& p, std::vector<Entry>& all);
std::wstring BlockerName(const NavBlocker& b);
std::wstring BlockerText(const Player& p);
void LegPoint(double& x, double& y);
bool OrderLeg(const Player& p);
void StartWalk(const Player& p, const Entry& e, DWORD now, const std::wstring& prefix = L"");
bool DoorWord(const std::wstring& s);
bool FindBlockingDoor(const Player& p, RawObject& door);
bool HandleBlockingDoor(const Player& p, double d, DWORD now);
std::vector<int> MoveKeys();
bool CancelWalkByKeys();
void WatchWalk(void* movie, DWORD now);
bool ReadQuests(void* movie, std::vector<Quest>& out, std::wstring& active);
std::wstring QuestTitle(const Quest& q);
std::wstring QuestText(const Quest& q);
QuestContext ReadQuestContext(void* movie);
int Relevance(const Quest& q, const QuestContext& c);
std::vector<const Quest*> OpenQuests(const QuestContext& c);
void PollQuests(void* movie, DWORD now, bool force);
std::wstring FromUtf8(const std::string& s);
bool ReadText(const std::wstring& path, std::wstring& out);
void SaveVisited();
void LoadGuide();
std::wstring GuideArea(const std::vector<Entry>& all);
int AreaNum(const std::wstring& a);
std::vector<std::wstring> QuestFamily(const std::wstring& resref);
std::wstring CatalogueArea(void* movie);
void AddQuestGuide(void* movie, const Player& p, std::vector<Entry>& all);
// Live quest steps (scan_steps.cpp)
void LoadSteps();
void StepsRefresh(DWORD now, bool force);
bool StepsLive();
std::wstring PlotNameByGuid(const std::wstring& guid);
std::wstring DestText();
std::wstring PlotsText();
// The game's own quest targets of every area (Plot Assist, plots.h): tag, its plot and quest
// title, the areas the tag stands in (from steps.txt; empty when unknown).
struct GameDest {
    std::wstring tag, plot, title, name;  // name: its conversation owner's
    std::vector<std::wstring> areas;
};
std::vector<GameDest> GameDestinations();
bool StepNews(const std::vector<std::wstring>& family, const std::wstring& prefix);
int StepClass(const std::wstring& tag, const std::vector<std::wstring>& family, const std::wstring& prefix,
              std::wstring* what, const std::wstring& owner = L"");
int StepFlag(const std::wstring& plotName, int flag);
std::wstring StepsText(const std::wstring& prefix);
void AnnounceNextStep(void* movie);
std::vector<Entry> NewQuestList(void* movie, const Player& p, const std::vector<Entry>& all);
// Rooms of an area list (scan_quests.cpp): e stands on another path grid than the hero;
// the exit here into the room where the object tagged `tag` stands.
bool OtherRoom(const Player& p, const Entry& e);
// The room the hero stands in (scanner.cpp AddEngineObjects, from the leader's engine
// object): its area object id (0 unknown) and the six-letter module prefix most of its
// own objects' tags carry ("arl110" in the chantry); the .are resref the index knows
// for that prefix, or empty.
extern unsigned g_heroArea;
extern std::wstring g_heroRoomPrefix;
std::wstring HeroRoomArea();
bool OtherRoomEntry(const Entry& e);
const Entry* RoomDoor(const Player& p, const std::vector<Entry>& all, const std::wstring& tag);
void SpeakQuestHint(void* movie, DWORD now, const wchar_t* prefix);
CombatRead ReadCombat(void* movie, unsigned id);
int Pct(double cur, double max);
double SideAngle(double tx, double ty, double orientDeg, double px, double py);
std::wstring SideWord(double a);
void BehindPoint(double tx, double ty, double orientDeg, double dist, double& bx, double& by);
std::wstring HealthWord(void* movie, const Entry& e, const Player& pl);
int Bucket(double cur, double max);
std::wstring NameOf(unsigned id);
bool IsCreature(unsigned id);
bool NearestEnemies(void* movie, DWORD now, Player& p);
std::wstring EnemyBrief(const Player& p, const Entry& e);
void SetTarget(unsigned id, const std::wstring& name);
bool BehindNow(void* movie, unsigned id, double& bx, double& by, bool& dead);
void GoBehind(void* movie, const Player& p, DWORD now);
void CombatTick(void* movie, DWORD now);
void SpeakCombatStatus(void* movie, DWORD now);
bool IsEnemyEntry(const Entry& e);
bool IsAllyEntry(const Entry& e);
unsigned TargetOf(void* movie, unsigned id);
std::wstring CreatureName(unsigned id);
std::wstring AimWord(void* movie, unsigned enemy, const Player& pl);
std::vector<unsigned> AttackersOf(void* movie, unsigned ally, const Player& pl);
void Defend(void* movie, unsigned ally, const std::wstring& name, bool withMe);
void DefendSelected(void* movie, DWORD now, bool withMe);
void AllyTick(void* movie, DWORD now);
std::wstring SlotKeyName(int i);
void ReadSlotNames(void* movie);
bool SlotEmpty(const Slot& s);
std::wstring SlotState(const Slot& s);
void QuickbarTick(void* movie, DWORD now);
void SlotKeyPressed(void* movie, int i);
void SpeakQuickbar(void* movie);
bool ReadPlotActions(void* movie, int& set, bool& enabled, std::vector<PlotAction>& out);
std::wstring PlotSetWord(int set);
std::wstring PlotStateWord(int state);
void SpeakPlotActions(void* movie);
void UsePlotAction(void* movie, int n);
void PlotTick(void* movie, DWORD now);
std::wstring SelectedName();
std::wstring MemberHp(const Member& m);
bool ReadParty(void* movie, std::wstring& selId, std::wstring& selName, int& count, std::wstring& leader, std::vector<Member>& out);
void PartyTick(void* movie, DWORD now);
void SpeakParty(void* movie);
void GatherParty(void* movie);
void SpeakApproval(void* movie);
void LoadFade();
void SaveFadeTaken();
void MarkTaken(const FadeData::Reward& r, const wchar_t* why);
std::wstring RewardName(const std::wstring& tag);
const RawObject* RewardObject(const FadeData::Reward& r, const std::vector<RawObject>& objs);
void ObserveRewards();
int RewardsLeft(const std::wstring& area);
std::wstring RewardIsland();
std::wstring IslandName(const std::wstring& area);
int FormBit(const std::wstring& word);
std::wstring FormWords(int bits);
void FadeForms(void* movie, int& have, int& active, std::vector<PlotAction>* acts = nullptr);
bool FadeWear(void* movie, int bit);
std::wstring FadeAreaNow(void* movie);
std::wstring GoalArea(const FadeGoal& g);
bool GoalDone(const FadeGoal& g, int have);
size_t CurrentGoal(int have);
bool InPolygon(const std::vector<NavPoint>& poly, const NavPoint& q);
std::vector<NavPassage> FadePassages(const std::wstring& area, std::vector<std::wstring>* names = nullptr);
void FadeRefreshExtra(void* movie, bool force = false);
bool FindTagged(const std::wstring& tag, Entry& out);
bool FindPedestal(const Player& p, const std::vector<NavPassage>& ps, int have, Entry& out);
std::wstring PassageWord(const NavPassage& ps, const std::wstring& name);
bool FadeGo(void* movie, const Player& p, DWORD now, const std::wstring& prefix);
void FadeStop(const wchar_t* why);
void FadeTick(void* movie, DWORD now);
void PuzzleTick(void* movie, DWORD now);  // floor plates of Wilhelm's Cellar (scan_puzzle.cpp)
bool NearestReward(const Player& p, const std::vector<NavPassage>& ps, int have, Entry& out, int& need, std::wstring& key);
std::wstring FadeLine(void* movie, const Player& p, Entry* target, bool* useTarget);
// Задания in the Fade: the guide's goal, then this island's essences the guide cannot
// take now, each with why (scan_fade.cpp).
void FadeTasks(void* movie, const Player& p, std::vector<Entry>& out);
// Задания: the items (scan_tasks.cpp); an item's End / Enter / Home when it is not a
// plain target (true: handled).
std::vector<Entry> TaskList(void* movie, const Player& p, const std::vector<Entry>& all);
bool TaskAct(void* movie, const Entry& e, DWORD now);
bool TaskHome(const Entry& e);
// Location guide (scan_locguide.cpp, locguide.txt): a hand-made walkthrough of one location
// (Redcliffe) by the game's live plot flags. On while the party is in a covered location;
// then Задания and Новые задания hold only its steps (newOnes: side quests not taken yet).
bool LocGuideOn();
bool LocHandedOver();  // in an area another guide leads (the Circle Tower Fade)
std::vector<Entry> LocTaskList(const Player& p, const std::vector<Entry>& all, bool newOnes);
void LocGuideTick(void* movie, DWORD now);
bool LocHome(const Entry& e);
std::wstring LocGuideText();
const Entry* ExitTowardArea(const Player& p, const std::vector<Entry>& all, const std::wstring& area);
std::wstring LocSimText(const std::wstring& area, const std::wstring& flags);
std::wstring FadeAttackRisk(void* movie, const Player& p, const Entry& e);
bool FadeHint(void* movie, DWORD now);
bool FadeNext(void* movie, DWORD now);
void WhereNext(void* movie, DWORD now);

}  // namespace scan
