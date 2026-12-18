// World scanner and walk-to, shared by both games. Runs on the game thread inside the
// HUD movie that exists while exploring (Minimap in Origins, CombinedHUD in Dragon
// Age II; menu.cpp IsScannerHost), using the Flash agent's
// DAOAccess.World(), which reads the game's data catalogue: map notes, quest
// destinations, quest givers and party members, with world X/Y in metres.
//
// Keys (exploring only, silent while a menu, popup or conversation is active):
//   PageDown next entry        PageUp previous entry       Home repeat
//   Ctrl+PageDown / Ctrl+PageUp  next / previous category (Все, Персонажи, Статисты,
//        Добыча, Объекты, Выходы, Места, Задания, Отряд, Враги)
//   End  walk to the entry (the game's own click-to-move, move.cpp); End again
//        while walking repeats the order
//   Delete  the current quest's journal text (again within 15 s: the next open quest);
//        changed quest texts are also read out by themselves while exploring
//   ] / [  nearest enemies within 40 m; an enemy's line says its health and which
//        way it faces you (смотрит на вас / к вам боком / к вам спиной)
//   Shift+Enter  walk behind the selected enemy and attack it there
//   F1..F4 (the game's party selection) are followed by the selected name;
//   Shift+Home  everyone's health and distance; Shift+End  companions come to the
//        controlled character; the game's H (hold position) is spoken
//   Ctrl+Backspace / Ctrl+1..9  the game's plot action buttons (Fade forms, armies)
//   Backspace  quickbar list (keys 1..0 with ability names and readiness); the
//        game's 1..0 are echoed, cooldown ends and sustained on/off are spoken
// PageUp/PageDown are the games' secondary zoom keys; the installer frees them in
// KeyBindings.ini (mouse wheel still zooms).
//
// Direction: forward = (-sin o, cos o) for the camera orientation o in degrees;
// a positive relative angle is to the left (proven with the F10 dumps).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#pragma comment(lib, "shell32.lib")
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "game.h"
#include "gfx.h"
#include "log.h"
#include "move.h"
#include "nav.h"
#include "objects.h"
#include <unordered_map>
#include <unordered_set>
#include "scanner.h"
#include "speech.h"
#include "scan_internal.h"
#include "devserver.h"

namespace scan {


std::vector<Entry> g_list;
std::vector<Entry> g_all;  // every entry of the last refresh, all categories
size_t g_sel = 0;
int g_cat = 0;
std::wstring g_selKey, g_area;
DWORD g_snapAt = 0;
double g_snapX = 0, g_snapY = 0;
KeyState g_next, g_prev, g_repeat, g_walk, g_use, g_enemyNext, g_enemyPrev;
// Names of engine objects, by id, for the current area (agent DAOAccess.Names).
std::unordered_map<unsigned, std::wstring> g_objNames;
// When each creature's catalogue answer was taken: hostility changes during a
// scene (test 17:47: Howe's soldiers turned hostile, the cache still said friendly).
std::unordered_map<unsigned, DWORD> g_objNamesAt;
// Health total from the catalogue (Objects.<id>.Attributes.7.Total); 0 = none.
// Test 20:58: creature 1714 "Солдат Хоу" had none, was attacked 53 times over an
// hour and never died: an enemy without health is not offered as a target.
std::unordered_map<unsigned, double> g_objHp;
std::unordered_set<unsigned> g_unreachable;  // enemies an attack could not reach, this area
// Creatures seen not in play in this area (RawObject::inPlay), to log when one wakes.
std::unordered_set<unsigned> g_dormantSeen;
// In a fight hostility is asked again sooner: creatures that turn hostile as the
// fight begins (Часовой 1283, test 2026-11-22 03:06:41) kept the cached friendly
// answer, so "Бой!" came with no enemy and Враги stayed empty for 3 s.
bool g_inFight = false;  // set by CombatTick
DWORD CreatureNameMs() { return g_inFight ? kFightNameMs : kCreatureNameMs; }
// Every cached creature answer counts as old (fight start).
void AgeCreatureNames() {
    DWORD old = GetTickCount() - 100000;
    for (auto& [id, at] : g_objNamesAt) at = old;
}
// Last Refresh timing parts (ms), logged when the whole took long.
double g_tEnum = 0, g_tNames = 0;
size_t g_tAsked = 0;

double NowMs() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}
std::vector<Quest> g_quests;
std::wstring g_questActive;  // Journal.ActivePlot.ResRef: the quest made active in the journal ("" none)
std::unordered_map<std::wstring, std::wstring> g_questSeen;  // resref -> description already known
bool g_questBaseline = false;
unsigned g_questStampNext = 10;
DWORD g_questPollAt = 0, g_questKeyAt = 0;
size_t g_questCycle = 0;
KeyState g_questKey;
KeyState g_quickSave, g_quickLoad;  // F5 / F9, both games' default bindings

// Walk in progress.
bool g_walking = false;
Entry g_target;
DWORD g_walkNextCheck = 0, g_lastMoveAt = 0;
double g_lastX = 0, g_lastY = 0;
std::wstring g_walkArea;     // area of the order: a load ends the watch (test 21:47:
                             // "Буфет, 713 м" said 12 minutes later in Ostagar)
unsigned g_walkerId = 0;
int g_walkRetries = 0;       // orders repeated after a stop (test 22:22: 235 m walk
unsigned g_useOnArrive = 0;    // object id to act on when the walk arrives
// Shift+Enter: walk behind this enemy, then attack it (friend's request 2026-11-25:
// a rogue's big damage is the backstab). The point behind it is followed while
// it turns or moves.
unsigned g_behindId = 0;
// Where the point behind an enemy is now; false when unknown; dead = it died.
std::unordered_set<unsigned> g_walkDoorsTried;
int g_walkDoorOpens = 0;
// Navigation (nav.h, 2026-11-24 after the Circle Tower stall): the way is searched on
// the game's own path grid with doors and barriers that cannot be opened closed, and
// walked leg by leg, so the game's planner never sees the door it would head for.
bool g_navWalk = false;          // this walk follows a searched route
std::vector<NavPoint> g_legs;
size_t g_leg = 0;
int g_walkLearns = 0;            // places learned as blocked during this walk
// Targets walked to in this area (Ctrl+End skips them).
std::unordered_set<std::wstring> g_reached;
// The Fade guide walks to a passage on the way: its arrival is not announced.
bool g_fadeLeg = false;

bool Pressed(KeyState& ks, int vk) {
    bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool fire = down && !ks.down;
    ks.down = down;
    return fire;
}

std::vector<std::wstring> SplitW(const std::wstring& s, wchar_t sep) {
    std::vector<std::wstring> out;
    size_t a = 0;
    while (true) {
        size_t b = s.find(sep, a);
        out.push_back(s.substr(a, b == std::wstring::npos ? std::wstring::npos : b - a));
        if (b == std::wstring::npos) break;
        a = b + 1;
    }
    return out;
}

double Num(const std::wstring& s) { return s.empty() ? 0.0 : wcstod(s.c_str(), nullptr); }

bool InCategory(const Entry& e) {
    // Enemies that an attack could not reach ("Не получается достать") are left out
    // for the rest of the area. Health alone cannot decide it: in the Korcari Wilds
    // (test 23:32) 58 darkspawn had no catalogue health at all.
    if (g_cat == kEnemyCat)
        return ((e.kind == L"creature" && e.extra.find(L"враг") != std::wstring::npos) || e.foe) &&
               !g_unreachable.count((unsigned)_wtoi(e.id.c_str()));
    for (const std::wstring& k : SplitW(kCats[g_cat].kinds, L' '))
        if (k == e.kind) return true;
    return false;
}

// Reads the agent's World() lines into the player and all entries.

// A plain word from a designer tag ("bhn000ip_door_main" -> "дверь") for objects
// that have no name.
std::wstring TagWord(const std::wstring& tag) {
    std::wstring t = tag;
    for (auto& c : t) c = (wchar_t)towlower(c);
    struct W { const wchar_t* part; const wchar_t* word; };
    static const W kWords[] = {
        {L"door", L"дверь"}, {L"gate", L"ворота"}, {L"chest", L"сундук"}, {L"crate", L"ящик"},
        {L"barrel", L"бочка"}, {L"sack", L"мешок"}, {L"box", L"ящик"}, {L"cabinet", L"шкаф"},
        {L"wardrobe", L"шкаф"}, {L"bookcase", L"книжный шкаф"}, {L"book", L"книга"}, {L"desk", L"стол"},
        {L"corpse", L"тело"}, {L"body", L"тело"}, {L"lever", L"рычаг"}, {L"ladder", L"лестница"},
        {L"stair", L"лестница"}, {L"transition", L"переход"}, {L"exit", L"выход"}, {L"container", L"контейнер"},
        {L"vase", L"ваза"}, {L"urn", L"урна"}, {L"pile", L"куча"}, {L"trap", L"ловушка"},
    };
    for (const W& w : kWords)
        if (t.find(w.part) != std::wstring::npos) return w.word;
    return L"";
}

// Raw memory of every live creature, once per area per game session, into
// DAOAccess.objdump.txt next to the log (capped at 6 MB): kept for finding the
// game's "hidden" flag by comparing people the player sees with those he does not
// (camp emissaries, test 2026-11-18 16:20).
bool g_dumpPending = false;
DWORD g_dumpAt = 0;  // the dump waits 5 s after an area change (flags settle after a load)
std::unordered_set<std::wstring> g_dumpedAreas;

void DumpCreatures(const std::vector<RawObject>& objs, const std::wstring& area) {
    std::wstring path = LogPath();
    path = path.substr(0, path.rfind(L'\\') + 1) + L"DAOAccess.objdump.txt";
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fa) && fa.nFileSizeLow > 6u * 1024 * 1024) return;
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    std::string out = "== area " + Utf8(area) + "\n";
    static unsigned char buf[0xC00];
    for (const RawObject& o : objs) {
        if (o.cls != "CCCreature" || o.dead) continue;
        if (!ReadObjectBytes(o.id, buf, sizeof buf)) continue;
        char head[200];
        sprintf_s(head, "obj %u pos %.1f %.1f sel %u %u talk %d f7f0 %d tag ", o.id, o.x, o.y, o.sel23c, o.sel23d,
                  o.talk ? 1 : 0, o.flag7f0);
        out += head + Utf8(o.tag) + " name " + Utf8(o.name) + "\n";
        static const char* hx = "0123456789abcdef";
        for (size_t i = 0; i < sizeof buf; i += 64) {
            char line[200];
            int n = sprintf_s(line, "%04x ", (unsigned)i);
            for (size_t k = 0; k < 64; ++k) {
                line[n++] = hx[buf[i + k] >> 4];
                line[n++] = hx[buf[i + k] & 15];
            }
            line[n++] = '\n';
            out.append(line, n);
        }
    }
    DWORD w = 0;
    WriteFile(h, out.data(), (DWORD)out.size(), &w, nullptr);
    CloseHandle(h);
    LogLine(L"objdump written for \"" + area + L"\" (" + std::to_wstring(out.size()) + L" bytes)");
}

