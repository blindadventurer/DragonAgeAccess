// modlife.h: patches, threads and hook counting that make the mod unloadable.
#include "modlife.h"
#include <mutex>
#include <vector>

namespace {
std::wstring g_dir;
std::mutex g_mutex;
struct Patch { void** slot; void* old; };
std::vector<Patch> g_patches;
std::vector<HANDLE> g_threads;
HANDLE g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);  // manual reset
volatile LONG g_inHooks = 0;
}  // namespace

const std::wstring& ModDir() { return g_dir; }
void SetModDir(const std::wstring& dir) { g_dir = dir; }

bool DevMode() {
    static int s = -1;
    if (s < 0) s = !g_dir.empty() && GetFileAttributesW((g_dir + L"\\dev.txt").c_str()) != INVALID_FILE_ATTRIBUTES;
    return s == 1;
}

bool PatchPointer(void** slot, void* value) {
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    void* was = *slot;
    *slot = value;
    VirtualProtect(slot, sizeof(void*), old, &old);
    std::lock_guard<std::mutex> lock(g_mutex);
    g_patches.push_back({slot, was});
    return true;
}

void UnpatchAll() {
    std::lock_guard<std::mutex> lock(g_mutex);
    for (auto it = g_patches.rbegin(); it != g_patches.rend(); ++it) {
        DWORD old = 0;
        if (!VirtualProtect(it->slot, sizeof(void*), PAGE_READWRITE, &old)) continue;
        *it->slot = it->old;
        VirtualProtect(it->slot, sizeof(void*), old, &old);
    }
    g_patches.clear();
}

HANDLE StartModThread(LPTHREAD_START_ROUTINE fn, void* arg) {
    HANDLE t = CreateThread(nullptr, 0, fn, arg, 0, nullptr);
    if (t) {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_threads.push_back(t);
    }
    return t;
}

bool ModStopping() { return WaitForSingleObject(g_stop, 0) == WAIT_OBJECT_0; }
bool ModWait(DWORD ms) { return WaitForSingleObject(g_stop, ms) == WAIT_OBJECT_0; }

bool StopModThreads(DWORD ms) {
    SetEvent(g_stop);
    std::vector<HANDLE> ts;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        ts = g_threads;
    }
    bool all = true;
    DWORD until = GetTickCount() + ms;
    for (HANDLE t : ts) {
        DWORD left = (int)(until - GetTickCount()) > 0 ? until - GetTickCount() : 0;
        if (WaitForSingleObject(t, left) != WAIT_OBJECT_0) all = false;
    }
    if (all) {
        std::lock_guard<std::mutex> lock(g_mutex);
        for (HANDLE t : g_threads) CloseHandle(t);
        g_threads.clear();
    }
    return all;
}

HookGuard::HookGuard() { InterlockedIncrement(&g_inHooks); }
HookGuard::~HookGuard() { InterlockedDecrement(&g_inHooks); }

bool WaitHooksIdle(DWORD ms) {
    DWORD start = GetTickCount();
    // Twice idle 20 ms apart: a thread may have read the old slot just before the unpatch.
    int idle = 0;
    while (GetTickCount() - start < ms) {
        if (g_inHooks == 0) {
            if (++idle >= 3) return true;
        } else {
            idle = 0;
        }
        Sleep(20);
    }
    return false;
}
