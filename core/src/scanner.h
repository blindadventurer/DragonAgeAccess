#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <vector>

// World scanner keys and speech. Call from the scanner HUD movie's Advance (game
// thread, agent ready); menuOpen silences it while a menu screen is active.
void ScannerTick(void* movie, DWORD now, bool menuOpen);

// F10 research dump: every engine object (class, type, position, usable flag)
// with the catalogue names tried for the first 150. Game thread, scanner HUD movie.
void ScannerDumpObjects(void* movie);

// Origins' Fade guide: the Fade map opened with these pin labels; returns the guide's
// advice ("Гид: выберите «Горящая Башня»") and the pin's name, or empty.
// A Fade map pin: its area tag (WorldMap.FadeMap.Locations.N.AreaTag), name, state words.
struct FadePin { std::wstring tag, label, value, pinTag; };  // pinTag: Locations.N.Tag (wml_fad_...)
std::wstring FadeMapAdvice(const std::vector<FadePin>& pins, std::wstring* pinTag);
// A pin's name: the companions' nightmares are all "Кошмарный сон" on the map (player
// 2026-11-26), so their own name ("Кошмарный сон Алистера") comes from fade.txt by tag.
std::wstring FadePinName(const std::wstring& areaTag, const std::wstring& label, const std::wstring& pinTag);