// Creatures parked out of the world: Flemeth at (-58, -18) in the Korcari Wilds,
// 1380 m from the player (test 23:31). Interiors use negative coordinates too (the
// Lothering chantry, -37..4), so only a negative position over 1000 m away counts.
// The target flag +0x23C is NOT a hidden mark: it is 0 for most creatures for a
// second or two after a load and then 1 for all (log 18:51:54 in the chantry: 20
// of 42 at 0, the revered mother and the priests among them, 0 of 42 at 18:56),
// so agent v26's filter on it hid real people and was removed.
bool HiddenCreature(const RawObject& o, const Player& pl, bool) {
    if (o.cls != "CCCreature" || o.dead) return false;
    return (o.x < 0 || o.y < 0) && std::hypot(o.x - pl.x, o.y - pl.y) > 1000.0;
}

// Where a usable placeable belongs, from the game's own action for it
// (placeable_interactions.gda: 15 Area Transition, 11 Loot, 1 Open, 3 Unlock):
// - a transition (the church door in Lothering, test 18:26, sat among 44
//   objects) is an exit;
// - something to loot, or a closed thing to open or unlock that is named or
//   tagged as a container (chest, crate, barrel, sack...), is loot;
// - the rest (inner doors, levers, boards, herbs that are used) stay objects.

bool ContainerWord(const Entry& e) {
    std::wstring low = Lower(e.name + L" " + e.tag);
    static const wchar_t* const kWords[] = {
        L"сундук", L"ящик", L"бочк", L"бочон", L"мешок", L"мешк", L"шкаф", L"урна", L"ваза", L"корзин", L"ларец",
        L"ларч", L"тайник", L"сумк", L"кошел", L"останки", L"труп", L"куча", L"шкатул", L"chest", L"crate",
        L"barrel", L"sack", L"box", L"cabinet", L"wardrobe", L"urn", L"vase", L"basket", L"bag", L"corpse",
        L"body", L"pile", L"container", L"cache", L"remains"};
    for (const wchar_t* w : kWords)
        if (low.find(w) != std::wstring::npos) return true;
    return false;
}

std::wstring PlaceableKind(const Entry& e) {
    auto has = [&](unsigned short a) { return e.act0 == a || e.act1 == a; };
    if (has(15)) return L"exit";
    if (has(11)) return L"loot";
    if ((has(1) || has(3)) && ContainerWord(e)) return L"loot";
    return L"object";
}

// Cunning totals of controlled rogues (the game's GUI data, Objects.<id>.Attributes.5
// .Total; property 5 Cunning in properties.gda), asked again after 5 s.
std::unordered_map<unsigned, double> g_cunning;
std::unordered_map<unsigned, DWORD> g_cunningAt;

void RefreshCunning(void* movie, unsigned id) {
    if (!id) return;
    DWORD now = GetTickCount();
    auto at = g_cunningAt.find(id);
    if (at != g_cunningAt.end() && now - at->second < 5000) return;
    g_cunningAt[id] = now;
    std::wstring v;
    GfxCall(movie, "DAOAccess.Val", {"Objects." + std::to_string(id) + ".Attributes.5.Total"}, &v);
    double c = _wtof(v.c_str());
    if (c <= 0) return;
    auto old = g_cunning.find(id);
    if (old == g_cunning.end() || old->second != c) LogLine(L"lock: cunning of " + std::to_wstring(id) + L" = " + v);
    g_cunning[id] = c;
}

// RawObject::lock with the skill weighed: a rogue whose pick would fail gets 5. The
// game's cursor check (lock 1) does not weigh skill: tester log 2026-12-06, the cottage
// chest (PickLockLevel 40) said "можно вскрыть" and each pick by Leliana gave "Не
// хватает умения". Formula from placeable_core.ncs (games\dao\src\objects.cpp PickRank).
signed char LockState(const RawObject& o) {
    if (o.lock != 1 || o.pickRank < 0 || !o.lockBy) return o.lock;
    auto it = g_cunning.find(o.lockBy);
    if (it == g_cunning.end()) return o.lock;
    double score = std::max(it->second - 10.0, 0.0) + 10.0 * o.pickRank;
    return o.pickLevel < 1000 && score >= o.pickLevel ? 1 : 5;
}

// Adds the engine's own objects: people, usable objects, exits, items on the
// ground. Catalogue entries with the same id (quest targets, party) win.
unsigned g_heroArea = 0;
std::wstring g_heroRoomPrefix;

// An entry of another room of this area list (2026-11-27: in the chantry the guide named
// Dwyn "3 м, сзади" and Owen "4 м": their houses lie at the same coordinates).
bool OtherRoomEntry(const Entry& e) {
    return g_heroArea && g_heroArea != 0xFFFFFFFFu && e.area && e.area != 0xFFFFFFFFu && e.area != g_heroArea;
}

