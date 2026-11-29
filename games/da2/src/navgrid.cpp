// Dragon Age II's path grid (decrypted dump games\da2\work\DragonAge2.dump.exe, capstone,
// read live 2026-11-25 18:48 in the prologue; games\da2\NOTEBOOK.md, Proven facts, Path grid):
//   app = *(0xD54494); P = *(app + 0x148); X = *P (the pathfinder)
//   grid lookup 0x841C50: holder = find(X, area key) (0x77B3A0, a hash map whose list
//     end node is *(X + 0x18); list node +0 next, value at node + 0x10); grid = *holder
//   grid: +0 originX, +4 originY, +0x10 cols, +0x14 rows, +0x18 cell (0.5 m),
//     +0x20 offset (0.25), +0x24 u8 cells, +0x28 s16 heights (1/16 m)
//   PathMap_GetTerrain 0x83BFF0: cells[row * cols + col] & 0xF (9 outside the grid;
//     12 seen for cells outside the walkable ground); WorldToRow 0x83C2E0:
//     (v - off - origin) / cell + 0.5. The same engine code as Origins, other offsets.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <string>
#include <cstdio>
#include "nav.h"

namespace {
constexpr DWORD kAppPtr = 0xD54494;
constexpr DWORD kAppPathfinder = 0x148;
constexpr DWORD kMapEnd = 0x18;
constexpr DWORD kNodeHolder = 0x10;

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
        h.cols = *(const int*)(g + 0x10);
        h.rows = *(const int*)(g + 0x14);
        h.cell = *(const float*)(g + 0x18);
        h.off = *(const float*)(g + 0x20);
        h.cells = *(const unsigned char* const*)(g + 0x24);
        h.heights = *(const short* const*)(g + 0x28);
        return h.cols > 0 && h.rows > 0 && h.cols <= 4096 && h.rows <= 4096 && h.cell > 0.05f && h.cell < 10.0f &&
               h.cells && h.heights && std::isfinite(h.ox) && std::isfinite(h.oy);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Grids of the loaded areas, by the hash map's list (at most cap).
int ListGrids(const unsigned char** out, int cap) {
    __try {
        const unsigned char* app = *(const unsigned char* const*)kAppPtr;
        if (!app) return 0;
        const unsigned char* const* p = *(const unsigned char* const* const*)(app + kAppPathfinder);
        if (!p) return 0;
        const unsigned char* x = *p;
        if (!x) return 0;
        const unsigned char* end = *(const unsigned char* const*)(x + kMapEnd);
        if (!end) return 0;
        int n = 0, steps = 0;
        for (const unsigned char* node = *(const unsigned char* const*)end; node && node != end && steps < 256;
             node = *(const unsigned char* const*)node, ++steps) {
            const unsigned char* holder = *(const unsigned char* const*)(node + kNodeHolder);
            const unsigned char* grid = holder ? *(const unsigned char* const*)holder : nullptr;
            if (grid && n < cap) out[n++] = grid;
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
// Every grid of the map with its extent ("*" the one at best).
std::wstring GridsText(const unsigned char* const* grids, int n, const void* best) {
    std::wstring line = std::to_wstring(n) + L":";
    for (int i = 0; i < n; ++i) {
        GridHdr h;
        if (!ReadHdr(grids[i], h)) continue;
        wchar_t b[160];
        swprintf_s(b, L" %ls%dx%d x %.1f..%.1f y %.1f..%.1f;", grids[i] == best ? L"*" : L"", h.cols, h.rows,
                   h.ox, h.ox + h.cols * h.cell, h.oy, h.oy + h.rows * h.cell);
        line += b;
    }
    return line;
}
}  // namespace

namespace {
// The grid the point (x, y) stands in: one with walkable ground near it, then the
// bigger one. An area list (Redcliffe village and its houses) keeps several grids;
// a point on another grid is in another room.
const unsigned char* PickGrid(const unsigned char* const* grids, int n, double x, double y, GridHdr& bh) {
    const unsigned char* best = nullptr;
    long long bestScore = -1;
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
        if (score > bestScore) {
            bestScore = score;
            best = grids[i];
            bh = h;
        }
    }
    return best;
}
}  // namespace

const void* NavGridAt(double x, double y) {
    const unsigned char* grids[64];
    int n = ListGrids(grids, 64);
    GridHdr h{};
    return PickGrid(grids, n, x, y, h);
}

bool ReadNavGrid(double x, double y, NavGrid& g) {
    const unsigned char* grids[64];
    int n = ListGrids(grids, 64);
    GridHdr bh{};
    const unsigned char* best = PickGrid(grids, n, x, y, bh);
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
    int n = ListGrids(grids, 64);
    return GridsText(grids, n, current);
}
