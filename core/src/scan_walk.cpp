// Walking to a target: routes on the path grid, doors on the way, the walk watch.
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"

namespace scan {


// A blocker's spoken name: its own, else what it is.
std::wstring BlockerName(const NavBlocker& b) {
    if (b.learned) return L"непроходимое место";
    if (!b.name.empty()) return b.name;
    std::wstring t = Lower(b.tag);
    if (t.find(L"barrier") != std::wstring::npos) return L"магический барьер";
    if (t.find(L"gate") != std::wstring::npos) return L"ворота";
    if (t.find(L"door") != std::wstring::npos) return L"дверь";
    return L"преграда";
}

// "Путь перекрывает: магический барьер, 21 м, справа." for the nearest blocker on the
// border of the region the hero can reach now, or empty.
std::wstring BlockerText(const Player& p) {
    std::vector<NavBlocker> bl = NavBorderBlockers(p.x, p.y);
    if (bl.empty()) return L"";
    Entry at;
    at.x = bl[0].x;
    at.y = bl[0].y;
    std::wstring dir = Direction(p, at);
    std::wstring s = L"Путь перекрывает: " + BlockerName(bl[0]) + L", " + DistText(Dist(p, at)) +
                     (dir.empty() ? L"" : L", " + dir) + L".";
    std::wstring log = L"nav border blockers:";
    for (const NavBlocker& b : bl)
        log += L" " + std::to_wstring(b.id) + L" " + b.tag + L" (" + std::to_wstring(b.x) + L"," + std::to_wstring(b.y) +
               L")" + (b.learned ? L" learned" : L"");
    LogLine(log);
    return s;
}

// The point the walker heads for now: the current leg's end, or the target.
void LegPoint(double& x, double& y) {
    if (g_navWalk && g_leg < g_legs.size()) {
        x = g_legs[g_leg].x;
        y = g_legs[g_leg].y;
    } else {
        x = g_target.x;
        y = g_target.y;
    }
}

bool OrderLeg(const Player& p) {
    double x, y;
    LegPoint(x, y);
    return g_walkerId && MoveCreatureTo(g_walkerId, x, y, p.x, p.y);
}

void StartWalk(const Player& p, const Entry& e, DWORD now, const std::wstring& prefix) {
    unsigned id = (unsigned)_wtoi(p.id.c_str());
    unsigned targetId = (unsigned)_wtoi(e.id.c_str());
    std::vector<NavPoint> legs;
    double metres = -1;
    NavResult nr = NavRoute(p.x, p.y, e.x, e.y, targetId, legs, &metres);
    if (nr != NavResult::NoGrid) LogLine(NavLastInfo());
    else {
        // No path grid fits here: the old straight walk. Logged so areas without a
        // grid can be found (check 2026-11-25).
        wchar_t b[120];
        swprintf_s(b, L" at %.1f %.1f in \"%s\", walking straight", p.x, p.y, g_area.c_str());
        LogLine(NavLastInfo() + b);
    }
    if (nr == NavResult::Unreachable) {
        LogLine(L"walk unreachable " + e.Key() + L" \"" + e.name + L"\" " + DistText(Dist(p, e)));
        std::wstring why = BlockerText(p);
        Speak(prefix + L"Сейчас не дойти: " + e.name + L". " + (why.empty() ? L"Прохода не найдено." : why), true);
        return;
    }
    g_navWalk = nr == NavResult::Ok;
    g_legs = legs;
    g_leg = 0;
    double fx = e.x, fy = e.y;
    if (g_navWalk && !g_legs.empty()) {
        fx = g_legs[0].x;
        fy = g_legs[0].y;
    }
    bool ok = id != 0 && MoveCreatureTo(id, fx, fy, p.x, p.y);
    LogLine(L"walk " + std::wstring(ok ? L"issued" : L"refused") + L" to " + e.Key() + L" \"" + e.name + L"\" " +
            DistText(Dist(p, e)) + (g_navWalk ? L", route " + std::to_wstring(g_legs.size()) + L" legs" : L""));
    if (!ok) {
        Speak(L"Не удалось отдать приказ", true);
        return;
    }
    // A way much longer than the straight line is said, so a turn away is expected.
    std::wstring way;
    if (g_navWalk && metres > 0 && metres > Dist(p, e) * 1.4 + 5.0)
        way = L", в обход, путь " + std::to_wstring((int)std::lround(metres)) + L" м";
    Speak(prefix + L"Иду: " + e.name + L", " + DistText(Dist(p, e)) + way, true);
    g_walkLearns = 0;
    g_useOnArrive = 0;  // set again by the caller when Enter walks first
    g_behindId = 0;     // set again by Shift+Enter
    g_walking = true;
    g_target = e;
    g_lastX = p.x;
    g_lastY = p.y;
    g_lastMoveAt = now;
    g_walkNextCheck = now + 500;
    g_walkArea = g_area;
    g_walkerId = id;
    g_walkRetries = 0;
    g_walkDoorsTried.clear();
    g_walkDoorOpens = 0;
}

bool DoorWord(const std::wstring& s) {
    std::wstring low = Lower(s);
    for (const wchar_t* w : {L"door", L"gate", L"двер", L"ворот", L"решетк", L"решётк"})
        if (low.find(w) != std::wstring::npos) return true;
    return false;
}

// The nearest closed or locked door within kDoorBlockRange of the walker (open doors,
// action 2 Close, do not block; the walk's own target is not in the way).
bool FindBlockingDoor(const Player& p, RawObject& door) {
    std::vector<RawObject> objs;
    EnumObjects(objs, kMaxObjectId);
    unsigned target = g_target.id.empty() ? 0 : (unsigned)_wtoi(g_target.id.c_str());
    double best = kDoorBlockRange;
    bool found = false;
    for (const RawObject& o : objs) {
        if (o.cls != "CCPlaceable" || !o.posOk || !o.inPlay || o.id == target) continue;
        if (!DoorWord(o.tag) && !DoorWord(o.name)) continue;
        if (FloorHatch(o)) continue;  // a trap door in the floor is walked over
        if (o.act0 == 2 || o.act1 == 2) continue;
        double d = std::hypot(o.x - p.x, o.y - p.y);
        if (d < best) {
            best = d;
            door = o;
            found = true;
        }
    }
    return found;
}

// A stop beside a closed door: open it (true, the watch waits for the next stop and
// then repeats the order with fresh retries), or end the walk when it is locked.
bool HandleBlockingDoor(const Player& p, double d, DWORD now) {
    RawObject door;
    if (g_walkDoorOpens >= kDoorOpensPerWalk || !FindBlockingDoor(p, door) || g_walkDoorsTried.count(door.id))
        return false;
    std::wstring name = door.name.empty() ? L"Дверь" : door.name;
    bool canOpen = door.usable && (door.act0 == 1 || door.act1 == 1);
    // On a searched route a door that cannot be opened is already a wall: the stop
    // has another cause, which the walk watch learns and routes around.
    if (g_navWalk && !canOpen) return false;
    g_walkDoorsTried.insert(door.id);
    LogLine(L"walk blocked by door " + std::to_wstring(door.id) + L" \"" + door.name + L"\" tag " + door.tag +
            L" usable " + std::to_wstring((int)door.usable) + L" act " + std::to_wstring(door.act0) + L"/" +
            std::to_wstring(door.act1) + L" at " + std::to_wstring(std::hypot(door.x - p.x, door.y - p.y)) +
            L" m, target " + g_target.Key());
    if (canOpen) {
        int action = InteractWith(door.id, false);
        LogLine(L"walk opens door " + std::to_wstring(door.id) + L" -> action " + std::to_wstring(action));
        if (action > 0) {
            ++g_walkDoorOpens;
            g_walkRetries = 0;
            g_lastMoveAt = now;
            Speak(L"Открываю: " + name, true);
            return true;
        }
    }
    g_walking = false;
    g_useOnArrive = 0;
    std::wstring dir = Direction(p, g_target);
    Speak(L"Путь закрыт: " + name + (door.usable ? L", заперта" : L", заперта, открыть нельзя") +
              L". Нужен обход. " + g_target.name + L", " + DistText(d) + (dir.empty() ? L"" : L", " + dir),
          true);
    return true;
}

// The game's own movement keys (KeyBindings.ini RunCharacterForward / Backward /
// Left / Right, _0 and _1; on this PC W, S, Q, E). Pressing one hands control
// back at once (player request 2026-11-18): before, the walk watch saw the stop
// after the player's own steps and repeated the order, pulling him on.
std::vector<int> MoveKeys() {
    static std::vector<int> s_keys;
    static bool s_read = false;
    if (s_read) return s_keys;
    s_read = true;
    wchar_t docs[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docs))) {
        std::wstring path = std::wstring(docs) + L"\\" DOCS_DIR L"\\Settings\\KeyBindings.ini";
        static const wchar_t* const kActions[] = {L"RunCharacterForward", L"RunCharacterBackward", L"RunCharacterLeft",
                                                  L"RunCharacterRight"};
        for (const wchar_t* a : kActions)
            for (int n = 0; n < 2; ++n) {
                wchar_t key[64], val[128] = {};
                swprintf_s(key, L"%s_%d", a, n);
                GetPrivateProfileStringW(L"Key Bindings", key, L"", val, 128, path.c_str());
                std::wstring v = val;
                if (v.find(L"+") != std::wstring::npos) continue;  // with a modifier: skip
                size_t b = v.find(L"Keyboard::Button_");
                if (b == std::wstring::npos) continue;
                std::wstring k = v.substr(b + 17);
                int vk = 0;
                if (k.size() == 1 && ((k[0] >= L'A' && k[0] <= L'Z') || (k[0] >= L'0' && k[0] <= L'9'))) vk = k[0];
                else if (k == L"Up") vk = VK_UP;
                else if (k == L"Down") vk = VK_DOWN;
                else if (k == L"Left") vk = VK_LEFT;
                else if (k == L"Right") vk = VK_RIGHT;
                if (vk) s_keys.push_back(vk);
            }
    }
    if (s_keys.empty()) s_keys = {'W', 'S', 'Q', 'E'};  // the game's defaults on this PC
    std::wstring list;
    for (int k : s_keys) list += L" " + std::to_wstring(k);
    LogLine(L"walk cancel keys:" + list);
    return s_keys;
}

