// devserver.h: a local TCP server; the game thread answers through DevPump.
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include "devserver.h"
#include "game.h"
#include "log.h"
#include "modlife.h"

#pragma comment(lib, "ws2_32.lib")

#ifndef DEV_PORT
#define DEV_PORT 27070
#endif

namespace {

struct Job {
    std::wstring cmd, answer;
    bool done = false;
};
std::mutex g_mutex;
std::condition_variable g_cv;
std::deque<std::shared_ptr<Job>> g_jobs;
DWORD g_lastPump = 0;

std::wstring Ask(const std::wstring& cmd) {
    auto job = std::make_shared<Job>();
    job->cmd = cmd;
    std::unique_lock<std::mutex> lock(g_mutex);
    g_jobs.push_back(job);
    // The scanner runs while the world is shown; menus and loading pause it.
    if (!g_cv.wait_for(lock, std::chrono::seconds(8), [&] { return job->done || ModStopping(); })) {
        for (auto it = g_jobs.begin(); it != g_jobs.end(); ++it)
            if (*it == job) { g_jobs.erase(it); break; }
        DWORD since = g_lastPump ? GetTickCount() - g_lastPump : 0;
        return L"busy: the scanner did not run for 8 s (menu, conversation, loading or pause?)" +
               (g_lastPump ? L" last ran " + std::to_wstring(since / 1000) + L" s ago" : std::wstring(L" never ran"));
    }
    return job->done ? job->answer : L"stopping";
}

std::wstring Answer(const std::wstring& line) {
    std::wstring cmd = line;
    while (!cmd.empty() && (cmd.back() == L'\r' || cmd.back() == L'\n' || cmd.back() == L' ')) cmd.pop_back();
    if (cmd == L"ping")
        return L"pong " MOD_NAME L" build " _CRT_WIDE(__DATE__) L" " _CRT_WIDE(__TIME__);
    if (cmd == L"reload") {
        std::wstring name = L"Local\\" MOD_NAME L"Reload" + std::to_wstring(GetCurrentProcessId());
        HANDLE e = OpenEventW(EVENT_MODIFY_STATE, FALSE, name.c_str());
        if (!e) return L"no loader event (old loader? restart the game once)";
        SetEvent(e);
        CloseHandle(e);
        return L"reload asked: the loader swaps the core within a second";
    }
    LogLine(L"dev: " + cmd);
    return Ask(cmd);
}

void Serve(SOCKET c) {
    DWORD tmo = 3000;
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tmo, sizeof tmo);
    std::string in;
    char buf[1024];
    while (in.find('\n') == std::string::npos && in.size() < 65536) {
        int n = recv(c, buf, sizeof buf, 0);
        if (n <= 0) break;
        in.append(buf, n);
    }
    std::string out = Utf8(Answer(Widen(in.substr(0, in.find('\n')).c_str()))) + "\n";
    for (size_t sent = 0; sent < out.size();) {
        int n = send(c, out.data() + sent, (int)(out.size() - sent), 0);
        if (n <= 0) break;
        sent += n;
    }
    shutdown(c, SD_BOTH);
    closesocket(c);
}

DWORD WINAPI ServerThread(LPVOID) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa)) return 1;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    BOOL excl = TRUE;
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&excl, sizeof excl);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(DEV_PORT);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    // The old core's socket may still be closing during a reload: try for 5 s.
    bool bound = false;
    for (int i = 0; i < 50 && !bound; ++i) {
        bound = bind(s, (sockaddr*)&a, sizeof a) == 0;
        if (!bound && ModWait(100)) break;
    }
    if (!bound || listen(s, 4)) {
        LogLine(L"dev server: port " + std::to_wstring(DEV_PORT) + L" unavailable (" + std::to_wstring(WSAGetLastError()) + L")");
        closesocket(s);
        WSACleanup();
        return 1;
    }
    LogLine(L"dev server: listening on 127.0.0.1:" + std::to_wstring(DEV_PORT));
    while (!ModStopping()) {
        fd_set rd;
        FD_ZERO(&rd);
        FD_SET(s, &rd);
        timeval tv = {0, 250000};
        if (select(0, &rd, nullptr, nullptr, &tv) <= 0) continue;
        SOCKET c = accept(s, nullptr, nullptr);
        if (c != INVALID_SOCKET) Serve(c);
    }
    closesocket(s);
    WSACleanup();
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_cv.notify_all();
    }
    return 0;
}

}  // namespace

void DevServerStart() { StartModThread(ServerThread); }

void DevPump(void* movie) {
    g_lastPump = GetTickCount();
    for (;;) {
        std::shared_ptr<Job> job;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            if (g_jobs.empty()) return;
            job = g_jobs.front();
            g_jobs.pop_front();
        }
        std::wstring answer;
        try {
            answer = ScannerDevCommand(movie, job->cmd);
        } catch (...) {
            answer = L"error: exception in the command";
        }
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            job->answer = answer;
            job->done = true;
        }
        g_cv.notify_all();
    }
}
