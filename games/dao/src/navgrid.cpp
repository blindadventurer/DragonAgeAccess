// The game's path grid (DAOrigins.exe, Steamless copy; Ghidra and a live read
// 2026-11-24, games\dao\NOTEBOOK.md, Path grid):
//   pathfinder singleton *(0xC4C0AC) (made by 0xA454D0, size 0xE4)
//   singleton +0: std::map {?, head +4, size +8} of area key -> holder; the grid is
//     [holder] (0xA486A0 looks it up, 0x7E60D0 uses it when a placeable is placed).
//     Node: +0 left, +4 parent, +8 right, +0xC key, +0x10 holder, +0x15 isnil.
//   grid: +0 originX, +4 originY, +0x20 cols, +0x24 rows, +0x30 cell (0.5 m),
//     +0x38 offset (0.25), +0x3C u8 cells, +0x40 s16 heights (1/16 m).
//   PathMap_GetTerrain 0xA49070: cells[row * cols + col] & 0xF (9 outside);
//   PathMap_CanStep 0xA455C0: from terrain < 9 to terrain < 8, height step <= 0.5 m;
//   PathMap_WorldToRow 0xA49410 / ToCol 0xA49440: (v - off - origin) / cell + 0.5.
// Circle Tower level 2: two grids, 218 x 218 (the floor) and 52 x 35.
// The map key is the id of the area object (room) the grid belongs to: the placement
// code 0x7E60D0(placeable, area) looks the grid up with 0xA486A0(key = [area + 0x10],
// the area object's id through 0x53CC40) (capstone over the Steamless exe, 2026-12-07).
// The client object keeps the same id at +0x254 (COMMAND_GETAREA 0x655000), the
// scanner's g_heroArea. An area list (Redcliffe village and its houses) keeps several
// rooms at overlapping coordinates, so the grid is picked by the hero's room first.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <string>
#include "log.h"
#include "nav.h"

namespace scan {
extern unsigned g_heroArea;  // scanner.cpp: the leader's area object, 0 = not known
}

