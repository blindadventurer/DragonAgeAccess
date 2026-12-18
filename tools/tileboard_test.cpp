// Checks core\src\tileboard.h by playing the board of Wilhelm's Cellar. Build: cl /EHsc /std:c++17 /I core\src
#include "tileboard.h"
#include <cstdio>
#include <random>
static int bad = 0;
#define CHECK(x) do { if (!(x)) { ++bad; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static TileBoard New() { TileBoard b; b.way = {6,11,16,17,22,23,18,19,20,25,24,19,18,13,8,9,14,13,18,17,16,11,12,13,18,17}; return b; }
int main() {
    TileBoard b = New();
    for (size_t i = 1; i < b.way.size(); ++i) CHECK(b.Around(b.way[i - 1]).count(b.way[i]));
    for (int c = 1; c <= 25; ++c) CHECK(b.FreeCell(b.Around(c)) == c);
    CHECK(b.FreeCell({1, 7, 11}) == 6);  // the tester's log: plates 50914, 50919, 50925
    std::set<int> all; for (int c = 1; c <= 25; ++c) all.insert(c);
    CHECK(b.FreeCell(all) == 0 && b.FreeCell({}) == 0);
    int cell = 6, n = 0; b.See(cell);
    while (b.Press() && n < 100) { cell = b.Press(); b.See(cell); ++n; }
    CHECK(n == 25 && b.Solved());
    std::mt19937 g(1);  // a player who often presses the wrong plate still gets there
    for (int t = 0; t < 2000; ++t) {
        b = New(); b.See(6); cell = 6;
        for (int k = 0; k < 60 && !b.Solved(); ++k) {
            auto a = b.Around(cell); auto it = a.begin(); std::advance(it, g() % a.size());
            cell = g() % 2 ? *it : b.Press(); CHECK(a.count(cell)); b.See(cell);
        }
        for (n = 0; b.Press() && n < 200; ++n) { CHECK(b.Around(cell).count(b.Press())); cell = b.Press(); b.See(cell); }
        CHECK(b.Solved());
    }
    b = New(); b.See(13); CHECK(b.hist.empty() && !b.Press());            // loaded half way: not known
    b = New(); for (int i = 0; i < 9; ++i) b.See(b.way[i]);
    b.See(6); CHECK(b.hist.size() == 1 && b.Press() == 11);               // loaded from the start
    b.See(22); CHECK(b.OnWay() && b.hist.size() == 5 && b.Press() == 23); // loaded a state seen before
    printf(bad ? "%d failures\n" : "all passed\n", bad); return bad != 0;
}
