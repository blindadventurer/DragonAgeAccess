// Origins' Circle Tower Fade guide (fade.txt).
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"

namespace scan {

FadeData g_fd;
std::unordered_map<std::wstring, std::wstring> g_fadePins;  // wml_fad_comp_a -> cir361ar_alistair
std::unordered_set<std::wstring> g_fadeTaken;  // reward keys seen used (fade_taken.txt)
std::wstring g_fadeArea;                       // the island the party is on, empty outside
std::unordered_set<std::wstring> g_fadeAvail;  // islands the last Fade map offered
std::unordered_set<size_t> g_fadeSkip;         // goals that need a form not learned yet
int g_fadeSkipHave = -1;
int g_fadeWorn = 0;                            // forms worn, as last read (FadeForms)
DWORD g_fadeWornAt = 0;                        // when g_fadeWorn last changed
int g_fadeHave = 0;                            // forms learned, as last read
size_t g_fadeLastGoal = SIZE_MAX;
DWORD g_fadeHintAt = 0;

void LoadFade() {
    if (g_fd.loaded) return;
    g_fd.loaded = true;
    LoadGuide();  // sets the folder
    std::wstring txt;
    if (!ReadText(g_guide.dir + L"\\fade.txt", txt)) {
        LogLine(L"fade: no fade.txt, Fade guide off");
        return;
    }
    for (std::wstring line : SplitW(txt, L'\n')) {
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        auto f = SplitW(line, L'\t');
        if (f.empty() || f[0].empty() || f[0][0] == L'#') continue;
        if (f[0] == L"F" && f.size() >= 3) {
            int bit = 1 << (int)g_fd.formWord.size();
            g_fd.formWord.push_back(f[1]);
            g_fd.formName.push_back(f[2]);
            if (f.size() >= 4)
                for (const std::wstring& t : SplitW(f[3], L','))
                    if (!t.empty()) g_fd.inPlaceNeed[Lower(t)] = bit;
        } else if (f[0] == L"N" && f.size() >= 3) {
            g_fd.islands.push_back({f[1], f[2]});
        } else if (f[0] == L"G" && f.size() >= 7) {
            g_fd.goals.push_back({f[1], f[2], f[3], f[4], Lower(f[5]), f[6]});
        } else if (f[0] == L"H" && f.size() >= 3) {
            std::vector<NavPoint> poly;
            for (const std::wstring& pt : SplitW(f[2], L' ')) {
                size_t c = pt.find(L',');
                if (c == std::wstring::npos) continue;
                poly.push_back({_wtof(pt.substr(0, c).c_str()), _wtof(pt.substr(c + 1).c_str())});
            }
            if (poly.size() >= 2) g_fd.walls[f[1]].push_back(poly);
        } else if (f[0] == L"T" && f.size() >= 5) {
            FadeData::Dest d;
            d.to = {_wtof(f[3].c_str()), _wtof(f[4].c_str())};
            if (f.size() >= 6)
                for (size_t i = 0; i < g_fd.formWord.size(); ++i)
                    if (f[5] == g_fd.formWord[i]) d.need = 1 << (int)i;
            g_fd.dest[f[1]][Lower(f[2])] = d;
        } else if (f[0] == L"R" && f.size() >= 5) {
            FadeData::Reward r;
            r.area = f[1];
            r.tag = Lower(f[2]);
            r.x = _wtof(f[3].c_str());
            r.y = _wtof(f[4].c_str());
            if (f.size() >= 6)
                for (size_t i = 0; i < g_fd.formWord.size(); ++i)
                    if (f[5] == g_fd.formWord[i]) r.need = 1 << (int)i;
            wchar_t k[64];
            swprintf_s(k, L"|%.1f|%.1f", r.x, r.y);
            r.key = r.area + k;
            g_fd.rewards.push_back(r);
        }
    }
    std::wstring taken;
    if (ReadText(g_guide.dir + L"\\fade_taken.txt", taken))
        for (std::wstring k : SplitW(taken, L'\n')) {
            while (!k.empty() && (k.back() == L'\r' || k.back() == L' ')) k.pop_back();
            if (!k.empty()) g_fadeTaken.insert(k);
        }
    std::wstring pins;
    if (ReadText(g_guide.dir + L"\\fade_pins.txt", pins))
        for (std::wstring k : SplitW(pins, L'\n')) {
            while (!k.empty() && (k.back() == L'\r' || k.back() == L' ')) k.pop_back();
            size_t bar = k.find(L'|');
            if (bar != std::wstring::npos) g_fadePins[k.substr(0, bar)] = k.substr(bar + 1);
        }
    g_fd.ok = !g_fd.goals.empty();
    LogLine(L"fade: " + std::to_wstring(g_fd.formWord.size()) + L" forms, " + std::to_wstring(g_fd.islands.size()) +
            L" islands, " + std::to_wstring(g_fd.goals.size()) + L" goals, " + std::to_wstring(g_fd.walls.size()) +
            L" areas with fire walls, " + std::to_wstring(g_fd.dest.size()) + L" areas with passages, " +
            std::to_wstring(g_fd.rewards.size()) + L" rewards (" + std::to_wstring(g_fadeTaken.size()) + L" taken)");
}

// The Fade map's companion pins (AreaTag "Fade_Follower", Tag wml_fad_comp_a/b/c, all named
// "Кошмарный сон") lead to the nightmare of follower 1, 2 or 3 (cir300pt_fade_portal.ncs:
// CIR_FADE_FOLLOWER_N); which companion that is the game keeps in a script variable. The
// mod learns it on arrival (WorldMap.LastClickedPinIndex) and keeps it in fade_pins.txt
// (pin tag|area), 2026-11-26.

void SaveFadePins() {
    std::string out;
    for (auto& kv : g_fadePins) out += Utf8(kv.first + L"|" + kv.second) + "\n";
    HANDLE h = CreateFileW((g_guide.dir + L"\\fade_pins.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD put = 0;
    WriteFile(h, out.data(), (DWORD)out.size(), &put, nullptr);
    CloseHandle(h);
}

void SaveFadeTaken() {
    std::string out;
    for (const std::wstring& k : g_fadeTaken) out += Utf8(k) + "\n";
    HANDLE h = CreateFileW((g_guide.dir + L"\\fade_taken.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD put = 0;
    WriteFile(h, out.data(), (DWORD)out.size(), &put, nullptr);
    CloseHandle(h);
}

void MarkTaken(const FadeData::Reward& r, const wchar_t* why) {
    if (!g_fadeTaken.insert(r.key).second) return;
    SaveFadeTaken();
    LogLine(L"fade reward taken " + r.key + L" " + r.tag + L" (" + why + L")");
}

// "эссенция ловкости" from the template's tag.
std::wstring RewardName(const std::wstring& tag) {
    static const std::pair<const wchar_t*, const wchar_t*> kStat[] = {
        {L"_str", L"силы"}, {L"_dex", L"ловкости"}, {L"_will", L"силы воли"},
        {L"_magic", L"магии"}, {L"_int", L"хитрости"}, {L"_con", L"телосложения"}};
    for (auto& k : kStat)
        if (tag.size() >= wcslen(k.first) && tag.compare(tag.size() - wcslen(k.first), std::wstring::npos, k.first) == 0)
            return std::wstring(L"эссенция ") + k.second;
    return L"эссенция";
}

// The live placeable of a reward on this island (same tag within 2 m); nullptr none.
const RawObject* RewardObject(const FadeData::Reward& r, const std::vector<RawObject>& objs) {
    for (const RawObject& o : objs)
        if (o.cls == "CCPlaceable" && o.posOk && Lower(o.tag) == r.tag && std::hypot(o.x - r.x, o.y - r.y) < 2.0)
            return &o;
    return nullptr;
}

// Rewards of this island that are gone or no longer usable are marked taken.
void ObserveRewards() {
    if (g_fadeArea.empty()) return;
    std::vector<RawObject> objs;
    EnumObjects(objs, kMaxObjectId);
    size_t placeables = 0;
    for (const RawObject& o : objs) placeables += o.cls == "CCPlaceable";
    // Few placeables: maybe not loaded yet, so a missing essence proves nothing (but
    // Weisshaupt has few at all: an essence that is there can still be judged).
    bool loaded = placeables >= 10;
    // A form worn for 3 s at least: the game makes the essence usable a moment after.
    bool wornLong = (int)(GetTickCount() - g_fadeWornAt) > 3000;
    for (const auto& r : g_fd.rewards) {
        if (r.area != g_fadeArea || g_fadeTaken.count(r.key)) continue;
        const RawObject* o = RewardObject(r, objs);
        if (!o) { if (loaded) MarkTaken(r, L"gone"); }
        else if (!o->inPlay) MarkTaken(r, L"not in play");
        // An essence for a form is unusable until the form is worn (2026-11-26: three
        // spirit essences were marked taken on arriving at their islands, never touched):
        // unusable counts as taken only while the form it needs is worn.
        else if (!o->usable && (r.need & ~g_fadeWorn) == 0 && (!r.need || wornLong)) MarkTaken(r, L"not usable");
    }
}

int RewardsLeft(const std::wstring& area) {
    int n = 0;
    for (const auto& r : g_fd.rewards)
        if ((area.empty() || r.area == area) && !g_fadeTaken.count(r.key)) ++n;
    return n;
}

// The island the rewards goal sends to: this one while it has some, else the first
// other island with rewards left; empty when every reward is taken.
std::wstring RewardIsland() {
    if (!g_fadeArea.empty() && RewardsLeft(g_fadeArea)) return g_fadeArea;
    for (const auto& r : g_fd.rewards)
        if (!g_fadeTaken.count(r.key)) return r.area;
    return L"";
}

std::wstring IslandName(const std::wstring& area) {
    for (auto& i : g_fd.islands)
        if (i.first == area) return i.second;
    return area;
}

int FormBit(const std::wstring& word) {
    for (size_t i = 0; i < g_fd.formWord.size(); ++i)
        if (g_fd.formWord[i] == word) return 1 << (int)i;
    return 0;
}

// "облик мыши" style words for the forms in bits.
std::wstring FormWords(int bits) {
    static const wchar_t* const kGen[] = {L"мыши", L"духа", L"огненного создания", L"голема"};
    std::wstring s;
    for (size_t i = 0; i < g_fd.formWord.size(); ++i) {
        if (!(bits & (1 << (int)i))) continue;
        std::wstring w = i < 4 ? std::wstring(kGen[i]) : g_fd.formName[i];
        s += (s.empty() ? L"облик " : L", облик ") + w;
    }
    return s;
}

// Forms on the Fade's plot action panel: learned (have) and worn now (active).
void FadeForms(void* movie, int& have, int& active, std::vector<PlotAction>* acts) {
    have = active = 0;
    int set = 0;
    bool enabled = false;
    std::vector<PlotAction> a;
    if (!ReadPlotActions(movie, set, enabled, a) || set != 2) return;
    for (const PlotAction& x : a)
        for (size_t i = 0; i < g_fd.formName.size(); ++i)
            if (Lower(x.name) == Lower(g_fd.formName[i])) {
                have |= 1 << (int)i;
                if (x.state == 3) active |= 1 << (int)i;
            }
    if (active != g_fadeWorn) g_fadeWornAt = GetTickCount();
    g_fadeWorn = active;
    if (acts) *acts = a;
}

// Wears the form (its button), or takes the worn one off (bit 0). True when pressed.
bool FadeWear(void* movie, int bit) {
    int have = 0, active = 0;
    std::vector<PlotAction> acts;
    FadeForms(movie, have, active, &acts);
    std::wstring want;
    if (bit) {
        if (active == bit) return false;
        for (size_t i = 0; i < g_fd.formName.size(); ++i)
            if (bit == (1 << (int)i)) want = g_fd.formName[i];
    } else {
        for (size_t i = 0; i < g_fd.formName.size(); ++i)
            if (active == (1 << (int)i)) want = g_fd.formName[i];  // pressing it again takes it off
        if (want.empty()) return false;
    }
    for (const PlotAction& a : acts)
        if (Lower(a.name) == Lower(want)) {
            std::wstring r;
            GfxCall(movie, "DAOAccess.UsePlotAction", {(double)a.index}, &r);
            LogLine(L"fade wear " + std::to_wstring(bit) + L": plot action " + std::to_wstring(a.index) + L" \"" + a.name +
                    L"\" state " + std::to_wstring(a.state) + L" -> " + r);
            Speak(bit ? L"Облик: " + a.name : L"Обычный облик", true);
            return true;
        }
    return false;
}

// The island the party is on: the Fade map's own player location, believed while the
// game's area name matches that island or the form panel is up (outside the Fade the
// map keeps its last value).
std::wstring FadeAreaNow(void* movie) {
    std::wstring tag, name;
    GfxCall(movie, "DAOAccess.Val", {"WorldMap.FadeMap.PlayerLocation.AreaTag"}, &tag);
    GfxCall(movie, "DAOAccess.Val", {"Area.Name"}, &name);
    tag = Lower(tag);
    bool island = false;
    std::wstring pin;
    for (auto& i : g_fd.islands)
        if (i.first == tag) { island = true; pin = Lower(i.second); }
    if (!island) return L"";
    std::wstring ln = Lower(name);
    if (!ln.empty() && (pin.find(ln) != std::wstring::npos || ln.find(pin) != std::wstring::npos)) return tag;
    int set = 0;
    bool en = false;
    std::vector<PlotAction> a;
    if (ReadPlotActions(movie, set, en, a) && set == 2) return tag;
    return L"";
}

std::wstring GoalArea(const FadeGoal& g) { return g.kind == L"rewards" ? RewardIsland() : g.area; }

bool GoalDone(const FadeGoal& g, int have) {
    if (g.kind == L"give") return (have & FormBit(g.arg)) != 0;
    if (g.kind == L"rewards") return RewardsLeft(L"") == 0;
    for (const Quest& q : g_quests)
        if (Lower(q.resref) == Lower(g.arg))
            return q.completed || (!g.done.empty() && q.desc.find(g.done) != std::wstring::npos);
    // A companion's nightmare (player 2026-11-26: free the companions before the Sloth
    // demon): no quest in the journal means that companion is not in the party.
    return g.kind == L"companion" && !g_quests.empty();
}

// The first goal not done, not waiting for a form, on an island the Fade map offers.
size_t CurrentGoal(int have) {
    if (g_fadeSkipHave != have) {
        g_fadeSkip.clear();
        g_fadeSkipHave = have;
    }
    for (int pass = 0; pass < 2; ++pass)
        for (size_t i = 0; i < g_fd.goals.size(); ++i) {
            const FadeGoal& g = g_fd.goals[i];
            if (GoalDone(g, have) || g_fadeSkip.count(i)) continue;
            std::wstring ga = GoalArea(g);
            bool offered = g_fadeAvail.empty() || g_fadeAvail.count(ga) || ga == g_fadeArea;
            if (pass == 0 && !offered) continue;
            return i;
        }
    return SIZE_MAX;
}

// Even-odd rule.
bool InPolygon(const std::vector<NavPoint>& poly, const NavPoint& q) {
    bool in = false;
    for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
        if (((poly[i].y > q.y) != (poly[j].y > q.y)) &&
            q.x < (poly[j].x - poly[i].x) * (q.y - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x)
            in = !in;
    return in;
}

// Passages of this island from the live objects and the file.
// A passage's name as the scanner says it (the catalogue's), not the raw object's: in
// the Raw Fade (2026-11-26) the portal 25279 read "re-ntuser-keyboard-l1-1-0ext-ms-" from
// memory while the scanner said "Теневой портал". An unusable spirit door has no name
// until the spirit form is worn.
std::wstring PassageName(const RawObject& o, const NavPassage& p) {
    std::wstring id = std::to_wstring(o.id);
    for (const Entry& e : g_all)
        if (e.id == id && !e.name.empty() && e.kind != L"mention") return e.name;
    bool cyr = false;
    for (wchar_t c : o.name) cyr = cyr || (c >= 0x400 && c <= 0x4FF);
    if (cyr) return o.name;
    std::wstring t = Lower(o.tag);
    if (t.find(L"mouse") != std::wstring::npos) return L"Мышиная нора";
    if (p.need == FormBit(L"spirit") || t.find(L"spirit") != std::wstring::npos) return L"Дверь для духов";
    if (t.find(L"portal") != std::wstring::npos || t.find(L"jump") != std::wstring::npos) return L"Теневой портал";
    return L"";
}

std::vector<NavPassage> FadePassages(const std::wstring& area, std::vector<std::wstring>* names) {
    std::vector<NavPassage> out;
    std::vector<RawObject> objs;
    EnumObjects(objs, kMaxObjectId);
    auto dit = g_fd.dest.find(area);
    for (const RawObject& o : objs) {
        if (o.cls != "CCPlaceable" || !o.posOk || !o.inPlay) continue;
        std::wstring t = Lower(o.tag);
        NavPassage p;
        p.id = o.id;
        p.at = {o.x, o.y};
        if (dit != g_fd.dest.end() && dit->second.count(t)) {
            p.jump = true;
            p.to = dit->second[t].to;
            p.need = dit->second[t].need;
            // A passage that needs a form counts even when the game marks it unusable:
            // the spirit portal (template Useable 0) is only usable in that form
            // (Templar's Nightmare 2026-11-26: the portal 30523 to the third hub was
            // dropped here, so no plan reached the pride demon).
            if (!o.usable && !p.need) continue;
            // A landing inside a fire wall (Templar's Nightmare: the portal to the fourth
            // hub, cir340wp_jump_5, lands in the burning corridor): wear fire to use it.
            auto lw = g_fd.walls.find(area);
            if (lw != g_fd.walls.end())
                for (size_t k = 0; k < lw->second.size() && p.toWall < 0; ++k)
                    if (InPolygon(lw->second[k], p.to)) {
                        p.toWall = (int)k;
                        p.need |= FormBit(L"fire");
                    }
        } else if (g_fd.inPlaceNeed.count(t)) {
            if (DoorBroken(o) || o.act0 == 2 || o.act1 == 2) continue;  // broken or open: free
            p.jump = false;
            p.need = g_fd.inPlaceNeed[t];
            float h = DoorHalfWidth(o);
            p.half = h > 0 ? h : 1.6;
        } else {
            continue;
        }
        out.push_back(p);
        if (names) names->push_back(PassageName(o, p));
    }
    auto wit = g_fd.walls.find(area);
    if (wit != g_fd.walls.end())
        for (size_t k = 0; k < wit->second.size(); ++k) {
            NavPassage p;
            p.jump = false;
            p.wall = (int)k;
            p.need = FormBit(L"fire");
            double sx = 0, sy = 0;
            for (const NavPoint& q : wit->second[k]) { sx += q.x; sy += q.y; }
            p.at = {sx / wit->second[k].size(), sy / wit->second[k].size()};
            out.push_back(p);
            if (names) names->push_back(L"огонь");
        }
    return out;
}

// Keeps the walk's closures in step with the island and the form worn. The objects
// are read again every 5 s, at once when the island or the form changes, or forced.
void FadeRefreshExtra(void* movie, bool force) {
    static std::wstring s_key, s_area;
    static int s_active = -1;
    static DWORD s_at = 0;
    DWORD now = GetTickCount();
    int have0 = 0, active0 = 0;
    if (!g_fadeArea.empty()) FadeForms(movie, have0, active0);
    if (!force && g_fadeArea == s_area && active0 == s_active && (int)(now - s_at) < 5000 && (int)(now - s_at) >= 0)
        return;
    s_area = g_fadeArea;
    s_active = active0;
    s_at = now;
    std::wstring key;
    std::vector<std::vector<NavPoint>> walls;
    std::vector<NavBlocker> closed;
    bool wallsClosed = false;
    if (!g_fadeArea.empty()) {
        int have = 0, active = 0;
        FadeForms(movie, have, active);
        int fire = FormBit(L"fire");
        auto wit = g_fd.walls.find(g_fadeArea);
        if (wit != g_fd.walls.end()) walls = wit->second;
        wallsClosed = !(active & fire);
        for (const NavPassage& p : FadePassages(g_fadeArea))
            if (!p.jump && p.wall < 0 && !(p.need & active)) {
                NavBlocker b;
                b.id = p.id;
                b.x = p.at.x;
                b.y = p.at.y;
                b.half = p.half;
                b.name = L"дверь, " + FormWords(p.need);
                closed.push_back(b);
                key += L" " + std::to_wstring(p.id);
            }
        key = g_fadeArea + L"|" + std::to_wstring(walls.size()) + (wallsClosed ? L"|closed" : L"|open") + key;
    }
    if (key == s_key) return;
    s_key = key;
    NavSetExtra(walls, wallsClosed, closed);
    LogLine(L"fade extra: " + (key.empty() ? std::wstring(L"none") : key));
}

// The live entry or object of a goal's target tag.
bool FindTagged(const std::wstring& tag, Entry& out) {
    for (const Entry& e : g_all)
        if (Lower(e.tag) == tag && e.kind != L"mention" && e.kind != L"quest") { out = e; return true; }
    std::vector<RawObject> objs;
    EnumObjects(objs, kMaxObjectId);
    for (const RawObject& o : objs)
        if (Lower(o.tag) == tag && o.posOk && !o.dead) {
            out = Entry();
            out.kind = o.cls == "CCCreature" ? L"person" : L"object";
            out.id = std::to_wstring(o.id);
            out.name = o.name.empty() ? L"цель" : o.name;
            out.tag = o.tag;
            out.x = o.x;
            out.y = o.y;
            return true;
        }
    return false;
}

// The usable Fade pedestal of this island with the shortest chain.
bool FindPedestal(const Player& p, const std::vector<NavPassage>& ps, int have, Entry& out) {
    std::vector<RawObject> objs;
    EnumObjects(objs, kMaxObjectId);
    size_t best = SIZE_MAX;
    double bd = 1e18;
    for (const RawObject& o : objs) {
        if (o.cls != "CCPlaceable" || !o.posOk || !o.inPlay || !o.usable) continue;
        if (Lower(o.tag).find(L"pedistal") == std::wstring::npos) continue;
        std::vector<NavStep> chain;
        if (!NavPlan(p.x, p.y, o.x, o.y, o.id, ps, have, chain)) continue;
        double d = std::hypot(o.x - p.x, o.y - p.y);
        if (chain.size() < best || (chain.size() == best && d < bd)) {
            best = chain.size();
            bd = d;
            out = Entry();
            out.kind = L"object";
            out.id = std::to_wstring(o.id);
            out.name = o.name.empty() ? L"Теневой пьедестал" : o.name;
            out.tag = o.tag;
            out.x = o.x;
            out.y = o.y;
        }
    }
    return best != SIZE_MAX;
}
FadeRun g_fr;

std::wstring PassageWord(const NavPassage& ps, const std::wstring& name) {
    if (ps.wall >= 0) return L"сквозь огонь";
    return name.empty() ? std::wstring(L"проход") : name;
}

// Plans from here to the goal and starts the next leg. False: nothing started.
bool FadeGo(void* movie, const Player& p, DWORD now, const std::wstring& prefix) {
    int have = 0, active = 0;
    FadeForms(movie, have, active);
    FadeRefreshExtra(movie, true);
    std::vector<std::wstring> names;
    std::vector<NavPassage> ps = FadePassages(g_fadeArea, &names);
    std::vector<NavStep> chain;
    unsigned gid = (unsigned)_wtoi(g_fr.goal.id.c_str());
    bool ok = NavPlan(p.x, p.y, g_fr.goal.x, g_fr.goal.y, gid, ps, have, chain);
    LogLine(L"fade go " + g_fr.goal.Key() + L" \"" + g_fr.goal.name + L"\" hop " + std::to_wstring(g_fr.hops) + L": " +
            NavLastInfo());
    std::vector<NavStep> all;
    int every = (1 << (int)g_fd.formWord.size()) - 1;
    bool needForms = !ok && NavPlan(p.x, p.y, g_fr.goal.x, g_fr.goal.y, gid, ps, every, all);
    g_fr.nearOnly = false;
    if (!ok && !needForms && !g_fr.useGoal) {
        // Behind something no form opens (Templar's Nightmare: the pride demon behind a
        // door its scene opens): go as close as the forms allow; the scene starts there.
        NavPoint closest;
        if (NavPlan(p.x, p.y, g_fr.goal.x, g_fr.goal.y, gid, ps, have, chain, &closest) && !std::isnan(closest.x)) {
            LogLine(L"fade go near " + g_fr.goal.Key() + L": " + NavLastInfo());
            ok = true;
            g_fr.nearOnly = true;
            g_fr.nearPt = closest;
        }
    }
    if (!ok) {
        g_fr.stage = 0;
        g_fadeLeg = false;
        std::wstring s = prefix + L"Сейчас не дойти: " + g_fr.goal.name + L".";
        if (needForms) {
            int need = 0;
            for (const NavStep& st : all) need |= ps[st.passage].need;
            need &= ~have;
            s += L" Нужен " + FormWords(need) + L".";
        } else {
            std::wstring why = BlockerText(p);
            s += L" " + (why.empty() ? std::wstring(L"Прохода не найдено.") : why);
        }
        Speak(s, true);
        return false;
    }
    if (chain.empty()) {
        // On foot from here. People are met in the usual form (a mouse cannot talk or
        // fight); the fire form stays on, the way may lead through flames it opened.
        // An essence only the spirit sees: the spirit form first.
        // An essence only a form sees: the form is put on at the essence (stage 7);
        // pressed at the walk's start the game ignored it (Weisshaupt 2026-11-26 02:07).
        if (active && active != FormBit(L"fire") && !g_fr.useGoal) {
            FadeWear(movie, 0);
            FadeRefreshExtra(movie, true);
        }
        g_fadeLeg = false;
        if (g_fr.nearOnly) {
            Entry nearEnt;
            nearEnt.kind = L"note";
            nearEnt.name = L"место возле цели";
            nearEnt.x = g_fr.nearPt.x;
            nearEnt.y = g_fr.nearPt.y;
            double left = std::hypot(g_fr.goal.x - g_fr.nearPt.x, g_fr.goal.y - g_fr.nearPt.y);
            StartWalk(p, nearEnt, now,
                      prefix + g_fr.goal.name + L": дальше закрыто, такую дверь открывает только сюжет. Подхожу как можно ближе, останется " +
                          DistText(left) + L". Там должна начаться сцена. ");
            g_fr.stage = g_walking ? 5 : 0;
            return g_walking;
        }
        StartWalk(p, g_fr.goal, now, prefix);
        if (g_walking && g_fr.useGoal && !g_fr.goalNeed) g_useOnArrive = gid;
        g_fr.stage = g_walking ? 5 : 0;
        return g_walking;
    }
    const NavStep& st = chain[0];
    g_fr.cur = ps[st.passage];
    g_fr.curName = names[st.passage];
    g_fr.enter = st.enter;
    std::wstring way;
    for (size_t i = 0; i < chain.size() && i < 4; ++i)
        way += (i ? L", затем " : L"") + PassageWord(ps[chain[i].passage], names[chain[i].passage]);
    if (chain.size() > 4) way += L" и дальше";
    Entry leg;
    if (g_fr.cur.jump) {
        leg.kind = L"object";
        leg.id = std::to_wstring(g_fr.cur.id);
        leg.x = g_fr.cur.at.x;
        leg.y = g_fr.cur.at.y;
    } else {
        leg.kind = L"note";
        leg.x = g_fr.enter.x;
        leg.y = g_fr.enter.y;
    }
    leg.name = PassageWord(g_fr.cur, g_fr.curName);
    double here = std::hypot(leg.x - p.x, leg.y - p.y);
    std::wstring intro;
    if (!prefix.empty() || g_fr.hops == 0) intro = prefix + g_fr.goal.name + L", путь: " + way + L". ";
    if (here <= 2.5) {
        if (!intro.empty()) Speak(intro, true);
        g_fr.stage = 2;  // already there
        g_fadeLeg = false;
        return true;
    }
    g_fadeLeg = true;
    StartWalk(p, leg, now, intro);
    if (!g_walking) {
        g_fadeLeg = false;
        g_fr.stage = 0;
        return false;
    }
    g_fr.stage = 1;
    return true;
}

void FadeStop(const wchar_t* why) {
    if (!g_fr.stage) return;
    LogLine(std::wstring(L"fade run stopped: ") + why);
    g_fr.stage = 0;
    g_fadeLeg = false;
}

void FadeTick(void* movie, DWORD now) {
    LoadFade();
    if (!g_fd.ok) return;
    static DWORD s_areaAt = 0;
    if ((int)(now - s_areaAt) >= 1000 || (int)(now - s_areaAt) < 0) {
        s_areaAt = now;
        std::wstring a = FadeAreaNow(movie);
        if (a != g_fadeArea) {
            LogLine(L"fade area " + (a.empty() ? std::wstring(L"none") : a) + L" (was " + g_fadeArea + L")");
            g_fadeArea = a;
            if (Lower(a).compare(0, 5, L"cir36") == 0 && Lower(a) != L"cir360ar_sloth_demon") {
                std::wstring idx, tag;
                GfxCall(movie, "DAOAccess.Val", {"WorldMap.LastClickedPinIndex"}, &idx);
                if (!idx.empty() && idx != L"undefined")
                    GfxCall(movie, "DAOAccess.Val", {Utf8(L"WorldMap.FadeMap.Locations." + idx + L".Tag")}, &tag);
                if (!tag.empty() && tag != L"undefined" && g_fadePins[tag] != a) {
                    g_fadePins[tag] = a;
                    SaveFadePins();
                    LogLine(L"fade pin " + tag + L" = " + a);
                }
            }
            FadeStop(L"area change");
        }
        FadeRefreshExtra(movie);
        static DWORD s_obsAt = 0;
        if (!g_fadeArea.empty() && ((int)(now - s_obsAt) >= 5000 || (int)(now - s_obsAt) < 0)) {
            s_obsAt = now;
            ObserveRewards();
        }
        // A goal reached or a form learned: the next one is said by itself.
        if (!g_fadeArea.empty()) {
            int have = 0, active = 0;
            FadeForms(movie, have, active);
            g_fadeHave = have;
            size_t gi = CurrentGoal(have);
            if (gi != g_fadeLastGoal) {
                bool first = g_fadeLastGoal == SIZE_MAX && gi != SIZE_MAX;
                g_fadeLastGoal = gi;
                LogLine(L"fade goal " + (gi == SIZE_MAX ? std::wstring(L"none") : std::to_wstring(gi) + L" " + g_fd.goals[gi].tag));
                if (!first && gi != SIZE_MAX) {
                    const FadeGoal& g = g_fd.goals[gi];
                    std::wstring ga = GoalArea(g);
                    Speak(L"Тень, новая цель: " + (ga == g_fadeArea ? std::wstring(L"здесь. ") : L"остров «" + IslandName(ga) + L"». ") +
                              g.text + L" Подробнее и идти: Задания, Enter.",
                          false);
                }
            }
        }
    }
    if (!g_fr.stage) return;
    if (g_cb.in && g_fr.stage != 5 && g_fr.stage != 6) {
        FadeStop(L"fight");
        int have = 0, active = 0;
        std::vector<PlotAction> acts;
        FadeForms(movie, have, active, &acts);
        std::wstring form;
        if (active == FormBit(L"mouse"))
            for (size_t i = 0; i < acts.size() && i < 9; ++i)
                if (acts[i].state == 3) form = L" Вы в облике мыши, снять: Ctrl+" + std::to_wstring(i + 1) + L".";
        Speak(L"Бой." + form + L" После боя путь продолжу: Задания, Enter", false);
        return;
    }
    Player p;
    std::vector<Entry> tmp;
    switch (g_fr.stage) {
    case 1:  // walking to the passage
        if (g_walking) return;
        if (!ReadWorld(movie, p, tmp)) return;
        if (std::hypot((g_fr.cur.jump ? g_fr.cur.at.x : g_fr.enter.x) - p.x,
                       (g_fr.cur.jump ? g_fr.cur.at.y : g_fr.enter.y) - p.y) > kNear) {
            FadeStop(L"leg ended short");
            return;
        }
        g_fadeLeg = false;
        g_fr.stage = 2;
        return;
    case 2:  // the form it needs
        if (g_fr.cur.need) {
            if (FadeWear(movie, g_fr.cur.need)) {
                g_fr.at = now;
                g_fr.stage = 3;
                return;
            }
        }
        g_fr.at = now - 2000;
        g_fr.stage = 3;
        return;
    case 3:  // use it once the form took
        if ((int)(now - g_fr.at) < 1500) return;
        if (!ReadWorld(movie, p, tmp)) return;
        g_fr.sx = p.x;
        g_fr.sy = p.y;
        if (g_fr.cur.id) {
            int action = InteractWith(g_fr.cur.id, false);
            LogLine(L"fade use " + std::to_wstring(g_fr.cur.id) + L" \"" + g_fr.curName + L"\" -> action " + std::to_wstring(action));
            if (action <= 0) {
                FadeStop(L"use refused");
                Speak(L"Не получилось использовать: " + PassageWord(g_fr.cur, g_fr.curName), true);
                return;
            }
            Speak((g_fr.cur.jump ? L"Прохожу: " : L"Ломаю: ") + PassageWord(g_fr.cur, g_fr.curName), true);
        } else {
            Speak(L"Прохожу сквозь огонь", true);
        }
        g_fr.at = now;
        g_fr.stage = 4;
        return;
    case 4: {  // after the use: wait for the jump (or the door to break), then plan again
        if (!ReadWorld(movie, p, tmp)) return;
        bool jumped = std::hypot(p.x - g_fr.sx, p.y - g_fr.sy) > 4.0;
        DWORD waited = now - g_fr.at;
        if (g_fr.cur.jump && !jumped) {
            if (waited > 10000) {
                FadeStop(L"no jump");
                Speak(L"Переход не сработал: " + PassageWord(g_fr.cur, g_fr.curName), true);
            }
            return;
        }
        if (!g_fr.cur.jump && g_fr.cur.wall < 0 && waited < 2500) return;
        if (++g_fr.hops > 15) {
            FadeStop(L"too many passages");
            Speak(L"Слишком длинный путь, остановился", true);
            return;
        }
        FadeGo(movie, p, now, L"");
        return;
    }
    case 5:  // the last leg
        if (!g_walking) {
            g_fr.stage = 0;
            g_fadeLeg = false;
            // An essence used on arrival: checked 3 s later. One that needs a form: put
            // the form on here, wait until it took, then use it (stages 7 and 8).
            if (!g_fr.rewardKey.empty()) {
                g_fr.stage = g_fr.goalNeed ? 7 : 6;
                g_fr.at = now;
                g_fr.usedAt = now;
            }
        }
        return;
    case 7: {  // at the essence: its form
        int have = 0, active = 0;
        FadeForms(movie, have, active);
        if ((active & g_fr.goalNeed) != g_fr.goalNeed) FadeWear(movie, g_fr.goalNeed);
        g_fr.at = now;
        g_fr.stage = 8;
        return;
    }
    case 8: {  // the form took (the panel says so, and a moment more): use the essence
        int have = 0, active = 0;
        FadeForms(movie, have, active);
        bool on = (active & g_fr.goalNeed) == g_fr.goalNeed;
        if ((!on || (int)(now - g_fadeWornAt) < 1500) && (int)(now - g_fr.at) < 6000) return;
        unsigned gid = (unsigned)_wtoi(g_fr.goal.id.c_str());
        int action = gid ? InteractWith(gid, false) : 0;
        LogLine(L"fade essence use " + g_fr.goal.id + L" form " + std::to_wstring(active) + L" -> action " +
                std::to_wstring(action));
        g_fr.usedAt = now;
        g_fr.at = now;
        g_fr.stage = 6;
        return;
    }
    case 6:
        if ((int)(now - g_fr.at) < 3000) return;
        g_fr.stage = 0;
        // The game's own word is the proof: "Постоянная прибавка к силе воли +1" floats up
        // when an essence is taken (2026-11-26 02:07:23); the object itself stays.
        if (FloatySince(g_fr.usedAt - 3000, L"Постоянная прибавка"))
            for (const auto& r : g_fd.rewards)
                if (r.key == g_fr.rewardKey) MarkTaken(r, L"bonus shown");
        ObserveRewards();
        if (!g_fadeTaken.count(g_fr.rewardKey)) {
            LogLine(L"fade reward still there after use: " + g_fr.rewardKey);
            Speak(L"Эссенция не взялась: " + g_fr.goal.name + L". Попробуйте ещё раз: Задания, Enter", false);
        } else {
            Speak(L"Взято: " + g_fr.goal.name + L". Эссенций осталось в Тени: " + std::to_wstring(RewardsLeft(L"")), false);
        }
        return;
    }
}

// What the guide wants now, as one line (Delete), and the target to walk to.
// The essence of this island to take next: reachable with the forms learned, fewest
// passages, then nearest. False when none.
bool NearestReward(const Player& p, const std::vector<NavPassage>& ps, int have, Entry& out, int& need,
                   std::wstring& key) {
    std::vector<RawObject> objs;
    EnumObjects(objs, kMaxObjectId);
    size_t best = SIZE_MAX;
    double bd = 1e18;
    for (const auto& r : g_fd.rewards) {
        if (r.area != g_fadeArea || g_fadeTaken.count(r.key) || (r.need & ~have)) continue;
        const RawObject* o = RewardObject(r, objs);
        if (!o || !o->inPlay || (!o->usable && !r.need)) continue;  // a form's essence: usable once worn
        std::vector<NavStep> chain;
        if (!NavPlan(p.x, p.y, o->x, o->y, o->id, ps, have, chain)) continue;
        double d = std::hypot(o->x - p.x, o->y - p.y);
        if (chain.size() < best || (chain.size() == best && d < bd)) {
            best = chain.size();
            bd = d;
            out = Entry();
            out.kind = L"object";
            out.id = std::to_wstring(o->id);
            out.name = o->name.empty() ? RewardName(r.tag) : o->name;
            out.tag = o->tag;
            out.x = o->x;
            out.y = o->y;
            need = r.need;
            key = r.key;
        }
    }
    return best != SIZE_MAX;
}

std::wstring FadeLine(void* movie, const Player& p, Entry* target, bool* useTarget) {
    int have = 0, active = 0;
    FadeForms(movie, have, active);
    ObserveRewards();
    size_t gi = CurrentGoal(have);
    if (gi == SIZE_MAX) return L"Тень: все цели гида выполнены, все эссенции собраны.";
    const FadeGoal& g = g_fd.goals[gi];
    std::wstring garea = GoalArea(g);
    std::vector<std::wstring> names;
    std::vector<NavPassage> ps = FadePassages(g_fadeArea, &names);
    std::wstring s = L"Тень, остров «" + IslandName(g_fadeArea) + L"». ";
    Entry t;
    bool use = false;
    g_fr.goalNeed = 0;
    g_fr.rewardKey.clear();
    // Essences of this island come first when the goal is elsewhere (before leaving)
    // or when collecting them is the goal.
    Entry rw;
    int rneed = 0;
    std::wstring rkey;
    if ((garea != g_fadeArea || g.kind == L"rewards") && NearestReward(p, ps, have, rw, rneed, rkey)) {
        int left = RewardsLeft(g_fadeArea);
        s += (g.kind == L"rewards" ? std::wstring(L"") : L"Перед уходом с острова соберите награды, здесь осталось " +
                                                              std::to_wstring(left) + L". ") +
             L"Цель: " + rw.name + (rneed ? L", возьму в облике духа" : L"") + L". Даёт навсегда плюс один к характеристике";
        t = rw;
        use = true;
        g_fr.goalNeed = rneed;
        g_fr.rewardKey = rkey;
    } else if (g.kind == L"rewards" && garea == g_fadeArea) {
        // Essences left here but none reachable now.
        if (target) *target = Entry();
        return s + L"На этом острове осталось эссенций: " + std::to_wstring(RewardsLeft(g_fadeArea)) +
               L", но дойти до них пока не получается: исследуйте остров.";
    } else if (garea == g_fadeArea) {
        if (!FindTagged(g.tag, t)) {
            if (target) *target = Entry();
            return s + L"Цель: " + g.text + L" Цели пока не видно: исследуйте остров.";
        }
        s += L"Цель: " + g.text + L" " + t.name;
    } else {
        // Essences left here that cannot be reached yet: say so, and with which forms
        // they can (player 2026-11-25: three essences in Добыча, the guide left silently).
        int left = RewardsLeft(g_fadeArea);
        if (left) {
            // Each one by name, with why (player 2026-11-26, Templar's Nightmare: the dexterity
            // essence was in Добыча and the hero stood in the pride demon's arena, a dead end
            // left only by the pedestal; "сейчас до них не дойти" did not say why).
            int need = 0, every = (1 << (int)g_fd.formWord.size()) - 1;
            bool noWayBack = false;
            std::wstring names;
            std::vector<RawObject> objs;
            EnumObjects(objs, kMaxObjectId);
            for (const auto& r : g_fd.rewards) {
                if (r.area != g_fadeArea || g_fadeTaken.count(r.key)) continue;
                const RawObject* o = RewardObject(r, objs);
                names += (names.empty() ? L"" : L", ") + (o && !o->name.empty() ? o->name : std::wstring(L"эссенция"));
                need |= r.need;
                std::vector<NavStep> all;
                if (NavPlan(p.x, p.y, r.x, r.y, 0, ps, every, all))
                    for (const NavStep& st : all) need |= ps[st.passage].need;
                else
                    noWayBack = true;
            }
            need &= ~have;
            s += std::wstring(left == 1 ? L"На этом острове осталась " : L"На этом острове остались: ") + names +
                 L". Сейчас до " + (left == 1 ? L"неё" : L"них") + L" не дойти";
            if (noWayBack) s += L": отсюда обратной дороги нет, только через теневой пьедестал";
            if (need) s += std::wstring(noWayBack ? L"; и нужен " : L": нужен ") + FormWords(need);
            s += L". Гид приведёт сюда перед демоном праздности. ";
        }
        s += L"Дальше остров «" + IslandName(garea) + L"». " + g.text;
        if (g.kind == L"rewards") s += L" Там эссенций: " + std::to_wstring(RewardsLeft(garea)) + L".";
        if (!FindPedestal(p, ps, have, t)) {
            if (target) *target = Entry();
            return s + L" Теневой пьедестал отсюда пока не найти: исследуйте остров.";
        }
        s += L" Сначала к теневому пьедесталу, на карте Тени выберите «" + IslandName(garea) + L"». Пьедестал";
        use = true;
    }
    std::wstring dir = Direction(p, t);
    s += L", " + DistText(Dist(p, t)) + (dir.empty() ? L"" : L", " + dir) + L".";
    std::vector<NavStep> chain;
    if (NavPlan(p.x, p.y, t.x, t.y, (unsigned)_wtoi(t.id.c_str()), ps, have, chain)) {
        if (chain.empty()) s += L" Можно дойти.";
        else {
            s += L" Путь:";
            for (size_t i = 0; i < chain.size() && i < 4; ++i)
                s += (i ? L", затем " : L" ") + PassageWord(ps[chain[i].passage], names[chain[i].passage]);
            s += L".";
        }
    } else {
        std::vector<NavStep> all;
        int every = (1 << (int)g_fd.formWord.size()) - 1;
        if (NavPlan(p.x, p.y, t.x, t.y, (unsigned)_wtoi(t.id.c_str()), ps, every, all)) {
            int need = 0;
            for (const NavStep& st : all) need |= ps[st.passage].need;
            need &= ~have;
            g_fadeSkip.insert(gi);
            LogLine(L"fade goal " + std::to_wstring(gi) + L" needs forms " + std::to_wstring(need) + L", skipped for now");
            s += L" Сейчас не дойти: нужен " + FormWords(need) + L".";
            size_t next = CurrentGoal(have);
            if (next != SIZE_MAX && next != gi)
                s += L" Пока займитесь другим: остров «" + IslandName(g_fd.goals[next].area) + L"», гид в Заданиях уже ведёт туда.";
        } else {
            std::vector<NavStep> part;
            NavPoint closest;
            if (!use && NavPlan(p.x, p.y, t.x, t.y, (unsigned)_wtoi(t.id.c_str()), ps, have, part, &closest) &&
                !std::isnan(closest.x))
                s += L" Цель за преградой, которую открывает сюжет. Ближе всего можно подойти на " +
                     DistText(std::hypot(t.x - closest.x, t.y - closest.y)) + L", там должна начаться сцена. Идти: Задания, Enter.";
            else
                s += L" Путь пока не найден: исследуйте остров.";
        }
    }
    if (target) *target = t;
    if (useTarget) *useTarget = use;
    return s;
}

// A melee attack the game would walk into fire for (test 2026-11-25 14:06: Enter on a
// burning templar in the Burning Tower, the hero fell from 75% to nothing in 1.6 s,
// twice: the game's own chase ignores the fire walls). Empty when safe or outside the
// Fade; else why not.
std::wstring FadeAttackRisk(void* movie, const Player& p, const Entry& e) {
    if (!g_fd.ok || g_fadeArea.empty()) return L"";
    int have = 0, active = 0;
    FadeForms(movie, have, active);
    if (active & FormBit(L"fire")) return L"";
    auto wit = g_fd.walls.find(g_fadeArea);
    if (wit != g_fd.walls.end())
        for (const auto& poly : wit->second)
            for (size_t i = 0; i < poly.size(); ++i) {
                const NavPoint& a = poly[i];
                const NavPoint& b = poly[(i + 1) % poly.size()];
                double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
                double t = l2 > 0 ? ((e.x - a.x) * dx + (e.y - a.y) * dy) / l2 : 0;
                t = std::max(0.0, std::min(1.0, t));
                if (std::hypot(a.x + t * dx - e.x, a.y + t * dy - e.y) < 2.5) return L"стоит в огне";
            }
    if (NavReachable(p.x, p.y, e.x, e.y, (unsigned)_wtoi(e.id.c_str())) == 0) return L"за огнём или преградой";
    return L"";
}

// Delete in the Fade: the guide's line (again within 15 s: the journal as before).
bool FadeHint(void* movie, DWORD now) {
    LoadFade();
    if (!g_fd.ok || g_fadeArea.empty()) return false;
    if (g_fadeHintAt && (int)(now - g_fadeHintAt) < 15000) {
        g_fadeHintAt = 0;
        return false;
    }
    Player p;
    if (!Refresh(movie, now, p, true)) return false;
    g_fadeHintAt = now;
    std::wstring s = FadeLine(movie, p, nullptr, nullptr);
    LogLine(L"fade hint: " + s);
    Speak(s + L" Идти: Задания, Enter.", true);
    return true;
}

// Ctrl+End in the Fade: walk to the guide's goal through every passage.
bool FadeNext(void* movie, DWORD now) {
    LoadFade();
    if (!g_fd.ok || g_fadeArea.empty()) return false;
    Player p;
    if (!Refresh(movie, now, p, true)) return false;
    Entry t;
    bool use = false;
    std::wstring line, note;
    int have = 0, active = 0;
    FadeForms(movie, have, active);
    // A goal that needs a form not learned yet is put aside and the next one taken.
    for (int i = 0; i < 4; ++i) {
        size_t before = CurrentGoal(have);
        line = FadeLine(movie, p, &t, &use);
        LogLine(L"fade next: " + line);
        if (CurrentGoal(have) == before) break;
        note = L"Прежняя цель пока недоступна. ";
    }
    if (t.kind.empty()) return false;  // nothing to head for: the usual Ctrl+End explores
    int goalNeed = g_fr.goalNeed;
    std::wstring rewardKey = g_fr.rewardKey;
    g_fr = FadeRun();
    g_fr.goal = t;
    g_fr.useGoal = use;
    g_fr.goalNeed = goalNeed;
    g_fr.rewardKey = rewardKey;
    FadeGo(movie, p, now, note + (use ? L"Гид: к теневому пьедесталу. " : L"Гид. "));
    return true;
}

// Задания in the Fade (player 2026-11-26): the guide's goal first (End walks its way,
// as Ctrl+End), then each essence of this island the guide cannot take now, with why.
// Reachable ones are left to the guide, which takes them on the way.
void FadeTasks(void* movie, const Player& p, std::vector<Entry>& out) {
    LoadFade();
    if (!g_fd.ok || g_fadeArea.empty()) return;
    // FadeLine sets what the running walk uses: keep it.
    int keepNeed = g_fr.goalNeed;
    std::wstring keepKey = g_fr.rewardKey;
    Entry goal;
    std::wstring line = FadeLine(movie, p, nullptr, nullptr);
    g_fr.goalNeed = keepNeed;
    g_fr.rewardKey = keepKey;
    goal.kind = L"task";
    goal.quest = L"fade";
    goal.lead = L"Гид Тени";
    goal.note = line + L" Enter: идти.";
    goal.noPos = true;
    goal.x = p.x;
    goal.y = p.y;
    out.push_back(goal);
    int have = 0, active = 0;
    FadeForms(movie, have, active);
    int every = (1 << (int)g_fd.formWord.size()) - 1;
    std::vector<NavPassage> ps = FadePassages(g_fadeArea);
    std::vector<RawObject> objs;
    EnumObjects(objs, kMaxObjectId);
    for (const auto& r : g_fd.rewards) {
        if (r.area != g_fadeArea || g_fadeTaken.count(r.key)) continue;
        std::vector<NavStep> chain;
        if (NavPlan(p.x, p.y, r.x, r.y, 0, ps, have, chain)) continue;  // the guide takes it
        Entry e;
        const RawObject* o = RewardObject(r, objs);
        e.kind = L"task";
        e.quest = L"reward:" + r.key;
        e.lead = L"Не взять сейчас";
        e.name = o && !o->name.empty() ? o->name : std::wstring(L"эссенция");
        e.id = o ? std::to_wstring(o->id) : L"";
        e.x = r.x;
        e.y = r.y;
        std::vector<NavStep> all;
        int need = r.need;
        if (NavPlan(p.x, p.y, r.x, r.y, 0, ps, every, all)) {
            for (const NavStep& st : all) need |= ps[st.passage].need;
            need &= ~have;
            e.note = need ? L"сейчас не взять, нужен " + FormWords(need) : L"сейчас не дойти";
        } else {
            e.note = L"отсюда не дойти, обратной дороги нет, только через теневой пьедестал";
        }
        e.note += L". Гид приведёт сюда перед демоном праздности";
        out.push_back(e);
    }
}

}  // namespace scan

using namespace scan;


std::wstring FadePinName(const std::wstring& areaTag, const std::wstring& label, const std::wstring& pinTag) {
    LoadFade();
    std::wstring tag = Lower(areaTag);
    if (tag == L"fade_follower") {
        auto it = g_fadePins.find(pinTag);
        return it != g_fadePins.end() ? IslandName(it->second) : std::wstring(L"Кошмарный сон спутника");
    }
    for (auto& i : g_fd.islands)
        if (Lower(i.first) == tag && (label.empty() || label == L"Кошмарный сон" || label == L"без подписи"))
            return i.second;
    return label;
}

// The Fade map opened (menu.cpp): which island the guide wants, from the pins the map
// offers (matched by area tag: the map names Mage Asunder "Разрозненные маги").
// Empty when the guide has nothing to say.
std::wstring FadeMapAdvice(const std::vector<FadePin>& pins, std::wstring* pinTag) {
    LoadFade();
    if (!g_fd.ok) return L"";
    g_fadeAvail.clear();
    // A companion pin offers its learned nightmare; an unlearned one any companion's.
    bool unknownCompanion = false;
    for (const FadePin& pn : pins) {
        if (pn.tag.empty() || pn.value.find(L"можно перейти") == std::wstring::npos) continue;
        if (Lower(pn.tag) != L"fade_follower") { g_fadeAvail.insert(Lower(pn.tag)); continue; }
        auto it = g_fadePins.find(pn.pinTag);
        if (it != g_fadePins.end()) g_fadeAvail.insert(Lower(it->second));
        else if (pn.value.find(L"пройдено") == std::wstring::npos) unknownCompanion = true;
    }
    if (unknownCompanion)
        for (auto& i : g_fd.islands)
            if (Lower(i.first).compare(0, 5, L"cir36") == 0) g_fadeAvail.insert(Lower(i.first));
    size_t gi = CurrentGoal(g_fadeHave);
    if (gi == SIZE_MAX) return L"";
    const FadeGoal& g = g_fd.goals[gi];
    std::wstring ga = GoalArea(g);
    if (ga == g_fadeArea)
        return L"Гид: цель на этом острове, закройте карту";
    std::wstring name = IslandName(ga);
    bool found = false;
    for (const FadePin& pn : pins) {
        bool learned = Lower(pn.tag) == L"fade_follower" && g_fadePins.count(pn.pinTag) &&
                       Lower(g_fadePins[pn.pinTag]) == Lower(ga);
        if (Lower(pn.tag) == Lower(ga) || learned) {
            if (pinTag) *pinTag = pn.pinTag;
            name = pn.label;  // the name the player hears on the map
            found = true;
        }
    }
    // A companion's nightmare not learned yet: any companion pin not done yet.
    if (!found && Lower(ga).compare(0, 5, L"cir36") == 0)
        for (const FadePin& pn : pins)
            if (Lower(pn.tag) == L"fade_follower" && !g_fadePins.count(pn.pinTag) &&
                pn.value.find(L"пройдено") == std::wstring::npos && pn.value.find(L"можно перейти") != std::wstring::npos) {
                if (pinTag) *pinTag = pn.pinTag;
                return L"Гид: выберите «Кошмарный сон спутника», курсор на нём. Чей он, карта не говорит; мод запомнит, когда вы войдёте";
            }
    return L"Гид: выберите «" + name + L"»" +
           (g.kind == L"rewards" ? L", там эссенций: " + std::to_wstring(RewardsLeft(ga)) : std::wstring());
}
