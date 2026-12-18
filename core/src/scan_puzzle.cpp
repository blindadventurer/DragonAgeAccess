// Floor plate puzzle of Wilhelm's Cellar (Origins, The Stone Prisoner): 25 plates in a 5 x 5
// board, one cell free, the plates around it can be pressed and slide into it. The mod puts the
// next plate under Enter and says which move it is. Facts: games\dao\NOTEBOOK.md Stages,
// Wilhelm's Cellar plates.
#include "scan_internal.h"
#include "tileboard.h"

namespace scan {
#ifdef GAME_DAO
namespace {
// Cell 1 stands at (57.83,-41.94); rows go towards -x, columns towards -y (tester log
// 2026-12-19: cells 1, 5, 7 and 11 to the centimetre).
constexpr double kX = 57.83, kY = -41.94, kStep = 1.504;
constexpr double kMidX = kX - 2 * kStep, kMidY = kY - 2 * kStep;
constexpr double kNearBoard = 7.0;
constexpr int kObjectCat = 4;  // "Объекты"

TileBoard g_board;
int g_said = -1;         // the cell last spoken, -1 nothing yet
bool g_near = false;
int g_candidate = 0;     // a free cell is taken when two reads agree (plates move)
std::wstring g_boardLog;

int CellAt(double x, double y) {
    int r = (int)std::lround((kX - x) / kStep), c = (int)std::lround((kY - y) / kStep);
    if (r < 0 || r > 4 || c < 0 || c > 4) return 0;
    if (std::hypot(kX - r * kStep - x, kY - c * kStep - y) > 0.4) return 0;
    return r * 5 + c + 1;
}
}  // namespace

void PuzzleTick(void* movie, DWORD now) {
    static DWORD s_areaAt = 0, s_at = 0;
    static bool s_here = false;
    static unsigned s_hero = 0;
    if (g_board.way.empty())  // the free cell along the guide's 25 moves (gamepressure.com)
        g_board.way = {6,  11, 16, 17, 22, 23, 18, 19, 20, 25, 24, 19, 18,
                       13, 8,  9,  14, 13, 18, 17, 16, 11, 12, 13, 18, 17};
    std::vector<RawObject> objs;
    if ((int)(now - s_areaAt) >= 5000 || (int)(now - s_areaAt) < 0) {
        s_areaAt = now;
        EnumObjects(objs, kMaxObjectId);
        s_here = false;
        for (const RawObject& o : objs)
            if (o.cls == "CCPlaceable" && Lower(o.tag).compare(0, 6, L"shl200") == 0) { s_here = true; break; }
        if (s_here) {
            Player p;
            std::vector<Entry> none;
            s_hero = ReadWorld(movie, p, none) ? (unsigned)_wtoi(p.id.c_str()) : 0;
        }
    }
    if (!s_here || !s_hero || g_inFight) return;
    if ((int)(now - s_at) < 400 && (int)(now - s_at) >= 0) return;
    s_at = now;
    RawObject hero;
    if (!ReadObject(s_hero, hero) || std::hypot(hero.x - kMidX, hero.y - kMidY) > kNearBoard) {
        g_near = false;
        return;
    }
    if (objs.empty()) EnumObjects(objs, kMaxObjectId);
    std::set<int> movable, covered;
    unsigned ids[26] = {};
    std::wstring log;
    for (const RawObject& o : objs) {
        if (o.cls != "CCPlaceable" || !o.posOk) continue;
        int c = CellAt(o.x, o.y);
        if (!c) continue;
        covered.insert(c);
        wchar_t b[160];
        swprintf_s(b, L" %d=%u:%.40ls:%u:%u/%u:%d%d", c, o.id, o.tag.c_str(), (unsigned)o.appearance, (unsigned)o.act0,
                   (unsigned)o.act1, (int)o.usable, (int)o.inPlay);
        log += b;
        if (o.usable && o.inPlay && o.act0 == 5) {
            movable.insert(c);
            ids[c] = o.id;
        }
    }
    if (log != g_boardLog) {  // everything on the board, so a test shows how it really works
        g_boardLog = log;
        LogLine(L"plates:" + log);
    }
    if (covered.size() < 24) return;
    int cell = g_board.FreeCell(movable);
    if (!cell) {
        // All moves but the last made and nothing can be pressed any more: it is done.
        if (movable.empty() && g_board.OnWay() && g_board.hist.size() + 1 == g_board.way.size()) cell = g_board.way.back();
        else { g_candidate = 0; return; }
    }
    if (cell != g_candidate) { g_candidate = cell; return; }
    bool changed = g_board.See(cell), entered = !g_near;
    g_near = true;
    int press = g_board.Press();
    if (!changed && !(entered && g_said != 0) && press == g_said) return;
    LogLine(L"plates free cell " + std::to_wstring(cell) + L", move " + std::to_wstring(g_board.hist.size()) +
            (g_board.OnWay() ? L" on the way" : L" off the way") + L", press " + std::to_wstring(press));
    if (g_board.hist.empty()) {
        if (g_said != 0)
            Speak(L"Плиты уже сдвинуты, а с чего начали, мод не знает. Загрузите сохранение, сделанное до первой плиты.", false);
        g_said = 0;
        return;
    }
    if (g_board.Solved()) {
        if (changed) Speak(L"Все плиты на месте.", false);
        g_said = 0;
        return;
    }
    bool first = g_said <= 0;
    g_said = press;
    if (!press || !ids[press]) return;
    g_cat = kObjectCat;
    g_selKey = L"object:" + std::to_wstring(ids[press]);
    std::wstring move = L"Ход " + std::to_wstring(g_board.hist.size()) + L" из " + std::to_wstring(g_board.way.size() - 1);
    if (!g_board.OnWay()) Speak(L"Сдвинута не та плита. Enter вернёт её на место.", false);
    else if (first || entered) Speak(L"Плиты сдвигаются на свободное место. Мод выбрал нужную плиту. " + move + L": нажмите Enter.", false);
    else Speak(move + L", Enter.", false);
}
#else
void PuzzleTick(void*, DWORD) {}
#endif
}  // namespace scan
