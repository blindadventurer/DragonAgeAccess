#pragma once
// The mod's life inside the game, so a new build can replace it while the game runs
// (hot reload, player's rule 2026-11-25; core\loader\loader.cpp swaps the builds).
// Everything the mod patches into the game goes through PatchPointer and every thread
// it starts through StartModThread; ModStop (main.cpp) undoes the patches, waits until
// no game thread runs inside a hook, and stops the threads before the DLL is freed.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

// The folder bin_ship\scripts\<Mod> (data files, prism.dll, the log beside it).
const std::wstring& ModDir();
void SetModDir(const std::wstring& dir);
// The mod's development switch: <ModDir>\dev.txt exists (deploy.ps1 writes it, releases
// never ship it). Turns on the dev server and the loader's reload on a new build.
bool DevMode();

// Writes value into a code pointer of the game (vtable slot) and remembers the old one.
bool PatchPointer(void** slot, void* value);
// Puts every patched pointer back, newest first.
void UnpatchAll();

// A thread ModStop waits for: its loop must end soon after ModStopping() turns true.
HANDLE StartModThread(LPTHREAD_START_ROUTINE fn, void* arg = nullptr);
bool ModStopping();
// Sleeps ms; true when the mod is stopping (end the loop).
bool ModWait(DWORD ms);
// Asks every thread to end and waits; false when one is still running after ms.
bool StopModThreads(DWORD ms);

// Put one at the top of every hook function the game calls.
struct HookGuard {
    HookGuard();
    ~HookGuard();
};
// Waits until no thread is inside a hook; false after ms.
bool WaitHooksIdle(DWORD ms);