namespace {
constexpr DWORD kPathfinder = 0xC4C0AC;

struct GridHdr {
    float ox, oy;
    int cols, rows;
    float cell, off;
    const unsigned char* cells;
    const short* heights;
};

bool ReadHdr(const unsigned char* g, GridHdr& h) {
    __try {
        h.ox = *(const float*)(g + 0);
        h.oy = *(const float*)(g + 4);
        h.cols = *(const int*)(g + 0x20);
        h.rows = *(const int*)(g + 0x24);
        h.cell = *(const float*)(g + 0x30);
        h.off = *(const float*)(g + 0x38);
        h.cells = *(const unsigned char* const*)(g + 0x3C);
        h.heights = *(const short* const*)(g + 0x40);
        return h.cols > 0 && h.rows > 0 && h.cols <= 4096 && h.rows <= 4096 && h.cell > 0.05f && h.cell < 10.0f &&
               h.cells && h.heights && std::isfinite(h.ox) && std::isfinite(h.oy);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Grids of the map with their keys (area object ids), by an in-order walk (at most 64).
int ListGrids(const unsigned char** out, unsigned* keys, int cap) {
    __try {
        const unsigned char* pf = *(const unsigned char* const*)kPathfinder;
        if (!pf) return 0;
        const unsigned char* m = *(const unsigned char* const*)pf;
        if (!m) return 0;
        const unsigned char* head = *(const unsigned char* const*)(m + 4);
        unsigned size = *(const unsigned*)(m + 8);
        if (!head || size > 4096) return 0;
        // Iterative in-order walk from the root (head->parent).
        const unsigned char* stack[64];
        int sp = 0, n = 0, steps = 0;
        const unsigned char* node = *(const unsigned char* const*)(head + 4);
        while ((node && node != head) || sp > 0) {
            if (++steps > 4 * (int)size + 16) break;
            while (node && node != head && sp < 64) {
                stack[sp++] = node;
                node = *(const unsigned char* const*)node;  // left
            }
            if (!sp) break;
            node = stack[--sp];
            const unsigned char* holder = *(const unsigned char* const*)(node + 0x10);
            const unsigned char* grid = holder ? *(const unsigned char* const*)holder : nullptr;
            if (grid && n < cap) {
                keys[n] = *(const unsigned*)(node + 0xC);
                out[n++] = grid;
            }
            node = *(const unsigned char* const*)(node + 8);  // right
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

bool CopyGrid(const GridHdr& h, NavGrid& g) {
    size_t n = (size_t)h.cols * h.rows;
    g.cells.resize(n);
    g.heights.resize(n);
    __try {
        memcpy(g.cells.data(), h.cells, n);
        memcpy(g.heights.data(), h.heights, n * sizeof(short));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// Every grid of the map with its key and extent ("*" the one at best).
std::wstring GridsText(const unsigned char* const* grids, const unsigned* keys, int n, const void* best) {
    std::wstring line = std::to_wstring(n) + L":";
    for (int i = 0; i < n; ++i) {
        GridHdr h;
        if (!ReadHdr(grids[i], h)) continue;
        wchar_t b[160];
        swprintf_s(b, L" %ls%dx%d key %u x %.1f..%.1f y %.1f..%.1f;", grids[i] == best ? L"*" : L"", h.cols, h.rows,
                   keys[i], h.ox, h.ox + h.cols * h.cell, h.oy, h.oy + h.rows * h.cell);
        line += b;
    }
    return line;
}
// Logged once per chosen grid (an island of the Fade may have several: the planner sees
// only the one the hero stands on).
void LogGrids(const unsigned char* const* grids, const unsigned* keys, int n, const unsigned char* best,
              const wchar_t* how) {
    static const void* s_logged = nullptr;
    if (!best || best == s_logged) return;
    s_logged = best;
    LogLine(L"nav grids (" + std::wstring(how) + L", hero room " + std::to_wstring(scan::g_heroArea) +
            L"): " + GridsText(grids, keys, n, best));
}
}  // namespace

namespace {
// The grid the point (x, y) stands in: one with walkable ground near it, then the
// bigger one. An area list (Redcliffe village and its houses) keeps several grids;
// a point on another grid is in another room. Only a guess where rooms overlap.
const unsigned char* PickGrid(const unsigned char* const* grids, int n, double x, double y, GridHdr& bh) {
    const unsigned char* best = nullptr;
    long long bestCells = -1;
    for (int i = 0; i < n; ++i) {
        GridHdr h;
        if (!ReadHdr(grids[i], h)) continue;
        int row = (int)((y - h.off - h.oy) / h.cell + 0.5), col = (int)((x - h.off - h.ox) / h.cell + 0.5);
        if (row < 0 || col < 0 || row >= h.rows || col >= h.cols) continue;
        // Prefer the grid with walkable ground near the point, then the bigger one.
        bool ground = false;
        __try {
            for (int dr = -2; dr <= 2 && !ground; ++dr)
                for (int dc = -2; dc <= 2 && !ground; ++dc) {
                    int r = row + dr, c = col + dc;
                    if (r >= 0 && c >= 0 && r < h.rows && c < h.cols && (h.cells[r * h.cols + c] & 0xF) < 8) ground = true;
                }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            continue;
        }
        long long score = (ground ? (1LL << 40) : 0) + (long long)h.cols * h.rows;
        if (score > bestCells) {
            bestCells = score;
            best = grids[i];
            bh = h;
        }
    }
    return best;
}

// The grid of the hero's room (key = scan::g_heroArea) when it holds the point.
const unsigned char* RoomGrid(const unsigned char* const* grids, const unsigned* keys, int n, double x, double y,
                              GridHdr& bh) {
    unsigned room = scan::g_heroArea;
    if (!room || room == 0xFFFFFFFFu) return nullptr;
    for (int i = 0; i < n; ++i) {
        GridHdr h;
        if (keys[i] != room || !ReadHdr(grids[i], h)) continue;
        int row = (int)((y - h.off - h.oy) / h.cell + 0.5), col = (int)((x - h.off - h.ox) / h.cell + 0.5);
        if (row < 0 || col < 0 || row >= h.rows || col >= h.cols) return nullptr;
        bh = h;
        return grids[i];
    }
    return nullptr;
}
}  // namespace

const void* NavGridAt(double x, double y) {
    const unsigned char* grids[64];
    unsigned keys[64];
    int n = ListGrids(grids, keys, 64);
    GridHdr h{};
    return PickGrid(grids, n, x, y, h);
}

bool ReadNavGrid(double x, double y, NavGrid& g) {
    const unsigned char* grids[64];
    unsigned keys[64];
    int n = ListGrids(grids, keys, 64);
    GridHdr bh{};
    // The hero's room first (tester log 2026-12-07: in the Redcliffe windmill the
    // biggest grid with ground was another room's, and every route was planned on it).
    const unsigned char* best = RoomGrid(grids, keys, n, x, y, bh);
    const wchar_t* how = L"by room";
    if (!best) {
        best = PickGrid(grids, n, x, y, bh);
        how = L"by position";
    }
    LogGrids(grids, keys, n, best, how);
    if (!best) return false;
    g.ox = bh.ox;
    g.oy = bh.oy;
    g.cols = bh.cols;
    g.rows = bh.rows;
    g.cell = bh.cell;
    g.off = bh.off;
    g.src = best;
    return CopyGrid(bh, g);
}

std::wstring NavGridsText(const void* current) {
    const unsigned char* grids[64];
    unsigned keys[64];
    int n = ListGrids(grids, keys, 64);
    return GridsText(grids, keys, n, current);
}
