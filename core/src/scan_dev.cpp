// The scanner's commands for the dev server (devserver.h). Game thread, scanner HUD
// movie. Text answers for Claude, one fact per line; nothing is spoken unless asked.
#include "scan_internal.h"
#include "devserver.h"

using namespace scan;

namespace {

std::wstring F1(double v) {
    wchar_t b[32];
    swprintf_s(b, L"%.1f", v);
    return b;
}

bool Has(const std::wstring& text, const std::wstring& word) {
    return word.empty() || Lower(text).find(Lower(word)) != std::wstring::npos;
}

std::wstring FormsText(int bits) {
    std::wstring s;
    for (size_t i = 0; i < g_fd.formWord.size(); ++i)
        if (bits & (1 << i)) s += (s.empty() ? L"" : L",") + g_fd.formWord[i];
    return s.empty() ? L"none" : s;
}

// Plans from the hero to (x, y) the way the Fade guide or the walk would, with the
// region graph when it fails.
std::wstring PlanText(void* movie, const Player& p, double x, double y, int forms, unsigned exclude) {
    std::wstring out;
    std::vector<std::wstring> diag;
    NavCaptureDiag(&diag);
    if (!g_fadeArea.empty() && g_fd.ok) {
        int have = 0, active = 0;
        FadeForms(movie, have, active);
        if (forms >= 0) have = forms;
        FadeRefreshExtra(movie, true);
        std::vector<std::wstring> names;
        std::vector<NavPassage> ps = FadePassages(g_fadeArea, &names);
        std::vector<NavStep> chain;
        NavPoint closest;
        bool full = NavPlan(p.x, p.y, x, y, exclude, ps, have, chain);  // the region graph when it fails
        bool ok = full || NavPlan(p.x, p.y, x, y, exclude, ps, have, chain, &closest);
        out += L"fade plan " + std::wstring(ok ? L"OK" : L"FAILED") + L", forms " + FormsText(have) + L": " +
               NavLastInfo() + L"\n";
        for (const NavStep& s : chain)
            out += L"  step: passage " + std::to_wstring(ps[s.passage].id) + L" \"" + names[s.passage] + L"\" enter (" +
                   F1(s.enter.x) + L"," + F1(s.enter.y) + L")\n";
    } else {
        std::vector<NavPoint> legs;
        double m = -1;
        NavResult r = NavRoute(p.x, p.y, x, y, exclude, legs, &m);
        out += std::wstring(L"route ") + (r == NavResult::Ok ? L"OK " : r == NavResult::NoGrid ? L"NO GRID " : L"UNREACHABLE ") +
               F1(m) + L" m, " + std::to_wstring(legs.size()) + L" legs: " + NavLastInfo() + L"\n";
    }
    NavCaptureDiag(nullptr);
    for (const std::wstring& l : diag) out += l + L"\n";
    return out;
}

}  // namespace

