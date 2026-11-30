// Location guide (player 2026-11-28: "делать проводник по заданиям охватывающий всю игру
// плохая идея, мы получаем массу мусора. давай сосредоточимся на локации редклиф"). A
// hand-made walkthrough of one location (locguide.txt, games\dao\data): every step names the
// plot flags that make it current and done, the people or objects to go to, and one spoken
// line. The game's own flags are read live (plots.h, scan_steps.cpp StepFlag), so the guide
// knows the step exactly; no conversation is guessed. While the party is in a covered
// location, Задания and Новые задания list only these steps, and the generic live mentions
// of AddQuestGuide are skipped there. Dragon Age II has no locguide.txt: nothing changes.
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"

namespace scan {

namespace {

struct LocCond {
    // Alternatives: the token holds when any of them does.
    struct Alt {
        bool neg = false, area = false;
        std::wstring plot;  // resref, or the area prefix for area tokens
        int flag = 0;
    };
    std::vector<Alt> alts;
};
struct LocTarget { std::wstring tag, area; };
struct LocStep {
    bool main = true;
    std::wstring id, plot, text;
    std::vector<LocCond> need, done;
    bool neverDone = false;
    std::vector<LocTarget> targets;
    std::wstring module;  // the location it belongs to: the M line above it ("arl")
};
struct LocGuide {
    bool loaded = false;
    std::vector<std::wstring> modules;  // "arl", "pre", "lot": one M line each, in file order
    std::unordered_map<std::wstring, std::wstring> names;  // module -> its name ("Редклиф")
    std::vector<LocStep> steps;
    std::vector<std::wstring> handoff;  // G lines: area prefixes another guide leads ("cir3": the Fade guide)
    // V lines (tools\exitflags.py): "area|exit tag" -> 1 locked, 2 inactive in the .are; a route
    // goes round them when it can (code review 2026-11-30).
    std::unordered_map<std::wstring, int> avoid;
} g_loc;

std::wstring g_locMain;     // ids of the open main steps at the last tick ("" none yet)
bool g_locSeen = false;
DWORD g_locAnnounceAt = 0;

std::vector<LocCond> ParseConds(const std::wstring& s, const std::unordered_map<std::wstring, std::wstring>& alias,
                                std::wstring& bad) {
    std::vector<LocCond> out;
    if (s == L"-" || s.empty()) return out;
    for (const std::wstring& tok : SplitW(s, L',')) {
        if (tok.empty()) continue;
        LocCond c;
        for (std::wstring a : SplitW(tok, L'|')) {
            LocCond::Alt alt;
            if (!a.empty() && a[0] == L'!') { alt.neg = true; a = a.substr(1); }
            if (!a.empty() && a[0] == L'@') {
                alt.area = true;
                alt.plot = Lower(a.substr(1));
            } else {
                size_t colon = a.find(L':');
                if (colon == std::wstring::npos) { bad += L" " + a; continue; }
                std::wstring p = Lower(a.substr(0, colon));
                auto it = alias.find(p);
                alt.plot = it != alias.end() ? it->second : p;
                alt.flag = _wtoi(a.substr(colon + 1).c_str());
            }
            c.alts.push_back(alt);
        }
        if (!c.alts.empty()) out.push_back(c);
    }
    return out;
}

void LoadLoc() {
    if (g_loc.loaded) return;
    g_loc.loaded = true;
    std::wstring txt;
    if (!ReadText(ModDir() + L"\\locguide.txt", txt)) {
        LogLine(L"locguide: no locguide.txt, location guide off");
        return;
    }
    std::unordered_map<std::wstring, std::wstring> alias;
    std::wstring bad, module;
    for (std::wstring line : SplitW(txt, L'\n')) {
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (line.empty() || line[0] == L'#') continue;
        auto f = SplitW(line, L';');
        if (f[0] == L"M" && f.size() >= 2) {
            module = Lower(f[1]);  // the steps below belong to this location (2026-11-30)
            g_loc.modules.push_back(module);
            if (f.size() > 2) g_loc.names[module] = f[2];
        } else if (f[0] == L"P" && f.size() >= 3) {
            std::wstring k = Lower(f[1]), v = Lower(f[2]);
            auto it = alias.find(k);
            if (it != alias.end() && it->second != v) bad += L" alias " + k + L" redefined";
            alias[k] = v;
        } else if (f[0] == L"V" && f.size() >= 4) {
            g_loc.avoid[Lower(f[1]) + L"|" + Lower(f[2])] = f[3] == L"inactive" ? 2 : 1;
        } else if (f[0] == L"G" && f.size() >= 2 && !f[1].empty()) {
            g_loc.handoff.push_back(Lower(f[1]));  // the Circle Tower's Fade: the Fade guide (2026-11-30)
        } else if (f[0] == L"S" && f.size() >= 8) {
            LocStep s;
            s.main = f[1] == L"main";
            s.id = f[2];
            auto pa = alias.find(Lower(f[3]));
            s.plot = pa != alias.end() ? pa->second : Lower(f[3]);
            s.need = ParseConds(f[4], alias, bad);
            s.neverDone = f[5] == L"-";
            s.done = ParseConds(f[5], alias, bad);
            if (f[6] != L"-")
                for (const std::wstring& t : SplitW(f[6], L',')) {
                    if (t.empty()) continue;
                    size_t at = t.find(L'@');
                    s.targets.push_back({Lower(t.substr(0, at)), at == std::wstring::npos ? L"" : Lower(t.substr(at + 1))});
                }
            s.module = module;
            s.text = f[7];
            for (size_t k = 8; k < f.size(); ++k) s.text += L";" + f[k];  // a ";" inside the text
            g_loc.steps.push_back(std::move(s));
        }
    }
    LogLine(L"locguide: " + std::to_wstring(g_loc.steps.size()) + L" steps for " + std::to_wstring(g_loc.modules.size()) +
            L" location(s)" + (bad.empty() ? L"" : L", bad tokens:" + bad));
}

// Dev server "locsim": the steps judged on given flags and area instead of the live ones, so
// the story stages run through this code, not a copy of its rules (2026-11-29: the Python
// simulation passed while this loader had dropped every step).
bool g_sim = false;
std::unordered_set<std::wstring> g_simFlags;  // "plot:flag", plot resref lower-case
std::wstring g_simArea;

bool AltHolds(const LocCond::Alt& a) {
    bool v;
    const std::wstring& area = g_sim ? g_simArea : g_guideArea;
    if (a.area) v = area.compare(0, a.plot.size(), a.plot) == 0;
    else if (g_sim) v = g_simFlags.count(a.plot + L":" + std::to_wstring(a.flag)) > 0;
    else v = StepFlag(a.plot, a.flag) == 1;  // a plot not in memory has no flag set
    return a.neg ? !v : v;
}

bool AllHold(const std::vector<LocCond>& cs) {
    for (const LocCond& c : cs) {
        bool any = false;
        for (const LocCond::Alt& a : c.alts)
            if (AltHolds(a)) { any = true; break; }
        if (!any) return false;
    }
    return true;
}

bool Open(const LocStep& s) { return AllHold(s.need) && (s.neverDone || !AllHold(s.done)); }

bool InJournalOpen(const std::wstring& plot) {
    for (const Quest& q : g_quests)
        if (Lower(q.resref) == plot) return true;
    return false;
}

// The exit here on the shortest way (the index's exits) to `area`, or to an area whose resref
// shares the first six letters of `tag` when no area is given. A way round locked and
// inactive exits comes first (code review 2026-11-30: from Dust Town the first route found to
// Janar's shop went through the locked Carta door): first only usable exits, then locked ones
// too, then any. An exit of this area is judged by its entry now (missing = not active yet,
// HasAct 3 = locked), a farther one by the V lines of locguide.txt (tools\exitflags.py).
const Entry* ExitToward(const Player& p, const std::vector<Entry>& all, const std::wstring& area,
                        const std::wstring& tag) {
    LoadLoc();
    if (g_guideArea.empty()) return nullptr;
    auto goal = [&](const std::wstring& a) {
        if (!area.empty()) return a == area;
        return tag.size() >= 6 && a.compare(0, 6, tag, 0, 6) == 0;
    };
    if (goal(g_guideArea)) return nullptr;  // that area is here: the target is not loaded
    auto entryHere = [&](const std::wstring& ex) {
        const Entry* best = nullptr;
        for (const Entry& e : all)
            // A locked door is an "object", not an "exit", but it is still the way in
            // (2026-11-30: the smithy door arl100ip_door_owen while Owen is shut in).
            if ((e.kind == L"exit" || e.kind == L"object") && Lower(e.tag) == ex && !OtherRoom(p, e) &&
                (!best || Dist(p, e) < Dist(p, *best)))
                best = &e;
        return best;
    };
    // 0 usable, 1 locked, 2 not there (inactive).
    auto cost = [&](const std::wstring& from, const std::wstring& ex, bool here) {
        if (here) {
            const Entry* e = entryHere(ex);
            return !e ? 2 : HasAct(*e, 3) ? 1 : 0;
        }
        auto it = g_loc.avoid.find(from + L"|" + ex);
        return it == g_loc.avoid.end() ? 0 : it->second;
    };
    for (int allow = 0; allow <= 2; ++allow) {
        std::unordered_map<std::wstring, std::wstring> first{{g_guideArea, L""}};
        std::vector<std::wstring> queue{g_guideArea};
        bool reached = false;
        for (size_t i = 0; i < queue.size() && i < 400 && !reached; ++i) {
            auto it = g_guide.links.find(queue[i]);
            if (it == g_guide.links.end()) continue;
            for (auto& l : it->second) {
                if (first.count(l.second)) continue;
                if (cost(queue[i], l.first, i == 0) > allow) continue;
                std::wstring ex = i == 0 ? l.first : first[queue[i]];
                first[l.second] = ex;
                if (goal(l.second)) {
                    if (const Entry* best = entryHere(ex)) return best;
                    reached = true;  // the way's first exit is not here: try a looser pass
                    break;
                }
                queue.push_back(l.second);
            }
        }
    }
    return nullptr;
}

// A step target by tag: the entry's tag, or for a game marker its object's tag.
bool HasTag(const Entry& e, const std::wstring& tag) {
    if (e.kind != L"quest" && Lower(e.tag) == tag) return true;
    return !e.objTag.empty() && Lower(e.objTag) == tag;
}

bool TargetKind(const Entry& e) {
    return e.kind == L"person" || e.kind == L"quest" || e.kind == L"extra" || e.kind == L"giver" || e.kind == L"creature" ||
           e.kind == L"object" || e.kind == L"loot" || e.kind == L"exit" || e.kind == L"party";
}

// One item of the list for an open step: its target here, the door toward it, or a line.
Entry StepItem(const Player& p, const std::vector<Entry>& all, const LocStep& s, std::wstring& log) {
    Entry t;
    const Entry* here = nullptr;
    std::wstring farName;
    for (const LocTarget& tg : s.targets)
        for (const Entry& e : all) {
            if (!TargetKind(e) || !HasTag(e, tg.tag)) continue;
            if (OtherRoom(p, e)) {
                if (farName.empty()) farName = e.name;
                continue;
            }
            if (!here || Dist(p, e) < Dist(p, *here)) here = &e;
        }
    // A target the scanner does not list (a waypoint or a map note the game marks, such as Ostagar's
    // meeting place pre100wp_meeting_player, 2026-11-30): the engine object with that tag in the
    // hero's area, as a place to walk to.
    const RawObject* raw = nullptr;
    if (!here) {
        static std::vector<RawObject> objs;
        objs.clear();
        bool read = false;
        for (const LocTarget& tg : s.targets) {
            if (!tg.area.empty() && tg.area != g_guideArea) continue;
            if (!read) {
                EnumObjects(objs, kMaxObjectId);
                read = true;
            }
            for (const RawObject& o : objs)
                if (o.posOk && Lower(o.tag) == tg.tag && (!g_heroArea || !o.area || o.area == g_heroArea) &&
                    (!raw || std::hypot(o.x - p.x, o.y - p.y) < std::hypot(raw->x - p.x, raw->y - p.y)))
                    raw = &o;
            if (raw) break;
        }
    }
    if (here) {
        t = *here;
        log += L" " + s.id + L"=" + here->Key();
    } else if (raw) {
        t.kind = L"note";  // a place: End walks there
        t.id = std::to_wstring(raw->id);
        t.x = raw->x;
        t.y = raw->y;
        t.tag = raw->tag;
        t.name = raw->name.empty() ? L"отметка" : raw->name;
        log += L" " + s.id + L"=place " + t.id;
    } else {
        const Entry* door = nullptr;
        std::wstring who;
        for (const LocTarget& tg : s.targets) {
            door = ExitToward(p, all, tg.area, tg.tag);
            if (door) {
                for (const Entry& e : all)
                    if (TargetKind(e) && HasTag(e, tg.tag) && !e.name.empty()) { who = e.name; break; }
                break;
            }
        }
        if (door) {
            t = *door;
            if (!who.empty()) t.name += L", там " + who;
            log += L" " + s.id + L"=door " + door->Key() + (who.empty() ? L"" : L"[" + who + L"]");
        } else {
            t.kind = L"task";
            t.noPos = true;
            t.x = p.x;
            t.y = p.y;
            t.note = s.text;
            t.lead = s.main ? g_loc.names[s.module] : L"Попутно";
            if (!s.targets.empty()) t.note += L". Сейчас дорогу туда не найти";
            log += L" " + s.id + L"=line";
        }
    }
    if (t.kind != L"task") t.lead = s.text;
    t.quest = L"loc:" + s.id;
    return t;
}

bool LocModule() {
    LoadLoc();
    if (g_guideArea.size() < 3) return false;
    for (const std::wstring& m : g_loc.modules)
        if (g_guideArea.compare(0, m.size(), m) == 0) return true;
    return false;
}

// The location the party is in (the longest module prefix of the guide area, or of the dev
// server's simulated area), and whether a step belongs to it.
std::wstring CurModule() {
    const std::wstring& area = g_sim ? g_simArea : g_guideArea;
    std::wstring best;
    for (const std::wstring& m : g_loc.modules)
        if (area.compare(0, m.size(), m) == 0 && m.size() > best.size()) best = m;
    return best;
}
bool Here(const LocStep& s) { return s.module == CurModule(); }

std::wstring OpenMainIds() {
    std::wstring ids;
    for (const LocStep& s : g_loc.steps)
        if (s.main && Here(s) && Open(s)) ids += (ids.empty() ? L"" : L" ") + s.id;
    return ids;
}

}  // namespace

// The exit here on the shortest way to an area (the index's exits), or null.
const Entry* ExitTowardArea(const Player& p, const std::vector<Entry>& all, const std::wstring& area) {
    return ExitToward(p, all, area, L"");
}

bool LocGuideOn() { return StepsLive() && LocModule() && !g_loc.steps.empty(); }

// The party is in an area a G line hands to another guide (the Circle Tower's Fade, cir3*):
// Задания there are that guide's (scan_tasks.cpp TaskList), the step of this file only says so.
bool LocHandedOver() {
    if (!LocGuideOn()) return false;
    const std::wstring& area = g_sim ? g_simArea : g_guideArea;
    for (const std::wstring& h : g_loc.handoff)
        if (area.compare(0, h.size(), h) == 0) return true;
    return false;
}

// Задания (newOnes false): the open main steps, then the side steps of quests in the journal.
// Новые задания (newOnes true): the side steps of quests not in the journal yet.
std::vector<Entry> LocTaskList(const Player& p, const std::vector<Entry>& all, bool newOnes) {
    std::vector<Entry> out;
    if (!LocGuideOn()) return out;
    std::wstring log;
    std::vector<Entry> side;
    for (int pass = 0; pass < 2; ++pass)
        for (const LocStep& s : g_loc.steps) {
            if (s.main != (pass == 0) || !Here(s) || !Open(s)) continue;
            bool isNew = !s.main && !InJournalOpen(s.plot);
            if (isNew != newOnes) continue;
            (pass == 0 ? out : side).push_back(StepItem(p, all, s, log));
        }
    // The game's own quest markers here (Plot Assist, Journal.PlotDestinations: the tags each
    // journal entry of the .plo switches on, 2026-11-29). They are what a sighted player sees on
    // the map, so they are the check of the steps above: a marker no step leads to is listed
    // after the main steps and logged ("marker not in steps"), a step whose target is marked is
    // logged as confirmed.
    if (!newOnes) {
        std::wstring mlog;
        for (const Entry& m : all) {
            if (m.kind != L"quest" || OtherRoom(p, m)) continue;
            bool covered = false;
            for (const std::vector<Entry>* v : {&out, &side})
                for (const Entry& t : *v)
                    if (t.id == m.id && t.kind != L"task") covered = true;
            mlog += L" " + m.id + L"[" + m.name + L"]" + (covered ? L"=step" : L"=extra");
            if (covered) continue;
            Entry t;
            for (const Entry& e : all)
                if (e.id == m.id && e.kind != L"quest" && TargetKind(e)) { t = e; break; }
            if (t.kind.empty()) {
                t = m;
                t.kind = L"note";  // a place: End walks there
            }
            t.lead = L"Метка задания «" + m.tag + L"»";
            t.quest = L"loc:mark:" + m.tag;
            out.push_back(t);
        }
        // The journal's targets in other rooms of this location (the game keeps them for every
        // area; the loaded markers above cover only this room): one through the door on the way.
        for (const GameDest& g : GameDestinations()) {
            bool covered = false, here = false;
            for (const LocStep& s : g_loc.steps)
                if (Here(s) && Open(s))
                    for (const LocTarget& tg : s.targets)
                        if (tg.tag == g.tag) covered = true;
            for (const Entry& e : all)
                if (HasTag(e, g.tag) && !OtherRoom(p, e)) here = true;
            if (here) continue;  // a loaded marker, judged above
            bool ours = false;
            for (const std::wstring& a : g.areas)
                for (const std::wstring& m : g_loc.modules)
                    if (a.compare(0, m.size(), m) == 0) ours = true;
            if (!ours) continue;  // another location's quest
            // A target of a step that is not open yet (another room, a later stage): the guide
            // decides when it leads there. The journal's raw areas may name a room the person
            // reaches only later (Valena in the smithy), so its door would lead the wrong way.
            // A step already done does not count (code review 2026-11-30): a marker still on
            // its target is a gap in the guide and is listed, like any other.
            bool later = false;
            if (!covered)
                for (const LocStep& s : g_loc.steps)
                    if (!AllHold(s.need))
                        for (const LocTarget& tg : s.targets)
                            if (tg.tag == g.tag) later = true;
            mlog += L" dest:" + g.tag + (covered ? L"=step" : later ? L"=later" : L"=extra");
            if (covered || later) continue;
            const Entry* door = nullptr;
            for (const std::wstring& a : g.areas)
                if ((door = ExitToward(p, all, a, L""))) break;
            if (!door) continue;
            Entry t = *door;
            if (!g.name.empty()) t.name += L", там " + g.name;
            t.lead = L"Метка задания «" + g.title + L"»";
            t.quest = L"loc:mark:" + g.title;
            out.push_back(t);
        }
        static std::wstring s_mlast;
        if (mlog != s_mlast) {
            s_mlast = mlog;
            LogLine(L"locguide markers in " + g_guideArea + L":" + (mlog.empty() ? std::wstring(L" none") : mlog));
        }
    }
    out.insert(out.end(), side.begin(), side.end());
    if (out.empty()) {
        Entry t;
        t.kind = L"task";
        t.noPos = true;
        t.x = p.x;
        t.y = p.y;
        t.quest = L"loc:none";
        t.lead = g_loc.names[CurModule()];
        t.note = newOnes ? L"новых заданий здесь нет" : L"здесь сейчас дел нет";
        out.push_back(t);
    }
    static std::wstring s_last;
    std::wstring line = std::wstring(newOnes ? L"locguide new in " : L"locguide in ") + g_guideArea + L":" + log;
    if (line != s_last) {
        s_last = line;
        LogLine(line);
    }
    return out;
}

// Every 2 s with the journal (PollQuests): when the open main steps change, the next one is
// said once the party is back in play (2.5 s later: a conversation ends, an area loads).
void LocGuideTick(void* movie, DWORD now) {
    if (!LocGuideOn()) return;
    std::wstring ids = OpenMainIds();
    if (!g_locSeen) {
        g_locSeen = true;
        g_locMain = ids;
        LogLine(L"locguide: open main steps: " + (ids.empty() ? std::wstring(L"none") : ids));
        return;
    }
    if (ids != g_locMain) {
        LogLine(L"locguide: main steps " + g_locMain + L" -> " + ids);
        // Only a step that got done counts, not one that merely opened by walking into an
        // area (castle1 -> castle2 at the mill door): an area change is not news.
        bool doneOne = false;
        for (const std::wstring& id : SplitW(g_locMain, L' ')) {
            if (id.empty() || (L" " + ids + L" ").find(L" " + id + L" ") != std::wstring::npos) continue;
            for (const LocStep& s : g_loc.steps)
                if (s.id == id && !s.neverDone && AllHold(s.done)) doneOne = true;
        }
        g_locMain = ids;
        if (doneOne) g_locAnnounceAt = now + 2500;
    }
    if (g_locAnnounceAt && (int)(now - g_locAnnounceAt) >= 0) {
        g_locAnnounceAt = 0;
        Player p;
        std::vector<Entry> all;
        if (!BuildWorld(movie, p, all)) return;
        auto items = LocTaskList(p, all, false);
        if (items.empty()) return;
        const Entry& t = items[0];
        std::wstring say = L"Шаг выполнен. Дальше: ";
        if (t.kind == L"task") {
            say += t.note;
        } else {
            std::wstring dir = Direction(p, t);
            say += t.lead + L": " + NameWithState(t) + L", " + DistText(Dist(p, t)) + (dir.empty() ? L"" : L", " + dir) +
                   L". Задания, Enter";
        }
        LogLine(L"locguide: next " + t.Key() + L" \"" + say + L"\"");
        Speak(say, false);
    }
}

// Home on a step: its line and, when its quest is in the journal, the journal text.
bool LocHome(const Entry& e) {
    if (e.quest.compare(0, 4, L"loc:") != 0) return false;
    std::wstring id = e.quest.substr(4);
    if (id.compare(0, 5, L"mark:") == 0) {  // a game marker: its quest's journal text
        std::wstring say = e.lead;
        for (const Quest& q : g_quests)
            if (QuestTitle(q) == id.substr(5) && !q.completed) say += L". " + QuestText(q);
        Speak(say, true);
        return true;
    }
    for (const LocStep& s : g_loc.steps) {
        if (s.id != id) continue;
        std::wstring say = s.text;
        for (const Quest& q : g_quests)
            if (Lower(q.resref) == s.plot && !q.completed) say += L". " + QuestText(q);
        Speak(say, true);
        return true;
    }
    Speak(e.lead + L": " + e.note, true);
    return true;
}

// Dev server: "locsim <area> <plot:flag>,..." -> the main and side steps open then (aliases of
// locguide.txt allowed for the plot).
std::wstring LocSimText(const std::wstring& area, const std::wstring& flags) {
    LoadLoc();
    std::unordered_map<std::wstring, std::wstring> alias;
    std::wstring txt;
    if (ReadText(ModDir() + L"\\locguide.txt", txt))
        for (std::wstring line : SplitW(txt, L'\n')) {
            if (!line.empty() && line.back() == L'\r') line.pop_back();
            auto f = SplitW(line, L';');
            if (f.size() >= 3 && f[0] == L"P") alias[Lower(f[1])] = Lower(f[2]);
        }
    g_simFlags.clear();
    for (const std::wstring& t : SplitW(flags, L',')) {
        size_t c = t.find(L':');
        if (c == std::wstring::npos) continue;
        std::wstring pl = Lower(t.substr(0, c));
        auto it = alias.find(pl);
        g_simFlags.insert((it != alias.end() ? it->second : pl) + L":" + std::to_wstring(_wtoi(t.substr(c + 1).c_str())));
    }
    g_simArea = Lower(area);
    g_sim = true;
    std::wstring mainIds, sideIds;
    for (const LocStep& s : g_loc.steps)
        if (Here(s) && Open(s)) (s.main ? mainIds : sideIds) += L" " + s.id;
    g_sim = false;
    return L"steps " + std::to_wstring(g_loc.steps.size()) + L", flags " + std::to_wstring(g_simFlags.size()) +
           L", area " + g_simArea + L"\nmain:" + mainIds + L"\nside:" + sideIds + L"\n";
}

// Dev server: every step with its state.
std::wstring LocGuideText() {
    LoadLoc();
    StepsRefresh(GetTickCount(), true);
    std::wstring s = L"area " + g_guideArea + L", guide " + (LocGuideOn() ? L"on" : L"off") + L", live flags " +
                     (StepsLive() ? L"yes" : L"no") + L"\n";
    for (const LocStep& st : g_loc.steps) {
        bool need = AllHold(st.need), done = !st.neverDone && AllHold(st.done);
        s += (need && !done ? L"* " : L"  ") + st.module + L" " + std::wstring(st.main ? L"main " : L"side ") + st.id + L" need " +
             (need ? L"yes" : L"no") + L" done " + (done ? L"yes" : L"no") + L"\n";
    }
    return s;
}

}  // namespace scan
