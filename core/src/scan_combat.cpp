// Combat narration, enemy cycling and attacks.
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"

namespace scan {

CombatState g_cb;

CombatRead ReadCombat(void* movie, unsigned id) {
    CombatRead r;
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.Combat", {(double)id}, &txt)) return r;
    auto f = SplitW(txt, L'\t');
    if (f.size() < 6) return r;
    r.ok = true;
    r.mode = _wtoi(f[0].c_str());
    r.hp = Num(f[1]);
    r.hpMax = Num(f[2]);
    r.ctarget = (unsigned)_wtoi(f[3].c_str());
    r.thp = Num(f[4]);
    r.thpMax = Num(f[5]);
    r.paused = f.size() > 6 && (f[6] == L"1" || f[6] == L"true");
    r.orientOk = f.size() > 7 && !f[7].empty();
    if (r.orientOk) r.torient = Num(f[7]);
    return r;
}

int Pct(double cur, double max) { return max > 0 ? (int)std::lround(cur * 100.0 / max) : -1; }

// Which side of a creature a point is on, from the creature's own facing
// (catalogue Objects.<id>.WorldOrientationY, CCObject +0xA8). forward = (-sin o,
// cos o) is proven for the hero (2026-11-17, camera dumps); for other creatures it
// is a HYPOTHESIS until the log shows enemies that attack the hero at about 0.
// Returns 0 (straight in front) .. 180 (straight behind), or -1 when too close.
double SideAngle(double tx, double ty, double orientDeg, double px, double py) {
    const double kPi = 3.14159265358979;
    double fx = -std::sin(orientDeg * kPi / 180.0), fy = std::cos(orientDeg * kPi / 180.0);
    double dx = px - tx, dy = py - ty, len = std::hypot(dx, dy);
    if (len < 0.05) return -1;
    double c = (fx * dx + fy * dy) / len;
    c = std::max(-1.0, std::min(1.0, c));
    return std::acos(c) * 180.0 / kPi;
}

std::wstring SideWord(double a) {
    if (a < 0) return L"";
    if (a <= kFrontAngle) return L"смотрит на вас";
    if (a < kBehindAngle) return L"к вам боком";
    return L"к вам спиной";
}

// Point the given distance straight behind a creature.
void BehindPoint(double tx, double ty, double orientDeg, double dist, double& bx, double& by) {
    const double kPi = 3.14159265358979;
    bx = tx + std::sin(orientDeg * kPi / 180.0) * dist;
    by = ty - std::cos(orientDeg * kPi / 180.0) * dist;
}

// ", 72%, к вам спиной, атакует: Мердок" for a live enemy, ", здоровье 72%" for a
// party member, and in a fight ", здоровье 35%, атакующих: 3" for a friendly
// creature (Murdock, a knight) and ", атакующих: 2" for a party member; each part
// only when the catalogue gives it.
std::wstring HealthWord(void* movie, const Entry& e, const Player& pl) {
    bool enemy = IsEnemyEntry(e);
    bool member = e.kind == L"party";
    bool ally = !enemy && !member && e.count <= 1 && IsAllyEntry(e);
    if ((!enemy && !member && !ally) || e.extra == L"тело" || e.id.empty()) return L"";
    if (ally && !g_cb.in) return L"";  // villagers' health outside a fight is noise
    unsigned id = (unsigned)_wtoi(e.id.c_str());
    if (id == 0) return L"";
    CombatRead r = ReadCombat(movie, id);
    if (!r.ok) return L"";
    std::wstring out;
    int p = e.hpKnown ? Pct(r.thp, r.thpMax) : -1;
    if (p >= 0) out = (enemy ? L", " : L", здоровье ") + std::to_wstring(p) + L"%";
    if (!enemy) {
        if (g_cb.in) {
            size_t n = AttackersOf(movie, id, pl).size();
            if (n > 0) out += L", атакующих: " + std::to_wstring(n);
        }
        return out;
    }
    std::wstring aim = AimWord(movie, id, pl);
    if (!aim.empty()) out += L", " + aim;
    if (enemy && r.orientOk) {
        RawObject o;
        double tx = e.x, ty = e.y;
        if (ReadObject(id, o) && o.posOk) { tx = o.x; ty = o.y; }
        if (std::hypot(tx - pl.x, ty - pl.y) <= kSideRange) {
            double a = SideAngle(tx, ty, r.torient, pl.x, pl.y);
            std::wstring w = SideWord(a);
            if (!w.empty()) out += L", " + w;
            wchar_t b[160];
            swprintf_s(b, L"side %u o=%.1f angle=%.0f at %.2f %.2f from %.2f %.2f", id, r.torient, a, tx, ty, pl.x, pl.y);
            LogLine(b);
        }
    }
    return out;
}
// 4 = above 75 %, 3, 2, 1, 0 = none left; -1 = unknown.
int Bucket(double cur, double max) {
    int p = Pct(cur, max);
    if (p < 0) return -1;
    return p <= 0 ? 0 : (int)std::ceil(p / 25.0);
}

std::wstring NameOf(unsigned id) {
    auto it = g_objNames.find(id);
    if (it == g_objNames.end()) return L"цель";
    std::wstring n = it->second;
    size_t bar = n.find(L'|');
    if (bar != std::wstring::npos) n.resize(bar);
    return n.empty() ? L"цель" : n;
}

bool IsCreature(unsigned id) {
    RawObject o;
    return id != 0 && ReadObject(id, o) && o.cls == "CCCreature";
}

// The enemy list within range, nearest first; selects the nearest.
bool NearestEnemies(void* movie, DWORD now, Player& p) {
    g_cat = kEnemyCat;
    g_selKey.clear();
    if (!Refresh(movie, now, p, true)) return false;
    while (!g_list.empty() && Dist(p, g_list.back()) > kEnemyRange) g_list.pop_back();
    g_sel = 0;
    if (!g_list.empty()) g_selKey = g_list[0].Key();
    return true;
}

std::wstring EnemyBrief(const Player& p, const Entry& e) {
    std::wstring dir = Direction(p, e);
    return e.name + L", " + DistText(Dist(p, e)) + (dir.empty() ? L"" : L", " + dir);
}

void SetTarget(unsigned id, const std::wstring& name) {
    g_cb.target = id;
    g_cb.targetName = name.empty() ? CreatureName(id) : name;  // "Убит: цель" when the cache lacked it
    g_cb.targetBucket = -1;
    g_cb.lastThp = -1;
    g_cb.hpChangeAt = GetTickCount();
}

bool BehindNow(void* movie, unsigned id, double& bx, double& by, bool& dead) {
    CombatRead r = ReadCombat(movie, id);
    RawObject o;
    if (!r.ok || !r.orientOk || !ReadObject(id, o) || !o.posOk) return false;
    dead = o.dead || (r.thpMax > 0 && r.thp <= 0);
    BehindPoint(o.x, o.y, r.torient, kBehindDist, bx, by);
    return true;
}

// Shift+Enter on a live enemy: attack at once when already behind it and close,
// else walk to the point behind its back (followed while it turns, WatchWalk) and
// attack on arrival through the combat mode.
void GoBehind(void* movie, const Player& p, DWORD now) {
    const Entry& e = g_list[g_sel];
    bool enemy = e.foe || (e.kind == L"creature" && e.extra.find(L"враг") != std::wstring::npos);
    unsigned id = (unsigned)_wtoi(e.id.c_str());
    if (!enemy || e.extra == L"тело" || id == 0) {
        Speak(L"Зайти за спину можно только к живому врагу", true);
        return;
    }
    CombatRead r = ReadCombat(movie, id);
    RawObject o;
    if (!r.ok || !r.orientOk || !ReadObject(id, o) || !o.posOk) {
        LogLine(L"behind: no facing for " + e.Key());
        Speak(L"Не знаю, куда смотрит: " + e.name, true);
        return;
    }
    double a = SideAngle(o.x, o.y, r.torient, p.x, p.y);
    double d = std::hypot(o.x - p.x, o.y - p.y);
    wchar_t b[160];
    swprintf_s(b, L"behind: %u o=%.1f angle=%.0f dist=%.1f", id, r.torient, a, d);
    LogLine(b);
    if (a >= kBehindAngle && d <= kBehindDist + 1.5) {
        int action = InteractWith(id, true);
        LogLine(L"behind: already behind, attack -> action " + std::to_wstring(action));
        if (action == 4) {
            SetTarget(id, e.name);
            Speak(L"Уже за спиной, атакую: " + e.name, true);
        } else {
            Speak(L"Не удалось атаковать: " + e.name, true);
        }
        return;
    }
    Entry t;
    t.kind = L"point";
    t.name = L"за спину: " + e.name;
    BehindPoint(o.x, o.y, r.torient, kBehindDist, t.x, t.y);
    StartWalk(p, t, now);
    if (g_walking) {
        g_useOnArrive = id;
        g_behindId = id;
    }
}

void CombatTick(void* movie, DWORD now) {
    if ((int)(now - g_cb.pollAt) < 400) return;
    DWORD dt = now - g_cb.pollAt;
    g_cb.pollAt = now;
    CombatRead r = ReadCombat(movie, g_cb.target);
    if (!r.ok) return;
    bool in = r.mode == 1;
    if (in && !g_cb.in) {
        g_cb.in = true;
        g_inFight = true;
        AgeCreatureNames();
        g_cb.prevCat = g_cat;
        g_cb.target = 0;
        g_cb.attackAt = 0;
        g_cb.foeRetry = 0;
        g_cb.hpBucket = Bucket(r.hp, r.hpMax);
        g_walking = false;
        Player p;
        std::wstring say = L"Бой!";
        if (NearestEnemies(movie, now, p) && !g_list.empty()) {
            say += L" Врагов рядом: " + std::to_wstring(g_list.size()) + L". Ближайший: " + EnemyBrief(p, g_list[0]);
        } else {
            g_cb.foeRetry = 5;
            g_cb.foeRetryAt = now + 700;
        }
        LogLine(L"combat start: " + say);
        Speak(say, true);
        return;
    }
    // Enemies that showed after "Бой!" (only while the player is still in Враги).
    if (in && g_cb.foeRetry > 0 && (int)(now - g_cb.foeRetryAt) >= 0) {
        g_cb.foeRetryAt = now + 700;
        if (g_cat != kEnemyCat) {
            g_cb.foeRetry = 0;
        } else {
            --g_cb.foeRetry;
            Player p;
            if (NearestEnemies(movie, now, p) && !g_list.empty()) {
                g_cb.foeRetry = 0;
                std::wstring say = L"Враги: " + std::to_wstring(g_list.size()) + L". Ближайший: " + EnemyBrief(p, g_list[0]);
                LogLine(L"combat enemies late: " + say);
                Speak(say, true);
                return;
            }
        }
    }
    // Paused (the player gives orders in the pause, test 2026-11-22 02:28:07): the
    // "no harm" clocks stand still, or every target looked unreachable after 12 s.
    // A long gap between polls is a menu or a conversation: the same.
    if (in && (r.paused || dt > 2000)) {
        if (g_cb.attackAt) g_cb.attackAt += dt;
        g_cb.hpChangeAt += dt;
    }
    if (!in && g_cb.in) {
        g_cb.in = false;
        g_inFight = false;
        g_cb.foeRetry = 0;
        g_cat = g_cb.prevCat;
        g_selKey.clear();
        g_cb.target = 0;
        g_cb.attackAt = 0;
        std::wstring say = L"Бой окончен";
        int hp = Pct(r.hp, r.hpMax);
        if (hp >= 0) say += L". Здоровье " + std::to_wstring(hp) + L"%";
        LogLine(L"combat end: " + say);
        Speak(say, true);
        return;
    }
    if (!in) return;
    // The game's own target for the leader, when it reports one.
    if (r.ctarget != 0 && r.ctarget != g_cb.target && IsCreature(r.ctarget)) {
        SetTarget(r.ctarget, L"");
        LogLine(L"combat target from game " + std::to_wstring(r.ctarget) + L" " + g_cb.targetName);
        return;
    }
    int hb = Bucket(r.hp, r.hpMax);
    if (hb >= 0) {
        if (g_cb.hpBucket >= 0 && hb < g_cb.hpBucket) {
            std::wstring say;
            if (hb == 0) {
                // Test 20:58: "Моё здоровье 0%, опасно!" when the hero fell; the game
                // then hands control to a companion (spoken by the party watch).
                std::wstring who = SelectedName();
                say = (who.empty() ? std::wstring(L"Вы") : who) + L" без сознания";
            } else {
                say = L"Моё здоровье " + std::to_wstring(Pct(r.hp, r.hpMax)) + L"%";
                if (hb <= 1) say += L", опасно!";
            }
            LogLine(L"combat " + say);
            Speak(say, hb <= 1);
        }
        g_cb.hpBucket = hb;
    }
    if (!g_cb.target) return;
    // An attack that harms nothing (test 20:58: 53 attacks on a soldier whose health
    // never showed): say so and offer the next enemy.
    if (r.thp != g_cb.lastThp) {
        g_cb.lastThp = r.thp;
        g_cb.hpChangeAt = now;
    }
    // With readable health: no change for kNoHarmMs. Without it (many darkspawn,
    // test 23:32) damage cannot be seen, so only a target still standing after
    // kNoHarmBlindMs of our attacks counts.
    bool readable = r.thpMax > 0;
    bool noHarm = g_cb.attackAt &&
                  (readable ? (int)(now - g_cb.attackAt) >= (int)kNoHarmMs && (int)(now - g_cb.hpChangeAt) >= (int)kNoHarmMs
                            : (int)(now - g_cb.attackAt) >= (int)kNoHarmBlindMs);
    if (noHarm) {
        g_cb.attackAt = 0;
        std::wstring say = L"Не получается достать: " + g_cb.targetName + L".";
        unsigned stuck = g_cb.target;
        g_unreachable.insert(stuck);
        Player p;
        if (NearestEnemies(movie, now, p)) {
            for (size_t i = 0; i < g_list.size(); ++i)
                if ((unsigned)_wtoi(g_list[i].id.c_str()) != stuck) {
                    g_sel = i;
                    g_selKey = g_list[i].Key();
                    say += L" Следующий: " + EnemyBrief(p, g_list[i]);
                    break;
                }
        }
        LogLine(L"combat no harm to " + std::to_wstring(stuck) + L": " + say);
        Speak(say, true);
        return;
    }
    RawObject o;
    bool gone = !ReadObject(g_cb.target, o) || o.dead;
    if (gone) {
        std::wstring say = L"Убит: " + g_cb.targetName + L".";
        g_cb.target = 0;
        g_cb.attackAt = 0;
        Player p;
        if (NearestEnemies(movie, now, p) && !g_list.empty())
            say += L" Следующий: " + EnemyBrief(p, g_list[0]);
        else
            say += L" Врагов рядом нет";
        LogLine(L"combat kill: " + say);
        Speak(say, true);
        return;
    }
    int tb = Bucket(r.thp, r.thpMax);
    if (tb > 0) {
        if (g_cb.targetBucket >= 0 && tb < g_cb.targetBucket) {
            std::wstring say = g_cb.targetName + L": " + std::to_wstring(Pct(r.thp, r.thpMax)) + L"%";
            LogLine(L"combat target " + say);
            Speak(say, false);
        }
        g_cb.targetBucket = tb;
    }
}

// ------------------------------------------------------------ whom enemies attack
// Player's idea 2026-12-10 (the Redcliffe night: Murdock died in every try while the
// party fought 30 m away): on pause, hear whom each enemy attacks, how many attack an
// ally, and send the companions at those enemies. Every creature's attack target is
// the catalogue value Objects.<id>.CombatTarget.ID (proven live 2026-12-10, NOTEBOOK
// Proven facts); Dragon Age II gives nothing there yet, so it stays silent.

bool IsEnemyEntry(const Entry& e) {
    return e.extra != L"тело" && (e.foe || (e.kind == L"creature" && e.extra.find(L"враг") != std::wstring::npos));
}

// A friendly creature that is not in the party: a person to talk to, a статист, or a
// quest target that is not a foe (Murdock is both "person" and "quest").
bool IsAllyEntry(const Entry& e) {
    if (IsEnemyEntry(e) || e.extra == L"тело" || e.id.empty()) return false;
    if (e.kind != L"person" && e.kind != L"extra" && e.kind != L"giver" && e.kind != L"quest") return false;
    unsigned id = (unsigned)_wtoi(e.id.c_str());
    if (id == 0) return false;
    for (const Member& m : g_party)
        if ((unsigned)_wtoi(m.id.c_str()) == id) return false;
    return IsCreature(id);
}

unsigned TargetOf(void* movie, unsigned id) {
    std::wstring v;
    if (!GfxCall(movie, "DAOAccess.Val", {Utf8(L"Objects." + std::to_wstring(id) + L".CombatTarget.ID")}, &v))
        return 0;
    return (unsigned)wcstoul(v.c_str(), nullptr, 10);
}

// A creature's name for speech: the scanner's own entry first, then the party, then
// the engine name cache.
std::wstring CreatureName(unsigned id) {
    std::wstring sid = std::to_wstring(id);
    for (const Entry& e : g_all)
        if (e.id == sid && e.kind != L"mention" && !e.name.empty()) return e.name;
    for (const Member& m : g_party)
        if (m.id == sid && !m.name.empty()) return m.name;
    return NameOf(id);
}

// "атакует вас" / "атакует: Мердок" for an enemy with a target; empty without one.
std::wstring AimWord(void* movie, unsigned enemy, const Player& pl) {
    unsigned t = TargetOf(movie, enemy);
    if (t == 0 || t == enemy) return L"";
    if (std::to_wstring(t) == pl.id) return L"атакует вас";
    return L"атакует: " + CreatureName(t);
}

// Live enemies of the area whose attack target is this creature, nearest to it first.
std::vector<unsigned> AttackersOf(void* movie, unsigned ally, const Player&) {
    RawObject a;
    bool aPos = ReadObject(ally, a) && a.posOk;
    std::vector<std::pair<double, unsigned>> found;
    std::unordered_set<unsigned> seen;
    for (const Entry& e : g_all) {
        if (!IsEnemyEntry(e)) continue;
        unsigned id = (unsigned)_wtoi(e.id.c_str());
        if (id == 0 || !seen.insert(id).second) continue;
        if (TargetOf(movie, id) != ally) continue;
        RawObject o;
        if (!ReadObject(id, o) || o.dead) continue;
        double d = aPos && o.posOk ? std::hypot(o.x - a.x, o.y - a.y) : 0.0;
        found.push_back({d, id});
    }
    std::sort(found.begin(), found.end());
    std::vector<unsigned> out;
    for (auto& f : found) out.push_back(f.second);
    return out;
}

AllyWatch g_ally;

// Ctrl+Enter (companions) or Ctrl+Shift+Enter (the whole party, you too): each one is
// ordered to attack one of the enemies that attack this ally, spread over them, with
// the game's own per-character attack order (OrderAttack). Orders given on pause run
// when it ends.
void Defend(void* movie, unsigned ally, const std::wstring& name, bool withMe) {
    Player p;
    std::vector<Entry> all;
    ReadWorld(movie, p, all);
    std::vector<unsigned> foes = AttackersOf(movie, ally, p);
    LogLine(L"defend " + std::to_wstring(ally) + L" " + name + L": " + std::to_wstring(foes.size()) + L" attackers");
    if (foes.empty()) {
        Speak(name + L": атакующих нет", true);
        return;
    }
    std::wstring selId, selName, leader;
    int count = 0;
    std::vector<Member> list;
    if (!ReadParty(movie, selId, selName, count, leader, list)) {
        Speak(L"Отряд недоступен", true);
        return;
    }
    std::wstring sent;
    size_t k = 0;
    for (const Member& m : list) {
        unsigned id = (unsigned)_wtoi(m.id.c_str());
        if (id == 0 || id == ally) continue;
        if (!withMe && m.id == p.id) continue;
        RawObject o;
        if (!ReadObject(id, o) || o.dead || (m.hpMax > 0 && m.hp <= 0)) continue;
        int r = OrderAttack(id, foes[k % foes.size()]);
        if (r == -2) {
            Speak(L"Приказы спутникам здесь не поддерживаются", true);
            return;
        }
        if (r != 1) continue;
        ++k;
        sent += (sent.empty() ? L"" : L", ") + m.name;
    }
    std::wstring say = L"Защита: " + name + L". Атакующих: " + std::to_wstring(foes.size()) + L". ";
    say += sent.empty() ? L"Некого послать" : L"В бой: " + sent;
    LogLine(L"defend: " + say);
    Speak(say, true);
}

// Ctrl+Enter on the scanner: the selected ally or party member; on anything else, the
// ally the last warning named (within a minute).
void DefendSelected(void* movie, DWORD now, bool withMe) {
    if (!g_list.empty() && g_sel < g_list.size() && !g_selKey.empty()) {
        const Entry& e = g_list[g_sel];
        unsigned id = (unsigned)_wtoi(e.id.c_str());
        if (id != 0 && (e.kind == L"party" || IsAllyEntry(e))) {
            Defend(movie, id, e.name, withMe);
            return;
        }
    }
    if (g_ally.lastWarned && (int)(now - g_ally.lastWarnedAt) < 60000) {
        Defend(movie, g_ally.lastWarned, g_ally.lastWarnedName, withMe);
        return;
    }
    Speak(L"Выберите союзника в сканере, потом Ctrl+Enter", true);
}

// Named allies in a fight (one person of that name in the area: Murdock, Perth, not
// "Рыцарь" x3): their health at 50 and 25 percent and their death are spoken once
// each, with where they are. Checked every second while the fight lasts; the first
// read of each ally is silent.
void AllyTick(void* movie, DWORD now) {
    if (!g_cb.in) {
        g_ally.level.clear();
        return;
    }
    if ((int)(now - g_ally.pollAt) < 1000) return;
    g_ally.pollAt = now;
    std::unordered_map<std::wstring, int> names;
    for (const Entry& e : g_all)
        if (e.kind == L"person" || e.kind == L"extra") ++names[e.name];
    Player p;
    p.id = L"";
    bool havePos = false;
    std::unordered_set<unsigned> seen;
    for (const Entry& e : g_all) {
        if (e.kind != L"person" || names[e.name] != 1 || !IsAllyEntry(e)) continue;
        unsigned id = (unsigned)_wtoi(e.id.c_str());
        if (!seen.insert(id).second) continue;
        RawObject o;
        bool dead = !ReadObject(id, o) || o.dead;
        int level;
        int pct = -1;
        if (dead) {
            level = -1;
        } else {
            CombatRead r = ReadCombat(movie, id);
            if (!r.ok || r.thpMax <= 0) continue;
            pct = Pct(r.thp, r.thpMax);
            level = pct <= 0 ? -1 : pct <= 25 ? 0 : pct <= 50 ? 1 : 2;
        }
        auto it = g_ally.level.find(id);
        if (it == g_ally.level.end()) {
            g_ally.level[id] = level;
            continue;
        }
        if (level >= it->second) {
            it->second = std::max(it->second, level);  // healed: warn again on the next fall
            continue;
        }
        it->second = level;
        std::wstring say;
        if (level < 0) {
            say = L"Союзник погиб: " + e.name;
        } else {
            if (!havePos) {
                std::vector<Entry> tmp;
                havePos = ReadWorld(movie, p, tmp);
            }
            Entry at = e;
            if (o.posOk) { at.x = o.x; at.y = o.y; }
            std::wstring dir = havePos ? Direction(p, at) : L"";
            say = (level == 0 ? L"Союзник тяжело ранен: " : L"Союзник ранен: ") + e.name + L", " +
                  std::to_wstring(pct) + L"%";
            if (havePos) say += L", " + DistText(Dist(p, at)) + (dir.empty() ? L"" : L", " + dir);
            size_t n = AttackersOf(movie, id, p).size();
            if (n > 0) say += L", атакующих: " + std::to_wstring(n);
            g_ally.lastWarned = id;
            g_ally.lastWarnedName = e.name;
            g_ally.lastWarnedAt = now;
            if (!g_ally.hinted) {
                g_ally.hinted = true;
                say += L". Защитить: Ctrl+Enter";
            }
        }
        LogLine(L"ally " + std::to_wstring(id) + L" level " + std::to_wstring(level) + L": " + say);
        Speak(say, level <= 0);
    }
}

// Home during a fight: own health, the target, how many enemies are close.
void SpeakCombatStatus(void* movie, DWORD now) {
    CombatRead r = ReadCombat(movie, g_cb.target);
    std::wstring say;
    int hp = Pct(r.hp, r.hpMax);
    if (hp >= 0) say = L"Моё здоровье " + std::to_wstring(hp) + L"%. ";
    Player p;
    std::vector<Entry> all;
    ReadWorld(movie, p, all);
    if (g_cb.target) {
        say += L"Цель: " + g_cb.targetName;
        int tp = Pct(r.thp, r.thpMax);
        if (tp >= 0) say += L", " + std::to_wstring(tp) + L"%";
        RawObject o;
        if (ReadObject(g_cb.target, o)) {
            Entry e;
            e.x = o.x;
            e.y = o.y;
            std::wstring dir = Direction(p, e);
            say += L", " + DistText(Dist(p, e)) + (dir.empty() ? L"" : L", " + dir);
        }
        say += L". ";
    } else {
        say += L"Цели нет. ";
    }
    size_t n = 0;
    if (g_cat == kEnemyCat)
        for (const Entry& e : g_list)
            if (Dist(p, e) <= kEnemyRange) ++n;
    say += L"Врагов рядом: " + std::to_wstring(n);
    LogLine(L"combat status: " + say);
    Speak(say, true);
}

}  // namespace scan
