// Shared navigation over the game's path grid (nav.h). The grid comes from the game
// (games\<game>\src\navgrid.cpp); doors and barriers that cannot be opened are closed
// here as discs, because the game marks only a few cells of a door (Circle Tower level
// 2, 2026-11-24: the locked door at (-19.9, 6.2) left a one-cell gap the game planned
// through, and the hero stopped in front of it on every walk out of the hall).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <climits>
#include <cmath>
#include <queue>
#include <string>
#include <vector>
#include "log.h"
#include "nav.h"
#include "objects.h"

namespace scan {
extern unsigned g_heroArea;  // scanner.cpp: the leader's area object, 0 = not known
}
using scan::g_heroArea;

namespace {

constexpr DWORD kGridMs = 1000;      // grid and blockers re-read after this
constexpr int kStepMax = 8;          // 0.5 m in heights of 1/16 m (PathMap_CanStep)
constexpr double kStartSearch = 3.0; // metres: a free cell this close counts as the start
constexpr double kGoalRange = 3.0;   // metres: reach this close to a target
constexpr double kLegMax = 20.0;     // metres: longest leg handed to the game
constexpr double kSeenBin = 4.0;     // metres: explored map resolution
constexpr double kSeenRadius = 10.0; // metres: what counts as explored around the hero

NavGrid g_grid;
DWORD g_gridAt = 0;
std::vector<unsigned char> g_block;  // 1 = closed by the mod
std::vector<NavBlocker> g_blockers, g_learned;
// Search from one start cell (cost: 10 a straight step, 14 a diagonal one).
std::vector<int> g_cost, g_parent;
int g_start = -1;
DWORD g_searchAt = 0;
const void* g_searchSrc = nullptr;
// Explored bins of the current grid.
std::vector<unsigned char> g_seen;
int g_seenCols = 0, g_seenRows = 0;
const void* g_seenSrc = nullptr;
std::wstring g_info;
// Closures from the game files (NavSetExtra).
std::vector<std::vector<NavPoint>> g_walls;
bool g_wallsClosed = false;
std::vector<NavBlocker> g_closed;

bool DoorWords(const std::wstring& s) {
    std::wstring low = s;
    for (wchar_t& c : low) {
        if (c >= L'A' && c <= L'Z') c = c - L'A' + L'a';
        else if (c >= 0x410 && c <= 0x42F) c = c + 0x20;
    }
    for (const wchar_t* w : {L"door", L"gate", L"barrier", L"двер", L"ворот", L"решетк", L"решётк", L"барьер"})
        if (low.find(w) != std::wstring::npos) return true;
    return false;
}

int Terrain(int i) { return g_grid.cells[i] & 0xF; }
bool Open(int i) { return Terrain(i) < 8 && !g_block[i]; }
bool Step(int a, int b) {
    if (Terrain(a) >= 9 || !Open(b)) return false;
    return std::abs((int)g_grid.heights[a] - (int)g_grid.heights[b]) <= kStepMax;
}
bool CellOf(double x, double y, int& r, int& c) {
    r = (int)std::floor((y - g_grid.off - g_grid.oy) / g_grid.cell + 0.5);
    c = (int)std::floor((x - g_grid.off - g_grid.ox) / g_grid.cell + 0.5);
    return r >= 0 && c >= 0 && r < g_grid.rows && c < g_grid.cols;
}
NavPoint Centre(int i) {
    int r = i / g_grid.cols, c = i % g_grid.cols;
    return {g_grid.ox + g_grid.off + c * g_grid.cell, g_grid.oy + g_grid.off + r * g_grid.cell};
}
double Metres(int cost) { return cost * g_grid.cell / 10.0; }

void MarkDiscIn(std::vector<unsigned char>& arr, double x, double y, double half) {
    int r0, c0;
    CellOf(x, y, r0, c0);
    int n = (int)std::ceil(half / g_grid.cell) + 1;
    for (int r = r0 - n; r <= r0 + n; ++r)
        for (int c = c0 - n; c <= c0 + n; ++c) {
            if (r < 0 || c < 0 || r >= g_grid.rows || c >= g_grid.cols) continue;
            double dx = (c - c0) * g_grid.cell, dy = (r - r0) * g_grid.cell;
            if (dx * dx + dy * dy <= half * half) arr[r * g_grid.cols + c] = 1;
        }
}
void MarkDisc(double x, double y, double half) { MarkDiscIn(g_block, x, y, half); }

// A fire wall: its outline widened by 0.7 m (the party's own width) and its inside.
void MarkWallIn(std::vector<unsigned char>& arr, const std::vector<NavPoint>& poly) {
    if (poly.size() < 2) return;
    for (size_t i = 0; i < poly.size(); ++i) {
        const NavPoint& a = poly[i];
        const NavPoint& b = poly[(i + 1) % poly.size()];
        double len = std::hypot(b.x - a.x, b.y - a.y);
        int steps = std::max(1, (int)std::ceil(len / 0.25));
        for (int s = 0; s <= steps; ++s)
            MarkDiscIn(arr, a.x + (b.x - a.x) * s / steps, a.y + (b.y - a.y) * s / steps, 0.7);
    }
    if (poly.size() < 3) return;
    double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
    for (const NavPoint& p : poly) {
        x0 = std::min(x0, p.x); x1 = std::max(x1, p.x);
        y0 = std::min(y0, p.y); y1 = std::max(y1, p.y);
    }
    for (double y = y0; y <= y1; y += g_grid.cell * 0.5)
        for (double x = x0; x <= x1; x += g_grid.cell * 0.5) {
            bool in = false;  // even-odd rule
            for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
                if (((poly[i].y > y) != (poly[j].y > y)) &&
                    x < (poly[j].x - poly[i].x) * (y - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x)
                    in = !in;
            int r, c;
            if (in && CellOf(x, y, r, c)) arr[r * g_grid.cols + c] = 1;
        }
}

// Doors, gates and barriers that stand closed and cannot be opened by the walk.
void GatherBlockers() {
    g_blockers.clear();
    std::vector<RawObject> objs;
    EnumObjects(objs, 8000);
    std::wstring seen;
    for (const RawObject& o : objs) {
        if (o.cls != "CCPlaceable" || !o.posOk || !o.inPlay) continue;
        // A door of another room of this area list stands at the same local coordinates
        // (tester log 2026-12-06: in Kaitlyn's house the windmill's dungeon door 20156
        // "blocked" the way out). Same test as the scanner's OtherRoomEntry.
        if (g_heroArea && g_heroArea != 0xFFFFFFFFu && o.area && o.area != 0xFFFFFFFFu && o.area != g_heroArea)
            continue;
        if (FloorHatch(o)) continue;  // walked over, shut or open (tester log 2026-12-07)
        if (WalkThroughBarrier(o)) continue;  // only light (tester log 2026-12-19)
        double half = DoorHalfWidth(o);
        if (half <= 0 && (DoorWords(o.tag) || DoorWords(o.name))) half = 1.6;
        if (half <= 0) continue;
        bool open = o.act0 == 2 || o.act1 == 2;            // its action is Close
        bool canOpen = o.usable && (o.act0 == 1 || o.act1 == 1);
        bool exit = o.usable && (o.act0 == 15 || o.act1 == 15);  // a usable area transition
        bool broken = DoorBroken(o);
        bool pass = open || canOpen || exit || broken;
        wchar_t line[96];
        swprintf_s(line, L" %u:%u:%u/%u:%d%ls", o.id, (unsigned)o.appearance, (unsigned)o.act0, (unsigned)o.act1,
                   (int)o.usable, broken ? L":broken" : pass ? L":pass" : L":SHUT");
        seen += line;
        if (pass) continue;
        NavBlocker b;
        b.id = o.id;
        b.name = o.name;
        b.tag = o.tag;
        b.x = o.x;
        b.y = o.y;
        b.half = half;
        g_blockers.push_back(b);
    }
    // Every door the navigation weighed (id:appearance:actions:usable:verdict), logged
    // when it changes, so a test shows why a way was shut or free.
    static std::wstring s_last;
    if (seen != s_last) {
        s_last = seen;
        LogLine(L"nav doors:" + seen);
    }
}

bool LoadGrid(double px, double py) {
    DWORD now = GetTickCount();
    if (!g_grid.cells.empty() && (int)(now - g_gridAt) < (int)kGridMs && (int)(now - g_gridAt) >= 0) {
        int r, c;
        if (CellOf(px, py, r, c)) return true;
    }
    NavGrid g;
    if (!ReadNavGrid(px, py, g)) return false;
    if (g.src != g_grid.src) g_learned.clear();  // another area
    g_grid = std::move(g);
    g_gridAt = now;
    g_block.assign(g_grid.cells.size(), 0);
    GatherBlockers();
    for (const NavBlocker& b : g_blockers) MarkDisc(b.x, b.y, b.half);
    for (const NavBlocker& b : g_learned) MarkDisc(b.x, b.y, b.half);
    for (const NavBlocker& b : g_closed) MarkDisc(b.x, b.y, b.half);
    if (g_wallsClosed)
        for (const auto& w : g_walls) MarkWallIn(g_block, w);
    g_start = -1;  // blockers may have changed: search again
    if (g_seenSrc != g_grid.src) {
        double w = g_grid.cols * g_grid.cell, h = g_grid.rows * g_grid.cell;
        g_seenCols = (int)std::ceil(w / kSeenBin) + 1;
        g_seenRows = (int)std::ceil(h / kSeenBin) + 1;
        g_seen.assign((size_t)g_seenCols * g_seenRows, 0);
        g_seenSrc = g_grid.src;
    }
    return true;
}

int NearestOpen(double x, double y, double range) {
    int r0, c0;
    CellOf(x, y, r0, c0);
    int n = (int)std::ceil(range / g_grid.cell);
    int best = -1;
    double bd = 1e9;
    for (int r = r0 - n; r <= r0 + n; ++r)
        for (int c = c0 - n; c <= c0 + n; ++c) {
            if (r < 0 || c < 0 || r >= g_grid.rows || c >= g_grid.cols) continue;
            int i = r * g_grid.cols + c;
            if (!Open(i)) continue;
            double d = std::hypot((double)(r - r0), (double)(c - c0));
            if (d < bd) { bd = d; best = i; }
        }
    return best;
}

// Dijkstra from the start cell over the whole grid (cached until the grid is re-read).
bool Search(double px, double py) {
    if (!LoadGrid(px, py)) {
        g_info = L"nav: no grid holds the hero";
        return false;
    }
    int s = NearestOpen(px, py, kStartSearch);
    if (s < 0) {
        // Tester log 2026-12-07 logged this as "no grid": the hero stood where the
        // chosen grid has no ground within 3 m (that grid was another room's).
        g_info = L"nav: no free cell within 3 m of the hero on the chosen grid";
        return false;
    }
    if (s == g_start && g_searchSrc == g_grid.src) return true;
    size_t n = g_grid.cells.size();
    g_cost.assign(n, INT_MAX);
    g_parent.assign(n, -1);
    using QE = std::pair<int, int>;
    std::priority_queue<QE, std::vector<QE>, std::greater<QE>> q;
    g_cost[s] = 0;
    q.push({0, s});
    const int cols = g_grid.cols, rows = g_grid.rows;
    static const int dr[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dc[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    while (!q.empty()) {
        auto [cst, i] = q.top();
        q.pop();
        if (cst != g_cost[i]) continue;
        int r = i / cols, c = i % cols;
        for (int k = 0; k < 8; ++k) {
            int r2 = r + dr[k], c2 = c + dc[k];
            if (r2 < 0 || c2 < 0 || r2 >= rows || c2 >= cols) continue;
            int j = r2 * cols + c2;
            if (!Step(i, j)) continue;
            if (k >= 4 && !(Step(i, r2 * cols + c) && Step(i, r * cols + c2))) continue;  // no corner cutting
            int nc = cst + (k < 4 ? 10 : 14);
            if (nc < g_cost[j]) {
                g_cost[j] = nc;
                g_parent[j] = i;
                q.push({nc, j});
            }
        }
    }
    g_start = s;
    g_searchSrc = g_grid.src;
    g_searchAt = GetTickCount();
    return true;
}

// The reached cell closest to the target within range (then the cheaper one).
int Goal(double tx, double ty, double range) {
    int r0, c0;
    CellOf(tx, ty, r0, c0);
    int n = (int)std::ceil(range / g_grid.cell);
    int best = -1;
    double bs = 1e18;
    for (int r = r0 - n; r <= r0 + n; ++r)
        for (int c = c0 - n; c <= c0 + n; ++c) {
            if (r < 0 || c < 0 || r >= g_grid.rows || c >= g_grid.cols) continue;
            int i = r * g_grid.cols + c;
            if (g_cost[i] == INT_MAX) continue;
            double d = std::hypot((double)(r - r0), (double)(c - c0)) * g_grid.cell;
            if (d > range) continue;
            double score = d * 1000.0 + g_cost[i];
            if (score < bs) { bs = score; best = i; }
        }
    return best;
}

double RangeFor(double tx, double ty, unsigned excludeId) {
    double range = kGoalRange;
    for (const NavBlocker& b : g_blockers)
        if (b.id == excludeId || std::hypot(b.x - tx, b.y - ty) < 0.5) range = std::max(range, b.half + 1.5);
    return range;
}

// Straight line between two cells: every cell on it open and every step allowed.
bool Line(int a, int b) {
    int r0 = a / g_grid.cols, c0 = a % g_grid.cols, r1 = b / g_grid.cols, c1 = b % g_grid.cols;
    int dr = std::abs(r1 - r0), dc = std::abs(c1 - c0), sr = r0 < r1 ? 1 : -1, sc = c0 < c1 ? 1 : -1;
    int err = dc - dr, r = r0, c = c0, prev = a;
    while (r != r1 || c != c1) {
        int e2 = 2 * err;
        // Supercover: a diagonal move checks both neighbours.
        if (e2 > -dr && e2 < dc) {
            int i1 = r * g_grid.cols + (c + sc), i2 = (r + sr) * g_grid.cols + c;
            if (!Step(prev, i1) || !Step(prev, i2)) return false;
        }
        if (e2 > -dr) { err -= dr; c += sc; }
        if (e2 < dc) { err += dc; r += sr; }
        int i = r * g_grid.cols + c;
        if (!Step(prev, i)) return false;
        prev = i;
    }
    return true;
}

std::wstring Num(double v) {
    wchar_t b[32];
    swprintf_s(b, L"%.1f", v);
    return b;
}

}  // namespace

NavResult NavRoute(double px, double py, double tx, double ty, unsigned excludeId, std::vector<NavPoint>& legs,
                   double* pathMetres) {
    legs.clear();
    if (!Search(px, py)) return NavResult::NoGrid;
    int goal = Goal(tx, ty, RangeFor(tx, ty, excludeId));
    if (goal < 0) {
        g_info = L"nav: unreachable " + Num(tx) + L" " + Num(ty) + L" from " + Num(px) + L" " + Num(py) + L", " +
                 std::to_wstring(g_blockers.size()) + L" blockers, " + std::to_wstring(g_learned.size()) + L" learned";
        return NavResult::Unreachable;
    }
    if (pathMetres) *pathMetres = Metres(g_cost[goal]);
    std::vector<int> cells;
    for (int i = goal; i >= 0; i = g_parent[i]) cells.push_back(i);
    std::reverse(cells.begin(), cells.end());
    // Greedy straightening: from each corner, the farthest cell in a clear line.
    size_t at = 0;
    while (at + 1 < cells.size()) {
        size_t farthest = at + 1;
        for (size_t k = cells.size() - 1; k > at + 1; --k) {
            NavPoint a = Centre(cells[at]), b = Centre(cells[k]);
            if (std::hypot(a.x - b.x, a.y - b.y) > kLegMax) continue;
            if (Line(cells[at], cells[k])) { farthest = k; break; }
        }
        legs.push_back(Centre(cells[farthest]));
        at = farthest;
    }
    g_info = L"nav: route " + std::to_wstring(legs.size()) + L" legs, " + Num(Metres(g_cost[goal])) + L" m, " +
             std::to_wstring(g_blockers.size()) + L" blockers, " + std::to_wstring(g_learned.size()) + L" learned:";
    for (const NavPoint& p : legs) g_info += L" (" + Num(p.x) + L"," + Num(p.y) + L")";
    return NavResult::Ok;
}

int NavReachable(double px, double py, double tx, double ty, unsigned excludeId) {
    if (!Search(px, py)) return -1;
    return Goal(tx, ty, RangeFor(tx, ty, excludeId)) >= 0 ? 1 : 0;
}

double NavPathMetres(double px, double py, double tx, double ty, unsigned excludeId) {
    if (!Search(px, py)) return -1;
    int goal = Goal(tx, ty, RangeFor(tx, ty, excludeId));
    return goal < 0 ? -1 : Metres(g_cost[goal]);
}

std::vector<NavBlocker> NavBorderBlockers(double px, double py) {
    std::vector<NavBlocker> out;
    if (!Search(px, py)) return out;
    std::vector<NavBlocker> all = g_blockers;
    all.insert(all.end(), g_learned.begin(), g_learned.end());
    all.insert(all.end(), g_closed.begin(), g_closed.end());
    for (const NavBlocker& b : all) {
        // A reached cell just outside the disc: the blocker borders the region.
        int r0, c0;
        CellOf(b.x, b.y, r0, c0);
        int n = (int)std::ceil((b.half + 1.0) / g_grid.cell);
        bool touches = false;
        for (int r = r0 - n; r <= r0 + n && !touches; ++r)
            for (int c = c0 - n; c <= c0 + n && !touches; ++c)
                if (r >= 0 && c >= 0 && r < g_grid.rows && c < g_grid.cols && g_cost[r * g_grid.cols + c] != INT_MAX)
                    touches = true;
        if (touches) out.push_back(b);
    }
    std::sort(out.begin(), out.end(), [&](const NavBlocker& a, const NavBlocker& b) {
        return std::hypot(a.x - px, a.y - py) < std::hypot(b.x - px, b.y - py);
    });
    return out;
}

void NavLearnBlock(double x, double y, double half) {
    NavBlocker b;
    b.x = x;
    b.y = y;
    b.half = half;
    b.learned = true;
    g_learned.push_back(b);
    g_gridAt = 0;  // re-mark on the next search
    LogLine(L"nav: learned block at " + Num(x) + L" " + Num(y) + L" r " + Num(half));
}

void NavMarkVisited(double x, double y) {
    if (g_seen.empty() || g_grid.cells.empty()) return;
    double bx0 = g_grid.ox, by0 = g_grid.oy;
    int n = (int)std::ceil(kSeenRadius / kSeenBin);
    int cr = (int)((y - by0) / kSeenBin), cc = (int)((x - bx0) / kSeenBin);
    for (int r = cr - n; r <= cr + n; ++r)
        for (int c = cc - n; c <= cc + n; ++c) {
            if (r < 0 || c < 0 || r >= g_seenRows || c >= g_seenCols) continue;
            double dx = (c + 0.5) * kSeenBin + bx0 - x, dy = (r + 0.5) * kSeenBin + by0 - y;
            if (dx * dx + dy * dy <= kSeenRadius * kSeenRadius) g_seen[r * g_seenCols + c] = 1;
        }
}

bool NavFrontier(double px, double py, double minMetres, NavPoint& out, double* pathMetres) {
    if (!Search(px, py) || g_seen.empty()) return false;
    int best = -1;
    for (size_t i = 0; i < g_cost.size(); ++i) {
        if (g_cost[i] == INT_MAX || Metres(g_cost[i]) < minMetres) continue;
        if (best >= 0 && g_cost[i] >= g_cost[best]) continue;
        NavPoint p = Centre((int)i);
        int r = (int)((p.y - g_grid.oy) / kSeenBin), c = (int)((p.x - g_grid.ox) / kSeenBin);
        if (r < 0 || c < 0 || r >= g_seenRows || c >= g_seenCols || g_seen[r * g_seenCols + c]) continue;
        // Away from walls: a cell whose neighbours are all open.
        int rr = (int)i / g_grid.cols, cc = (int)i % g_grid.cols;
        bool clear = rr > 0 && cc > 0 && rr + 1 < g_grid.rows && cc + 1 < g_grid.cols;
        for (int d = -1; d <= 1 && clear; ++d)
            for (int e = -1; e <= 1 && clear; ++e) clear = Open((rr + d) * g_grid.cols + cc + e);
        if (clear) best = (int)i;
    }
    if (best < 0) return false;
    out = Centre(best);
    if (pathMetres) *pathMetres = Metres(g_cost[best]);
    return true;
}

void NavResetArea() {
    g_learned.clear();
    g_seen.clear();
    g_seenSrc = nullptr;
    g_grid = NavGrid();
    g_start = -1;
}

std::wstring NavLastInfo() { return g_info; }

void NavSetExtra(const std::vector<std::vector<NavPoint>>& walls, bool wallsClosed,
                 const std::vector<NavBlocker>& closed) {
    g_walls = walls;
    g_wallsClosed = wallsClosed;
    g_closed = closed;
    g_gridAt = 0;  // re-mark on the next search
}

namespace {
std::wstring g_dumpDir;
std::vector<std::wstring>* g_diagSink = nullptr;

// The planner's input as a file (navplan.bin in the mod folder) for an offline re-run
// with the same code (scratch plandump.cpp): grid, the mod's closures, the
// passages, the fire walls.
void NavDumpPlan(double px, double py, double tx, double ty, unsigned excludeId,
                 const std::vector<NavPassage>& passages, int have) {
    if (g_dumpDir.empty()) return;
    std::wstring path = g_dumpDir + L"\\navplan.bin";
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    std::string buf("NPD1");
    auto put = [&](const void* p, size_t n) { buf.append((const char*)p, n); };
    auto putI = [&](int v) { put(&v, 4); };
    auto putD = [&](double v) { put(&v, 8); };
    put(&g_grid.ox, 4); put(&g_grid.oy, 4); put(&g_grid.cell, 4); put(&g_grid.off, 4);
    putI(g_grid.cols); putI(g_grid.rows);
    size_t n = g_grid.cells.size();
    put(g_grid.cells.data(), n);
    put(g_grid.heights.data(), n * sizeof(short));
    put(g_block.data(), n);
    putD(px); putD(py); putD(tx); putD(ty);
    putI(have); putI((int)excludeId);
    putI((int)passages.size());
    for (const NavPassage& p : passages) {
        putI((int)p.id); putI(p.need);
        putD(p.at.x); putD(p.at.y); putD(p.to.x); putD(p.to.y);
        putI(p.jump ? 1 : 0); putD(p.half); putI(p.wall); putI(p.toWall);
    }
    putI((int)g_walls.size());
    for (const auto& w : g_walls) {
        putI((int)w.size());
        for (const NavPoint& q : w) { putD(q.x); putD(q.y); }
    }
    DWORD wr = 0;
    WriteFile(h, buf.data(), (DWORD)buf.size(), &wr, nullptr);
    CloseHandle(h);
    LogLine(L"plan diag: planner input saved to " + path + L" (" + std::to_wstring(buf.size()) + L" bytes)");
}
}  // namespace

void NavSetDumpDir(const std::wstring& dir) { g_dumpDir = dir; }
void NavCaptureDiag(std::vector<std::wstring>* sink) { g_diagSink = sink; }
const void* NavGridSrc() { return g_grid.src; }

bool NavPlan(double px, double py, double tx, double ty, unsigned excludeId,
             const std::vector<NavPassage>& passages, int have, std::vector<NavStep>& chain,
             NavPoint* closest, double nearMax) {
    chain.clear();
    if (closest) closest->x = closest->y = NAN;
    if (!LoadGrid(px, py)) {
        g_info = L"plan: no grid";
        return false;
    }
    const int cols = g_grid.cols, rows = g_grid.rows;
    const size_t n = g_grid.cells.size();
    // The planning grid: what the walk sees (fire walls closed unless the party wears
    // the fire form), plus every in-place passage closed.
    std::vector<unsigned char> blk = g_block;
    for (const NavPassage& p : passages)
        if (!p.jump && p.wall < 0) MarkDiscIn(blk, p.at.x, p.at.y, std::max(p.half, 1.0));
    auto open = [&](int i) { return Terrain(i) < 8 && !blk[i]; };
    // Regions: cells joined by allowed steps.
    std::vector<int> comp(n, -1);
    int ncomp = 0;
    static const int dr[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dc[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    std::vector<int> stack;
    for (size_t s = 0; s < n; ++s) {
        if (comp[s] >= 0 || !open((int)s)) continue;
        comp[s] = ncomp;
        stack.assign(1, (int)s);
        while (!stack.empty()) {
            int i = stack.back();
            stack.pop_back();
            int r = i / cols, c = i % cols;
            for (int k = 0; k < 8; ++k) {
                int r2 = r + dr[k], c2 = c + dc[k];
                if (r2 < 0 || c2 < 0 || r2 >= rows || c2 >= cols) continue;
                int j = r2 * cols + c2;
                if (comp[j] >= 0 || !open(j) || Terrain(i) >= 9) continue;
                if (std::abs((int)g_grid.heights[i] - (int)g_grid.heights[j]) > kStepMax) continue;
                if (k >= 4 && !(open(r2 * cols + c) && open(r * cols + c2))) continue;
                comp[j] = ncomp;
                stack.push_back(j);
            }
        }
        ++ncomp;
    }
    // The region of the nearest open cell within range of a point (-1 none).
    auto regionAt = [&](double x, double y, double range) {
        int r0, c0;
        if (!CellOf(x, y, r0, c0)) return -1;
        int m = (int)std::ceil(range / g_grid.cell), best = -1;
        double bd = 1e9;
        for (int r = r0 - m; r <= r0 + m; ++r)
            for (int c = c0 - m; c <= c0 + m; ++c) {
                if (r < 0 || c < 0 || r >= rows || c >= cols) continue;
                int i = r * cols + c;
                if (comp[i] < 0) continue;
                double d = std::hypot((double)(r - r0), (double)(c - c0));
                if (d < bd) { bd = d; best = comp[i]; }
            }
        return best;
    };
    int start = regionAt(px, py, kStartSearch);
    if (start < 0) {
        g_info = L"plan: no free cell near the hero";
        return false;
    }
    std::vector<char> goal(ncomp, 0);
    {
        double range = RangeFor(tx, ty, excludeId);
        int r0, c0;
        CellOf(tx, ty, r0, c0);
        int m = (int)std::ceil(range / g_grid.cell);
        for (int r = r0 - m; r <= r0 + m; ++r)
            for (int c = c0 - m; c <= c0 + m; ++c) {
                if (r < 0 || c < 0 || r >= rows || c >= cols) continue;
                int i = r * cols + c;
                if (comp[i] >= 0 && std::hypot((double)(r - r0), (double)(c - c0)) * g_grid.cell <= range) goal[comp[i]] = 1;
            }
    }
    // The sides of every in-place passage: region -> the cell of it nearest the passage.
    std::vector<std::vector<std::pair<int, int>>> sides(passages.size());
    for (size_t k = 0; k < passages.size(); ++k) {
        const NavPassage& p = passages[k];
        if (p.jump) continue;
        std::vector<NavPoint> probe;
        double reach = 1.5;
        if (p.wall >= 0 && p.wall < (int)g_walls.size()) {
            const auto& poly = g_walls[p.wall];
            for (size_t i = 0; i < poly.size(); ++i) {
                const NavPoint& a = poly[i];
                const NavPoint& b = poly[(i + 1) % poly.size()];
                int steps = std::max(1, (int)std::ceil(std::hypot(b.x - a.x, b.y - a.y) / 1.0));
                for (int s = 0; s <= steps; ++s) probe.push_back({a.x + (b.x - a.x) * s / steps, a.y + (b.y - a.y) * s / steps});
            }
            reach = 1.6;
        } else {
            probe.push_back(p.at);
            reach = std::max(p.half, 1.0) + 1.6;
        }
        std::vector<int> bestCell(ncomp, -1);
        std::vector<double> bestD(ncomp, 1e9);
        for (const NavPoint& q : probe) {
            int r0, c0;
            if (!CellOf(q.x, q.y, r0, c0)) continue;
            int m = (int)std::ceil(reach / g_grid.cell);
            for (int r = r0 - m; r <= r0 + m; ++r)
                for (int c = c0 - m; c <= c0 + m; ++c) {
                    if (r < 0 || c < 0 || r >= rows || c >= cols) continue;
                    int i = r * cols + c;
                    if (comp[i] < 0) continue;
                    double d = std::hypot((double)(r - r0), (double)(c - c0)) * g_grid.cell;
                    if (d > reach) continue;
                    // The side's cell nearest the passage's middle (a wall's centroid).
                    NavPoint ci = Centre(i);
                    double score = std::hypot(ci.x - p.at.x, ci.y - p.at.y);
                    if (score < bestD[comp[i]]) { bestD[comp[i]] = score; bestCell[comp[i]] = i; }
                }
        }
        for (int c = 0; c < ncomp; ++c)
            if (bestCell[c] >= 0) sides[k].push_back({c, bestCell[c]});
    }
    std::vector<int> jumpFrom(passages.size(), -1), jumpTo(passages.size(), -1);
    // Every region with ground within 3 m of a jump's object can use it, not only the
    // nearest cell's (Raw Fade 2026-11-26: the portal at (68.0,135.3) had a pocket of a few
    // cells beside it as its nearest region, and the hero's region never reached it).
    std::vector<std::vector<int>> jumpFroms(passages.size());
    auto regionsNear = [&](double x, double y, double range) {
        std::vector<int> out;
        int r0, c0;
        if (!CellOf(x, y, r0, c0)) return out;
        int m = (int)std::ceil(range / g_grid.cell);
        for (int r = r0 - m; r <= r0 + m; ++r)
            for (int c = c0 - m; c <= c0 + m; ++c) {
                if (r < 0 || c < 0 || r >= rows || c >= cols) continue;
                int i = r * cols + c;
                if (comp[i] < 0 || std::hypot((double)(r - r0), (double)(c - c0)) * g_grid.cell > range) continue;
                if (std::find(out.begin(), out.end(), comp[i]) == out.end()) out.push_back(comp[i]);
            }
        return out;
    };
    std::vector<int> wallPassage(g_walls.size(), -1);  // wall index -> its passage
    for (size_t k = 0; k < passages.size(); ++k)
        if (!passages[k].jump && passages[k].wall >= 0 && passages[k].wall < (int)g_walls.size())
            wallPassage[passages[k].wall] = (int)k;
    for (size_t k = 0; k < passages.size(); ++k)
        if (passages[k].jump) {
            jumpFrom[k] = regionAt(passages[k].at.x, passages[k].at.y, 3.0);
            jumpFroms[k] = regionsNear(passages[k].at.x, passages[k].at.y, 3.0);
            jumpTo[k] = regionAt(passages[k].to.x, passages[k].to.y, 3.0);
        }
    // Breadth first over regions: fewest passages.
    struct Prev { int from = -1, passage = -1; NavPoint enter; };
    std::vector<Prev> prev(ncomp);
    std::vector<char> seen(ncomp, 0);
    std::vector<int> queue{start};
    seen[start] = 1;
    int reached = goal[start] ? start : -1;
    for (size_t qi = 0; qi < queue.size() && reached < 0; ++qi) {
        int c = queue[qi];
        for (size_t k = 0; k < passages.size() && reached < 0; ++k) {
            const NavPassage& p = passages[k];
            if (p.need & ~have) continue;
            auto go = [&](int to, NavPoint enter) {
                if (to < 0 || seen[to]) return;
                seen[to] = 1;
                prev[to] = {c, (int)k, enter};
                queue.push_back(to);
                if (goal[to]) reached = to;
            };
            if (p.jump) {
                if (std::find(jumpFroms[k].begin(), jumpFroms[k].end(), c) == jumpFroms[k].end()) continue;
                go(jumpTo[k], p.at);
                // Landing inside a fire wall (worn fire form, p.need has it): every side
                // of that wall is reached from the landing.
                int wp = p.toWall >= 0 && p.toWall < (int)wallPassage.size() ? wallPassage[p.toWall] : -1;
                if (wp >= 0)
                    for (auto& s : sides[wp]) go(s.first, p.at);
            } else {
                int mine = -1;
                for (auto& s : sides[k])
                    if (s.first == c) mine = s.second;
                if (mine < 0) continue;
                for (auto& s : sides[k])
                    if (s.first != c) go(s.first, Centre(mine));
            }
        }
    }
    bool partial = false;
    NavPoint nearPt;
    if (reached < 0 && closest) {
        // The reachable cell closest to the target in a straight line.
        int best = -1;
        double bd = nearMax;
        for (size_t i = 0; i < n; ++i) {
            if (comp[i] < 0 || !seen[comp[i]]) continue;
            NavPoint q = Centre((int)i);
            double d = std::hypot(q.x - tx, q.y - ty);
            if (d < bd) { bd = d; best = (int)i; }
        }
        if (best >= 0) {
            reached = comp[best];
            nearPt = Centre(best);
            partial = true;
        }
    }
    if (reached < 0) {
        g_info = L"plan: no chain from region " + std::to_wstring(start) + L" of " + std::to_wstring(ncomp) +
                 L", forms " + std::to_wstring(have) + L", " + std::to_wstring(passages.size()) + L" passages";
        // The last resort failed too: log the region graph once per situation, so a test
        // shows which link is missing (Templar's Nightmare, 2026-11-25).
        if (closest || g_diagSink) {
            static std::vector<std::wstring> s_done;
            std::wstring key = std::to_wstring((size_t)g_grid.src) + L"|" + std::to_wstring(start) + L"|" +
                               std::to_wstring(have) + L"|" + std::to_wstring(passages.size()) + L"|" +
                               std::to_wstring((int)tx) + L"," + std::to_wstring((int)ty);
            if (g_diagSink || std::find(s_done.begin(), s_done.end(), key) == s_done.end()) {
                if (!g_diagSink) s_done.push_back(key);
                std::vector<std::wstring> lines;
                int tr, tc;
                bool tin = CellOf(tx, ty, tr, tc);
                std::wstring s = L"plan diag: grid origin (" + Num(g_grid.ox) + L"," + Num(g_grid.oy) + L") " +
                                 std::to_wstring(cols) + L"x" + std::to_wstring(rows) + L" cell " + Num(g_grid.cell) +
                                 L", extent x " + Num(g_grid.ox) + L".." + Num(g_grid.ox + cols * g_grid.cell) + L" y " +
                                 Num(g_grid.oy) + L".." + Num(g_grid.oy + rows * g_grid.cell) + L"; hero (" + Num(px) +
                                 L"," + Num(py) + L") region " + std::to_wstring(start) + L"; target (" + Num(tx) + L"," +
                                 Num(ty) + L") " + (tin ? L"in grid" : L"OUTSIDE the grid") + L"; goal regions:";
                for (int c = 0; c < ncomp; ++c)
                    if (goal[c]) s += L" " + std::to_wstring(c);
                s += L"; reached:";
                for (int c = 0; c < ncomp; ++c)
                    if (seen[c]) s += L" " + std::to_wstring(c);
                lines.push_back(s);
                std::vector<int> cnt(ncomp, 0);
                std::vector<double> x0(ncomp, 1e9), x1(ncomp, -1e9), y0(ncomp, 1e9), y1(ncomp, -1e9);
                for (size_t i = 0; i < n; ++i) {
                    int c = comp[i];
                    if (c < 0) continue;
                    ++cnt[c];
                    NavPoint q = Centre((int)i);
                    x0[c] = std::min(x0[c], q.x); x1[c] = std::max(x1[c], q.x);
                    y0[c] = std::min(y0[c], q.y); y1[c] = std::max(y1[c], q.y);
                }
                for (int c = 0; c < ncomp; ++c)
                    lines.push_back(L"plan diag region " + std::to_wstring(c) + L": " + std::to_wstring(cnt[c]) +
                                    L" cells, x " + Num(x0[c]) + L".." + Num(x1[c]) + L" y " + Num(y0[c]) + L".." +
                                    Num(y1[c]));
                for (size_t k = 0; k < passages.size(); ++k) {
                    const NavPassage& p = passages[k];
                    std::wstring l = L"plan diag passage " + std::to_wstring(k) + L" id " + std::to_wstring(p.id) +
                                     L" need " + std::to_wstring(p.need) + L" at (" + Num(p.at.x) + L"," + Num(p.at.y) +
                                     L")";
                    if (p.jump) {
                        l += L" jump to (" + Num(p.to.x) + L"," + Num(p.to.y) + L") regions " +
                             std::to_wstring(jumpFrom[k]) + L" -> " + std::to_wstring(jumpTo[k]);
                        if (jumpFroms[k].size() > 1) {
                            l += L" (usable from";
                            for (int r : jumpFroms[k]) l += L" " + std::to_wstring(r);
                            l += L")";
                        }
                        if (p.toWall >= 0) l += L", lands in wall " + std::to_wstring(p.toWall);
                    } else {
                        l += p.wall >= 0 ? L" wall " + std::to_wstring(p.wall) : L" in place half " + Num(p.half);
                        l += L" sides";
                        for (auto& sd : sides[k]) l += L" " + std::to_wstring(sd.first);
                    }
                    lines.push_back(l);
                }
                if (g_diagSink) g_diagSink->insert(g_diagSink->end(), lines.begin(), lines.end());
                else LogLines(lines);
                NavDumpPlan(px, py, tx, ty, excludeId, passages, have);
            }
        }
        return false;
    }
    if (partial) *closest = nearPt;
    for (int c = reached; c != start; c = prev[c].from) chain.push_back({prev[c].passage, prev[c].enter});
    std::reverse(chain.begin(), chain.end());
    g_info = L"plan: " + std::to_wstring(chain.size()) + L" passages, regions " + std::to_wstring(ncomp) + L", forms " +
             std::to_wstring(have) + (partial ? L", only near (" + Num(nearPt.x) + L"," + Num(nearPt.y) + L")" : L"") + L":";
    for (const NavStep& s : chain)
        g_info += L" " + std::to_wstring(passages[s.passage].id) + L"@(" + Num(s.enter.x) + L"," + Num(s.enter.y) + L")";
    return true;
}
