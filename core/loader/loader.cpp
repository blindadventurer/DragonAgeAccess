// The mod's loader: bin_ship\scripts\<MOD_NAME>.asi, loaded by Ultimate ASI Loader.
// It stays in the game for its whole life and holds nothing of the game itself: it
// loads the core, scripts\<MOD_NAME>\<MOD_NAME>Core.dll, from a copy in
// scripts\<MOD_NAME>\run (so a new build can be copied over the original while the game
// runs) and calls its ModStart. In development (scripts\<MOD_NAME>\dev.txt) it watches
// the core file and an event the dev server sets (command "reload"): then it calls the
// old core's ModStop (hooks off, threads ended), frees it and starts the new build.
// Hot reload, player's rule 2026-11-25 (core\src\modlife.h). A change to this loader
// itself still needs a game restart; keep it small and stable.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <string>
#include "game.h"

namespace {

// deploy.ps1 compares this line of the built and the installed loader: a new number
// means the game must restart to take the new loader. Raise it with every loader change.
const char kLoaderVersion[] = "DragonAgeAccessLoader v1";

typedef int (*StartFn)(const wchar_t*, int);
typedef int (*StopFn)();

std::wstring g_modDir, g_core, g_runDir, g_log;
HMODULE g_mod = nullptr;
StopFn g_stop = nullptr;
int g_generation = 0;
FILETIME g_coreTime = {};

void Log(const std::wstring& text) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t stamp[64];
    swprintf_s(stamp, L"%04d-%02d-%02d %02d:%02d:%02d.%03d ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
               t.wMilliseconds);
    std::wstring w = stamp + std::wstring(L"loader: ") + text + L"\r\n";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    HANDLE h = CreateFileW(g_log.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD put = 0;
    WriteFile(h, s.data(), (DWORD)s.size(), &put, nullptr);
    CloseHandle(h);
}

bool CoreTime(FILETIME& ft) {
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExW(g_core.c_str(), GetFileExInfoStandard, &fa)) return false;
    ft = fa.ftLastWriteTime;
    return true;
}

// Old copies of earlier runs (the files of a running game stay locked and are skipped).
void CleanRunDir() {
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW((g_runDir + L"\\*.dll").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do DeleteFileW((g_runDir + L"\\" + fd.cFileName).c_str());
    while (FindNextFileW(f, &fd));
    FindClose(f);
}

bool LoadCore() {
    CoreTime(g_coreTime);
    std::wstring copy = g_runDir + L"\\" MOD_NAME L"Core-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                        std::to_wstring(g_generation) + L".dll";
    if (!CopyFileW(g_core.c_str(), copy.c_str(), FALSE)) {
        Log(L"cannot copy " + g_core + L" (error " + std::to_wstring(GetLastError()) + L")");
        return false;
    }
    HMODULE m = LoadLibraryW(copy.c_str());
    if (!m) {
        Log(L"cannot load " + copy + L" (error " + std::to_wstring(GetLastError()) + L")");
        return false;
    }
    auto start = (StartFn)GetProcAddress(m, "ModStart");
    auto stop = (StopFn)GetProcAddress(m, "ModStop");
    if (!start || !stop) {
        Log(L"the core has no ModStart / ModStop, not started");
        FreeLibrary(m);
        return false;
    }
    g_mod = m;
    g_stop = stop;
    Log(L"core " + std::to_wstring(g_generation) + L" loaded from " + copy);
    start(g_modDir.c_str(), g_generation);
    return true;
}

void Reload(const wchar_t* why) {
    Log(std::wstring(L"reload (") + why + L")");
    if (g_mod) {
        int ok = g_stop();
        if (ok) {
            FreeLibrary(g_mod);
        } else {
            // A thread or hook did not let go in time: keep the old code mapped (it is
            // unhooked and idle) rather than free code that may still run.
            Log(L"old core did not stop cleanly; left loaded, unhooked");
        }
        g_mod = nullptr;
        g_stop = nullptr;
    }
    ++g_generation;
    LoadCore();
}

DWORD WINAPI LoaderThread(LPVOID) {
    CreateDirectoryW(g_runDir.c_str(), nullptr);
    CleanRunDir();
    LoadCore();
    if (GetFileAttributesW((g_modDir + L"\\dev.txt").c_str()) == INVALID_FILE_ATTRIBUTES) return 0;  // release
    std::wstring name = L"Local\\" MOD_NAME L"Reload" + std::to_wstring(GetCurrentProcessId());
    HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, name.c_str());
    Log(L"" + std::wstring(kLoaderVersion, kLoaderVersion + sizeof kLoaderVersion - 1) +
        L", development mode: reload on a new " MOD_NAME L"Core.dll or the dev server's \"reload\"");
    FILETIME seen = g_coreTime;
    int stable = 0;
    for (;;) {
        bool asked = WaitForSingleObject(ev, 1000) == WAIT_OBJECT_0;
        FILETIME ft;
        bool changed = false;
        if (CoreTime(ft) && CompareFileTime(&ft, &g_coreTime) != 0) {
            // Wait until the copy has finished: the same time on two checks in a row.
            stable = CompareFileTime(&ft, &seen) == 0 ? stable + 1 : 0;
            seen = ft;
            changed = stable >= 1;
        }
        if (asked) Reload(L"asked by the dev server");
        else if (changed) Reload(L"new build");
        if (asked || changed) {
            stable = 0;
            seen = g_coreTime;
        }
    }
}

}  // namespace

extern "C" __declspec(dllexport) void InitializeASI() {}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        wchar_t self[MAX_PATH] = L"";
        GetModuleFileNameW(module, self, MAX_PATH);  // ...\scripts\<MOD_NAME>.asi
        std::wstring base = self;
        base = base.substr(0, base.rfind(L'.'));
        g_modDir = base;                             // ...\scripts\<MOD_NAME>
        g_log = base + L".log";
        g_core = base + L"\\" MOD_NAME L"Core.dll";
        g_runDir = base + L"\\run";
        HANDLE t = CreateThread(nullptr, 0, LoaderThread, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
