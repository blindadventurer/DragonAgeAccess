#pragma once
#include <string>
#include <vector>

// Navigation over the game's own path grid (Origins: proven 2026-11-24, see
// games\dao\NOTEBOOK.md, Path grid). The game plans its walks on this grid but does
// not mark closed doors and invisible barriers whole, so a walk can head for a door
// locked for good and stop there. The mod closes such objects itself, searches the
// way on the grid and walks it leg by leg.

// ---- per game (games\<game>\src\navgrid.cpp)

// A copy of the grid of the area the point (x, y) stands in.
//   row = (int)((y - off - oy) / cell + 0.5), col = (int)((x - off - ox) / cell + 0.5)
//   cells[row * cols + col] & 0xF: terrain, < 8 walkable, 8 blocked, 9 wall / outside
//   heights: 1/16 m; a step between two cells is allowed up to 0.5 m.
struct NavGrid {
    float ox = 0, oy = 0, cell = 0, off = 0;
    int cols = 0, rows = 0;
    std::vector<unsigned char> cells;
    std::vector<short> heights;
    const void* src = nullptr;  // the game's grid object (changes with the area)
};
// False when this game has no known grid or nothing fits the point. Game thread.
bool ReadNavGrid(double x, double y, NavGrid& g);
// Every grid of the map: "N: *cols x rows x x0..x1 y y0..y1; ..." (* = current). Dev server.
std::wstring NavGridsText(const void* current);
// The game's grid object the point (x, y) stands in (nullptr: none). Two points on
// different grids are in different rooms of one area list (Redcliffe village keeps its
// houses loaded as grids round (0,0)). Cheap: no copy. Game thread.
const void* NavGridAt(double x, double y);

// ---- shared (core\src\nav.cpp)

struct NavPoint { double x = 0, y = 0; };

// What closes the way: a door or barrier the mod treats as a wall.
struct NavBlocker {
    unsigned id = 0;
    std::wstring name, tag;
    double x = 0, y = 0, half = 0;
    bool learned = false;  // a place where a walk stopped for no visible reason
};

// Result of a route search.
enum class NavResult { NoGrid, Ok, Unreachable };

// The way from (px, py) to near (tx, ty), as legs (the last one ends at the target's
// reachable side). excludeId: the target object itself, never a blocker. Game thread.
NavResult NavRoute(double px, double py, double tx, double ty, unsigned excludeId, std::vector<NavPoint>& legs,
                   double* pathMetres);
// Whether (tx, ty) can be reached from (px, py) now: 1 yes, 0 no, -1 unknown.
int NavReachable(double px, double py, double tx, double ty, unsigned excludeId);
// Path length in metres (-1 unknown or unreachable).
double NavPathMetres(double px, double py, double tx, double ty, unsigned excludeId);
// Blockers on the border of the region reachable from (px, py), nearest first.
std::vector<NavBlocker> NavBorderBlockers(double px, double py);
// A walk stopped here for no visible reason: treat a small disc as blocked in this area.
void NavLearnBlock(double x, double y, double half);
// The hero was here (marks the explored map of this area).
void NavMarkVisited(double x, double y);
// The nearest reachable place not explored yet, at least minMetres along the way.
bool NavFrontier(double px, double py, double minMetres, NavPoint& out, double* pathMetres);
// A new area: forget learned blocks and the explored map.
void NavResetArea();
// One line for the log about the last search.
std::wstring NavLastInfo();

// ---- closures known from the game files (Origins' Fade, games\dao\data\fade.txt)

// Fire walls the grid does not show (the triggers that burn the party to death) as
// polygons, closed while `wallsClosed`; and objects closed as discs (doors that need a
// form the party does not wear now). Set again whenever they change; empty outside.
void NavSetExtra(const std::vector<std::vector<NavPoint>>& walls, bool wallsClosed,
                 const std::vector<NavBlocker>& closed);

// A way through that the grid cannot see: a jump (mouse hole, spirit door, stairs, Fade
// portal: using the object at `at` puts the party at `to`) or a crossing in place (a
// door that needs a form, a fire wall), whose sides lie round `at`.
struct NavPassage {
    unsigned id = 0;      // the placeable to use (0 for a fire wall)
    int need = 0;         // the form bits it needs (0: none)
    NavPoint at, to;
    bool jump = true;
    double half = 2.0;    // in place: the object's half width
    int wall = -1;        // in place: index into the walls of NavSetExtra
    int toWall = -1;      // jump: it lands inside this fire wall (Templar's Nightmare,
                          // the portal to the fourth hub lands in a burning corridor)
};
struct NavStep {
    int passage = -1;     // index into the passages given
    NavPoint enter;       // where to stand to use or cross it
};
// The passages to use, in order, from (px, py) to near (tx, ty) with the forms in
// `have`, on the grid the walk sees (fire walls closed unless NavSetExtra opened them)
// with every in-place passage closed. True
// with an empty chain: reachable on foot. False: no chain with these forms.
// closest: when given and no chain reaches the target, the chain to the reachable place
// closest to it in a straight line (at most nearMax metres away) is returned instead,
// with *closest set to that place (a goal behind a door only a scene opens); otherwise
// closest->x stays NAN.
bool NavPlan(double px, double py, double tx, double ty, unsigned excludeId,
             const std::vector<NavPassage>& passages, int have, std::vector<NavStep>& chain,
             NavPoint* closest = nullptr, double nearMax = 30.0);
// Where a failed last-resort plan saves its input (navplan.bin) for an offline re-run.
void NavSetDumpDir(const std::wstring& dir);
// The dev server: while set, a failed plan writes its region graph here (every time).
void NavCaptureDiag(std::vector<std::wstring>* sink);
// The grid object the navigation uses now (NavGridsText marks it).
const void* NavGridSrc();
