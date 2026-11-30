// Live quest steps (player 2026-11-27: "научить наш гид постоянно следить за текущим
// заданием и определять шаг"; in Redcliffe the guide pointed at Teagan in the chantry
// while Tomas, 30 m away, was the step). The game's own plot flags are read from memory
// (plots.h, every 2 s with the journal) and every conversation of the game is in
// steps.txt (games\dao\tools\stepindex.py). For a person or object here the mod plays its
// conversation as the game would with the flags as they are now: the first start line
// whose condition holds, every player reply whose condition holds, after a reply the
// first NPC line that holds (flags 256+ and plots not in memory count as holding). What
// that conversation would set and is not set yet is what it moves on now.
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"
#include "plots.h"

namespace scan {

namespace {

struct StepNode {
    int condPlot = -1, condFlag = 0;
    bool want = true;
    int actPlot = -1, actFlag = 0;
    bool reply = false;
    std::vector<int> kids;
};
struct StepDlg {
    std::vector<int> starts;
    std::vector<std::wstring> areas;  // where its owners stand (.are instances)
    std::wstring owner;               // the owner's name
    std::unordered_map<int, StepNode> nodes;
};
struct StepPlot {
    std::wstring guid, name, title;
    std::unordered_set<int> journal;
};

struct Steps {
    bool loaded = false, ok = false;
    std::vector<StepPlot> plots;
    std::unordered_map<std::wstring, StepDlg> dlgs;
    std::unordered_map<std::wstring, std::vector<std::wstring>> tagDlgs;  // tag -> dialogues
    std::unordered_map<std::wstring, std::wstring> areaNames;           // area resref -> its name
} g_steps;
unsigned g_liveGen = 0;  // grows with every change of the live flags

std::unordered_map<std::wstring, PlotBits> g_live, g_livePrev;
bool g_liveOk = false, g_liveSeen = false;
DWORD g_liveAt = 0;
std::wstring g_liveChanges;  // "plot:flag ..." set since the last read (log, announcement)

std::vector<int> Ints(const std::wstring& s) {
    std::vector<int> v;
    if (s == L"-") return v;
    for (const std::wstring& x : SplitW(s, L','))
        if (!x.empty()) v.push_back(_wtoi(x.c_str()));
    return v;
}

bool PlotFlagTriple(const std::wstring& s, int& p, int& f, int* w) {
    if (s == L"-") return false;
    auto v = SplitW(s, L':');
    if (v.size() < 2) return false;
    p = _wtoi(v[0].c_str());
    f = _wtoi(v[1].c_str());
    if (w) *w = v.size() > 2 ? _wtoi(v[2].c_str()) : 1;
    return true;
}

// 1 set, 0 clear, -1 unknown (flag 256+, plot not in memory, no live read).
int Flag(int plot, int flag) {
    if (!g_liveOk || plot < 0 || plot >= (int)g_steps.plots.size() || flag < 0 || flag >= 128) return -1;
    auto it = g_live.find(g_steps.plots[plot].guid);
    if (it == g_live.end()) return -1;
    return it->second.Has(flag) ? 1 : 0;
}

// strict: a condition the mod cannot read (flag 256+, plot not in memory) fails instead
// of holding (for people not here: the story often gates them by such checks).
bool Holds(const StepNode& n, bool strict = false) {
    if (n.condPlot < 0) return true;
    int v = Flag(n.condPlot, n.condFlag);
    return v < 0 ? !strict : (v == 1) == n.want;
}

// What this conversation would set now: (plot, flag) pairs not set yet.
std::vector<std::pair<int, int>> DlgMoves(const StepDlg& d, bool strict = false) {
    std::vector<std::pair<int, int>> out;
    int start = -1;
    for (int s : d.starts) {
        auto it = d.nodes.find(s);
        if (it != d.nodes.end() && Holds(it->second, strict)) { start = s; break; }
    }
    if (start < 0) return out;
    std::unordered_set<int> seen;
    std::vector<int> todo{start};
    while (!todo.empty() && seen.size() < 4000) {
        int i = todo.back();
        todo.pop_back();
        if (!seen.insert(i).second) continue;
        auto it = d.nodes.find(i);
        if (it == d.nodes.end()) continue;
        const StepNode& n = it->second;
        if (n.actPlot >= 0 && Flag(n.actPlot, n.actFlag) == 0) {
            std::pair<int, int> m{n.actPlot, n.actFlag};
            if (std::find(out.begin(), out.end(), m) == out.end()) out.push_back(m);
        }
        for (int k : n.kids) {
            auto kt = d.nodes.find(k);
            if (kt == d.nodes.end() || !Holds(kt->second, strict)) continue;
            todo.push_back(k);
            if (n.reply) break;  // after a reply the game plays the first NPC line that holds
        }
    }
    return out;
}

bool Noise(const std::wstring& plot) {
    return plot.find(L"talked_to") != std::wstring::npos || plot.find(L"ambient") != std::wstring::npos ||
           plot.find(L"post_plot") != std::wstring::npos || plot.find(L"autoss") != std::wstring::npos;
}

}  // namespace

void LoadSteps() {
    if (g_steps.loaded) return;
    g_steps.loaded = true;
    std::wstring txt;
    if (!ReadText(ModDir() + L"\\steps.txt", txt)) {
        LogLine(L"steps: no steps.txt, live quest steps off");
        return;
    }
    StepDlg* cur = nullptr;
    size_t nodes = 0;
    for (std::wstring line : SplitW(txt, L'\n')) {
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (line.empty() || line[0] == L'#') continue;
        auto f = SplitW(line, L'\t');
        if (f[0] == L"G" && f.size() >= 4) {
            int i = _wtoi(f[1].c_str());
            if (i < 0 || i > 100000) continue;
            if ((int)g_steps.plots.size() <= i) g_steps.plots.resize(i + 1);
            StepPlot& p = g_steps.plots[i];
            p.guid = f[2];
            for (auto& c : p.guid) c = (wchar_t)towupper(c);
            p.name = Lower(f[3]);
            if (f.size() > 4)
                for (int j : Ints(f[4])) p.journal.insert(j);
            if (f.size() > 5) p.title = f[5];
        } else if (f[0] == L"A" && f.size() >= 3) {
            g_steps.areaNames[Lower(f[1])] = f[2];
        } else if (f[0] == L"D" && f.size() >= 4) {
            cur = &g_steps.dlgs[f[1]];
            cur->starts = Ints(f[3]);
            if (f.size() > 4 && f[4] != L"-")
                for (const std::wstring& a : SplitW(f[4], L',')) cur->areas.push_back(Lower(a));
            if (f.size() > 5) cur->owner = f[5];
            for (const std::wstring& t : SplitW(f[2], L','))
                if (!t.empty()) g_steps.tagDlgs[Lower(t)].push_back(f[1]);
        } else if (f[0] == L"N" && f.size() >= 6 && cur) {
            StepNode n;
            n.reply = f[2] == L"R";
            int w = 1;
            if (PlotFlagTriple(f[3], n.condPlot, n.condFlag, &w)) n.want = w != 0;
            else n.condPlot = -1;
            if (!PlotFlagTriple(f[4], n.actPlot, n.actFlag, nullptr)) n.actPlot = -1;
            n.kids = Ints(f[5]);
            cur->nodes[_wtoi(f[1].c_str())] = std::move(n);
            ++nodes;
        }
    }
    g_steps.ok = !g_steps.dlgs.empty();
    LogLine(L"steps: " + std::to_wstring(g_steps.plots.size()) + L" plots, " + std::to_wstring(g_steps.dlgs.size()) +
            L" conversations, " + std::to_wstring(nodes) + L" lines");
}

// Every 2 s with the journal (PollQuests). Changes of flags are kept for the log and
// for StepNews; the first read after a load only takes a baseline.
void StepsRefresh(DWORD now, bool force) {
    LoadSteps();
    if (!g_steps.ok) return;
    if (!force && g_liveSeen && (int)(now - g_liveAt) < 2000) return;
    g_liveAt = now;
    std::unordered_map<std::wstring, PlotBits> fresh;
    bool ok = ReadPlotFlags(fresh);
    if (ok != g_liveOk) LogLine(ok ? L"steps: live plot flags read (" + std::to_wstring(fresh.size()) + L" plots)"
                                   : L"steps: live plot flags not readable");
    if (!ok) {
        g_liveOk = false;
        return;
    }
    if (g_liveSeen && g_liveOk) {
        std::unordered_map<std::wstring, int> byGuid;
        for (size_t i = 0; i < g_steps.plots.size(); ++i) byGuid[g_steps.plots[i].guid] = (int)i;
        std::wstring ch;
        for (auto& kv : fresh) {
            auto old = g_live.find(kv.first);
            PlotBits was = old == g_live.end() ? PlotBits{} : old->second;
            if (was == kv.second) continue;
            auto bi = byGuid.find(kv.first);
            std::wstring name = bi == byGuid.end() ? kv.first : g_steps.plots[bi->second].name;
            for (int f = 0; f < 128; ++f)
                if (kv.second.Has(f) != was.Has(f))
                    ch += L" " + name + L":" + std::to_wstring(f) + (kv.second.Has(f) ? L"+" : L"-");
        }
        if (!ch.empty()) {
            ++g_liveGen;
            LogLine(L"steps: flags" + ch);
            g_liveChanges += ch;
        }
    }
    if (!g_liveSeen) ++g_liveGen;
    g_live.swap(fresh);
    g_liveOk = true;
    g_liveSeen = true;
}

bool StepsLive() { return g_steps.ok && g_liveOk; }

std::wstring PlotNameByGuid(const std::wstring& guid) {
    LoadSteps();
    for (const StepPlot& p : g_steps.plots)
        if (p.guid == guid) return p.name;
    return guid;
}

namespace {
// Dragon Age II's plot index (games\da2\data\plots.txt, games\da2\tools\plotindex.py): plot
// GUID -> name and title, conversation owner tag -> areas. Origins uses steps.txt instead.
struct PlotIndex {
    bool loaded = false, ok = false;
    std::unordered_map<std::wstring, std::pair<std::wstring, std::wstring>> plots;  // guid -> name, title
    std::unordered_map<std::wstring, std::vector<std::wstring>> tagAreas;
} g_pidx;

void LoadPlotIndex() {
    if (g_pidx.loaded) return;
    g_pidx.loaded = true;
    std::wstring txt;
    if (!ReadText(ModDir() + L"\\plots.txt", txt)) return;
    for (std::wstring line : SplitW(txt, L'\n')) {
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (line.empty() || line[0] == L'#') continue;
        auto f = SplitW(line, L'\t');
        if (f[0] == L"G" && f.size() >= 4) {
            g_pidx.plots[f[1]] = {Lower(f[2]), f[3]};
        } else if (f[0] == L"D" && f.size() >= 4) {
            for (const std::wstring& t : SplitW(f[2], L','))
                for (const std::wstring& a : SplitW(f[3], L',')) {
                    if (t.empty() || a.empty()) continue;
                    auto& v = g_pidx.tagAreas[Lower(t)];
                    if (std::find(v.begin(), v.end(), Lower(a)) == v.end()) v.push_back(Lower(a));
                }
        }
    }
    g_pidx.ok = !g_pidx.plots.empty();
    LogLine(L"plots.txt: " + std::to_wstring(g_pidx.plots.size()) + L" plots, " +
            std::to_wstring(g_pidx.tagAreas.size()) + L" owner tags");
}
}  // namespace

// The game's own quest targets with the areas their tags stand in (the conversation owners'
// .are instances in steps.txt or plots.txt; a tag with no conversation has none). Read at
// most every 1 s.
std::vector<GameDest> GameDestinations() {
    static std::vector<GameDest> s_cache;
    static DWORD s_at = 0;
    static bool s_ok = false;
    DWORD now = GetTickCount();
    if (s_ok && now - s_at < 1000) return s_cache;
    LoadSteps();
    LoadPlotIndex();
    s_at = now;
    s_cache.clear();
    // Only with an index (Origins steps.txt, Dragon Age II plots.txt; both readers proven in
    // their games 2026-11-29 / 30): without one the titles and places are unknown.
    if (!g_steps.ok && !g_pidx.ok) return s_cache;
    std::vector<PlotDest> d;
    s_ok = ReadPlotDestinations(d);
    for (const PlotDest& x : d) {
        GameDest g;
        g.tag = Lower(x.tag);
        for (const std::wstring& guid : x.plots) {
            for (const StepPlot& p : g_steps.plots)
                if (p.guid == guid) {
                    if (g.plot.empty()) { g.plot = p.name; g.title = p.title; }
                }
            auto pi = g_pidx.plots.find(guid);
            if (g.plot.empty() && pi != g_pidx.plots.end()) { g.plot = pi->second.first; g.title = pi->second.second; }
        }
        auto ta = g_pidx.tagAreas.find(g.tag);
        if (ta != g_pidx.tagAreas.end()) g.areas = ta->second;
        auto td = g_steps.tagDlgs.find(g.tag);
        if (td != g_steps.tagDlgs.end())
            for (const std::wstring& dn : td->second) {
                auto dl = g_steps.dlgs.find(dn);
                if (dl == g_steps.dlgs.end()) continue;
                if (g.name.empty()) g.name = dl->second.owner;
                for (const std::wstring& a : dl->second.areas)
                    if (std::find(g.areas.begin(), g.areas.end(), a) == g.areas.end()) g.areas.push_back(a);
            }
        s_cache.push_back(g);
    }
    return s_cache;
}

// Dev server "plots": the live plot flag read alone, with no step index (to prove a game's
// reader, Dragon Age II first): how many plots, and the first ones with their set flags.
std::wstring PlotsText() {
    std::unordered_map<std::wstring, PlotBits> live;
    if (!ReadPlotFlags(live)) return L"no plot flag reader in this game, or the read failed";
    std::wstring s = std::to_wstring(live.size()) + L" plots\n";
    int n = 0;
    for (const auto& kv : live) {
        std::wstring flags;
        for (int f = 0; f < 128; ++f)
            if (kv.second.Has(f)) flags += L" " + std::to_wstring(f);
        if (flags.empty()) continue;
        s += kv.first + L" " + PlotNameByGuid(kv.first) + L":" + flags + L"\n";
        if (++n >= 40) break;
    }
    return s;
}

// Dev server: the game's own quest targets of every area (plots.h ReadPlotDestinations).
std::wstring DestText() {
    std::vector<PlotDest> d;
    if (!ReadPlotDestinations(d)) return L"no destination reader in this game, or the read failed";
    std::wstring s = std::to_wstring(d.size()) + L" destinations\n";
    for (const PlotDest& x : d) {
        s += x.tag + L":";
        for (const std::wstring& g : x.plots) s += L" " + PlotNameByGuid(g);
        s += L"\n";
    }
    for (const GameDest& g : GameDestinations()) {
        s += L"  " + g.tag + L" «" + g.title + L"» in";
        for (const std::wstring& a : g.areas) s += L" " + a;
        s += L"\n";
    }
    return s;
}

// Flags of plots in `family` or of the quest's own module (prefix) that changed since
// the last call: the quest moved on. Taken once.
bool StepNews(const std::vector<std::wstring>& family, const std::wstring& prefix) {
    if (g_liveChanges.empty()) return false;
    std::wstring ch;
    ch.swap(g_liveChanges);
    for (const std::wstring& item : SplitW(ch, L' ')) {
        if (item.empty() || item.back() != L'+') continue;
        std::wstring plot = item.substr(0, item.find(L':'));
        if (std::find(family.begin(), family.end(), plot) != family.end()) return true;
        if (!prefix.empty() && plot.compare(0, prefix.size(), prefix) == 0 && !Noise(plot)) return true;
    }
    return false;
}

// Whether the name (each word of 3+ letters) appears in the text, Russian endings allowed
// (WordMatch, as the name mentions of the scanner).
bool NameInText(const std::wstring& name, const std::wstring& text) {
    if (name.empty() || text.empty()) return false;
    std::vector<std::wstring> nw;
    for (const std::wstring& w : Words(name))
        if (w.size() >= 3) nw.push_back(w);
    if (nw.empty()) return false;
    std::vector<std::wstring> pool = Words(text);
    for (const std::wstring& w : nw) {
        bool hit = false;
        for (const std::wstring& t : pool)
            if (WordMatch(w, t)) { hit = true; break; }
        if (!hit) return false;
    }
    return true;
}

// What the conversation of the object tagged `tag` (named `owner`) moves on now for a
// quest whose family is `family` (lower-case plot names) and module `prefix`:
//   0 a journal step of the quest; 1 another flag of the quest, or a step of an open
//   journal quest of the module whose journal text names the owner (2026-11-27 after
//   Teagan: "Поговорить с Мердоком"); 2 a journal step of an open journal quest of the
//   module; 3 another flag of one; 4 a journal step of a module plot not in the journal
//   (a side quest to take); 5 another flag of the module;
//   -1 nothing; -2 not known (no conversation in the index or no live flags).
// `what` gets the moves.
int StepClass(const std::wstring& tag, const std::vector<std::wstring>& family, const std::wstring& prefix,
              std::wstring* what, const std::wstring& owner) {
    if (!StepsLive()) return -2;
    auto it = g_steps.tagDlgs.find(Lower(tag));
    if (it == g_steps.tagDlgs.end()) return -2;
    auto openQuest = [](const std::wstring& plot) -> const Quest* {
        for (const Quest& q : g_quests)
            if (!q.completed && Lower(q.resref) == plot) return &q;
        return nullptr;
    };
    int best = -1;
    for (const std::wstring& dn : it->second) {
        auto d = g_steps.dlgs.find(dn);
        if (d == g_steps.dlgs.end()) continue;
        for (auto& m : DlgMoves(d->second)) {
            const StepPlot& p = g_steps.plots[m.first];
            bool journal = p.journal.count(m.second) != 0;
            int c = -1;
            if (std::find(family.begin(), family.end(), p.name) != family.end()) c = journal ? 0 : 1;
            else if (!prefix.empty() && p.name.compare(0, prefix.size(), prefix) == 0 && !Noise(p.name)) {
                if (const Quest* q = openQuest(p.name))
                    // Only the step's heading, its first sentence ("Поговорить с Мердоком."):
                    // the rest often names the giver (Teagan in "Деревня в осаде").
                    c = NameInText(owner, q->desc.substr(0, q->desc.find(L'.'))) ? 1 : journal ? 2 : 3;
                else
                    c = journal ? 4 : 5;
            }
            if (c < 0) continue;
            if (what) *what += L" " + p.name + L":" + std::to_wstring(m.second);
            if (best < 0 || c < best) best = c;
        }
    }
    return best;
}

// 1 set, 0 clear, -1 unknown, by plot name.
int StepFlag(const std::wstring& plotName, int flag) {
    std::wstring n = Lower(plotName);
    for (size_t i = 0; i < g_steps.plots.size(); ++i)
        if (g_steps.plots[i].name == n) return Flag((int)i, flag);
    return -1;
}

// Dev server: the flags set in plots whose name starts with `prefix`.
std::wstring StepsText(const std::wstring& prefix) {
    LoadSteps();
    StepsRefresh(GetTickCount(), true);
    if (!g_steps.ok) return L"no steps.txt";
    if (!g_liveOk) return L"live plot flags not readable";
    std::wstring out = std::to_wstring(g_live.size()) + L" plots in memory\n";
    std::wstring pre = Lower(prefix);
    for (const StepPlot& p : g_steps.plots) {
        if (p.name.empty() || (!pre.empty() && p.name.compare(0, pre.size(), pre) != 0)) continue;
        auto it = g_live.find(p.guid);
        if (it == g_live.end()) continue;
        std::wstring on;
        for (int f = 0; f < 128; ++f)
            if (it->second.Has(f)) on += L" " + std::to_wstring(f) + (p.journal.count(f) ? L"*" : L"");
        if (!on.empty() || !pre.empty()) out += p.name + L":" + (on.empty() ? L" -" : on) + L"\n";
    }
    return out;
}

// ---------------------------------------------------------------- Новые задания
// (player 2026-11-27: "анализировать не попавшие к нам в журнал задания и показывать в
// отдельной категории куда пойти чтобы взять сайд квесты"; chose here and other places.)
// A quest not taken yet: a plot the party has in memory with journal steps, none of
// them set, and not in the journal. Who gives it: a conversation that, played with the
// live flags, sets one of its journal steps.

namespace {
// Per live-flag generation: dialogue -> quests it gives now (plot indexes).
std::unordered_map<std::wstring, std::vector<int>> g_givers, g_giversStrict;
unsigned g_giversGen = ~0u;
size_t g_giversQuests = ~(size_t)0;

// The six origin stories (bhn human noble, bhm mage, bec city elf, bed Dalish, bdn dwarf
// noble, bdc dwarf commoner) keep their plots in every save, all clear for the five not
// played: only the one being played counts, and none once it is over.
bool OriginOther(const std::wstring& name) {
    static const wchar_t* kOrigins[] = {L"bhn", L"bhm", L"bec", L"bed", L"bdn", L"bdc"};
    for (const wchar_t* o : kOrigins)
        if (name.compare(0, 3, o) == 0) return g_guideArea.compare(0, 3, o) != 0;
    return false;
}

// The prologue (pre: Ostagar, the Korcari Wilds) and the finale (cli, epi) only while there.
bool ChapterOther(const std::wstring& name) {
    static const wchar_t* kOnlyThere[] = {L"pre", L"cli", L"epi"};
    for (const wchar_t* o : kOnlyThere)
        if (name.compare(0, 3, o) == 0) return g_guideArea.compare(0, 3, o) != 0;
    return false;
}

bool InJournal(const std::wstring& plot) {
    for (const Quest& q : g_quests)
        if (Lower(q.resref) == plot) return true;
    return false;
}

bool NotTaken(int plot) {
    const StepPlot& p = g_steps.plots[plot];
    if (p.title.empty() || p.journal.empty() || p.name.compare(0, 2, L"zz") == 0 || OriginOther(p.name) ||
        ChapterOther(p.name))
        return false;
    // A sub-quest of a quest not taken yet is a later step of that chain (the Gauntlet of
    // the Urn), not a quest to take now (quests.txt P lines).
    auto par = g_guide.parent.find(p.name);
    if (par != g_guide.parent.end() && par->second.find(L"plot_group") == std::wstring::npos && !InJournal(par->second))
        return false;
    auto it = g_live.find(p.guid);
    if (it == g_live.end()) return false;
    for (int f : p.journal)
        if (it->second.Has(f)) return false;
    return !InJournal(p.name);
}

void BuildGivers() {
    if (g_giversGen == g_liveGen && g_giversQuests == g_quests.size()) return;
    g_giversGen = g_liveGen;
    g_giversQuests = g_quests.size();
    g_givers.clear();
    g_giversStrict.clear();
    DWORD t0 = GetTickCount();
    for (auto& kv : g_steps.dlgs)
        for (int strict = 0; strict < 2; ++strict) {
            std::vector<int> gives;
            for (auto& m : DlgMoves(kv.second, strict != 0)) {
                if (!g_steps.plots[m.first].journal.count(m.second) || !NotTaken(m.first)) continue;
                if (std::find(gives.begin(), gives.end(), m.first) == gives.end()) gives.push_back(m.first);
            }
            if (!gives.empty()) (strict ? g_giversStrict : g_givers)[kv.first] = gives;
        }
    LogLine(L"steps: givers " + std::to_wstring(g_givers.size()) + L" conversations give a new quest, " +
            std::to_wstring(g_giversStrict.size()) + L" without unread checks (" + std::to_wstring(GetTickCount() - t0) +
            L" ms)");
}

std::wstring Titles(const std::vector<int>& plots) {
    std::wstring t;
    for (int i : plots) t += (t.empty() ? L"«" : L", «") + g_steps.plots[i].title + L"»";
    return t;
}
}  // namespace

std::vector<Entry> NewQuestList(void* movie, const Player& p, const std::vector<Entry>& all) {
    std::vector<Entry> out;
    if (movie) PollQuests(movie, GetTickCount(), false);
    LoadSteps();
    LoadGuide();
    if (!StepsLive()) return out;
    if (LocGuideOn()) return LocTaskList(p, all, true);  // Redcliffe: its own side quests only
    BuildGivers();
    // Here: the people and objects of this map, nearest first; one in a house of this map
    // through the door of that house.
    std::unordered_set<std::wstring> doneDlg, doneDoor;
    std::vector<Entry> here;
    for (const Entry& e : all) {
        bool kindOk = e.kind == L"person" || e.kind == L"extra" || e.kind == L"object" || e.kind == L"loot" ||
                      e.kind == L"giver" || e.kind == L"creature";
        if (!kindOk || e.id.empty() || e.extra.find(L"враг") != std::wstring::npos) continue;
        auto it = g_steps.tagDlgs.find(Lower(e.tag));
        if (it == g_steps.tagDlgs.end()) continue;
        std::vector<int> gives;
        for (const std::wstring& dn : it->second) {
            auto g = g_givers.find(dn);
            if (g == g_givers.end()) continue;
            doneDlg.insert(dn);
            for (int x : g->second)
                if (std::find(gives.begin(), gives.end(), x) == gives.end()) gives.push_back(x);
        }
        if (gives.empty()) continue;
        Entry t;
        if (OtherRoom(p, e)) {
            const Entry* door = RoomDoor(p, all, e.tag);
            if (!door) continue;
            if (!doneDoor.insert(door->id + L"|" + e.name).second) continue;
            t = *door;
            t.name += L", там " + e.name;
        } else {
            t = e;
        }
        t.quest = L"new:" + g_steps.plots[gives[0]].name + L":" + e.id;
        t.lead = L"Новое задание " + Titles(gives);
        here.push_back(t);
    }
    std::sort(here.begin(), here.end(), [&](const Entry& a, const Entry& b) { return Dist(p, a) < Dist(p, b); });
    out.insert(out.end(), here.begin(), here.end());
    // Other places of this location only: areas of the same module as the one the party is
    // in (arl* in Redcliffe: the village, its houses, the castle). Player 2026-11-27: "не
    // показывал задания к примеру денерим или орзамар пока мы не в данной локации".
    // Unknown area (no guide area yet): nothing from other places.
    std::wstring module = g_guideArea.size() >= 3 ? g_guideArea.substr(0, 3) : L"";
    if (module.empty()) return out;
    struct Far {
        int rank;
        std::wstring area, owner;
        std::vector<int> gives;
    };
    std::vector<Far> away;
    std::unordered_set<int> listed;
    std::vector<std::wstring> names;
    for (auto& kv : g_giversStrict) names.push_back(kv.first);
    std::sort(names.begin(), names.end());  // the same order every time
    for (const std::wstring& dn : names) {
        if (doneDlg.count(dn)) continue;
        const StepDlg& d = g_steps.dlgs[dn];
        if (d.areas.empty()) continue;
        if (std::find(d.areas.begin(), d.areas.end(), g_guideArea) != d.areas.end()) continue;  // here, not loaded now
        std::wstring area;
        int rank = 9;
        for (const std::wstring& a : d.areas) {
            if (a.compare(0, 3, module) != 0) continue;  // another location
            int r = g_visited.count(a) ? 0 : 1;          // places already seen first
            if (r < rank) { rank = r; area = a; }
        }
        if (area.empty()) continue;
        std::vector<int> gives;
        for (int x : g_giversStrict[dn])
            if (listed.insert(x).second) gives.push_back(x);  // a quest once, at its first giver
        if (gives.empty()) continue;
        away.push_back({rank, area, d.owner, gives});
    }
    std::stable_sort(away.begin(), away.end(), [](const Far& a, const Far& b) {
        if (a.rank != b.rank) return a.rank < b.rank;
        return a.area < b.area;
    });
    for (const Far& f : away) {
        Entry t;
        t.kind = L"task";
        t.noPos = true;
        t.x = p.x;
        t.y = p.y;
        auto an = g_steps.areaNames.find(f.area);
        std::wstring place = an != g_steps.areaNames.end() ? an->second : f.area;
        t.quest = L"new:" + g_steps.plots[f.gives[0]].name;
        t.lead = L"Новое задание " + Titles(f.gives);
        t.note = L"в местности «" + place + L"»" + (f.owner.empty() ? L"" : L", " + f.owner);
        out.push_back(t);
    }
    return out;
}

}  // namespace scan
