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

// The exit toward the area of one of the game's own targets of quest q (Plot Assist,
// GameDestinations), when that target is not on this map; its owner's name after "там".
const Entry* GameTargetDoor(const Player& p, const std::vector<Entry>& all, const Quest& q, const std::wstring& title) {
    static Entry s_door;
    for (const GameDest& g : GameDestinations()) {
        if (g.plot != Lower(q.resref) && g.title != title) continue;
        bool here = false;
        for (const Entry& e : all)
            if (!OtherRoomEntry(e) && (Lower(e.tag) == g.tag || Lower(e.objTag) == g.tag)) here = true;
        if (here) continue;
        for (const std::wstring& a : g.areas)
            if (const Entry* d = ExitTowardArea(p, all, a)) {
                s_door = *d;
                if (!g.name.empty()) s_door.name += L", там " + g.name;
                return &s_door;
            }
    }
    return nullptr;
}

bool SameTag(const Entry& e, const std::wstring& tag) {
    return (!e.tag.empty() && Lower(e.tag) == tag) || (!e.objTag.empty() && Lower(e.objTag) == tag);
}

// The game's own quest markers (Plot Assist, GameDestinations) that no item lists yet, for
// every quest the index knows (2026-11-30, Dragon Age II: the prologue's marker is the
// waypoint mp_plot_assist, which the scanner does not list): a person or object here, else
// the waypoint with that tag ("отметка", End walks there), else the exit toward its area
// when that area is of this location (same three letters as the guide area).
void AddGameMarkers(const Player& p, const std::vector<Entry>& all, std::vector<Entry>& out) {
    std::vector<RawObject> objs;
    bool objsRead = false;
    for (const GameDest& g : GameDestinations()) {
        if (g.title.empty() || g.tag.empty()) continue;  // a plot the index does not know
        bool listed = false;
        for (const Entry& t : out)
            if (SameTag(t, g.tag)) listed = true;
        if (listed) continue;
        const Entry* here = nullptr;
        for (const Entry& e : all)
            if (e.kind != L"mention" && !OtherRoomEntry(e) && SameTag(e, g.tag) && (!here || Dist(p, e) < Dist(p, *here)))
                here = &e;
        Entry t;
        if (here) {
            t = *here;
        } else {
            if (!objsRead) {
                EnumObjects(objs, kMaxObjectId);
                objsRead = true;
            }
            const RawObject* best = nullptr;
            for (const RawObject& o : objs)
                if (o.posOk && Lower(o.tag) == g.tag &&
                    (!best || std::hypot(o.x - p.x, o.y - p.y) < std::hypot(best->x - p.x, best->y - p.y)))
                    best = &o;
            if (best) {
                t.kind = L"note";  // a place: End walks there
                t.id = std::to_wstring(best->id);
                t.x = best->x;
                t.y = best->y;
                t.tag = g.tag;
                t.name = best->name.empty() ? L"отметка" : best->name;
            } else {
                const Entry* door = nullptr;
                for (const std::wstring& a : g.areas)
                    if (g_guideArea.size() >= 3 && a.compare(0, 3, g_guideArea, 0, 3) == 0 &&
                        (door = ExitTowardArea(p, all, a)))
                        break;
                if (!door) continue;
                t = *door;
                if (!g.name.empty()) t.name += L", там " + g.name;
            }
        }
        t.quest = L"mark:" + g.tag;
        t.lead = L"Метка задания «" + g.title + L"»";
        out.push_back(t);
    }
}

}  // namespace

std::vector<Entry> TaskList(void* movie, const Player& p, const std::vector<Entry>& all) {
    std::vector<Entry> out;
    DWORD now = GetTickCount();
    if (movie) PollQuests(movie, now, false);
    // A location with a hand-made walkthrough (Redcliffe, 2026-11-28): its steps only.
    if (LocGuideOn()) {
        // The Circle Tower's Fade (G line of locguide.txt): the Fade guide's goal and the
        // essences it cannot take now; the location guide's own step only when it has none.
        if (LocHandedOver()) {
            FadeTasks(movie, p, out);
            if (!out.empty()) return out;
        }
        return LocTaskList(p, all, false);
    }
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
        AddGameMarkers(p, all, out);
        hint(L"активного задания нет. В журнале выберите задание и нажмите «Сделать активным»");
        return out;
    }
    if (active->completed) {
        AddGameMarkers(p, all, out);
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
        // Order: the game's own map marker; then the guide's mentions by priority (people
        // whose conversation moves the quest on now, the door to their room, static
        // setters, name mentions, the exit on the way on: Entry::prio), nearest first.
        const Entry* best = nullptr;
        int bestRank = 1 << 20;
        double bestD = 1e18;
        for (const Entry& e : all) {
            int rank = -1;
            if (OtherRoomEntry(e) && !(e.kind == L"mention" && e.origin == L"exit")) continue;  // another house
            if (e.kind == L"quest" && (e.tag == q->name || e.tag == title)) rank = 0;  // map marker
            else if (e.kind == L"mention" && e.tag == title)
                rank = 1 + e.prio * 2 + (e.origin == L"exit" && e.note.empty() ? 1 : 0);
            if (rank < 0) continue;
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
            if (!best->note.empty()) t.name += L", там " + best->note;  // the door to their room
        } else if (const Entry* door = GameTargetDoor(p, all, *q, title)) {
            // The journal keeps this quest's target in another area (Plot Assist, every area):
            // the exit on the way there (2026-11-29).
            t = *door;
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
    // The game's markers of other open quests on this map (2026-11-29, Redcliffe: the markers
    // on Murdock and Perth belong to "Деревня в осаде", a quest of another branch than the active
    // "Эрл Редклифа", and were never listed; the guide sent the party to the smithy instead).
    // A sighted player sees them on the map, so they follow the active quest's items.
    for (const Entry& m : all) {
        if (m.kind != L"quest" || OtherRoomEntry(m)) continue;
        bool listed = false;
        for (const Entry& t : out)
            if (t.id == m.id) listed = true;
        if (listed) continue;
        const Entry* o = nullptr;
        for (const Entry& e : all)
            if (e.id == m.id && e.kind != L"quest" && e.kind != L"mention") { o = &e; break; }
        Entry t = o ? *o : m;
        if (!o) t.kind = L"note";
        t.quest = L"mark:" + m.id;
        t.lead = L"Метка задания «" + m.tag + L"»";
        out.push_back(t);
    }
    AddGameMarkers(p, all, out);  // the journal's targets the catalogue above does not show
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
    if (e.quest.compare(0, 4, L"loc:") == 0) return LocHome(e);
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