void AddEngineObjects(void* movie, const Player& pl, std::vector<Entry>& out) {
    std::vector<RawObject> objs;
    double t0 = NowMs();
    // Dragon Age II: the position offset inside objects is found on the player first
    // (Origins knows it: its PosOffset() is never negative).
    if (PosOffset() < 0 && pl.ok) CalibratePos((unsigned)_wtoi(pl.id.c_str()), pl.x, pl.y);
    EnumObjects(objs, kMaxObjectId);
    g_tEnum = NowMs() - t0;
    for (const RawObject& o : objs)
        if (o.lock == 1 && o.lockBy) {
            RefreshCunning(movie, o.lockBy);
            break;  // one controlled character for every lock
        }
    // The hero's room: the leader's area object, and the module prefix its own objects
    // carry (votes of area-own tags, "arl110cr_teagan" -> "arl110").
    {
        unsigned heroId = (unsigned)_wtoi(pl.id.c_str());
        unsigned heroArea = 0;
        for (const RawObject& o : objs)
            if (o.id == heroId) heroArea = o.area;
        std::unordered_map<std::wstring, int> votes;
        for (const RawObject& o : objs)
            if (heroArea && o.area == heroArea && AreaOwnTag(o.tag)) votes[Lower(o.tag).substr(0, 6)]++;
        std::wstring best;
        int top = 0;
        for (auto& kv : votes)
            if (kv.second > top || (kv.second == top && kv.first < best)) { top = kv.second; best = kv.first; }
        if (heroArea != g_heroArea || best != g_heroRoomPrefix)
            LogLine(L"room: hero area object " + std::to_wstring(heroArea) + L", prefix " + best + L" (" +
                    std::to_wstring(top) + L" tags)");
        g_heroArea = heroArea;
        g_heroRoomPrefix = best;
    }
    g_tNames = 0;
    g_tAsked = 0;
    if (g_dumpPending && (int)(GetTickCount() - g_dumpAt) >= 0) {
        g_dumpPending = false;
        if (!g_area.empty() && !g_dumpedAreas.count(g_area)) {
            g_dumpedAreas.insert(g_area);
            DumpCreatures(objs, g_area);
        }
    }
    int live = 0, unflagged = 0;
    for (const RawObject& o : objs)
        if (o.cls == "CCCreature" && !o.dead && o.posOk) {
            ++live;
            if (o.sel23c == 0) ++unflagged;
        }
    bool flagUsable = live > 0 && unflagged * 10 < live * 8;
    std::wstring hidden;
    std::unordered_set<std::wstring> known, questKnown;
    for (const Entry& e : out) {
        known.insert(e.id);
        if (e.kind == L"quest" || e.kind == L"giver") questKnown.insert(e.id);
    }
    std::unordered_set<unsigned> knownCreatures;  // quest targets / givers that are creatures
    known.insert(pl.id);
    std::vector<Entry> add;
    std::vector<bool> talkable;  // parallel to add: friendly creature with a conversation
    std::vector<bool> dormant;   // parallel to add: creature not in play (left out below)
    std::wstring woke, offObjs;
    size_t nOffObjs = 0, nOffProps = 0;
    std::wstring ask;
    for (const RawObject& o : objs) {
        if (!o.posOk) continue;
        if (HiddenCreature(o, pl, flagUsable) && !known.count(std::to_wstring(o.id))) {
            hidden += L" " + std::to_wstring(o.id) + L":" + (o.name.empty() ? o.tag : o.name);
            continue;
        }
        // Generic props not in play (tag genip_: sacks, crates, a campfire, charred bodies
        // set out for a later scene) answer nothing: tester log 2026-12-06, 8 of them in
        // Redcliffe each gave "Ничего не произошло", and the area file has them Active 0.
        // Side-quest props of the same kind (liteip_: dead drops and body bags of the rogue
        // quests, 12 in the area files) wait not in play until their quest: the Redcliffe
        // dead drop liteip_rogue_deaddrop4 gave "Ничего не произошло" too. Named ones of the
        // area (the chanter's board arl100ip_chantry_board, also not in play) still work,
        // so only these two families are left out; they come back when the game turns them
        // on. Dragon Age II: every placeable is in play (its objects.cpp), nothing changes.
        std::wstring lowTag = Lower(o.tag);
        if (o.cls == "CCPlaceable" && !o.inPlay && o.usable &&
            (lowTag.rfind(L"genip_", 0) == 0 || lowTag.rfind(L"liteip_", 0) == 0) &&
            !known.count(std::to_wstring(o.id))) {
            ++nOffProps;
            continue;
        }
        // Other objects and exits not in play are kept and logged.
        if (!o.inPlay && ((o.cls == "CCPlaceable" && o.usable) || o.cls == "CCTriggerAreaTransition"))
            if (++nOffObjs <= 40) offObjs += L" " + std::to_wstring(o.id) + L":" + (o.name.empty() ? o.tag : o.name);
        std::wstring kind;
        if (o.cls == "CCCreature" && o.dead && !o.lootable) continue;  // the dead leave the list
        if (o.cls == "CCCreature" && o.dead) kind = L"loot";              // a body to search
        else if (o.cls == "CCCreature") kind = L"creature";
        else if (o.cls == "CCPlaceable" && o.usable) kind = L"object";
        else if (o.cls == "CCTriggerAreaTransition") kind = L"exit";
        // CCItem objects are mostly gear worn by people, with positions that are not
        // theirs (test 2026-11-17 03:30: dozens of guard shields "23 m" away); loot on
        // the ground is a placeable (bag), so items are left out.
        else continue;
        if (kind == L"item") {
            // Carried items may sit exactly on their owner: keep only items on the ground.
            bool carried = std::hypot(o.x - pl.x, o.y - pl.y) < 0.05;
            for (const Entry& m : out)
                if (m.kind == L"party" && std::hypot(o.x - m.x, o.y - m.y) < 0.05) carried = true;
            if (carried) continue;
        }
        std::wstring id = std::to_wstring(o.id);
        if (known.count(id)) {
            for (Entry& m : out)
                if (m.id == id && m.objTag.empty()) m.objTag = o.tag;
            // A quest target or giver that is a creature keeps its catalogue entry, but
            // its hostility is asked like any creature's (the Sloth demon, see Entry::foe).
            if (kind == L"creature" && questKnown.count(id)) {
                knownCreatures.insert(o.id);
                bool stale = !g_objNames.count(o.id) ||
                             (std::hypot(o.x - pl.x, o.y - pl.y) <= kRecheckRange &&
                              (int)(GetTickCount() - g_objNamesAt[o.id]) > (int)CreatureNameMs());
                if (stale) ask += (ask.empty() ? L"" : L",") + id;
            }
            continue;
        }
        Entry e;
        e.kind = kind;
        e.id = id;
        e.x = o.x;
        e.y = o.y;
        e.name = o.name;  // from memory; the catalogue name below wins when there is one
        e.tag = o.tag;
        e.act0 = o.act0;
        e.act1 = o.act1;
        e.lock = LockState(o);
        if (o.dead) e.extra = L"тело";
        add.push_back(e);
        talkable.push_back(o.talk && o.flag7f0 == 0);
        // Creatures not in play (RawObject::inPlay): reserve waves, ambushes, people of
        // a later scene, companions parked outside the party. Catalogue entries such
        // as the party never get here (known above).
        bool sleeping = o.cls == "CCCreature" && !o.dead && !o.inPlay;
        dormant.push_back(sleeping);
        if (sleeping) g_dormantSeen.insert(o.id);
        else if (o.cls == "CCCreature" && g_dormantSeen.erase(o.id))
            woke += L" " + id + L":" + (o.name.empty() ? o.tag : o.name);
        // Asked once; creatures within kRecheckRange again after kCreatureNameMs
        // (hostility changes in a scene). Re-asking every creature of the area on
        // every key press was suspected in the lag report of 2026-11-18.
        bool stale = !g_objNames.count(o.id) ||
                     (kind == L"creature" && std::hypot(o.x - pl.x, o.y - pl.y) <= kRecheckRange &&
                      (int)(GetTickCount() - g_objNamesAt[o.id]) > (int)CreatureNameMs());
        if (stale) ask += (ask.empty() ? L"" : L",") + id;
    }
    if (!ask.empty()) {
        std::wstring txt;
        double t1 = NowMs();
        GfxCall(movie, "DAOAccess.Names", {Utf8(ask)}, &txt);
        g_tNames = NowMs() - t1;
        auto ids = SplitW(ask, L',');
        g_tAsked = ids.size();
        auto lines = SplitW(txt, L'\n');
        for (size_t i = 0; i < ids.size(); ++i) {
            std::wstring name, extra;
            if (i < lines.size()) {
                auto f = SplitW(lines[i], L'\t');
                name = f.size() > 0 ? f[0] : L"";
                if (f.size() > 2 && f[2] == L"1") extra += L"враг ";
                if (f.size() > 3 && f[3] == L"1") extra += L"мёртв";
                if (!extra.empty()) name += L"|" + extra;
                g_objHp[(unsigned)_wtoi(ids[i].c_str())] = f.size() > 4 ? Num(f[4]) : 0.0;
            }
            g_objNames[(unsigned)_wtoi(ids[i].c_str())] = name;
            g_objNamesAt[(unsigned)_wtoi(ids[i].c_str())] = GetTickCount();
        }
    }
    for (Entry& e : out) {
        unsigned uid = (unsigned)_wtoi(e.id.c_str());
        if ((e.kind != L"quest" && e.kind != L"giver") || !knownCreatures.count(uid)) continue;
        const std::wstring& n = g_objNames[uid];
        size_t bar = n.find(L'|');
        e.foe = bar != std::wstring::npos && n.find(L"враг", bar) != std::wstring::npos &&
                n.find(L"мёртв", bar) == std::wstring::npos;
        if (e.foe) e.hpKnown = g_objHp[uid] > 0;
    }
    std::wstring slept, contra;
    size_t nSlept = 0;
    for (size_t k = 0; k < add.size(); ++k) {
        Entry& e = add[k];
        unsigned uid = (unsigned)_wtoi(e.id.c_str());
        if (dormant[k]) {
            // A creature not in play cannot be hit (Dragon Age II test 19:55: every
            // enemy attacked without health was one). Kept only if the catalogue
            // shows its health, which would mean the flag is wrong.
            // Hired companions waiting at camp are in the area too, not in play, yet
            // with health (Стэн and пупсик at 160-190 m on the road, log 2026-11-24
            // 02:47): the approval list (every hired companion) tells them apart.
            static std::unordered_set<unsigned> s_comp;
            static DWORD s_compAt = 0;
            if (g_objHp[uid] > 0 && (s_compAt == 0 || GetTickCount() - s_compAt > 30000)) {
                s_compAt = GetTickCount();
                s_comp.clear();
                std::wstring txt;
                if (GfxCall(movie, "DAOAccess.Approval", {}, &txt))
                    for (const std::wstring& line : SplitW(txt, L'\n')) {
                        unsigned cid = (unsigned)_wtoi(line.c_str());
                        if (cid) s_comp.insert(cid);
                    }
            }
            if (g_objHp[uid] > 0 && !s_comp.count(uid)) {
                contra += L" " + e.id;
            } else {
                ++nSlept;
                if (nSlept <= 40) slept += L" " + e.id;
                continue;
            }
        }
        std::wstring n = g_objNames[uid];
        size_t bar = n.find(L'|');
        if (bar != std::wstring::npos) {
            if (e.extra != L"тело") e.extra = n.substr(bar + 1);  // a body is no longer an enemy
            n.resize(bar);
        }
        if (e.kind == L"creature") {
            e.hpKnown = g_objHp[uid] > 0;
            // Friendly: a character with a conversation, or a статист (cursor code
            // 0x70CAD0 gives such creatures no action).
            if (e.extra.find(L"враг") == std::wstring::npos) e.kind = talkable[k] ? L"person" : L"extra";
        }
        if (n.empty()) n = e.name;  // memory name
        if (n.empty()) n = TagWord(e.tag);
        if (n.empty())
            n = e.kind == L"object" ? L"объект" : e.kind == L"exit" ? L"выход" : L"существо";
        e.name = n;
        if (e.kind == L"object") e.kind = PlaceableKind(e);
        out.push_back(e);
    }
    // Every entry gets its engine object's room (catalogue entries share the object id).
    std::unordered_map<std::wstring, unsigned> areaOf;
    for (const RawObject& o : objs) areaOf[std::to_wstring(o.id)] = o.area;
    for (Entry& e : out) {
        auto a = areaOf.find(e.id);
        if (a != areaOf.end()) e.area = a->second;
    }
    if (!woke.empty()) LogLine(L"scan woke:" + woke);
    static std::wstring s_lastSlept;
    std::wstring sl = L"scan not in play left out: " + std::to_wstring(nSlept) + L":" + slept +
                      (contra.empty() ? L"" : L" | flag contradicted by health:" + contra) +
                      L" | not in play props left out: " + std::to_wstring(nOffProps) +
                      L" | not in play objects kept: " + std::to_wstring(nOffObjs) + L":" + offObjs;
    if (sl != s_lastSlept) LogLine(sl);
    s_lastSlept = sl;
    static std::wstring s_lastHidden;
    std::wstring sum = L"scan hidden creatures (" + std::to_wstring(unflagged) + L" of " + std::to_wstring(live) +
                       L" without the target flag" + (flagUsable ? L"" : L", flag ignored") + L"):" + hidden;
    if (sum != s_lastHidden) LogLine(sum);
    s_lastHidden = sum;
}

// Doors all read "Дверь" (test 17:26: 20 of them in the castle). Each gets the
// nearest map note (room names such as "Комната Фергюса") as "возле: ...".
// HYPOTHESIS: map notes sit inside or at the door of their room.
void LabelDoors(std::vector<Entry>& all) {
    for (Entry& e : all) {
        if (e.kind != L"object" && e.kind != L"exit") continue;
        std::wstring low = e.name + L" " + e.tag;
        for (auto& c : low) c = (wchar_t)towlower(c);
        if (low.find(L"двер") == std::wstring::npos && low.find(L"ворот") == std::wstring::npos &&
            low.find(L"door") == std::wstring::npos && low.find(L"gate") == std::wstring::npos)
            continue;
        const Entry* best = nullptr;
        double bestD = kDoorNoteRange;
        for (const Entry& n : all) {
            if (n.kind != L"note" || n.name.empty()) continue;
            double d = std::hypot(n.x - e.x, n.y - e.y);
            if (d < bestD) { bestD = d; best = &n; }
        }
        if (best) e.name += L", возле: " + best->name;
    }
}

// Lower case for Latin and Cyrillic (the CRT's "C" locale only folds ASCII).
std::wstring Lower(std::wstring s) {
    for (auto& c : s) {
        if (c >= 0x410 && c <= 0x42F) c = (wchar_t)(c + 0x20);
        else if (c == 0x401) c = 0x451;
        else c = (wchar_t)towlower(c);
    }
    return s;
}

bool Letter(wchar_t c) { return (c >= 0x400 && c <= 0x4FF) || iswalpha(c); }

// Lower-case words of a text, markup (<emp>...</emp>) left out.
std::vector<std::wstring> Words(const std::wstring& text) {
    std::vector<std::wstring> v;
    std::wstring cur;
    bool tag = false;
    for (wchar_t c : Lower(text) + L" ") {
        if (c == L'<') tag = true;
        if (!tag && Letter(c)) { cur += c; continue; }
        if (c == L'>') tag = false;
        if (!cur.empty()) v.push_back(cur);
        cur.clear();
    }
    return v;
}

bool IsBeing(const Entry& e) {
    return e.kind == L"person" || e.kind == L"extra" || e.kind == L"party" || e.kind == L"creature";
}

