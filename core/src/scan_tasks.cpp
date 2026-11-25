// Задания, rebuilt around the guide (player 2026-11-26: "категория заданий в сканере
// почти бесполезна"; chose one item per quest, Delete dropped, essences out of reach
// listed with why). Items, in order:
//   - in the Fade: the Fade guide's goal ("Гид Тени: ...", End walks its way as
//     Ctrl+End), then this island's essences it cannot take now (FadeTasks);
//   - each open quest (most relevant here, then most recent), with its next step on
//     this map: its map marker, else a person or object that moves it on (quest guide
//     or a name from its text), else the exit toward its next area; End walks there,
//     Enter acts on it, Home reads the quest's journal text. No step here: a note says so;
//   - people with a new quest, and map markers of no open quest.
// Since 2026-11-26 later the same night (player): only the quest made active in the
// journal ("Сделать активным", Journal.ActivePlot) and its sub-quests; none: one item
// that says how to choose one.
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"

namespace scan {

namespace {

const Quest* QuestByResref(const std::wstring& resref) {
    for (const Quest& q : g_quests)
        if (q.resref == resref) return &q;
    return nullptr;
}

// The entry a mention copies (same object, its own kind and tag).
const Entry* Original(const Entry& m, const std::vector<Entry>& all) {
    for (const Entry& e : all)
        if (e.kind == m.origin && e.id == m.id) return &e;
    return nullptr;
}

}  // namespace

std::vector<Entry> TaskList(void* movie, const Player& p, const std::vector<Entry>& all) {
    std::vector<Entry> out;
    DWORD now = GetTickCount();
    if (movie) PollQuests(movie, now, false);
    // Only the quest made active in the journal (player 2026-11-26: "только когда мы
    // через журнал сделали задание активным"): it, its sub-quests when it is a parent,
    // and in the Fade the Fade guide when the active quest is one of the Fade's.
    auto hint = [&](const std::wstring& note) {
        Entry t;
        t.kind = L"task";
        t.quest = L"none";
        t.lead = L"Задания";
        t.note = note;
        t.noPos = true;
        t.x = p.x;
        t.y = p.y;
        out.push_back(t);
    };
    const Quest* active = nullptr;
    for (const Quest& q : g_quests)
        if (!g_questActive.empty() && q.resref == g_questActive) active = &q;
    if (!active) {
        hint(L"активного задания нет. В журнале выберите задание и нажмите «Сделать активным»");
        return out;
    }
    if (active->completed) {
        hint(L"активное задание «" + QuestTitle(*active) + L"» выполнено. В журнале сделайте активным следующее");
        return out;
    }
    auto fadeFamily = [](const Quest& q) {
        std::wstring r = Lower(q.resref), par = Lower(q.parent);
        return r.compare(0, 4, L"cir3") == 0 || par.compare(0, 4, L"cir3") == 0;
    };
    // The Fade is a part of the Circle Tower story ("Разорванный Круг", cir000pt_main,
    // was the active quest there): any Circle Tower quest brings the Fade guide.
    bool fadeGuide = !g_fadeArea.empty() && Lower(active->resref).compare(0, 3, L"cir") == 0;
    if (fadeGuide) FadeTasks(movie, p, out);
    std::vector<const Quest*> quests{active};
    for (const Quest& q : g_quests)
        if (q.parent == active->resref && !q.completed && !q.name.empty()) quests.push_back(&q);
    for (const Quest* q : quests) {
        if (fadeGuide && fadeFamily(*q)) continue;  // the Fade guide's items above
        std::wstring title = QuestTitle(*q);
        const Entry* best = nullptr;
        int bestRank = 99;
        double bestD = 1e18;
        for (const Entry& e : all) {
            int rank = 99;
            if (e.kind == L"quest" && (e.tag == q->name || e.tag == title)) rank = 0;            // map marker
            else if (e.kind == L"mention" && e.tag == title && e.origin != L"exit") rank = 1;  // a step here
            else if (e.kind == L"mention" && e.tag == title) rank = 2;                         // the way on
            if (rank == 99) continue;
            double d = Dist(p, e);
            if (rank < bestRank || (rank == bestRank && d < bestD)) { best = &e; bestRank = rank; bestD = d; }
        }
        Entry t;
        if (best && best->kind == L"quest") {
            t = *best;
            t.kind = L"note";  // a place: End walks, Enter uses a door or exit beside it
        } else if (best) {
            const Entry* o = Original(*best, all);
            t = o ? *o : *best;
            if (!o) { t.kind = best->origin; t.origin.clear(); }
        } else {
            if (fadeGuide) continue;  // in the Fade the guide's items say where to go
            t.kind = L"task";
            t.noPos = true;
            t.x = p.x;
            t.y = p.y;
            t.note = L"на этой карте шага нет, Home: текст задания";
        }
        t.quest = q->resref;
        t.lead = L"Задание «" + title + L"»";
        out.push_back(t);
    }
    return out;
}

// End or Enter on an item that is not a plain target.
bool TaskAct(void* movie, const Entry& e, DWORD now) {
    if (e.kind != L"task") return false;
    if (e.quest == L"fade") {
        WhereNext(movie, now);  // the Fade guide's walk (FadeNext), as Ctrl+End
        return true;
    }
    Speak((e.name.empty() ? e.lead : e.name) + L": " + e.note, true);
    return true;
}

// Home: a quest's journal text; a guide item's full line.
bool TaskHome(const Entry& e) {
    if (e.quest.empty()) return false;
    if (const Quest* q = QuestByResref(e.quest)) {
        Speak(QuestText(*q), true);
        return true;
    }
    if (e.kind == L"task") {
        Speak(e.lead + (e.name.empty() ? L"" : L", " + e.name) + L": " + e.note, true);
        return true;
    }
    return false;
}

}  // namespace scan