// A movement key while walking: the walk watch lets go (no repeated orders). The
// game's own keyboard movement takes over the character (HYPOTHESIS that it also
// drops the click-to-move path; the log line "walk cancelled" with the positions
// after it shows whether the leader kept going).
bool CancelWalkByKeys() {
    if (!g_walking) return false;
    for (int vk : MoveKeys())
        if (GetAsyncKeyState(vk) & 0x8000) {
            g_walking = false;
            LogLine(L"walk cancelled by movement key " + std::to_wstring(vk) + L", target " + g_target.Key());
            Speak(L"Автоходьба выключена", true);
            return true;
        }
    return false;
}

// While walking: arrival, or a stop short of the target (repeated up to
// kWalkRetries times before it is announced).
void WatchWalk(void* movie, DWORD now) {
    if (!g_walking || (int)(now - g_walkNextCheck) < 0) return;
    g_walkNextCheck = now + 500;
    std::wstring area;
    GfxCall(movie, "DAOAccess.Val", {"Area.Name"}, &area);
    if (!area.empty() && area != g_walkArea) {
        g_walking = false;
        g_useOnArrive = 0;
        LogLine(L"walk ended by area change to \"" + area + L"\"");
        return;
    }
    // On the tactical pause nothing moves: the stop clock must not run (an order
    // given on pause is carried out after it).
    std::wstring paused;
    GfxCall(movie, "DAOAccess.Val", {"Client.Paused"}, &paused);
    if (paused == L"1" || paused == L"true") {
        g_lastMoveAt = now;
        return;
    }
    Player p;
    std::vector<Entry> all;
    if (!ReadWorld(movie, p, all)) return;
    if (g_behindId) {
        double bx, by;
        bool dead = false;
        if (BehindNow(movie, g_behindId, bx, by, dead)) {
            if (dead) {
                g_walking = false;
                g_useOnArrive = 0;
                g_behindId = 0;
                LogLine(L"behind: target died on the way");
                Speak(L"Цель убита", true);
                return;
            }
            if (std::hypot(bx - g_target.x, by - g_target.y) > kBehindFollow) {
                g_target.x = bx;
                g_target.y = by;
                g_navWalk = false;
                g_legs.clear();
                bool ok = MoveCreatureTo(g_walkerId, bx, by, p.x, p.y);
                wchar_t b[120];
                swprintf_s(b, L"behind: point moved to %.1f %.1f, order %s", bx, by, ok ? L"issued" : L"refused");
                LogLine(b);
            }
        }
    }
    // Follow a moving target (a companion, a person). A folded group follows its
    // nearest member, whose own entry carries the same id.
    for (const Entry& e : all)
        if ((e.kind == g_target.kind && e.id == g_target.id && !e.id.empty()) || e.Key() == g_target.Key()) {
            g_target.x = e.x;
            g_target.y = e.y;
        }
    if (!g_target.id.empty() && (g_target.kind == L"person" || g_target.kind == L"extra" || g_target.kind == L"creature")) {
        RawObject o;
        if (ReadObject((unsigned)_wtoi(g_target.id.c_str()), o) && o.posOk) {
            g_target.x = o.x;
            g_target.y = o.y;
        }
    }
    double d = Dist(p, g_target);
    if (std::hypot(p.x - g_lastX, p.y - g_lastY) > 0.3) {
        g_lastX = p.x;
        g_lastY = p.y;
        g_lastMoveAt = now;
    }
    NavMarkVisited(p.x, p.y);
    // A route: the next leg once this one's end is near.
    if (g_navWalk && g_leg < g_legs.size() &&
        std::hypot(g_legs[g_leg].x - p.x, g_legs[g_leg].y - p.y) <= kLegReach) {
        ++g_leg;
        bool ok = OrderLeg(p);
        g_lastMoveAt = now;
        g_walkRetries = 0;
        double lx, ly;
        LegPoint(lx, ly);
        wchar_t b[160];
        swprintf_s(b, L"walk leg %u of %u -> %.1f %.1f, order %s", (unsigned)g_leg + 1, (unsigned)g_legs.size() + 1, lx,
                   ly, ok ? L"issued" : L"refused");
        LogLine(b);
    }
    // Arrived after Enter on a far target: the default action now (talk, open...).
    auto useNow = [&]() {
        unsigned id = g_useOnArrive;
        g_useOnArrive = 0;
        if (!id) return false;
        bool behind = id == g_behindId;
        g_behindId = 0;
        int action = InteractWith(id, behind);
        LogLine(L"use on arrival " + g_target.Key() + L" \"" + g_target.name + L"\" -> action " + std::to_wstring(action));
        if (action <= 0) return false;
        if (behind) {
            std::wstring name = NameOf(id);
            SetTarget(id, name);
            Speak(L"Атакую со спины: " + name, true);
        } else {
            Speak(UseVerb(g_target, id) + g_target.name, true);
            StartUseWatch(g_target, id, p.id, now);
        }
        return true;
    };
    if (d <= kArrive) {
        g_walking = false;
        g_reached.insert(g_target.Key());
        if (!g_target.id.empty()) g_reached.insert(L"id:" + g_target.id);
        LogLine(L"walk arrived " + g_target.Key() + L" " + std::to_wstring(d));
        if (!useNow() && !g_fadeLeg) Speak(L"Пришли: " + g_target.name, true);
    } else if ((int)(now - g_lastMoveAt) >= (int)kStuckMs) {
        std::wstring dir = Direction(p, g_target);
        if (d <= kNear) {
            g_walking = false;
            g_reached.insert(g_target.Key());
            if (!g_target.id.empty()) g_reached.insert(L"id:" + g_target.id);
            LogLine(L"walk arrived near " + g_target.Key() + L" " + std::to_wstring(d));
            if (!useNow() && !g_fadeLeg)
                Speak(L"Пришли: " + g_target.name + L", " + DistText(d) + (dir.empty() ? L"" : L", " + dir), true);
        } else if (HandleBlockingDoor(p, d, now)) {
            // opened (the next stop repeats the order) or locked (walk ended)
        } else if (g_walkRetries < kWalkRetries && OrderLeg(p)) {
            ++g_walkRetries;
            g_lastMoveAt = now;
            LogLine(L"walk stopped at " + std::to_wstring(d) + L" m, order repeated (" +
                    std::to_wstring(g_walkRetries) + L")");
        } else if (g_navWalk && g_walkLearns < kWalkLearns) {
            // Stopped on a searched route with nothing to open: something the grid
            // does not show stands just ahead. Close a small disc there and search again.
            double lx, ly;
            LegPoint(lx, ly);
            double dx = lx - p.x, dy = ly - p.y, len = std::hypot(dx, dy);
            if (len > 0.1) NavLearnBlock(p.x + dx / len * 1.0, p.y + dy / len * 1.0, 0.7);
            ++g_walkLearns;
            std::vector<NavPoint> legs;
            NavResult nr = NavRoute(p.x, p.y, g_target.x, g_target.y, (unsigned)_wtoi(g_target.id.c_str()), legs, nullptr);
            LogLine(L"walk stuck, search again: " + NavLastInfo());
            if (nr == NavResult::Ok) {
                g_legs = legs;
                g_leg = 0;
                g_walkRetries = 0;
                g_lastMoveAt = now;
                OrderLeg(p);
            } else {
                g_walking = false;
                g_useOnArrive = 0;
                std::wstring why = BlockerText(p);
                Speak(L"Дальше не пройти. " + g_target.name + L", " + DistText(d) + (dir.empty() ? L"" : L", " + dir) +
                          L". " + why,
                      true);
            }
        } else {
            g_walking = false;
            g_useOnArrive = 0;
            LogLine(L"walk stopped short of " + g_target.Key() + L" " + std::to_wstring(d));
            Speak(L"Остановился. " + g_target.name + L", " + DistText(d) + (dir.empty() ? L"" : L", " + dir), true);
        }
    }
}

}  // namespace scan