// Doubles the player met in the camp (test 2026-11-18 15:10): every companion has
// a map note at their spot ("Морриган", tag wp_camp_gen00fl_morrigan) beside the
// person herself, and the world map exit was there three times (exit note plus
// two placeables "Карта мира"). People and objects are what Enter acts on, so:
// - a map note with the name of a creature in the area goes;
// - a companion spot note (tag "gen00fl", the dog's note says "Пес" while the dog
//   is named by the player) goes when a creature stands within 6 m of it;
// - a map note or exit note goes when an object or exit of the same name is
//   within 25 m (the door "Церковь" beside the note "Церковь", "Доска певчего").
// Same-named objects all stay: the rule that dropped one within 5 m of another
// (agent v25) hid separate bodies and crates in Lothering ("Разбойник",
// "Мертвый храмовник", "Ящик", log 16:52) and missed the two world map tables,
// which stand 8 m apart.
void Dedupe(std::vector<Entry>& all) {
    std::vector<bool> drop(all.size(), false);
    // A shop note (icon ico_mm_store, "Купец" in Lothering, test 18:51: the only
    // entry of "Места") marks the merchant standing there: the person within 10 m
    // gets ", торговец" and the note goes.
    for (size_t i = 0; i < all.size(); ++i) {
        if (all[i].kind != L"note" || all[i].extra.find(L"ico_mm_store") == std::wstring::npos) continue;
        Entry* best = nullptr;
        double bestD = 10.0;
        for (Entry& o : all) {
            if (o.kind != L"person" && o.kind != L"giver") continue;
            double d = std::hypot(o.x - all[i].x, o.y - all[i].y);
            if (d < bestD) { bestD = d; best = &o; }
        }
        if (!best) continue;
        std::wstring low = Lower(best->name);
        if (low.find(L"торгов") == std::wstring::npos && low.find(L"купец") == std::wstring::npos)
            best->name += L", торговец";
        drop[i] = true;
    }
    for (size_t i = 0; i < all.size(); ++i) {
        Entry& e = all[i];
        std::wstring name = Lower(e.name);
        if (name.empty()) continue;
        bool note = e.kind == L"note" || (e.kind == L"exit" && e.extra.find(L"ico_mm_") != std::wstring::npos);
        if (note) {
            bool spot = Lower(e.extra).find(L"gen00fl") != std::wstring::npos;
            for (size_t j = 0; j < all.size() && !drop[i]; ++j) {
                const Entry& o = all[j];
                if (j == i) continue;
                double d = std::hypot(o.x - e.x, o.y - e.y);
                if (IsBeing(o) && (Lower(o.name) == name || (spot && d <= 6.0))) drop[i] = true;
                // Exit notes and plain map notes: the object (door) of that name is what
                // Enter uses (test 18:26: the player stood on the note "Церковь",
                // pressed Enter, only walked; the door object:14895 "Церковь" opens it).
                if ((o.kind == L"object" || o.kind == L"exit" || o.kind == L"loot") &&
                    o.extra.find(L"ico_mm_") == std::wstring::npos && Lower(o.name) == name && d <= 25.0)
                    drop[i] = true;
            }
        }
    }
    std::vector<Entry> out;
    std::wstring gone;
    for (size_t i = 0; i < all.size(); ++i) {
        if (drop[i]) gone += L" " + all[i].Key() + L" \"" + all[i].name + L"\"";
        else out.push_back(all[i]);
    }
    if (!gone.empty()) {
        static std::wstring s_lastGone;
        if (gone != s_lastGone) LogLine(L"scan doubles dropped:" + gone);
        s_lastGone = gone;
    }
    all.swap(out);
}

bool ReadWorld(void* movie, Player& pl, std::vector<Entry>& out) {
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.World", {}, &txt) || txt.empty()) return false;
    for (const std::wstring& line : SplitW(txt, L'\n')) {
        if (line.empty()) continue;
        auto f = SplitW(line, L'\t');
        if (f.size() < 6) continue;
        if (f[0] == L"player") {
            pl.id = f[1]; pl.name = f[2]; pl.x = Num(f[3]); pl.y = Num(f[4]); pl.orient = Num(f[5]);
            pl.ok = !f[3].empty();
            continue;
        }
        if (f[3].empty() && f[4].empty()) continue;  // no position
        Entry e;
        e.kind = f[0]; e.id = f[1]; e.name = f[2]; e.x = Num(f[3]); e.y = Num(f[4]); e.extra = f[5];
        // Map notes with the exit icon are the area's exits (Ostagar: "Королевский
        // тракт", "Дикие земли Коркари"; "Выходы" was empty there, test 21:53).
        if (e.kind == L"note" && e.extra.find(L"ico_mm_exit") != std::wstring::npos) e.kind = L"exit";
        if (e.kind == L"quest") {
            // extra = "ActiveQuest|Tooltip"; the tooltip is the quest's name (test 17:07:
            // "Поручение отца"). Some targets have no object name (quest:218).
            size_t bar = e.extra.find(L'|');
            if (bar != std::wstring::npos) e.tag = e.extra.substr(bar + 1);
            if (e.name.empty()) e.name = L"отметка";
        }
        out.push_back(e);
    }
    // A quest marker may be a map note (test 18:04: quest:1074 = note:1074 "Главный
    // зал", with no object name): use the note's name.
    for (Entry& q : out)
        if (q.kind == L"quest" && q.name == L"отметка")
            for (const Entry& n : out)
                if ((n.kind == L"note" || n.kind == L"exit") && n.id == q.id && !n.name.empty()) q.name = n.name;
    return pl.ok;
}

double Dist(const Player& p, const Entry& e) { return std::hypot(e.x - p.x, e.y - p.y) * kMetresPerUnit; }

// People and статисты with the same name, kFoldMin or more of them, become one
// entry at the nearest of them (test 21:49, Ostagar: 28 "Солдат" and 14 "Пес
// мабари" among 91 creatures; the player paged to entry 121). End and Enter act
// on that nearest one.
void Fold(const Player& p, std::vector<Entry>& list) {
    std::unordered_map<std::wstring, int> counts;
    for (const Entry& e : list)
        if (e.kind == L"person" || e.kind == L"extra") counts[e.kind + L"|" + e.name]++;
    std::unordered_map<std::wstring, size_t> rep;  // group -> index in out
    std::vector<Entry> out;
    for (const Entry& e : list) {
        std::wstring g = e.kind + L"|" + e.name;
        auto c = counts.find(g);
        if (c == counts.end() || c->second < kFoldMin) { out.push_back(e); continue; }
        auto r = rep.find(g);
        if (r == rep.end()) {
            rep[g] = out.size();
            out.push_back(e);
            out.back().count = c->second;
        } else if (Dist(p, e) < Dist(p, out[r->second])) {
            int n = out[r->second].count;
            out[r->second] = e;
            out[r->second].count = n;
        }
    }
    list.swap(out);
}

std::wstring Direction(const Player& p, const Entry& e) {
    double dx = e.x - p.x, dy = e.y - p.y;
    if (std::hypot(dx, dy) < 1.0) return L"";
    const double kPi = 3.14159265358979;
    double rel = std::atan2(-dx, dy) * 180.0 / kPi - p.orient;
    while (rel > 180) rel -= 360;
    while (rel <= -180) rel += 360;
    static const wchar_t* const kSectors[] = {L"впереди", L"впереди слева", L"слева", L"сзади слева",
                                              L"сзади", L"сзади справа", L"справа", L"впереди справа"};
    return kSectors[(int)std::floor((rel + 22.5 + 360.0) / 45.0) % 8];
}

std::wstring KindWord(const Entry& e) {
    if (!e.lead.empty()) {  // an item of Задания: its quest, then the target's own word
        Entry base = e;
        base.lead.clear();
        return e.lead + L": " + KindWord(base);
    }
    if (e.kind == L"quest") return e.tag.empty() ? L"цель задания, " : L"цель задания «" + e.tag + L"», ";
    if (e.kind == L"giver") return L"задание, ";
    if (e.kind == L"mention") return e.tag.empty() ? L"особое, " : L"по заданию «" + e.tag + L"», ";
    if (e.kind == L"party") return L"спутник, ";
    if (e.kind == L"exit") return L"выход, ";
    if (e.kind == L"creature" && e.extra.find(L"враг") != std::wstring::npos) return L"враг, ";
    return L"";
}

// What the game would do with a placeable now (its two actions, ids of
// placeable_interactions.gda, see PlaceableKind): the door's state or the verb,
// spoken after the name. Test 2026-11-21/22: doors 1 Open (closed) 15 times, 2
// Close (open) 20, 3 Unlock (locked) 6; 5 Use (altar, portal, lyrium vein); 6
// Examine (bookcases, books, statues). Exits (15) and loot (11) say it by kind.
bool HasAct(const Entry& e, unsigned short a) { return e.act0 == a || e.act1 == a; }

// What the game's own lock check says for the controlled character (RawObject::lock),
// as a sighted player reads it from the lock cursor: grey with "Не удаётся открыть",
// or a usable one. 2026-12-04, tester in the Redcliffe chantry: 8 presses on locked
// chests, each "Заперто, пробую открыть" and then silence.
std::wstring LockWord(signed char lock) {
    switch (lock) {
        case 1: return L", можно вскрыть";
        case 2: return L", есть ключ";
        case 3: return L", нужен ключ";
        case 4: return L", вскрыть может разбойник";
        case 5: return L", не хватает умения";
        default: return L"";
    }
}

bool DoorLike(const Entry& e) {
    std::wstring low = Lower(e.name + L" " + e.tag);
    return low.find(L"двер") != std::wstring::npos || low.find(L"door") != std::wstring::npos ||
           low.find(L"ворот") != std::wstring::npos || low.find(L"gate") != std::wstring::npos ||
           low.find(L"решетк") != std::wstring::npos || low.find(L"решётк") != std::wstring::npos;
}

std::wstring ActState(const Entry& e) {
    std::wstring k = e.kind == L"mention" ? e.origin : e.kind;
    if (k != L"object" && k != L"exit" && k != L"loot") return L"";
    if (!e.act0 && !e.act1) return L"";
    // Gates ("Ворота") are plural; other doors and bars feminine; the rest neuter.
    std::wstring low = Lower(e.name);
    bool door = DoorLike(e);
    bool plural = low.find(L"ворот") != std::wstring::npos;
    const wchar_t* end = !door ? L"о" : plural ? L"ы" : L"а";
    if (HasAct(e, 3)) return std::wstring(L"заперт") + end + LockWord(e.lock);
    if (k == L"loot") return L"";
    if (door && HasAct(e, 1)) return std::wstring(L"закрыт") + end;
    if (door && HasAct(e, 2)) return std::wstring(L"открыт") + end;
    if (HasAct(e, 7)) return L"ловушка, обезвредить";
    if (HasAct(e, 12)) return L"ловушка";
    if (HasAct(e, 1)) return L"открыть";
    if (HasAct(e, 2)) return L"закрыть";
    if (HasAct(e, 5)) return L"использовать";
    if (HasAct(e, 10)) return L"поговорить";
    if (HasAct(e, 4)) return L"разрушить";
    if (HasAct(e, 13)) return L"опрокинуть";
    if (HasAct(e, 16) || HasAct(e, 17)) return L"повернуть";
    if (HasAct(e, 18)) return L"починить";
    if (HasAct(e, 8)) return L"укрытие";
    if (HasAct(e, 6)) return L"только осмотреть";
    return L"";
}

// The name with the state after its own part: "Дверь, закрыта, возле: Кухня".
std::wstring NameWithState(const Entry& e) {
    std::wstring n = e.name.empty() ? std::wstring(L"без имени") : e.name;
    std::wstring st = ActState(e);
    if (st.empty()) return n;
    size_t at = n.find(L", возле:");  // ("near" is a windows.h macro)
    if (at == std::wstring::npos) return n + L", " + st;
    return n.substr(0, at) + L", " + st + n.substr(at);
}

std::wstring DistText(double d) {
    return d < 1.5 ? std::wstring(L"рядом") : std::to_wstring((int)std::lround(d)) + L" м";
}

