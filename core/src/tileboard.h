// A sliding-tile board (rows x cols, one free cell) with a known solution, kept apart from
// the game so tools\tileboard_test.cpp can check it. Cells are numbered from 1, row by row.
// The way is the list of cells the free one passes through; a tile is pressed at the next
// cell of the way and slides into the free one.
#pragma once
#include <cstdlib>
#include <set>
#include <vector>

struct TileBoard {
    int rows = 5, cols = 5;
    std::vector<int> way;   // the free cell along the solution, the starting one first
    std::vector<int> hist;  // the free cell as seen, taken-back moves removed; empty = not known
    std::vector<std::vector<int>> seen;  // earlier histories, to find the place again after a load

    std::set<int> Around(int c) const {
        std::set<int> s;
        int r = (c - 1) / cols, k = (c - 1) % cols;
        if (r > 0) s.insert(c - cols);
        if (r + 1 < rows) s.insert(c + cols);
        if (k > 0) s.insert(c - 1);
        if (k + 1 < cols) s.insert(c + 1);
        return s;
    }
    // The free cell when exactly the tiles around one cell can be pressed, else 0.
    int FreeCell(const std::set<int>& movable) const {
        int found = 0;
        for (int c = 1; c <= rows * cols; ++c)
            if (Around(c) == movable) {
                if (found) return 0;
                found = c;
            }
        return found;
    }
    // Takes the free cell seen now. True when the state changed.
    bool See(int cell) {
        if (!hist.empty() && hist.back() == cell) return false;
        if (!hist.empty() && Around(hist.back()).count(cell)) {
            if (hist.size() > 1 && hist[hist.size() - 2] == cell) hist.pop_back();
            else hist.push_back(cell);
            seen.push_back(hist);
            return true;
        }
        // First sight or a jump (a save was loaded): the start, or the last state like it.
        std::vector<int> h;
        if (cell == way[0]) h = {cell};
        else
            for (size_t i = seen.size(); i-- > 0 && h.empty();)
                if (seen[i].back() == cell) h = seen[i];
        bool changed = h != hist;
        hist = h;
        return changed;
    }
    bool OnWay() const {
        if (hist.empty() || hist.size() > way.size()) return false;
        for (size_t i = 0; i < hist.size(); ++i)
            if (hist[i] != way[i]) return false;
        return true;
    }
    bool Solved() const { return OnWay() && hist.size() == way.size(); }
    // The cell whose tile to press now: the next of the way, or back after a wrong move; 0 none.
    int Press() const {
        if (hist.empty() || Solved()) return 0;
        if (OnWay()) return way[hist.size()];
        return hist.size() > 1 ? hist[hist.size() - 2] : 0;
    }
};