std::wstring ScannerDevCommand(void* movie, const std::wstring& line) {
    std::vector<std::wstring> a;
    for (const std::wstring& w : SplitW(line, L' '))
        if (!w.empty()) a.push_back(w);
    std::wstring cmd = a.empty() ? L"help" : a[0];
    auto arg = [&](size_t i) { return i < a.size() ? a[i] : std::wstring(); };
    auto rest = [&](size_t i) {
        std::wstring s;
        for (size_t k = i; k < a.size(); ++k) s += (s.empty() ? L"" : L" ") + a[k];
        return s;
    };
    DWORD now = GetTickCount();
    Player p;
    if (cmd == L"help")
        return L"commands:\n"
               L"  pos                    area, hero position and facing, Fade island and goal\n"
               L"  loc                    the location guide's steps (Redcliffe), * = open now\n"
               L"  dest                   the game's quest targets (Plot Assist) of every area\n"
               L"  scan [word]            the scanner's entries (kind id name x y distance tag)\n"
               L"  objects [radius] [word]  raw engine objects near the hero (default 30 m)\n"
               L"  grids                  every path grid of the map (* = the one in use)\n"
               L"  plan x y [formbits]    the guide's or walk's plan from the hero, region graph if it fails\n"
               L"  plan id <objectid>     the same to an object\n"
               L"  fade                   Fade state: forms, goal, passages, plan to the goal\n"
               L"  wear <form>|off        Fade: put on a form (mouse, spirit, fire, golem) or take it off\n"
               L"  say <text>             speak through the screen reader\n"
               L"  ping, reload           answered by the server itself\n";
    if (cmd == L"wear") {  // the Fade form by word (mouse, spirit, fire, golem) or "off"
        if (g_fadeArea.empty()) return L"not in the Fade";
        int bit = arg(1) == L"off" ? 0 : FormBit(arg(1));
        if (arg(1) != L"off" && !bit) return L"no form \"" + arg(1) + L"\"";
        return FadeWear(movie, bit) ? L"form action pressed" : L"nothing to do (already so, or no button)";
    }
    if (cmd == L"val") {  // catalogue values: val <path> [count] reads path, or path.0..count-1.<rest> with *
        std::wstring path = arg(1), out;
        int n = _wtoi(arg(2).c_str());
        if (n <= 0) {
            GfxCall(movie, "DAOAccess.Val", {Utf8(path)}, &out);
            return path + L" = " + out;
        }
        for (int i = 0; i < n; ++i) {
            std::wstring q = path, v;
            size_t star = q.find(L'*');
            if (star != std::wstring::npos) q.replace(star, 1, std::to_wstring(i));
            GfxCall(movie, "DAOAccess.Val", {Utf8(q)}, &v);
            out += q + L" = " + v + L"\n";
        }
        return out;
    }
    if (cmd == L"defend") {  // defend <ally id> [all]: what Ctrl+Enter does on that ally
        unsigned id = (unsigned)_wtoi(arg(1).c_str());
        if (!id) return L"defend <ally id> [all]";
        Defend(movie, id, CreatureName(id), arg(2) == L"all");
        return L"done, see the log (defend ..., order attack ...)";
    }
    if (cmd == L"order") {  // order <member id> <target id>: one attack order, as the game gives it
        unsigned m = (unsigned)_wtoi(arg(1).c_str()), t = (unsigned)_wtoi(arg(2).c_str());
        if (!m || !t) return L"order <member id> <target id>";
        return L"order attack -> " + std::to_wstring(OrderAttack(m, t));
    }
    if (cmd == L"say") {
        Speak(rest(1), true);
        return L"said";
    }
    if (!Refresh(movie, now, p, true) || !p.ok) return L"no hero (not in the world?)";
    std::wstring head = L"hero " + p.name + L" (" + F1(p.x) + L"," + F1(p.y) + L") facing " + F1(p.orient) +
                        L", area \"" + g_area + L"\"";
    if (cmd == L"targets") {  // every enemy's attack target and every ally's attackers, as spoken
        std::wstring s = head + L", fight " + (g_cb.in ? L"on" : L"off") + L"\n";
        std::unordered_set<std::wstring> done;
        for (const Entry& e : g_all) {
            bool en = IsEnemyEntry(e), al = !en && (e.kind == L"party" || IsAllyEntry(e));
            if ((!en && !al) || !done.insert(e.id).second) continue;
            unsigned id = (unsigned)_wtoi(e.id.c_str());
            s += (en ? L"enemy " : L"ally ") + e.id + L" \"" + e.name + L"\" " + F1(Dist(p, e)) + L" m -> " +
                 std::to_wstring(TargetOf(movie, id)) + L" | said:" + HealthWord(movie, e, p);
            if (al) s += L" | attackers " + std::to_wstring(AttackersOf(movie, id, p).size());
            s += L"\n";
        }
        return s;
    }
    if (cmd == L"pos") {
        std::wstring s = head + L"\n";
        if (!g_fadeArea.empty())
            s += L"fade area " + g_fadeArea + L", goal " + g_fr.goal.Key() + L" \"" + g_fr.goal.name + L"\" (" +
                 F1(g_fr.goal.x) + L"," + F1(g_fr.goal.y) + L"), run stage " + std::to_wstring(g_fr.stage) + L"\n";
        return s;
    }
    if (cmd == L"scan") {
        std::wstring s = head + L"\n" + std::to_wstring(g_all.size()) + L" entries\n";
        std::vector<const Entry*> es;
        for (const Entry& e : g_all)
            if (Has(e.name + L" " + e.kind + L" " + e.tag, arg(1))) es.push_back(&e);
        std::sort(es.begin(), es.end(), [&](const Entry* x, const Entry* y) { return Dist(p, *x) < Dist(p, *y); });
        for (const Entry* e : es)
            s += e->kind + L" " + e->id + L" \"" + e->name + L"\" (" + F1(e->x) + L"," + F1(e->y) + L") " +
                 F1(Dist(p, *e)) + L" m tag " + e->tag + (e->extra.empty() ? L"" : L" extra " + e->extra) +
                 L" act " + std::to_wstring(e->act0) + L"/" + std::to_wstring(e->act1) + L"\n";
        return s;
    }
    if (cmd == L"objects") {
        double r = arg(1).empty() ? 30.0 : _wtof(arg(1).c_str());
        std::wstring word = arg(2);
        std::vector<RawObject> objs;
        EnumObjects(objs, kMaxObjectId);
        std::vector<const RawObject*> hits;
        for (const RawObject& o : objs) {
            if (!o.posOk || std::hypot(o.x - p.x, o.y - p.y) > r) continue;
            if (!Has(o.tag + L" " + o.name + L" " + Widen(o.cls.c_str()), word)) continue;
            hits.push_back(&o);
        }
        std::sort(hits.begin(), hits.end(), [&](const RawObject* x, const RawObject* y) {
            return std::hypot(x->x - p.x, x->y - p.y) < std::hypot(y->x - p.x, y->y - p.y);
        });
        std::wstring s = head + L"\n" + std::to_wstring(hits.size()) + L" objects within " + F1(r) + L" m\n";
        for (const RawObject* o : hits)
            s += std::to_wstring(o->id) + L" " + Widen(o->cls.c_str()) + L" tag " + o->tag + L" \"" + o->name + L"\" (" +
                 F1(o->x) + L"," + F1(o->y) + L") " + F1(std::hypot(o->x - p.x, o->y - p.y)) + L" m usable " +
                 std::to_wstring((int)o->usable) + L" act " + std::to_wstring(o->act0) + L"/" + std::to_wstring(o->act1) +
                 L" app " + std::to_wstring(o->appearance) + L" area " + std::to_wstring(o->area) + (o->inPlay ? L"" : L" not-in-play") +
                 (o->dead ? L" dead" : L"") + L"\n";
        return s;
    }
    if (cmd == L"grids") {
        NavReachable(p.x, p.y, p.x, p.y, 0);  // loads the hero's grid
        return head + L"\ngrids " + NavGridsText(NavGridSrc()) + L"\n";
    }
    if (cmd == L"plan") {
        double x = 0, y = 0;
        unsigned ex = 0;
        int forms = -1;
        if (arg(1) == L"id") {
            ex = (unsigned)_wtoi(arg(2).c_str());
            std::vector<RawObject> objs;
            EnumObjects(objs, kMaxObjectId);
            bool found = false;
            for (const RawObject& o : objs)
                if (o.id == ex && o.posOk) { x = o.x; y = o.y; found = true; }
            if (!found) return L"no object " + arg(2);
        } else {
            if (a.size() < 3) return L"plan x y [formbits] | plan id <objectid>";
            x = _wtof(arg(1).c_str());
            y = _wtof(arg(2).c_str());
            if (a.size() > 3) forms = _wtoi(arg(3).c_str());
        }
        return head + L"\n" + PlanText(movie, p, x, y, forms, ex);
    }
    if (cmd == L"obj") {  // one object by id, also ones with no position (areas)
        RawObject o;
        if (!ReadObject((unsigned)_wtoi(arg(1).c_str()), o)) return L"no object " + arg(1);
        return Widen(o.cls.c_str()) + L" tag " + ObjectTag(o.ptr) + L" \"" + ObjectName(o.ptr) + L"\" (" + F1(o.x) +
               L"," + F1(o.y) + L") area " + std::to_wstring(o.area) + L"\n";
    }
    if (cmd == L"steps") return StepsText(arg(1));
    if (cmd == L"plots") return PlotsText();  // the live plot flags alone (a reader's proof)
    if (cmd == L"dest") return DestText();  // the journal's quest targets (Plot Assist), every area
    if (cmd == L"loc") return LocGuideText();
    if (cmd == L"locsim") return LocSimText(arg(1), arg(2));  // locsim <area> <plot:flag,...>  // the location guide's steps and their state
    if (cmd == L"step") {  // the live step evaluation of one tag for the active quest
        std::wstring q = Lower(g_questActive), pre = q.substr(0, 3), what;
        auto fam = QuestFamily(q);
        int c = StepClass(arg(1), fam, pre, &what);
        return L"active " + g_questActive + L", class " + std::to_wstring(c) + L" (0 journal step, 1 quest flag, 2 module, "
               L"-1 nothing, -2 unknown):" + what + L"\n";
    }
    if (cmd == L"tasks" || cmd == L"newq") {  // Задания / Новые задания as built now, not spoken
        std::vector<Entry> fresh;
        Player fp;
        if (!BuildWorld(movie, fp, fresh)) return L"no world";
        std::vector<Entry> ts = cmd == L"tasks" ? TaskList(movie, fp, fresh) : NewQuestList(movie, fp, fresh);
        std::wstring s = head + L"\n" + std::to_wstring(ts.size()) + L" items\n";
        for (size_t i = 0; i < ts.size(); ++i) {
            const Entry& e = ts[i];
            s += std::to_wstring(i + 1) + L". [" + e.Key() + L"] " +
                 (e.kind == L"task" ? e.lead + (e.name.empty() ? L"" : L", " + e.name) + L": " + e.note
                                    : KindWord(e) + NameWithState(e)) +
                 (e.noPos ? L"" : L", " + DistText(Dist(p, e)) + L" " + Direction(p, e)) + L"\n";
        }
        return s;
    }
    if (cmd == L"fadeline") {  // what Delete would say in the Fade, not spoken
        if (g_fadeArea.empty()) return L"not in the Fade";
        Entry t;
        bool use = false;
        std::wstring line = FadeLine(movie, p, &t, &use);
        return line + L"\ntarget " + t.Key() + L" \"" + t.name + L"\" (" + F1(t.x) + L"," + F1(t.y) + L")" +
               (use ? L" use on arrival" : L"");
    }
    if (cmd == L"fade") {
        if (g_fadeArea.empty()) return head + L"\nnot in the Fade (or no fade.txt)";
        int have = 0, active = 0;
        std::vector<PlotAction> acts;
        FadeForms(movie, have, active, &acts);
        std::wstring s = head + L"\nfade area " + g_fadeArea + L", forms learned " + FormsText(have) + L", worn " +
                         FormsText(active) + L"\ngoal " + g_fr.goal.Key() + L" \"" + g_fr.goal.name + L"\" (" +
                         F1(g_fr.goal.x) + L"," + F1(g_fr.goal.y) + L"), run stage " + std::to_wstring(g_fr.stage) + L"\n";
        std::vector<std::wstring> names;
        std::vector<NavPassage> ps = FadePassages(g_fadeArea, &names);
        for (size_t k = 0; k < ps.size(); ++k)
            s += L"passage " + std::to_wstring(k) + L" id " + std::to_wstring(ps[k].id) + L" \"" + names[k] + L"\" need " +
                 FormsText(ps[k].need) + L" at (" + F1(ps[k].at.x) + L"," + F1(ps[k].at.y) + L")" +
                 (ps[k].jump ? L" to (" + F1(ps[k].to.x) + L"," + F1(ps[k].to.y) + L")" : std::wstring(L" in place")) + L"\n";
        if (!g_fr.goal.id.empty() || g_fr.goal.x || g_fr.goal.y)
            s += PlanText(movie, p, g_fr.goal.x, g_fr.goal.y, -1, (unsigned)_wtoi(g_fr.goal.id.c_str()));
        return s;
    }
    return L"unknown command \"" + cmd + L"\"; try help";
}