// Origins, the Circle Tower Fade (areas cir300-cir370). From the game files
// (2026-11-24: .are placed objects, .utp templates, plot texts, talk table): the
// passages need a form the hero learns there. Templates and their names:
// cir000ip_fade_mouse_hole "Мышиная нора" (mouse form, from the mouse in the Raw
// Fade), cir000ip_fade_spirit_portal "Дверь для духов" (spirit form, the templar
// spirit of the Darkspawn Invasion), cir000ip_fade_golem_door "Тяжелая дверь"
// (golem form, the cursed mage of Mage Asunder), fire (form "огненное создание",
// the templar of the Burning Tower; abilities "Принятие формы: дух / огненное
// создание / голем", talk table 337477-337482), cir000ip_fade_pedistal "Теневой пьедестал"
// (travel between the islands), cir000ip_raw_fade_jump / _barr "Теневой портал".
// Passages come in pairs whose tags end in _a and _b (cir310wp_mouse_1_a / _b);
// using one end puts the hero at the other. Tags are matched first, the Russian
// names when a tag says nothing.
std::wstring FadeNeed(const Entry& e) {
    std::wstring t = Lower(e.tag), n = Lower(e.name);
    auto has = [](const std::wstring& s, const wchar_t* w) { return s.find(w) != std::wstring::npos; };
    // English names (games without a Russian talk table): Mouse Hole, Spirit Door,
    // Massive Door, Fade Pedestal, Fade Portal.
    if (has(t, L"mouse") || has(n, L"мышиная нора") || has(n, L"mouse hole")) return L"нужна форма мыши";
    if (has(t, L"spirit_portal") || has(t, L"wp_spirit") || has(n, L"дверь для духов") || has(n, L"spirit door"))
        return L"нужна форма духа";
    if (has(t, L"golem_door") || has(n, L"тяжелая дверь") || has(n, L"тяжёлая дверь") || has(n, L"massive door"))
        return L"нужна форма голема";
    if (has(t, L"fade_pedistal") || has(n, L"теневой пьедестал") || has(n, L"fade pedestal"))
        return L"переход между островами Тени";
    if (has(t, L"cir300ip_fade_portal") || has(n, L"теневой портал") || has(n, L"fade portal")) return L"теневой портал";
    return L"";
}

// The other end of a paired Fade passage (same tag, _a <-> _b), as "второй конец:
// 15 м, слева", or empty when the tag has no pair or the other end is not listed.
std::wstring FadePartner(const Player& p, const Entry& e) {
    std::wstring t = Lower(e.tag);
    if (t.size() < 3 || t.compare(0, 3, L"cir") != 0) return L"";
    if (t.size() < 2 || t[t.size() - 2] != L'_' || (t.back() != L'a' && t.back() != L'b')) return L"";
    std::wstring other = t.substr(0, t.size() - 1) + (t.back() == L'a' ? L'b' : L'a');
    for (const Entry& x : g_all) {
        if (Lower(x.tag) != other) continue;
        std::wstring dir = Direction(p, x);
        return L"второй конец: " + DistText(Dist(p, x)) + (dir.empty() ? L"" : L", " + dir);
    }
    return L"";
}

// ", 72%" for a live enemy, ", здоровье 72%" for a party member; empty for others
// or when the catalogue gives no health (defined after ReadCombat).

void SpeakEntry(const Player& p, const wchar_t* why, void* movie) {
    if (g_list.empty()) {
        LogLine(L"scan empty in category " + std::wstring(kCats[g_cat].name));
        Speak(std::wstring(kCats[g_cat].name) + L": ничего не найдено", true);
        return;
    }
    const Entry& e = g_list[g_sel];
    g_selKey = e.Key();
    if (e.kind == L"task") {  // Задания: a guide line or a quest with no step here
        std::wstring say = e.lead + (e.name.empty() ? L"" : L", " + e.name) + L": " + e.note;
        if (!e.noPos) {
            std::wstring d = Direction(p, e);
            say += L", " + DistText(Dist(p, e)) + (d.empty() ? L"" : L", " + d);
        }
        say += L", " + std::to_wstring(g_sel + 1) + L" из " + std::to_wstring(g_list.size());
        LogLine(std::wstring(L"scan ") + why + L" " + e.Key() + L" \"" + say + L"\"");
        Speak(say, true);
        return;
    }
    std::wstring dir = Direction(p, e);
    std::wstring fade = FadeNeed(e);
    if (!fade.empty()) {
        std::wstring partner = FadePartner(p, e);
        if (!partner.empty()) fade += L", " + partner;
    }
    // Reachability from the path grid (nav.h); party members are always near.
    int reach = e.kind == L"party" ? -1 : NavReachable(p.x, p.y, e.x, e.y, (unsigned)_wtoi(e.id.c_str()));
    // Health while browsing (player 2026-11-25: on pause the enemies' health was
    // not spoken; it only came after Enter).
    std::wstring hp = movie ? HealthWord(movie, e, p) : L"";
    std::wstring say = (e.foe ? L"враг, " : L"") + KindWord(e) + NameWithState(e) + hp +
                       (fade.empty() ? L"" : L", " + fade) +
                       (e.count > 1 ? L", всего " + std::to_wstring(e.count) + L", ближайший" : L"") +
                       (e.extra == L"тело" ? L", тело" : L"") + (reach == 0 ? L", не дойти" : L"") + L", " +
                       DistText(Dist(p, e)) +
                       (dir.empty() ? L"" : L", " + dir) + L", " + std::to_wstring(g_sel + 1) + L" из " +
                       std::to_wstring(g_list.size());
    wchar_t pos[160];
    swprintf_s(pos, L" | player %.2f %.2f o=%.1f entry %.2f %.2f", p.x, p.y, p.orient, e.x, e.y);
    LogLine(std::wstring(L"scan ") + why + L" " + e.Key() + L" \"" + say + L"\" extra=" + e.extra + pos);
    Speak(say, true);
}

// Quest steps the designers gave no marker (test 2026-11-18 17:08: "talk to the
// revered mother" about Sten, no marker anywhere, the player did not know where to
// look). People, objects, places and exits whose name appears in an open quest's
// text are copied into "Задания" as "по заданию «...»". Russian words change
// endings ("преподобной матерью" for "Преподобная мать"), so each word of the name
// (3 letters or more) must share its start with a word of the text: 3 letters for
// short words, up to 6 for long ones. Bodies and enemies are left out (a bandit
// quest would mark every bandit).
bool WordMatch(const std::wstring& w, const std::wstring& t) {
    size_t n = 0;
    while (n < w.size() && n < t.size() && w[n] == t[n]) ++n;
    size_t need = w.size() <= 4 ? 3 : std::min<size_t>(w.size() - 2, 6);
    return n >= need;
}

// Words of a text written with a capital letter inside a sentence (names:
// "Стэна", "Мириам"), lower-cased; sentence starts and the heading do not count.
std::vector<std::wstring> NameWords(const std::wstring& text) {
    std::vector<std::wstring> v;
    std::wstring cur;
    bool tag = false, start = true, cap = false;
    for (wchar_t c : text + L" ") {
        if (c == L'<') tag = true;
        if (!tag && Letter(c)) {
            if (cur.empty()) cap = (c >= 0x410 && c <= 0x42F) || c == 0x401 || (c >= L'A' && c <= L'Z');
            cur += c;
            continue;
        }
        if (!cur.empty()) {
            if (cap && !start) v.push_back(Lower(cur));
            start = false;
            cur.clear();
        }
        if (c == L'>') tag = false;
        if (c == L'.' || c == L'!' || c == L'?' || c == L':' || c == L'\n') start = true;
    }
    return v;
}

// Test 18:10 (Lothering): 40 "Беженец", 3 "Храмовник", "Разбойник", "Торговец",
// "Купец" were listed because the texts speak of refugees, templars, bandits. Now
// only one of a kind in the area (a name met twice is a crowd), no статисты, and a
// one-word name must stand in the text as a name (capital letter inside a
// sentence: "Стэна"); multi-word names ("Преподобная мать", "Старейшина Мириам")
// match by every word.
void AddMentions(std::vector<Entry>& all) {
    struct QW { std::wstring title; std::vector<std::wstring> words, names; };
    std::vector<QW> qs;
    for (const Quest& q : g_quests)
        if (!q.completed && !q.desc.empty()) qs.push_back({QuestTitle(q), Words(q.desc), NameWords(q.desc)});
    if (qs.empty()) return;
    // kind|lower name -> how many, things standing within 2 m of each other counted once
    // (2026-11-26: "Тело Ниалла" is a body and a bodybag on one spot, and the Litany step
    // was dropped as a crowd).
    std::unordered_map<std::wstring, std::vector<std::pair<double, double>>> spots;
    for (const Entry& e : all) {
        auto& v = spots[e.kind + L"|" + Lower(e.name)];
        bool same = false;
        for (auto& q : v) same = same || std::hypot(q.first - e.x, q.second - e.y) < 2.0;
        if (!same) v.push_back({e.x, e.y});
    }
    std::unordered_map<std::wstring, int> seen;
    for (auto& kv : spots) seen[kv.first] = (int)kv.second.size();
    std::unordered_set<std::wstring> added;
    std::vector<Entry> add;
    for (const Entry& e : all) {
        bool kindOk = e.kind == L"person" || e.kind == L"object" || e.kind == L"exit" || e.kind == L"note" ||
                      e.kind == L"loot";
        if (!kindOk || e.extra == L"тело") continue;
        if (seen[e.kind + L"|" + Lower(e.name)] > 1) continue;
        std::wstring base = e.name.substr(0, e.name.find(L", возле:"));
        if (added.count(Lower(base))) continue;
        std::vector<std::wstring> nw;
        bool longWord = false;
        // Words that say what it is, not who: "Тело Ниалла" matches a text about Niall.
        static const wchar_t* const kGeneric[] = {L"тело", L"труп", L"останки", L"мешок", L"сумка"};
        for (const std::wstring& w : Words(base)) {
            bool generic = false;
            for (const wchar_t* g : kGeneric) generic = generic || Lower(w) == g;
            if (w.size() >= 3 && !generic) { nw.push_back(w); longWord = longWord || w.size() >= 4; }
        }
        if (nw.empty() || !longWord) continue;
        for (const QW& q : qs) {
            const std::vector<std::wstring>& pool = nw.size() == 1 ? q.names : q.words;
            bool all3 = true;
            for (const std::wstring& w : nw) {
                bool hit = false;
                for (const std::wstring& t : pool)
                    if (WordMatch(w, t)) { hit = true; break; }
                if (!hit) { all3 = false; break; }
            }
            if (!all3) continue;
            added.insert(Lower(base));
            Entry m = e;
            m.origin = e.kind;
            m.kind = L"mention";
            m.tag = q.title;
            add.push_back(m);
            break;
        }
    }
    for (Entry& m : add) all.push_back(m);
}

