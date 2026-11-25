// Journal quests and the quest guide (quests.txt).
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"

namespace scan {


// ---------------------------------------------------------------- quests

bool ReadQuests(void* movie, std::vector<Quest>& out, std::wstring& active) {
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.Quests", {}, &txt) || txt.empty()) return false;
    for (const std::wstring& line : SplitW(txt, L'\n')) {
        auto f = SplitW(line, L'\t');
        if (f.size() >= 2 && f[0] == L"active") { active = f[1]; continue; }
        if (f.size() < 6 || f[0].empty()) continue;
        Quest q;
        q.resref = f[0]; q.parent = f[1]; q.name = f[2];
        q.completed = f[3] == L"1" || f[3] == L"true";
        q.updated = f[4] == L"1" || f[4] == L"true";
        q.desc = f[5];
        out.push_back(q);
    }
    return true;
}

std::wstring QuestTitle(const Quest& q) {
    for (const Quest& p : g_quests)
        if (!q.parent.empty() && p.resref == q.parent && !p.name.empty() && p.name != q.name)
            return p.name + L" — " + q.name;
    return q.name;
}

std::wstring QuestText(const Quest& q) {
    std::wstring t = L"Задание «" + QuestTitle(q) + L"»";
    if (!q.desc.empty()) t += L": " + q.desc;
    std::wstring out;
    for (wchar_t c : t)
        if (!(c == L' ' && !out.empty() && out.back() == L' ')) out += c;
    // "Заголовок.. Текст" (a heading that already ended with a dot) -> one dot;
    // an ellipsis "..." stays.
    for (size_t i = 0; i + 1 < out.size(); ++i)
        if (out[i] == L'.' && out[i + 1] == L'.' && (i + 2 >= out.size() || out[i + 2] != L'.') &&
            (i == 0 || out[i - 1] != L'.'))
            out.erase(i, 1);
    return out;
}

QuestContext ReadQuestContext(void* movie) {
    QuestContext c;
    Player pl;
    std::vector<Entry> all;
    ReadWorld(movie, pl, all);
    std::unordered_map<std::wstring, int> prefixes;
    for (const Entry& e : all) {
        if (e.kind == L"quest" && !e.tag.empty()) c.marked.push_back(e.tag);
        if (e.kind == L"note" || (e.kind == L"exit" && e.extra.find(L"ico_mm_exit") != std::wstring::npos)) {
            auto f = SplitW(e.extra, L'|');
            if (f.size() > 1 && f[1].size() > 3) prefixes[f[1].substr(0, 3)]++;
        }
    }
    int best = 0;
    for (auto& kv : prefixes)
        if (kv.second > best) { best = kv.second; c.prefix = kv.first; }
    for (auto& ch : c.prefix) ch = (wchar_t)towlower(ch);
    return c;
}

int Relevance(const Quest& q, const QuestContext& c) {
    int r = 0;
    std::wstring title = QuestTitle(q);
    for (const std::wstring& m : c.marked)
        if (m == q.name || title.find(m) != std::wstring::npos) r += 2;
    std::wstring rr = q.resref;
    for (auto& ch : rr) ch = (wchar_t)towlower(ch);
    if (!c.prefix.empty() && rr.compare(0, c.prefix.size(), c.prefix) == 0) r += 1;
    return r;
}

// Open quests: tied to this place first (marker here, same module), then the
// most recently changed (the journal's "updated" mark and the tracked quest count
// as changes seen before the first poll). Test 17:45: the tracked quest was the
// Shale DLC offer "Сулкеров перевал" while the player was in Castle Cousland.
std::vector<const Quest*> OpenQuests(const QuestContext& c) {
    std::vector<const Quest*> v;
    for (const Quest& q : g_quests)
        if (!q.completed && !q.name.empty()) v.push_back(&q);
    std::stable_sort(v.begin(), v.end(), [&](const Quest* a, const Quest* b) {
        int ra = Relevance(*a, c), rb = Relevance(*b, c);
        if (ra != rb) return ra > rb;
        return a->stamp > b->stamp;
    });
    return v;
}

// Every 2 s while exploring: a new or changed quest text is read out (queued, so
// it follows the game's "Задание обновлено"). The first read after loading or an
// area change is silent.
void PollQuests(void* movie, DWORD now, bool force) {
    if (!force && (int)(now - g_questPollAt) < 2000 && g_questBaseline) return;
    g_questPollAt = now;
    static std::wstring s_area;
    std::wstring area;
    GfxCall(movie, "DAOAccess.Val", {"Area.Name"}, &area);
    if (area != s_area) {  // a load or an area change: take a new silent baseline
        s_area = area;
        g_questBaseline = false;
        g_questSeen.clear();
    }
    std::vector<Quest> fresh;
    std::wstring active;
    if (!ReadQuests(movie, fresh, active)) return;
    std::vector<const Quest*> changed;
    for (Quest& q : fresh) {
        unsigned old = 0;
        for (const Quest& o : g_quests)
            if (o.resref == q.resref) old = o.stamp;
        q.stamp = old;
        if (!g_questBaseline && old == 0) q.stamp = q.updated ? 2 : (q.resref == active ? 1 : 0);
        auto it = g_questSeen.find(q.resref);
        bool isNew = it == g_questSeen.end();
        if (!isNew && it->second == q.desc) continue;
        g_questSeen[q.resref] = q.desc;
        if (!g_questBaseline) continue;
        q.stamp = g_questStampNext++;
        if (!q.completed) changed.push_back(&q);
    }
    g_quests.swap(fresh);
    if (!g_questBaseline) {
        g_questBaseline = true;
        std::vector<std::wstring> lines{L"quests baseline: " + std::to_wstring(g_quests.size()) + L" plots, active " + active};
        for (const Quest& q : g_quests)
            lines.push_back(L"  " + q.resref + L" parent=" + q.parent + L" done=" + (q.completed ? L"1" : L"0") +
                            L" upd=" + (q.updated ? L"1" : L"0") + L" \"" + q.name + L"\"");
        LogLines(lines);
        return;
    }
    for (const Quest* c : changed) {
        // pointers into the old vector are gone after the swap: find by resref
        for (const Quest& q : g_quests)
            if (q.resref == c->resref) {
                LogLine(L"quest changed " + q.resref + L" \"" + QuestText(q) + L"\"");
                Speak(QuestText(q), false);
            }
    }
}
Guide g_guide;
std::unordered_set<std::wstring> g_visited;
std::wstring g_guideArea, g_guideFrom;
std::unordered_map<std::wstring, std::wstring> g_guideHints;  // quest resref -> "выход «Третий этаж»"

std::wstring FromUtf8(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

bool ReadText(const std::wstring& path, std::wstring& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    std::string data;
    char buf[65536];
    DWORD got = 0;
    while (ReadFile(h, buf, sizeof(buf), &got, nullptr) && got) data.append(buf, got);
    CloseHandle(h);
    out = FromUtf8(data);
    return true;
}

void SaveVisited() {
    std::string s;
    for (const std::wstring& a : g_visited) s += Utf8(a) + "\n";
    HANDLE h = CreateFileW((g_guide.dir + L"\\visited.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD put = 0;
    WriteFile(h, s.data(), (DWORD)s.size(), &put, nullptr);
    CloseHandle(h);
}

void LoadGuide() {
    if (g_guide.loaded) return;
    g_guide.loaded = true;
    wchar_t self[MAX_PATH] = L"";
    HMODULE me = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&LoadGuide, &me);
    GetModuleFileNameW(me, self, MAX_PATH);
    g_guide.dir = self;
    g_guide.dir = g_guide.dir.substr(0, g_guide.dir.rfind(L'.'));  // ...\scripts\<Mod>
    std::wstring txt;
    if (!ReadText(g_guide.dir + L"\\quests.txt", txt)) {
        LogLine(L"guide: no quests.txt, quest guide off");
        return;
    }
    size_t n = 0;
    for (std::wstring line : SplitW(txt, L'\n')) {
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        auto f = SplitW(line, L'\t');
        if (f.empty() || f[0].empty() || f[0][0] == L'#') continue;
        ++n;
        if (f[0] == L"P" && f.size() >= 3) {
            g_guide.parent[f[1]] = f[2];
            g_guide.kids[f[2]].push_back(f[1]);
        } else if (f[0] == L"R" && f.size() >= 3) {
            g_guide.areas[f[1]].insert(f[2]);
            g_guide.known.insert(f[2]);
        } else if (f[0] == L"S" && f.size() >= 5) {
            g_guide.setters[f[1]].push_back({f[3], f[4]});
            g_guide.tagAreas[f[3]].push_back(f[4]);
            g_guide.known.insert(f[4]);
        } else if (f[0] == L"L" && f.size() >= 4) {
            g_guide.links[f[1]].push_back({f[2], f[3]});
            g_guide.tagAreas[f[2]].push_back(f[1]);
            g_guide.known.insert(f[1]);
            g_guide.known.insert(f[3]);
        }
    }
    g_guide.ok = n > 0;
    std::wstring vis;
    if (ReadText(g_guide.dir + L"\\visited.txt", vis))
        for (std::wstring a : SplitW(vis, L'\n')) {
            while (!a.empty() && (a.back() == L'\r' || a.back() == L' ')) a.pop_back();
            if (!a.empty()) g_visited.insert(a);
        }
    LogLine(L"guide: " + std::to_wstring(n) + L" index lines, " + std::to_wstring(g_visited.size()) + L" areas visited");
}

// The area resref, from the tags of exits and quest objects standing here.
std::wstring GuideArea(const std::vector<Entry>& all) {
    std::unordered_map<std::wstring, int> votes;
    std::unordered_set<std::wstring> seen;
    for (const Entry& e : all) {
        std::wstring t = Lower(e.tag);
        if (t.empty() || !seen.insert(t).second) continue;
        auto it = g_guide.tagAreas.find(t);
        if (it == g_guide.tagAreas.end()) continue;
        std::unordered_set<std::wstring> once(it->second.begin(), it->second.end());
        for (const std::wstring& a : once) votes[a] += once.size() == 1 ? 3 : 1;  // a tag of one area counts more
    }
    std::wstring best;
    int top = 0;
    for (auto& kv : votes)
        if (kv.second > top) { top = kv.second; best = kv.first; }
    return best;
}

int AreaNum(const std::wstring& a) { return a.size() >= 6 ? _wtoi(a.substr(3, 3).c_str()) : 0; }

// The quest's family: its topmost plot below the campaign groups and everything under it.
std::vector<std::wstring> QuestFamily(const std::wstring& resref) {
    std::wstring root = resref;
    for (int i = 0; i < 8; ++i) {
        auto it = g_guide.parent.find(root);
        if (it == g_guide.parent.end() || it->second.find(L"plot_group") != std::wstring::npos) break;
        root = it->second;
    }
    std::vector<std::wstring> fam{root};
    for (size_t i = 0; i < fam.size() && fam.size() < 200; ++i) {
        auto it = g_guide.kids.find(fam[i]);
        if (it != g_guide.kids.end()) fam.insert(fam.end(), it->second.begin(), it->second.end());
    }
    return fam;
}

// The area the game itself says the party is in, when the index knows that name.
// In the Fade every island shares its object tags, so the vote of GuideArea found
// nothing there (log 2026-11-25, Вейсхаупт); fademap.gfx compares
// WorldMap.FadeMap.Locations.N.AreaTag with WorldMap.PrimaryMap.PlayerLocation.AreaTag,
// map.gfx reads Area.ResRef. Which of them holds the .are resref is not proven:
// every answer is logged once per change ("guide catalogue ...").
std::wstring CatalogueArea(void* movie) {
    static std::wstring lastLog;
    const char* paths[] = {"Area.ResRef", "Area.Tag", "WorldMap.FadeMap.PlayerLocation.AreaTag",
                           "WorldMap.PrimaryMap.PlayerLocation.AreaTag"};
    std::wstring found, log;
    for (const char* path : paths) {
        std::wstring v;
        GfxCall(movie, "DAOAccess.Val", {path}, &v);
        std::wstring lv = Lower(v);
        log += FromUtf8(path) + L"=" + v + L" ";
        if (found.empty() && !lv.empty() && g_guide.known.count(lv)) found = lv;
    }
    if (log != lastLog) {
        lastLog = log;
        LogLine(L"guide catalogue " + log + L"-> " + (found.empty() ? L"none" : found));
    }
    return found;
}

void AddQuestGuide(void* movie, std::vector<Entry>& all) {
    LoadGuide();
    if (!g_guide.ok) return;
    std::wstring cur = movie ? CatalogueArea(movie) : L"";
    if (cur.empty()) cur = GuideArea(all);
    if (cur.empty()) return;
    if (cur != g_guideArea) {
        if (!g_guideArea.empty()) g_guideFrom = g_guideArea;
        g_guideArea = cur;
        bool fresh = g_visited.insert(cur).second;
        if (fresh) SaveVisited();
        LogLine(L"guide area " + cur + L" (from " + g_guideFrom + L")" + (fresh ? L", first visit" : L""));
    }
    g_guideHints.clear();
    std::unordered_set<std::wstring> taken;
    for (const Entry& e : all)
        if (e.kind == L"mention" || e.kind == L"quest" || e.kind == L"giver") taken.insert(e.id);
    // Ways out of here: the first exit on the shortest way to every area.
    std::unordered_map<std::wstring, std::wstring> firstExit;  // area -> exit tag here
    std::unordered_map<std::wstring, int> dist{{cur, 0}};
    std::vector<std::wstring> queue{cur};
    for (size_t i = 0; i < queue.size(); ++i) {
        auto it = g_guide.links.find(queue[i]);
        if (it == g_guide.links.end()) continue;
        for (auto& l : it->second) {
            if (dist.count(l.second)) continue;
            dist[l.second] = dist[queue[i]] + 1;
            firstExit[l.second] = i == 0 ? l.first : firstExit[queue[i]];
            queue.push_back(l.second);
        }
    }
    std::vector<Entry> add;
    std::wstring log;
    for (const Quest& q : g_quests) {
        if (q.completed || q.name.empty()) continue;
        std::wstring title = QuestTitle(q), prefix = Lower(q.resref).substr(0, 3);
        auto fam = QuestFamily(Lower(q.resref));
        // People and objects here that move this quest on.
        for (const std::wstring& plot : fam) {
            auto it = g_guide.setters.find(plot);
            if (it == g_guide.setters.end()) continue;
            for (auto& s : it->second) {
                if (s.second != cur) continue;
                for (const Entry& e : all) {
                    bool kindOk = e.kind == L"person" || e.kind == L"extra" || e.kind == L"object" ||
                                  e.kind == L"loot" || e.kind == L"exit" || e.kind == L"creature";
                    if (!kindOk || e.id.empty() || taken.count(e.id) || Lower(e.tag) != s.first) continue;
                    if (e.extra.find(L"враг") != std::wstring::npos) continue;  // enemies are in Враги
                    taken.insert(e.id);
                    Entry m = e;
                    m.origin = e.kind;
                    m.kind = L"mention";
                    m.tag = title;
                    add.push_back(m);
                    log += L" " + q.resref + L":" + e.Key();
                }
            }
        }
        // The way to the nearest area of this quest not visited yet.
        std::wstring bestExit, bestArea;
        int bestScore = 1 << 30;
        for (const std::wstring& plot : fam) {
            auto it = g_guide.areas.find(plot);
            if (it == g_guide.areas.end()) continue;
            for (const std::wstring& a : it->second) {
                if (a == cur || g_visited.count(a) || a.compare(0, 3, prefix) != 0 || !firstExit.count(a)) continue;
                int score = dist[a];
                if (a.compare(0, 3, cur, 0, 3) == 0 && AreaNum(a) < AreaNum(cur)) score += 100;
                const std::wstring& ex = firstExit[a];
                for (auto& l : g_guide.links[cur])
                    if (l.first == ex && l.second == g_guideFrom) score += 50;
                if (score < bestScore) { bestScore = score; bestExit = ex; bestArea = a; }
            }
        }
        if (bestExit.empty()) continue;
        for (const Entry& e : all) {
            if (e.kind != L"exit" || Lower(e.tag) != bestExit) continue;
            g_guideHints[q.resref] = L"выход «" + e.name + L"»";
            log += L" " + q.resref + L"->" + bestExit + L"->" + bestArea + L"(" + std::to_wstring(bestScore) + L")";
            if (taken.count(e.id)) break;
            taken.insert(e.id);
            Entry m = e;
            m.origin = e.kind;
            m.kind = L"mention";
            m.tag = title;
            add.push_back(m);
            break;
        }
    }
    for (Entry& m : add) all.push_back(m);
    static std::wstring s_lastLog;
    if (log != s_lastLog) {
        s_lastLog = log;
        LogLine(L"guide in " + cur + L":" + (log.empty() ? L" nothing" : log));
    }
}

// Delete: the most recent open quest; pressed again within 15 s, the next one.
void SpeakQuestHint(void* movie, DWORD now, const wchar_t* prefix) {
    PollQuests(movie, now, true);
    QuestContext ctx = ReadQuestContext(movie);
    auto open = OpenQuests(ctx);
    if (open.empty()) {
        LogLine(L"quest hint: no open quests");
        Speak(std::wstring(prefix) + L"Открытых заданий нет", true);
        return;
    }
    bool again = g_questKeyAt != 0 && (int)(now - g_questKeyAt) < 15000 && *prefix == 0;
    g_questCycle = again ? (g_questCycle + 1) % open.size() : 0;
    g_questKeyAt = *prefix == 0 ? now : 0;
    const Quest& q = *open[g_questCycle];
    std::wstring say = std::wstring(prefix) + QuestText(q);
    auto hint = g_guideHints.find(q.resref);
    if (hint != g_guideHints.end()) {
        wchar_t last = say.empty() ? L' ' : say.back();
        say += (last == L'.' || last == L'!' || last == L'?') ? L" " : L". ";
        say += L"Дальше: " + hint->second;
    }
    if (open.size() > 1) {
        wchar_t last = say.empty() ? L' ' : say.back();
        say += (last == L'.' || last == L'!' || last == L'?') ? L" " : L". ";
        say += std::to_wstring(g_questCycle + 1) + L" из " + std::to_wstring(open.size());
    }
    std::wstring order;
    for (const Quest* o : open) order += L" " + o->resref + L"=" + std::to_wstring(Relevance(*o, ctx));
    LogLine(L"quest hint prefix " + ctx.prefix + L", order" + order);
    LogLine(L"quest hint " + q.resref + L" \"" + say + L"\"");
    Speak(say, true);
}

}  // namespace scan
