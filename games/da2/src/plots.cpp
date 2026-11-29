// Live plot flags and the journal's quest targets of Dragon Age II (DragonAge2.exe, Steam
// build 0x4f1e9fb5; Ghidra 2026-11-30 on the running-module dump games\da2\work\
// DragonAge2.dump.exe; games\da2\NOTEBOOK.md, Proven facts, Plot flags and quest targets).
// NOT proven in the running game yet: every read is guarded, and a failed read only turns
// the guide off (the callers treat false as "no reader").
//   PartyPlots_SetFlag 0x6D9FA0, called by the SetPlot script command 0x552FE0 with
//   ECX = *(*(*(*(0xD54494) + 0x100) + 0x80) + 0x2B8) = the plot manager.
//   PartyPlots_FindEntry 0x6D5620: the manager holds a hash map at +0xC whose list head is
//   *(manager + 0x28) and size *(manager + 0x2C); list node +0 next, +0x24 the entry:
//   +0 plot index (into manager + 0x90, 0x14 a resource), +4 four dwords of flags 0..127.
//   The node's key is a wstring at +8 (buffer +0xC inline while capacity +0x20 < 8, length
//   +0x1C), as in Origins: HYPOTHESIS until a live read shows plot GUIDs there.
//   Quest targets: SetFlag walks the flag's assist list (count 0x6AE870 = field 13320, tag
//   0x6AE8C0 = 13321, kind 0x6AE9B0 = 13322: 2 add, 0 and 1 remove) and calls
//   Journal_AddDestination 0x68A5B0 on the journal; GetJournal 0x5A6D40, called by the
//   game with ECX = *(0xD54494) (0x6D9FEC), returns *(module + 0x3D4). Journal_Refresh
//   0x667380 walks a std::map at journal + 0x194: head *(journal + 0x1AC), size *(journal +
//   0x1B0); node +0 left, +4 parent, +8 right, +0xC key wstring (the tag), +0x28 value whose
//   GUID vector runs from *(node + 0x34) to *(node + 0x38), 0x1C a wstring; nil byte +0x41.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cwctype>
#include "plots.h"

namespace {
constexpr DWORD kGame = 0xD54494;
constexpr DWORD kGetJournal = 0x5A6D40;
constexpr int kMax = 4096;
typedef const unsigned char* (__thiscall* GetJournalFn)(const void* game);

struct Rec {
    wchar_t key[40];
    unsigned len;
    unsigned w[4];
};
Rec g_recs[kMax];

unsigned ReadWs(const unsigned char* ws, wchar_t* out, unsigned max) {
    unsigned len = *(const unsigned*)(ws + 0x14), cap = *(const unsigned*)(ws + 0x18);
    const wchar_t* buf = cap < 8 ? (const wchar_t*)(ws + 4) : *(const wchar_t* const*)(ws + 4);
    if (!buf || len == 0 || len >= max) return 0;
    for (unsigned i = 0; i < len; ++i) out[i] = buf[i];
    return len;
}

const unsigned char* Ptr(const unsigned char* p, unsigned off) { return *(const unsigned char* const*)(p + off); }

// Plain memory reads only (no C++ objects here: __try needs a function without unwinding).
int ReadRaw() {
    __try {
        const unsigned char* g = *(const unsigned char* const*)kGame;
        if (!g) return 0;
        const unsigned char* a = Ptr(g, 0x100);
        if (!a) return 0;
        const unsigned char* b = Ptr(a, 0x80);
        if (!b) return 0;
        const unsigned char* mgr = Ptr(b, 0x2B8);
        if (!mgr) return 0;
        const unsigned char* head = Ptr(mgr, 0x28);
        unsigned count = *(const unsigned*)(mgr + 0x2C);
        if (!head || count > 20000) return 0;
        const unsigned char* node = Ptr(head, 0);
        int n = 0;
        unsigned steps = 0;
        while (node && node != head && steps++ <= count && n < kMax) {
            Rec& r = g_recs[n];
            r.len = ReadWs(node + 8, r.key, 40);
            for (int i = 0; i < 4; ++i) r.w[i] = *(const unsigned*)(node + 0x28 + 4 * i);
            if (r.len) ++n;
            node = Ptr(node, 0);
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

struct DestRec {
    wchar_t tag[64];
    unsigned len;
    wchar_t plot[4][36];
    unsigned plen[4];
    unsigned np;
};
DestRec g_dest[512];

int ReadDestRaw() {
    __try {
        const void* game = *(const void* const*)kGame;
        if (!game) return 0;
        const unsigned char* journal = ((GetJournalFn)kGetJournal)(game);
        if (!journal) return 0;
        const unsigned char* head = Ptr(journal, 0x1AC);
        unsigned size = *(const unsigned*)(journal + 0x1B0);
        if (!head || size > 500) return 0;
        const unsigned char* stack[64];
        int sp = 0, n = 0;
        const unsigned char* node = Ptr(head, 4);  // root
        unsigned guard = 0;
        auto nil = [&](const unsigned char* x) { return !x || x == head || x[0x41] != 0; };
        while (!nil(node) || sp > 0) {
            if (++guard > 4 * size + 8) break;
            while (!nil(node) && sp < 64) {
                stack[sp++] = node;
                node = Ptr(node, 0);  // left
            }
            node = stack[--sp];
            if (n < 512) {
                DestRec& r = g_dest[n];
                r.len = ReadWs(node + 0xC, r.tag, 64);
                r.np = 0;
                const unsigned char* first = Ptr(node, 0x34);
                const unsigned char* last = Ptr(node, 0x38);
                for (const unsigned char* e = first; e && e < last && r.np < 4; e += 0x1C) {
                    r.plen[r.np] = ReadWs(e, r.plot[r.np], 36);
                    ++r.np;
                }
                if (r.len) ++n;
            }
            node = Ptr(node, 8);  // right
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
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