// Objects the designers placed for this area's story (player 2026-11-24: "приходится
// хаотично тыкать на все объекты"): a tag of the area's own module, "cir210ip_...",
// "cir210cr_owain" (three letters, three digits, ip/cr/..., underscore), unlike the
// stock ones every area shares (genip_door..., corpse_shambling, abomination_rage).
// Circle Tower level 2 from the .are: Овэйн, Годвин, the blood mages, the amulet
// body, Irving's desk, shelf and book, the toppled statue. They join Задания as
// "особое, <name>"; the walk and Enter act on them as on the original entry.
bool AreaOwnTag(const std::wstring& tag) {
    std::wstring t = Lower(tag);
    if (t.size() < 9 || t[8] != L'_') return false;
    for (int i = 0; i < 3; ++i)
        if (t[i] < L'a' || t[i] > L'z') return false;
    for (int i = 3; i < 6; ++i)
        if (t[i] < L'0' || t[i] > L'9') return false;
    if (t.compare(0, 3, L"gen") == 0 || t.compare(0, 2, L"zz") == 0) return false;
    return true;
}

void AddSpecials(std::vector<Entry>& all) {
    std::unordered_set<std::wstring> mentioned;
    for (const Entry& e : all)
        if (e.kind == L"mention" || e.kind == L"quest" || e.kind == L"giver") mentioned.insert(e.id);
    // Redcliffe tags its whole militia (arl100cr_militia_1..4 "Ополченец", objdump
    // 2026-11-24): a name met twice among them is a crowd, not a story piece.
    auto candidate = [&](const Entry& e) {
        bool kindOk = e.kind == L"person" || e.kind == L"object" || e.kind == L"loot";
        return kindOk && !e.id.empty() && e.extra != L"тело" && AreaOwnTag(e.tag);
    };
    std::unordered_map<std::wstring, int> names;
    for (const Entry& e : all)
        if (candidate(e)) names[Lower(e.name)]++;
    std::vector<Entry> add;
    for (const Entry& e : all) {
        if (!candidate(e) || mentioned.count(e.id) || names[Lower(e.name)] > 1) continue;
        Entry m = e;
        m.origin = e.kind;
        m.kind = L"mention";
        m.tag.clear();  // no quest title: KindWord says "особое"
        add.push_back(m);
    }
    for (Entry& m : add) all.push_back(m);
}

// Fresh positions every press; the order is rebuilt only when the snapshot is
// old, the player moved, the area or the category changed, so paging is stable.
// The world as the scanner lists it: catalogue, engine objects, mentions, the quest
// guide and the area's own objects.
bool BuildWorld(void* movie, Player& p, std::vector<Entry>& all) {
    if (!ReadWorld(movie, p, all)) return false;
    AddEngineObjects(movie, p, all);
    Dedupe(all);
    LabelDoors(all);
    AddMentions(all);
    AddQuestGuide(movie, p, all);
    AddSpecials(all);
    return true;
}

// A step of the active quest was just done (scan_quests.cpp PollQuests): its next step.
void AnnounceNextStep(void* movie) {
    Player p;
    std::vector<Entry> all;
    if (!BuildWorld(movie, p, all)) return;
    for (const Entry& t : TaskList(movie, p, all)) {
        if (t.quest != g_questActive) continue;
        std::wstring say = L"Шаг задания выполнен.";
        if (!t.noPos) {
            std::wstring dir = Direction(p, t);
            say += L" Дальше: " + KindWord(t) + NameWithState(t) + L", " + DistText(Dist(p, t)) +
                   (dir.empty() ? L"" : L", " + dir) + L". Задания, Enter";
        }
        LogLine(L"steps: next " + t.Key() + L" \"" + say + L"\"");
        Speak(say, false);
        return;
    }
}

bool Refresh(void* movie, DWORD now, Player& p, bool force) {
    std::vector<Entry> all;
    double t0 = NowMs();
    if (!ReadWorld(movie, p, all)) {
        LogLine(L"scan: World() gave no player");
        return false;
    }
    double tWorld = NowMs() - t0;
    AddEngineObjects(movie, p, all);
    // An enemy marked unreachable that stands this close is clearly reachable (test
    // 2026-11-22 02:29: spiders marked while the game was paused then fought the
    // player at 2 m and were only in Все).
    for (const Entry& e : all) {
        unsigned uid = (unsigned)_wtoi(e.id.c_str());
        if (!g_unreachable.count(uid) || Dist(p, e) > 5.0) continue;
        g_unreachable.erase(uid);
        LogLine(L"combat reachable again: " + e.Key() + L" \"" + e.name + L"\" " + DistText(Dist(p, e)));
    }
    Dedupe(all);
    LabelDoors(all);
    AddMentions(all);
    AddQuestGuide(movie, p, all);
    AddSpecials(all);
    g_all = all;
    double total = NowMs() - t0;
    if (total > 30.0) {
        wchar_t b[200];
        swprintf_s(b, L"scan timing: %.0f ms (world %.0f, objects %.0f, names %.0f for %u)", total, tWorld, g_tEnum,
                   g_tNames, (unsigned)g_tAsked);
        LogLine(b);
    }
    std::vector<Entry> fresh;
    if (g_cat == kQuestCat) {
        fresh = TaskList(movie, p, all);  // one item per quest, the guide first (scan_tasks.cpp)
    } else if (g_cat == kNewCat) {
        fresh = NewQuestList(movie, p, all);  // here first, then other places (scan_steps.cpp)
    } else {
        for (const Entry& e : all)
            if (InCategory(e) && !OtherRoomEntry(e)) fresh.push_back(e);  // houses at the same place
        if (g_cat != kEnemyCat) Fold(p, fresh);
    }
    std::wstring area;
    GfxCall(movie, "DAOAccess.Val", {"Area.Name"}, &area);
    bool stale = force || (int)(now - g_snapAt) >= (int)kStaleMs || (int)(now - g_snapAt) < 0 ||
                 std::hypot(p.x - g_snapX, p.y - g_snapY) > kStaleMove || area != g_area;
    if (area != g_area) {
        LogLine(L"scan area \"" + area + L"\" (was \"" + g_area + L"\")");
        g_area = area;
        g_selKey.clear();
        g_objNames.clear();
        g_unreachable.clear();
        g_dormantSeen.clear();
        g_walking = false;
        g_reached.clear();
        NavResetArea();
        g_dumpPending = true;
        g_dumpAt = GetTickCount() + 5000;
    }
    if (stale) {
        if (g_cat != kQuestCat && g_cat != kNewCat)  // Задания keep the guide's order
            std::sort(fresh.begin(), fresh.end(), [&](const Entry& a, const Entry& b) { return Dist(p, a) < Dist(p, b); });
        g_list.swap(fresh);
        g_snapAt = now;
        g_snapX = p.x;
        g_snapY = p.y;
        std::vector<std::wstring> lines{L"scan rebuild " + std::to_wstring(g_list.size()) + L" entries, category " +
                                        kCats[g_cat].name + L", area \"" + area + L"\""};
        for (const Entry& e : g_list)
            lines.push_back(L"  " + e.Key() + L" \"" + e.name + L"\" " + std::to_wstring((int)std::lround(Dist(p, e))) +
                            L" m extra=" + e.extra +
                            (e.act0 || e.act1 ? L" act=" + std::to_wstring(e.act0) + L"/" + std::to_wstring(e.act1) : L"") +
                            (e.lock ? L" lock=" + std::to_wstring(e.lock) : L""));
        LogLines(lines);
    } else {
        // Same order; update positions, drop vanished entries, append newcomers.
        std::vector<Entry> kept;
        for (const Entry& old : g_list)
            for (const Entry& f : fresh)
                if (f.Key() == old.Key()) { kept.push_back(f); break; }
        for (const Entry& f : fresh) {
            bool known = false;
            for (const Entry& k : kept) known = known || k.Key() == f.Key();
            if (!known) kept.push_back(f);
        }
        g_list.swap(kept);
    }
    g_sel = 0;
    for (size_t i = 0; i < g_list.size(); ++i)
        if (g_list[i].Key() == g_selKey) { g_sel = i; break; }
    return true;
}

// Ctrl+End: walk to the next thing worth going to that can be reached now, without
// paging the lists (player 2026-11-24: the whole game by scanner and autowalk, no
// manual walking in big tangled areas). Order: quest targets and people or objects
// that move a quest on; the exit the quest guide points to; other exits; then the
// nearest part of the area not explored yet. Things already walked to in this area
// are skipped. Within a group the shortest way wins. Nothing left: what closes the way.
void WhereNext(void* movie, DWORD now) {
    if (FadeNext(movie, now)) return;
    Player p;
    if (!Refresh(movie, now, p, true)) { Speak(L"Сканер недоступен", true); return; }
    NavMarkVisited(p.x, p.y);
    struct Cand { const Entry* e; int group; double metres; };
    std::vector<Cand> cands;
    bool grid = NavReachable(p.x, p.y, p.x, p.y, 0) >= 0;
    for (const Entry& e : g_all) {
        int group = -1;
        if (e.kind == L"quest" || e.kind == L"giver") group = 0;
        else if (e.kind == L"mention" && e.origin != L"exit") group = 0;
        else if (e.kind == L"mention" && e.origin == L"exit") group = 1;
        else if (e.kind == L"exit") group = 2;
        if (group < 0 || e.foe || e.extra.find(L"враг") != std::wstring::npos) continue;
        // Walked to already (an exit is listed both as itself and as a guide mention).
        if (g_reached.count(e.Key()) || (!e.id.empty() && g_reached.count(L"id:" + e.id))) continue;
        if (Dist(p, e) <= kNear) continue;  // already here
        double m = grid ? NavPathMetres(p.x, p.y, e.x, e.y, (unsigned)_wtoi(e.id.c_str())) : Dist(p, e);
        if (m < 0) continue;  // cannot be reached now
        cands.push_back({&e, group, m});
    }
    std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) {
        return a.group != b.group ? a.group < b.group : a.metres < b.metres;
    });
    std::wstring log = L"where next:";
    for (size_t i = 0; i < cands.size() && i < 8; ++i)
        log += L" " + std::to_wstring(cands[i].group) + L":" + cands[i].e->Key() + L"(" +
               std::to_wstring((int)cands[i].metres) + L")";
    if (!cands.empty()) {
        LogLine(log);
        Entry t = *cands[0].e;
        static const wchar_t* const kWhy[] = {L"задание", L"дальше по заданию", L"выход"};
        StartWalk(p, t, now, std::wstring(L"Дальше, ") + kWhy[cands[0].group] + L". ");
        return;
    }
    NavPoint fr;
    double fm = 0;
    if (NavFrontier(p.x, p.y, 8.0, fr, &fm)) {
        LogLine(log + L" none; frontier " + std::to_wstring(fr.x) + L" " + std::to_wstring(fr.y) + L" " +
                std::to_wstring((int)fm) + L" m");
        Entry t;
        t.kind = L"note";
        t.name = L"неизведанное место";
        t.x = fr.x;
        t.y = fr.y;
        StartWalk(p, t, now, L"Дальше, разведка. ");
        return;
    }
    LogLine(log + L" none; no frontier");
    if (!grid) {
        Speak(L"Дальше: новых целей поблизости нет", true);
        return;
    }
    std::wstring why = BlockerText(p);
    // Live enemies that can be reached: often the barrier falls when they do.
    const Entry* foe = nullptr;
    double fd = 1e9;
    for (const Entry& e : g_all) {
        if (!(e.foe || e.extra.find(L"враг") != std::wstring::npos)) continue;
        double m = NavPathMetres(p.x, p.y, e.x, e.y, (unsigned)_wtoi(e.id.c_str()));
        if (m >= 0 && m < fd) { fd = m; foe = &e; }
    }
    std::wstring s = L"Здесь всё изведано. " + (why.empty() ? std::wstring(L"Новых путей не найдено.") : why);
    if (foe) s += L" Рядом враг: " + foe->name + L", " + DistText(Dist(p, *foe)) + L". Возможно, проход откроется после боя.";
    Speak(s, true);
}

}  // namespace scan

