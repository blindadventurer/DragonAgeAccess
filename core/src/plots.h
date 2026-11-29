#pragma once
#include <string>
#include <unordered_map>
#include <vector>

// Live plot flags: what the game itself remembers of every quest step. Each game reads
// them at its own proven addresses (games\<game>\src\plots.cpp).
// Origins: games\dao\NOTEBOOK.md, Proven facts, Live plot flags.

// Flags 0..127 of one plot as bits. Flags 256 and up ("defined" flags) are computed by
// the plot's script and never stored, so they are unknown here.
struct PlotBits {
    unsigned w[4] = {0, 0, 0, 0};
    bool Has(int flag) const { return flag >= 0 && flag < 128 && (w[flag >> 5] >> (flag & 31) & 1u); }
    bool operator==(const PlotBits& o) const { return w[0] == o.w[0] && w[1] == o.w[1] && w[2] == o.w[2] && w[3] == o.w[3]; }
};

// Every plot the party has: GUID in upper-case hex -> its flags. False when this game
// has no proven reader or the party is not there (menus, loading). Game thread or any
// thread: it only reads memory (guarded).
bool ReadPlotFlags(std::unordered_map<std::wstring, PlotBits>& out);

// The game's own quest targets (Plot Assist), for every area at once: each tag the journal
// keeps as a destination, with the GUIDs (upper-case hex) of the plots that asked for it.
// Origins: games\dao\NOTEBOOK.md, Proven facts, Plot Assist. Game thread only (Origins calls
// one of the game's getters, as the game does). False when this game has no proven reader.
struct PlotDest {
    std::wstring tag;
    std::vector<std::wstring> plots;
};
bool ReadPlotDestinations(std::vector<PlotDest>& out);
