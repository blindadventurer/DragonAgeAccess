#pragma once
// Development server (player's rule 2026-11-25, all projects): Claude asks the running
// game directly instead of the player testing and describing. Only with
// <ModDir>\dev.txt (deploy.ps1 writes it; releases never ship it), only on 127.0.0.1,
// port DEV_PORT of game.h. One request per connection: a line of UTF-8 text in, the
// answer back, then the server closes the connection (tools\dev.py is the client).
//   ping                  build and generation, answered at once
//   reload                the loader loads the newest core build (hot reload)
//   anything else         run on the game thread by the scanner (scan_dev.cpp, "help")
#include <string>

void DevServerStart();
// Game thread, scanner HUD movie (ScannerTick): runs the commands waiting.
void DevPump(void* movie);
// The scanner's answer to a command (scan_dev.cpp). Game thread.
std::wstring ScannerDevCommand(void* movie, const std::wstring& cmd);