using namespace scan;


namespace scan {

// The verb said on Enter, from the placeable's own action (a locked door was silent:
// "Вторая дверь", 7 presses, test 2026-11-22 00:4x). A locked one says what the game's
// lock check allows the controlled character now (read again: the selection may have
// changed since the list was built).
std::wstring UseVerb(const Entry& e, unsigned id) {
    if (HasAct(e, 3)) {
        RawObject o;
        signed char lock = id && ReadObject(id, o) ? LockState(o) : e.lock;
        switch (lock) {
            case 1: return L"Вскрываю замок: ";
            case 2: return L"Открываю ключом: ";
            case 3: return L"Заперто, нужен ключ: ";
            case 4: return L"Заперто, вскрыть может разбойник, выберите его: ";
            case 5: return L"Заперто, не хватает умения: ";
            default: return L"Заперто, пробую открыть: ";
        }
    }
    if (HasAct(e, 1)) return L"Открываю: ";
    if (HasAct(e, 2)) return L"Закрываю: ";
    if (HasAct(e, 11)) return L"Обыскиваю: ";
    if (HasAct(e, 5)) return L"Использую: ";
    if (HasAct(e, 6)) return L"Осматриваю: ";
    if (HasAct(e, 15)) return L"Переход: ";
    return L"Действие: ";
}

// After Enter on an object the game may do nothing at all: tester 2026-12-04 in the
// Redcliffe chantry pressed a crate 3 times ("Обыскиваю") and a bookshelf 5 times
// ("Осматриваю") and heard nothing more. The watch waits until the controlled
// character has stood still for a moment; when no screen, conversation, floating text,
// alert or change of the object came, it says "Ничего не произошло".
struct UseWatch {
    unsigned id = 0, player = 0;
    std::wstring name;
    DWORD at = 0, stillAt = 0, checkAt = 0, deadline = 0;
    float x = 0, y = 0;
    unsigned short act0 = 0, act1 = 0;
    bool usable = false;
};
UseWatch g_useWatch;
constexpr DWORD kUseQuietMs = 2500, kUseStillMs = 1500, kUseGiveUpMs = 12000;

void StartUseWatch(const Entry& e, unsigned id, const std::wstring& playerId, DWORD now) {
    g_useWatch.id = 0;
    if (!id || (!e.act0 && !e.act1) || HasAct(e, 15)) return;  // people, exits: they answer by themselves
    RawObject o;
    if (!ReadObject(id, o)) return;
    if (HasAct(e, 3) && (o.lock == 3 || o.lock == 4)) return;  // the reason is already said
    UseWatch w;
    w.id = id;
    w.player = (unsigned)_wtoi(playerId.c_str());
    w.name = e.name;
    w.at = w.stillAt = now;
    w.checkAt = now + 250;
    w.deadline = now + kUseGiveUpMs;
    w.act0 = o.act0;
    w.act1 = o.act1;
    w.usable = o.usable;
    RawObject pl;
    if (w.player && ReadObject(w.player, pl)) {
        w.x = pl.x;
        w.y = pl.y;
    }
    g_useWatch = w;
}

void UseWatchTick(void* movie, DWORD now, bool menuOpen) {
    UseWatch& w = g_useWatch;
    if (!w.id || (int)(now - w.checkAt) < 0) return;
    w.checkAt = now + 250;
    auto done = [&](const wchar_t* why) {
        LogLine(L"use watch " + std::to_wstring(w.id) + L" \"" + w.name + L"\": " + why + L" after " +
                std::to_wstring(now - w.at) + L" ms");
        w.id = 0;
    };
    if (menuOpen) return done(L"screen");
    if ((int)(LastNoticeAt() - w.at) >= 0 && LastNoticeAt() != 0) return done(L"notice");
    RawObject o;
    if (!ReadObject(w.id, o)) return done(L"object gone");
    if (o.act0 != w.act0 || o.act1 != w.act1 || o.usable != w.usable) return done(L"object changed");
    std::wstring paused;
    GfxCall(movie, "DAOAccess.Val", {"Client.Paused"}, &paused);
    RawObject pl;
    bool moved = w.player && ReadObject(w.player, pl) && std::hypot(pl.x - w.x, pl.y - w.y) > 0.2;
    if (moved) {
        w.x = pl.x;
        w.y = pl.y;
    }
    if (moved || paused == L"1" || paused == L"true") {
        w.stillAt = now;
        if ((int)(w.deadline - (now + 3000)) < 0) w.deadline = now + 3000;
    }
    if ((int)(now - w.at) >= (int)kUseQuietMs && (int)(now - w.stillAt) >= (int)kUseStillMs) {
        done(L"nothing");
        Speak(L"Ничего не произошло", false);
        return;
    }
    if ((int)(now - w.deadline) >= 0) return done(L"gave up");
}

}  // namespace scan

