// Speech service: the only file that calls Prism. One thread owns the backend;
// Speak() only queues. Every spoken line is logged with its result.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <utility>
#include "prism.h"
#include "log.h"
#include "speech.h"
#include "modlife.h"

namespace {

decltype(&prism_init) p_init;
decltype(&prism_registry_create_best) p_create_best;
decltype(&prism_backend_name) p_backend_name;
decltype(&prism_backend_output) p_output;
decltype(&prism_error_string) p_error_string;
decltype(&prism_version_string) p_version_string;
decltype(&prism_backend_free) p_backend_free;
decltype(&prism_shutdown) p_shutdown;

std::wstring g_modDir;
std::mutex g_mutex;
std::condition_variable g_cv;
struct Line { std::wstring text; bool interrupt, secret; };
std::deque<Line> g_queue;

template <class T> bool Resolve(HMODULE m, T& fn, const char* name) {
    fn = reinterpret_cast<T>(GetProcAddress(m, name));
    if (!fn) LogLine(L"speech: missing Prism function " + Widen(name));
    return fn != nullptr;
}

DWORD WINAPI SpeechThread(LPVOID) {
    std::wstring dllPath = g_modDir + L"\\prism.dll";
    HMODULE m = LoadLibraryW(dllPath.c_str());
    if (!m) {
        LogLine(L"speech: cannot load " + dllPath + L" (error " + std::to_wstring(GetLastError()) + L")");
        return 1;
    }
    bool ok = Resolve(m, p_init, "prism_init") & Resolve(m, p_create_best, "prism_registry_create_best") &
              Resolve(m, p_backend_name, "prism_backend_name") & Resolve(m, p_output, "prism_backend_output") &
              Resolve(m, p_error_string, "prism_error_string") & Resolve(m, p_version_string, "prism_version_string");
    if (!ok) return 1;
    LogLine(L"speech: loaded " + dllPath + L", Prism " + Widen(p_version_string()));

    PrismContext* ctx = p_init(nullptr);
    PrismBackend* backend = ctx ? p_create_best(ctx) : nullptr;
    if (!backend) {
        LogLine(L"speech: no Prism backend started, the mod stays silent");
        return 1;
    }
    LogLine(L"speech: backend " + Widen(p_backend_name(backend)));
    p_backend_free = reinterpret_cast<decltype(p_backend_free)>(GetProcAddress(m, "prism_backend_free"));
    p_shutdown = reinterpret_cast<decltype(p_shutdown)>(GetProcAddress(m, "prism_shutdown"));

    for (;;) {
        Line item;
        {
            std::unique_lock<std::mutex> lock(g_mutex);
            g_cv.wait_for(lock, std::chrono::milliseconds(200), [] { return !g_queue.empty(); });
            if (g_queue.empty()) {
                if (!ModStopping()) continue;
                // Hot reload: the new build starts its own backend; prism.dll stays loaded.
                if (p_backend_free) p_backend_free(backend);
                if (p_shutdown) p_shutdown(ctx);
                return 0;
            }
            item = std::move(g_queue.front());
            g_queue.pop_front();
        }
        std::string utf8 = Utf8(item.text);
        PrismError r = p_output(backend, utf8.c_str(), item.interrupt);
        LogLine(L"speak [" + std::wstring(item.interrupt ? L"interrupt" : L"queue") + L"] " +
                (item.secret ? std::wstring(L"<скрыто>") : L"\"" + item.text + L"\"") + L" -> " +
                Widen(p_error_string(r)));
    }
}

}  // namespace

void SpeechStart(const std::wstring& modDir) {
    g_modDir = modDir;
    StartModThread(SpeechThread);
}

// The last lines handed to Speak, with the tick they were queued (SaidRecently).
static std::deque<std::pair<std::wstring, DWORD>> g_recent;

bool SaidRecently(const std::wstring& text, DWORD ms) {
    if (text.empty()) return false;
    DWORD now = GetTickCount();
    std::lock_guard<std::mutex> lock(g_mutex);
    for (const auto& r : g_recent)
        if (r.first == text && now - r.second <= ms) return true;
    return false;
}

static void Queue(const std::wstring& text, bool interrupt, bool secret) {
    if (text.empty()) return;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_recent.push_back({text, GetTickCount()});
        if (g_recent.size() > 16) g_recent.pop_front();
        if (interrupt) g_queue.clear();
        g_queue.push_back(Line{text, interrupt, secret});
    }
    g_cv.notify_one();
}

void Speak(const std::wstring& text, bool interrupt) { Queue(text, interrupt, false); }

void SpeakPrivate(const std::wstring& text, bool interrupt) { Queue(text, interrupt, true); }
