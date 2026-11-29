// Live plot flags of Origins (DAOrigins.exe, Steamless copy; Ghidra 2026-11-27, read live
// from outside the game the same night; games\dao\NOTEBOOK.md, Proven facts):
//   Game_GetParty 0x6A2CC0: party = *(*(0xC327EC) + 0xD0) + 0x58
//   PartyPlots = *(party + 0x210): stdext::hash_map<wstring GUID, entry>
//     +8 list head (sentinel node), +0xC count
//   node: +0 next, +8 wstring key (buffer +0xC inline while capacity +0x20 < 8, length
//     +0x1C), +0x24 index, +0x28 resource, +0x2C four dwords of flags 0..127
//     (PlotBits_Test 0x75BC70).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cwctype>
#include "plots.h"

namespace {
constexpr DWORD kGame = 0xC327EC;
constexpr int kMax = 4096;

struct Rec {
    wchar_t key[40];
    unsigned len;
    unsigned w[4];
};
Rec g_recs[kMax];

// Plain memory reads only (no C++ objects here: __try needs a function without unwinding).
int ReadRaw() {
    __try {
        const unsigned char* g = *(const unsigned char* const*)kGame;
        if (!g) return 0;
        const unsigned char* m = *(const unsigned char* const*)(g + 0xD0);
        if (!m) return 0;
        const unsigned char* party = *(const unsigned char* const*)(m + 0x58);
        if (!party) return 0;
        const unsigned char* plots = *(const unsigned char* const*)(party + 0x210);
        if (!plots) return 0;
        const unsigned char* head = *(const unsigned char* const*)(plots + 8);
        unsigned count = *(const unsigned*)(plots + 0xC);
        if (!head || count > 20000) return 0;
        const unsigned char* node = *(const unsigned char* const*)head;
        int n = 0;
        unsigned steps = 0;
        while (node && node != head && steps++ <= count && n < kMax) {
            unsigned len = *(const unsigned*)(node + 0x1C), cap = *(const unsigned*)(node + 0x20);
            const wchar_t* buf = cap < 8 ? (const wchar_t*)(node + 0xC) : *(const wchar_t* const*)(node + 0xC);
            if (buf && len > 0 && len < 40) {
                Rec& r = g_recs[n++];
                r.len = len;
                for (unsigned i = 0; i < len; ++i) r.key[i] = buf[i];
                for (int i = 0; i < 4; ++i) r.w[i] = *(const unsigned*)(node + 0x2C + 4 * i);
            }
            node = *(const unsigned char* const*)node;
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
}  // namespace

bool ReadPlotFlags(std::unordered_map<std::wstring, PlotBits>& out) {
    out.clear();
    int n = ReadRaw();
    if (n <= 0) return false;
    out.reserve(n * 2);
    for (int i = 0; i < n; ++i) {
        std::wstring key(g_recs[i].key, g_recs[i].len);
        for (auto& c : key) c = (wchar_t)towupper(c);
        PlotBits b;
        for (int k = 0; k < 4; ++k) b.w[k] = g_recs[i].w[k];
        out[key] = b;
    }
    return true;
}

// ---- Plot Assist destinations (Ghidra 2026-11-29; games\dao\NOTEBOOK.md, Proven facts):
//   PartyPlots_SetFlag 0x75F7E0, when it sets a flag below 128, walks the flag's .plo assist
//   list (field 13019, count 0x75C920, tag 0x75C980, on/off 0x75CA20) and calls
//   Journal_AddDestination 0x6F6130(tag, plot GUID) or Journal_RemoveDestination 0x6F58E0.
//   The journal: GetJournal 0x5D5810, called by the game with ECX = *(0xC327EC) (0x75F824),
//   returns *(module + 0x490). Journal_Refresh 0x6F20E0 walks the map at journal + 0x118
//   (std::map<wstring tag, vector<wstring GUID>>: +4 head, +8 size; node +0 left, +4 parent,
//   +8 right, +0xC key, +0x28 vector (+4 first, +8 last, elements 0x1C)) and switches on the
//   marker (vtable +0x184, byte +0x259) of every loaded object with that tag. wstring: +4
//   buffer (inline while capacity +0x18 < 8), +0x14 length.
namespace {
constexpr DWORD kGetJournal = 0x5D5810;
typedef const unsigned char* (__thiscall* GetJournalFn)(const void* game);

struct DestRec {
    wchar_t tag[64];
    unsigned len;
    wchar_t plot[4][36];
    unsigned plen[4];
    unsigned np;
};
DestRec g_dest[512];

unsigned ReadWs(const unsigned char* ws, wchar_t* out, unsigned max) {
    unsigned len = *(const unsigned*)(ws + 0x14), cap = *(const unsigned*)(ws + 0x18);
    const wchar_t* buf = cap < 8 ? (const wchar_t*)(ws + 4) : *(const wchar_t* const*)(ws + 4);
    if (!buf || len == 0 || len >= max) return 0;
    for (unsigned i = 0; i < len; ++i) out[i] = buf[i];
    return len;
}

int ReadDestRaw() {
    __try {
        const void* game = *(const void* const*)kGame;
        if (!game) return 0;
        const unsigned char* journal = ((GetJournalFn)kGetJournal)(game);
        if (!journal) return 0;
        const unsigned char* head = *(const unsigned char* const*)(journal + 0x118 + 4);
        unsigned size = *(const unsigned*)(journal + 0x118 + 8);
        if (!head || size > 500) return 0;
        // In-order walk without recursion: the nil leaves are the head itself.
        const unsigned char* stack[64];
        int sp = 0, n = 0;
        const unsigned char* node = *(const unsigned char* const*)(head + 4);  // root
        unsigned guard = 0;
        while ((node && node != head) || sp > 0) {
            if (++guard > 4 * size + 8) break;
            while (node && node != head && sp < 64) {
                stack[sp++] = node;
                node = *(const unsigned char* const*)node;  // left
            }
            node = stack[--sp];
            if (n < 512) {
                DestRec& r = g_dest[n];
                r.len = ReadWs(node + 0xC, r.tag, 64);
                r.np = 0;
                const unsigned char* first = *(const unsigned char* const*)(node + 0x28 + 4);
                const unsigned char* last = *(const unsigned char* const*)(node + 0x28 + 8);
                for (const unsigned char* e = first; e && e < last && r.np < 4; e += 0x1C) {
                    r.plen[r.np] = ReadWs(e, r.plot[r.np], 36);
                    ++r.np;
                }
                if (r.len) ++n;
            }
            node = *(const unsigned char* const*)(node + 8);  // right
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
}  // namespace

bool ReadPlotDestinations(std::vector<PlotDest>& out) {
    out.clear();
    int n = ReadDestRaw();
    if (n < 0) return false;
    for (int i = 0; i < n; ++i) {
        PlotDest d;
        d.tag.assign(g_dest[i].tag, g_dest[i].len);
        for (unsigned k = 0; k < g_dest[i].np; ++k) {
            std::wstring g(g_dest[i].plot[k], g_dest[i].plen[k]);
            for (auto& c : g) c = (wchar_t)towupper(c);
            d.plots.push_back(g);
        }
        out.push_back(d);
    }
    return true;
}