void ScannerTick(void* movie, DWORD now, bool menuOpen) {
    if (DevMode()) DevPump(movie);  // Claude's questions from the dev server (devserver.h)
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    bool usable = pid == GetCurrentProcessId() && !menuOpen;

    bool next = Pressed(g_next, VK_NEXT), prev = Pressed(g_prev, VK_PRIOR);
    bool rep = Pressed(g_repeat, VK_HOME), walk = Pressed(g_walk, VK_END), use = Pressed(g_use, VK_RETURN);
    bool enemyNext = Pressed(g_enemyNext, VK_OEM_6), enemyPrev = Pressed(g_enemyPrev, VK_OEM_4);
    bool questKey = Pressed(g_questKey, VK_DELETE);
    bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;

    if (menuOpen) g_walking = false;  // a conversation or menu ends the watch quietly
    else {
        if (usable) CancelWalkByKeys();
        WatchWalk(movie, now);
        PollQuests(movie, now, false);
        CombatTick(movie, now);
        AllyTick(movie, now);
        QuickbarTick(movie, now);
        PartyTick(movie, now);
        PlotTick(movie, now);
        FadeTick(movie, now);
        PuzzleTick(movie, now);
    }
    for (int f = 0; f < 4; ++f)
        if (Pressed(g_fKeys[f], VK_F1 + f) && usable) {
            g_partyForce = true;  // say the selection even when it did not change
            g_partyForceAt = now;
        }
    bool shiftDown = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;

    // Quickbar keys: the game's own 1..0 (Ctrl+digit belongs to the menu reader)
    // and Backspace for the list.
    int slotKey = -1, plotKey = -1;
    for (int d = 0; d < 10; ++d)
        if (Pressed(g_slotKeys[d], d == 9 ? '0' : '1' + d)) {
            if (ctrl) plotKey = d;
            else slotKey = d;
        }
    bool listKey = Pressed(g_listKey, VK_BACK);
    // The game's quick save and quick load (F5, F9 in KeyBindings.ini of both games)
    // gave no sound at all (2026-11-24: the save landed in QuickSave_1 unannounced).
    // Only the game in front is checked: the save screen the game shows at once
    // counts as a menu, and a press in that frame was lost (log 2026-11-24 09:13:32).
    bool front = pid == GetCurrentProcessId();
    if (Pressed(g_quickSave, VK_F5) && front) Speak(L"Быстрое сохранение", true);
    if (Pressed(g_quickLoad, VK_F9) && front) Speak(L"Быстрая загрузка", true);
    if (usable && plotKey >= 0 && plotKey < 9) { UsePlotAction(movie, plotKey); return; }
    if (usable && slotKey >= 0) { SlotKeyPressed(movie, slotKey); return; }
    if (usable && listKey && ctrl) { SpeakPlotActions(movie); return; }
    if (usable && listKey) { SpeakQuickbar(movie); return; }

    UseWatchTick(movie, now, menuOpen);
    if (!usable || !(next || prev || rep || walk || use || enemyNext || enemyPrev || questKey)) return;
    g_useWatch.id = 0;  // the player moved on (Enter starts a new watch below)

    if (questKey && shiftDown) {
        SpeakApproval(movie);
        return;
    }
    if (questKey) return;  // Delete alone: nothing since 2026-11-26 (all of it is in Задания)
    if (walk && shiftDown) {
        GatherParty(movie);
        return;
    }
    if (walk && ctrl) return;  // Ctrl+End: nothing since 2026-11-26 (player: a needless double of Задания, Enter)
    // Ctrl+Enter: companions attack the enemies that attack the selected ally (or the one
    // the last warning named); Ctrl+Shift+Enter sends you too (player's idea 2026-12-10).
    if (use && ctrl) {
        DefendSelected(movie, now, shiftDown);
        return;
    }

    // ] / [ : nearest live enemies, re-sorted on every press (they move).
    if (enemyNext || enemyPrev) {
        bool switching = g_cat != kEnemyCat;
        g_cat = kEnemyCat;
        if (switching) g_selKey.clear();
        std::wstring keep = g_selKey;
        Player p;
        if (!Refresh(movie, now, p, true)) { Speak(L"Сканер недоступен", true); return; }
        // Refresh(force) sorted by distance: keep the close ones only.
        size_t total = g_list.size();
        while (!g_list.empty() && Dist(p, g_list.back()) > kEnemyRange) g_list.pop_back();
        if (g_list.empty()) {
            LogLine(L"scan enemies: none within range, " + std::to_wstring(total) + L" in the area");
            Speak(L"Врагов поблизости нет", true);
            g_selKey.clear();
            return;
        }
        size_t n = g_list.size(), cur = n;
        for (size_t i = 0; i < n; ++i)
            if (g_list[i].Key() == keep) cur = i;
        if (cur == n) g_sel = enemyNext ? 0 : n - 1;  // nothing chosen yet, or it died
        else g_sel = enemyNext ? (cur + 1) % n : (cur + n - 1) % n;
        SpeakEntry(p, enemyNext ? L"enemy-next" : L"enemy-prev", movie);
        return;
    }

    if (ctrl && (next || prev)) {
        g_cat = (g_cat + (next ? 1 : kCatCount - 1)) % kCatCount;
        g_selKey.clear();
        Player p;
        if (!Refresh(movie, now, p, true)) { Speak(L"Сканер недоступен", true); return; }
        LogLine(L"scan category " + std::wstring(kCats[g_cat].name) + L" " + std::to_wstring(g_list.size()));
        if (g_cat == kQuestCat && g_list.empty()) {
            Speak(L"Задания: открытых заданий нет", true);
            return;
        }
        if (g_cat == kNewCat && g_list.empty()) {
            Speak(StepsLive() ? L"Новые задания: ничего не найдено" : L"Новые задания: флаги сюжета не читаются", true);
            return;
        }
        Speak(std::wstring(kCats[g_cat].name) + L", " + std::to_wstring(g_list.size()), true);
        return;
    }

    Player p;
    if (!Refresh(movie, now, p, false)) {
        Speak(L"Сканер недоступен", true);
        return;
    }
    if (g_list.empty() && g_cat == kQuestCat) {
        Speak(L"Открытых заданий нет", true);
        return;
    }
    if (g_list.empty()) { SpeakEntry(p, L"empty", movie); return; }
    size_t n = g_list.size();
    if (next) {
        if (!g_selKey.empty()) g_sel = (g_sel + 1) % n;
        SpeakEntry(p, L"next", movie);
    } else if (prev) {
        g_sel = g_selKey.empty() ? n - 1 : (g_sel + n - 1) % n;
        SpeakEntry(p, L"prev", movie);
    } else if (rep) {
        if (shiftDown) SpeakParty(movie);
        else if (g_cb.in) SpeakCombatStatus(movie, now);
        else if ((g_cat == kQuestCat || g_cat == kNewCat) && !g_selKey.empty() && TaskHome(g_list[g_sel])) {}
        else SpeakEntry(p, L"repeat", movie);
    } else if (walk) {
        if (g_selKey.empty()) { Speak(L"Сначала выберите объект клавишами PageUp и PageDown", true); return; }
        if (TaskAct(movie, g_list[g_sel], now)) return;
        StartWalk(p, g_list[g_sel], now);
    } else if (use) {
        // The game's own default action (talk, open, use, pick up, attack), walking
        // there first, as a click on the object. Map notes are places: walk.
        if (g_selKey.empty()) { Speak(L"Сначала выберите объект клавишами PageUp и PageDown", true); return; }
        if (TaskAct(movie, g_list[g_sel], now)) return;
        if (shiftDown) {
            std::wstring risk = FadeAttackRisk(movie, p, g_list[g_sel]);
            if (!risk.empty()) {
                Speak(L"Не захожу за спину: " + g_list[g_sel].name + L" " + risk, true);
                return;
            }
            GoBehind(movie, p, now);
            return;
        }
        const Entry& e = g_list[g_sel];
        unsigned id = (unsigned)_wtoi(e.id.c_str());
        if (e.kind == L"note" || e.origin == L"note") {
            // A place on the map is only a point; when a door or an exit stands within
            // 10 m of it (a building's entrance), Enter uses that instead.
            const Entry* door = nullptr;
            double best = 10.0;
            for (const Entry& o : g_all) {
                if (o.kind != L"exit" && o.kind != L"object") continue;
                if (o.extra.find(L"ico_mm_") != std::wstring::npos || o.extra == L"тело") continue;
                std::wstring low = Lower(o.name + L" " + o.tag);
                bool doorish = o.kind == L"exit" || low.find(L"двер") != std::wstring::npos ||
                               low.find(L"ворот") != std::wstring::npos || low.find(L"door") != std::wstring::npos ||
                               low.find(L"gate") != std::wstring::npos || low.find(L"trans") != std::wstring::npos;
                double d = std::hypot(o.x - e.x, o.y - e.y);
                if (doorish && d < best) { best = d; door = &o; }
            }
            if (!door) { StartWalk(p, e, now); return; }
            id = (unsigned)_wtoi(door->id.c_str());
            LogLine(L"note " + e.Key() + L" uses nearby " + door->Key() + L" \"" + door->name + L"\" " +
                    std::to_wstring(best) + L" m");
            Speak(L"Вход: " + door->name, true);
        }
        if (id == 0) { StartWalk(p, e, now); return; }
        std::wstring inCombat;
        GfxCall(movie, "DAOAccess.Val", {"GUI.SelectedChar.InCombat"}, &inCombat);
        if (inCombat.empty()) GfxCall(movie, "DAOAccess.Val", {"Party.Leader.InCombat"}, &inCombat);
        bool fighting = inCombat == L"1" || g_cb.in;
        // An ability the game waits to aim (Shock: its key starts the game's own
        // targeting, which only a mouse click ends): cast it on this creature as that
        // click would (objects.h CastPendingOn). The game walks into range itself.
        bool being = e.foe || e.kind == L"creature" || e.kind == L"person" || e.kind == L"extra" ||
                     e.kind == L"party" || e.origin == L"person";
        if (being && PendingAbility() != 0) {
            unsigned ability = 0;
            int c = CastPendingOn(id, fighting, &ability);
            if (c > 0) {
                std::wstring an;
                for (int i = 0; i < 10; ++i)
                    if (g_slots[i].value == std::to_wstring(ability)) an = g_slots[i].name;
                for (int i = 0; i < 10; ++i) g_slots[i].pending = false;
                g_castValue = std::to_wstring(ability);
                g_castAt = GetTickCount64();
                if (an.empty()) an = L"Умение";
                if (e.foe || e.extra.find(L"враг") != std::wstring::npos) {
                    if (id != g_cb.target) SetTarget(id, e.name);
                    if (!g_cb.attackAt) g_cb.attackAt = now;
                }
                CombatRead r = ReadCombat(movie, id);
                int tp = Pct(r.thp, r.thpMax);
                Speak(an + L": " + e.name + (tp >= 0 ? L", " + std::to_wstring(tp) + L"%" : L"") +
                          (c == 3 ? L", по месту" : L""),
                      true);
                g_walking = false;
                return;
            }
            if (c == -3) {
                Speak(L"Нельзя применить на эту цель: " + e.name, true);
                return;
            }
            if (c < 0) {
                Speak(c == -4 ? L"Игра не приняла цель: " + e.name : L"Сбой мода при применении, записан в журнал",
                      true);
                return;
            }
        }
        // The Fade: no melee order the game would carry out through fire.
        if (e.foe || e.extra.find(L"враг") != std::wstring::npos || e.kind == L"creature") {
            std::wstring risk = FadeAttackRisk(movie, p, e);
            if (!risk.empty()) {
                LogLine(L"fade attack refused: " + e.Key() + L" \"" + e.name + L"\" " + risk);
                Speak(L"Не атакую: " + e.name + L" " + risk + L", игра поведёт героя через огонь. Отойдите и ждите, "
                      L"пока враг подойдёт, или бейте умением издалека",
                      true);
                return;
            }
        }
        // Far away and not fighting: walk there, act on arrival (kUseFar).
        if (!fighting && Dist(p, e) > kUseFar) {
            LogLine(L"use " + e.Key() + L" \"" + e.name + L"\" far (" + DistText(Dist(p, e)) + L"): walk first");
            StartWalk(p, e, now);
            if (g_walking) g_useOnArrive = id;
            return;
        }
        // In a fight the combat mode gives the order (DA2: the catalogue has no
        // InCombat field, so every attack of test 19:55 went through explore mode).
        int action = InteractWith(id, fighting);
        LogLine(L"use " + e.Key() + L" \"" + e.name + L"\" -> action " + std::to_wstring(action));
        // An ability waiting for its target (test 19:23: Enter on the enemy after
        // key 2 used Удар щитом, its cooldown started).
        int pend = -1;
        for (int i = 0; i < 10; ++i)
            if (g_slots[i].pending && !SlotEmpty(g_slots[i])) pend = i;
        if (action == 4) {
            // The "no harm" clock starts with the first order on this target; the
            // player presses Enter every few seconds, which must not restart it.
            bool newTarget = id != g_cb.target;
            if (newTarget) SetTarget(id, e.name);
            if (newTarget || !g_cb.attackAt) g_cb.attackAt = now;
            CombatRead r = ReadCombat(movie, id);
            int tp = Pct(r.thp, r.thpMax);
            g_cb.targetBucket = Bucket(r.thp, r.thpMax);
            // DA2 fights are fast: the player presses Enter for every blow (test
            // 19:55: up to 25 presses on one enemy, each said "Атакую"). Only a
            // new target is spoken; further blows are silent, the target's health
            // is still told in quarters by CombatTick, its death by the kill line.
            bool again = !newTarget && pend < 0;
            if (pend >= 0) {
                Speak(g_slots[pend].name + L": " + e.name + (tp >= 0 ? L", " + std::to_wstring(tp) + L"%" : L""), true);
                g_slots[pend].pending = false;
            } else if (!again) {
                Speak(L"Атакую: " + e.name + (tp >= 0 ? L", " + std::to_wstring(tp) + L"%" : L""), true);
            }
            g_walking = false;
        } else if (action > 0) {
            Speak(UseVerb(e, id) + e.name, true);
            StartUseWatch(e, id, p.id, now);
            g_walking = false;
        } else if (action == 0) {
            Speak(L"Нет действия. Иду к объекту", true);
            StartWalk(p, e, now);
        } else {
            Speak(L"Не удалось. Иду к объекту", true);
            StartWalk(p, e, now);
        }
    }
}

void ScannerDumpObjects(void* movie) {
    std::vector<RawObject> objs;
    DWORD t0 = GetTickCount();
    EnumObjects(objs, kMaxObjectId);
    DWORD t1 = GetTickCount();
    std::unordered_map<std::string, int> counts;
    for (const RawObject& o : objs) counts[o.cls + "/" + std::to_string(o.type)]++;
    std::vector<std::wstring> lines{L"objects: " + std::to_wstring(objs.size()) + L" in " + std::to_wstring(t1 - t0) +
                                    L" ms; explore mode " + (ExploreMode() ? L"captured" : L"not captured") +
                                    L", combat mode " + (CombatMode() ? L"captured" : L"not captured")};
    for (auto& c : counts) lines.push_back(L"  class " + Widen(c.first.c_str()) + L" x" + std::to_wstring(c.second));
    std::wstring ask;
    size_t shown = 0;
    for (const RawObject& o : objs) {
        if (shown++ >= 150) break;
        ask += (ask.empty() ? L"" : L",") + std::to_wstring(o.id);
    }
    std::wstring txt;
    GfxCall(movie, "DAOAccess.Names", {Utf8(ask)}, &txt);
    auto names = SplitW(txt, L'\n');
    for (size_t i = 0; i < objs.size() && i < 150; ++i) {
        const RawObject& o = objs[i];
        wchar_t b[200];
        swprintf_s(b, L"  id %u %S type %u pos %.2f %.2f %.2f usable %d f7f0 %d talk %d | ", o.id, o.cls.c_str(),
                   o.type, o.x, o.y, o.z, (int)o.usable, o.flag7f0, (int)o.talk);
        lines.push_back(std::wstring(b) + L"mem name \"" + o.name + L"\" tag \"" + o.tag + L"\" | catalogue " +
                        (i < names.size() ? names[i] : std::wstring()));
    }
    LogLines(lines);
}

