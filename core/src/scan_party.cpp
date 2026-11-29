// Quickbar, party, plot action buttons (Fade forms, armies), approval.
// Part of the world scanner (scanner.cpp); shared declarations in scan_internal.h.
#include "scan_internal.h"

namespace scan {

Slot g_slots[10];
std::wstring g_castValue;  // ability the mod last cast on Enter, and when
ULONGLONG g_castAt = 0;
bool g_slotsRead = false;
DWORD g_slotsPollAt = 0;
KeyState g_slotKeys[10], g_listKey;

std::wstring SlotKeyName(int i) { return std::to_wstring(i == 9 ? 0 : i + 1); }

void ReadSlotNames(void* movie) {
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.QuickNames", {}, &txt)) return;
    auto lines = SplitW(txt, L'\n');
    for (int i = 0; i < 10 && i < (int)lines.size(); ++i) {
        auto f = SplitW(lines[i], L'\t');
        if (f.size() < 5) continue;
        g_slots[i].name = f[0];
        g_slots[i].stack = f[1];
        g_slots[i].error = f[2] == L"1" || f[2] == L"true";
        g_slots[i].warning = f[3] == L"1" || f[3] == L"true";
    }
}

bool SlotEmpty(const Slot& s) { return s.value.empty() || s.value == L"0"; }

std::wstring SlotState(const Slot& s) {
    std::wstring t;
    int n = _wtoi(s.stack.c_str());
    if (n > 0) t += L", " + std::to_wstring(n) + L" шт.";
    if (s.on) t += L", включено";
    if (s.cd > 0.001) t += L", перезарядка " + std::to_wstring((int)std::lround(s.cd * 100)) + L"%";
    else if (s.error) t += L", недоступно";
    else if (s.warning) t += L", не выполнены условия";
    else t += L", готово";
    return t;
}

void QuickbarTick(void* movie, DWORD now) {
    if ((int)(now - g_slotsPollAt) < 500) return;
    g_slotsPollAt = now;
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.QuickState", {}, &txt) || txt.empty()) return;
    auto lines = SplitW(txt, L'\n');
    Slot old[10];
    for (int i = 0; i < 10; ++i) old[i] = g_slots[i];
    bool namesStale = !g_slotsRead;
    for (int i = 0; i < 10 && i < (int)lines.size(); ++i) {
        auto f = SplitW(lines[i], L'\t');
        if (f.size() < 4) continue;
        Slot& s = g_slots[i];
        if (s.value != f[0]) namesStale = true;
        s.value = f[0];
        s.cd = Num(f[1]);
        s.on = f[2] == L"1";
        s.pending = f[3] == L"1" || f[3] == L"true";
    }
    // The game's own targeting state (Origins): Shock never showed PendingActivation
    // (test 2026-11-22 02:24-02:28), but its id sits there while the game waits.
    unsigned pa = PendingAbility();
    if (pa)
        for (int i = 0; i < 10; ++i)
            if (g_slots[i].value == std::to_wstring(pa)) g_slots[i].pending = true;
    // Just cast by the mod (CastPendingOn): the game still shows it waiting for a
    // moment, which said "выберите цель" again (test 2026-11-22 17:30:45).
    if (!g_castValue.empty() && GetTickCount64() - g_castAt < 1500)
        for (int i = 0; i < 10; ++i)
            if (g_slots[i].value == g_castValue) g_slots[i].pending = false;
    if (namesStale) ReadSlotNames(movie);
    if (!g_slotsRead) {  // first read: silent
        g_slotsRead = true;
        std::vector<std::wstring> log{L"quickbar first read"};
        for (int i = 0; i < 10; ++i)
            log.push_back(L"  " + SlotKeyName(i) + L" value=" + g_slots[i].value + L" \"" + g_slots[i].name + L"\"" +
                          SlotState(g_slots[i]));
        LogLines(log);
        return;
    }
    for (int i = 0; i < 10; ++i) {
        const Slot& s = g_slots[i];
        const Slot& o = old[i];
        if (SlotEmpty(s) || s.value != o.value) continue;
        std::wstring say;
        if (o.cd > 0.001 && s.cd <= 0.001) say = L"Готово: " + s.name;
        else if (s.on != o.on) say = (s.on ? L"Включено: " : L"Выключено: ") + s.name;
        else if (s.pending && !o.pending) say = s.name + L": выберите цель, Enter на враге";
        if (say.empty()) continue;
        LogLine(L"quickbar " + SlotKeyName(i) + L" \"" + say + L"\"");
        Speak(say, false);
    }
}

// The game's key 1..0 was pressed: say what it does (or why nothing happens).
void SlotKeyPressed(void* movie, int i) {
    ReadSlotNames(movie);
    const Slot& s = g_slots[i];
    std::wstring say;
    if (SlotEmpty(s)) say = L"Ячейка " + SlotKeyName(i) + L" пуста";
    else if (s.cd > 0.001) say = s.name + L": перезарядка, " + std::to_wstring((int)std::lround(s.cd * 100)) + L"%";
    else if (s.error) say = s.name + L": недоступно";
    else say = s.name;
    LogLine(L"quickbar key " + SlotKeyName(i) + L" \"" + say + L"\"");
    Speak(say, true);
}

// Backspace: every filled slot with its key and state.
void SpeakQuickbar(void* movie) {
    ReadSlotNames(movie);
    std::wstring say;
    int n = 0;
    for (int i = 0; i < 10; ++i) {
        const Slot& s = g_slots[i];
        if (SlotEmpty(s)) continue;
        say += SlotKeyName(i) + L": " + (s.name.empty() ? L"без имени" : s.name) + SlotState(s) + L". ";
        ++n;
    }
    if (n == 0) say = L"Панель быстрого доступа пуста";
    LogLine(L"quickbar list \"" + say + L"\"");
    Speak(say, true);
}
std::vector<Member> g_party;
std::wstring g_selId, g_leaderId;
int g_selCount = -1;
bool g_partyRead = false, g_partyForce = false;
DWORD g_partyPollAt = 0, g_partyForceAt = 0;
KeyState g_fKeys[4], g_partyKey;
// Party.HoldPositions (the game's H, ToggleHoldParty in KeyBindings.ini): the
// companions stay where they are instead of following. Test 23:44: Джори stood
// 121 m away for 15 s while the player stood still. HYPOTHESIS: 1 = holding (the
// F10 dump of 02:19 read 0 while the party followed).
std::wstring g_holdRaw, g_hold;  // last raw value read / last value acted on
KeyState g_gatherKey;

bool ReadPlotActions(void* movie, int& set, bool& enabled, std::vector<PlotAction>& out) {
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.PlotActions", {}, &txt) || txt.empty()) return false;
    auto lines = SplitW(txt, L'\n');
    if (lines.empty()) return false;
    auto h = SplitW(lines[0], L'\t');
    set = h.size() > 0 ? _wtoi(h[0].c_str()) : 0;
    enabled = h.size() > 1 && (h[1] == L"1" || h[1] == L"true");
    for (size_t i = 1; i < lines.size(); ++i) {
        auto f = SplitW(lines[i], L'\t');
        if (f.size() < 3) continue;
        PlotAction a;
        a.index = _wtoi(f[0].c_str());
        a.name = f[1].empty() ? L"без названия" : f[1];
        a.state = _wtoi(f[2].c_str());
        out.push_back(a);
    }
    return true;
}

std::wstring PlotSetWord(int set) { return set == 2 ? L"Облики" : set == 1 ? L"Армии" : L"Особые действия"; }
std::wstring PlotStateWord(int state) {
    return state == 3 ? L", принят" : state == 2 ? L", недоступно" : L"";
}

void SpeakPlotActions(void* movie) {
    int set = 0;
    bool enabled = false;
    std::vector<PlotAction> acts;
    ReadPlotActions(movie, set, enabled, acts);
    LogLine(L"plot actions: set " + std::to_wstring(set) + L", enabled " + std::to_wstring(enabled) + L", " +
            std::to_wstring(acts.size()) + L" buttons");
    if (acts.empty() || set == 0) { Speak(L"Особых действий сейчас нет", true); return; }
    std::wstring say = PlotSetWord(set) + L": ";
    for (size_t i = 0; i < acts.size() && i < 9; ++i)
        say += (i ? L"; " : L"") + std::wstring(L"Ctrl+") + std::to_wstring(i + 1) + L" " + acts[i].name +
               PlotStateWord(acts[i].state);
    if (!enabled) say += L". Сейчас недоступны";
    Speak(say, true);
}

void UsePlotAction(void* movie, int n) {
    int set = 0;
    bool enabled = false;
    std::vector<PlotAction> acts;
    ReadPlotActions(movie, set, enabled, acts);
    if (set == 0 || n >= (int)acts.size()) {
        Speak(acts.empty() || set == 0 ? L"Особых действий сейчас нет" : L"Нет такого действия", true);
        return;
    }
    const PlotAction& a = acts[n];
    if (!enabled || a.state == 2) { Speak(a.name + L": сейчас недоступно", true); return; }
    std::wstring r;
    GfxCall(movie, "DAOAccess.UsePlotAction", {(double)a.index}, &r);
    LogLine(L"plot action " + std::to_wstring(a.index) + L" \"" + a.name + L"\" state " + std::to_wstring(a.state) +
            L" -> " + r);
    Speak((set == 2 ? L"Облик: " : L"") + a.name, true);
}

// Says once when the buttons appear or change (entering the Fade, a new form).
void PlotTick(void* movie, DWORD now) {
    static DWORD at = 0;
    static std::wstring last;
    if ((int)(now - at) < 1000) return;
    at = now;
    int set = 0;
    bool enabled = false;
    std::vector<PlotAction> acts;
    if (!ReadPlotActions(movie, set, enabled, acts)) return;
    std::wstring key = std::to_wstring(set) + L":";
    for (const PlotAction& a : acts) key += a.name + L",";
    if (key == last) return;
    bool first = last.empty();
    last = key;
    LogLine(L"plot actions changed: " + key);
    if (first || set == 0 || acts.empty()) return;
    Speak(PlotSetWord(set) + L" на панели: " + std::to_wstring(acts.size()) +
              L". Список: Ctrl+Backspace, выбрать: Ctrl и цифра",
          false);
}

std::wstring SelectedName() {
    for (const Member& m : g_party)
        if (m.id == g_selId) return m.name;
    return L"";
}

std::wstring MemberHp(const Member& m) {
    int p = Pct(m.hp, m.hpMax);
    return p < 0 ? L"" : L", здоровье " + std::to_wstring(p) + L"%";
}

bool ReadParty(void* movie, std::wstring& selId, std::wstring& selName, int& count, std::wstring& leader,
               std::vector<Member>& out) {
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.Party", {}, &txt) || txt.empty()) return false;
    auto lines = SplitW(txt, L'\n');
    auto h = SplitW(lines[0], L'\t');
    if (h.size() < 4) return false;
    // Right after a hot reload the agent answers "undefined" for one poll (log 2026-11-29
    // 23:54, 23:56, 00:00: "Травмы. undefined: undefined", then hold on and off): not a read.
    if (h[0] == L"undefined" || h[3] == L"undefined" || (h.size() > 4 && h[4] == L"undefined")) return false;
    g_holdRaw = h.size() > 4 ? h[4] : L"";
    selId = h[0];
    selName = h[1];
    count = _wtoi(h[2].c_str());
    leader = h[3];
    for (size_t i = 1; i < lines.size(); ++i) {
        auto f = SplitW(lines[i], L'\t');
        if (f.size() < 5 || f[0].empty() || f[0] == L"0" || f[0] == L"undefined") continue;
        Member m;
        m.id = f[0];
        m.name = f[1];
        m.sel = f[2] == L"1" || f[2] == L"true";
        m.hp = Num(f[3]);
        m.hpMax = Num(f[4]);
        m.bucket = Bucket(m.hp, m.hpMax);
        if (f.size() > 5 && f[5] != L"undefined") m.injuries = f[5];
        out.push_back(m);
    }
    return true;
}

void PartyTick(void* movie, DWORD now) {
    if (g_partyForce) {
        if ((int)(now - g_partyForceAt) < 250) return;  // let the game apply the key first
    } else if ((int)(now - g_partyPollAt) < 400) {
        return;
    }
    g_partyPollAt = now;
    std::wstring selId, selName, leader;
    int count = 0;
    std::vector<Member> fresh;
    if (!ReadParty(movie, selId, selName, count, leader, fresh)) return;
    // Companions' health in a fight: below half, at each quarter lost.
    for (const Member& m : fresh) {
        for (const Member& o : g_party) {
            if (o.id != m.id || !g_cb.in || m.id == selId || o.bucket < 0 || m.bucket < 0) continue;
            if (m.bucket < o.bucket && m.bucket <= 2) {
                std::wstring say = m.bucket == 0 ? m.name + L" без сознания" : m.name + MemberHp(m);
                LogLine(L"party health \"" + say + L"\"");
                Speak(say, false);
            }
        }
    }
    // Injuries (player request 2026-11-18): a new one is said when it comes, the
    // healing when the last one goes; after a load, the injured are listed once.
    {
        std::wstring news;
        for (const Member& m : fresh) {
            const Member* old = nullptr;
            for (const Member& o : g_party)
                if (o.id == m.id) old = &o;
            if (!g_partyRead || !old) {
                if (!g_partyRead && !m.injuries.empty()) news += m.name + L": " + m.injuries + L". ";
                continue;
            }
            if (m.injuries == old->injuries) continue;
            if (m.injuries.empty()) { news += m.name + L": травмы вылечены. "; continue; }
            std::wstring added;
            for (const std::wstring& t : SplitW(m.injuries, L';')) {
                std::wstring n = (!t.empty() && t[0] == L' ') ? t.substr(1) : t;
                if (old->injuries.find(n) == std::wstring::npos) added += (added.empty() ? L"" : L", ") + n;
            }
            if (!added.empty()) news += m.name + L" получает травму: " + added + L". ";
            else news += m.name + L": одна из травм вылечена, остались: " + m.injuries + L". ";
        }
        if (!news.empty()) {
            if (!g_partyRead) news = L"Травмы. " + news;
            LogLine(L"party injuries \"" + news + L"\"");
            Speak(news, false);
        }
    }
    bool changed = g_partyRead && (selId != g_selId || count != g_selCount);
    if (g_partyRead && (changed || g_partyForce)) {
        std::vector<std::wstring> names;
        std::wstring say;
        for (const Member& m : fresh)
            if (m.sel) names.push_back(m.name);
        if (names.size() > 1) {
            if (names.size() == fresh.size()) say = L"Выбран весь отряд";
            else {
                say = L"Выбраны: ";
                for (size_t i = 0; i < names.size(); ++i) say += (i ? L", " : L"") + names[i];
            }
            say += L". Управление: " + selName;
        } else {
            say = selName;
            for (const Member& m : fresh)
                if (m.id == selId) say += MemberHp(m);
        }
        LogLine(L"party select id " + selId + L" leader " + leader + L" count " + std::to_wstring(count) + L" \"" +
                say + L"\"");
        Speak(say, true);
        if (selId != g_selId) {
            g_slotsRead = false;    // the quickbar is now this character's: silent re-read
            g_cb.hpBucket = -1;     // "Моё здоровье" now follows this character
            g_walking = false;
        }
    }
    if (!g_partyRead)
        LogLine(L"party first read: selected " + selId + L" " + selName + L", leader " + leader + L", hold \"" +
                g_holdRaw + L"\"");
    // Hold position: said when it changes, and once after loading when it is on.
    if (!g_holdRaw.empty() && g_holdRaw != g_hold) {
        bool on = g_holdRaw != L"0";
        if (!g_hold.empty() || on) {
            std::wstring say = on ? L"Отряд держит позицию и не идёт за вами. Клавиша H отменяет"
                                  : L"Отряд снова следует за вами";
            LogLine(L"party hold " + g_holdRaw + L" \"" + say + L"\"");
            Speak(say, false);
        }
        g_hold = g_holdRaw;
    }
    g_partyRead = true;
    g_partyForce = false;
    g_selId = selId;
    g_selCount = count;
    g_leaderId = leader;
    g_party.swap(fresh);
}

// Shift+Home: everyone's health.
void SpeakParty(void* movie) {
    std::wstring selId, selName, leader;
    int count = 0;
    std::vector<Member> list;
    if (!ReadParty(movie, selId, selName, count, leader, list) || list.empty()) {
        Speak(L"Отряд недоступен", true);
        return;
    }
    RawObject me;
    bool meOk = ReadObject((unsigned)_wtoi(selId.c_str()), me);
    std::wstring say = L"Отряд: ";
    for (size_t i = 0; i < list.size(); ++i) {
        say += (i ? L"; " : L"") + list[i].name + MemberHp(list[i]);
        if (!list[i].injuries.empty()) say += L", травмы: " + list[i].injuries;
        RawObject o;
        if (list[i].id == selId) say += L", управление";
        else if (meOk && ReadObject((unsigned)_wtoi(list[i].id.c_str()), o))
            say += L", " + DistText(std::hypot(o.x - me.x, o.y - me.y));
    }
    if (g_hold != L"" && g_hold != L"0") say += L". Отряд держит позицию";
    LogLine(L"party list \"" + say + L"\"");
    Speak(say, true);
}

// Shift+End: every companion farther than 4 m walks to the controlled character
// (the same move order as End, one per companion, spread around the leader).
void GatherParty(void* movie) {
    std::wstring selId, selName, leader;
    int count = 0;
    std::vector<Member> list;
    RawObject me;
    if (!ReadParty(movie, selId, selName, count, leader, list) || !ReadObject((unsigned)_wtoi(selId.c_str()), me)) {
        Speak(L"Отряд недоступен", true);
        return;
    }
    std::wstring called;
    int k = 0;
    for (const Member& m : list) {
        if (m.id == selId) continue;
        RawObject o;
        unsigned id = (unsigned)_wtoi(m.id.c_str());
        if (!ReadObject(id, o) || o.dead) continue;
        double d = std::hypot(o.x - me.x, o.y - me.y);
        if (d <= 4.0) continue;
        double a = 2.0944 * k++ + 2.5;  // 120 degrees apart, behind-ish
        bool ok = MoveCreatureTo(id, me.x + 2.0 * std::cos(a), me.y + 2.0 * std::sin(a), o.x, o.y);
        LogLine(L"gather " + m.name + L" " + std::to_wstring(d) + L" m -> " + (ok ? L"ordered" : L"refused"));
        if (ok) called += (called.empty() ? L"" : L", ") + m.name + L" " + DistText(d);
    }
    std::wstring say = called.empty() ? L"Отряд уже рядом" : L"Ко мне: " + called;
    if (g_hold != L"" && g_hold != L"0") say += L". Отряд держит позицию, клавиша H отменяет";
    Speak(say, true);
}

// Shift+Delete: how each companion feels about the hero, from the game's own
// approval list (Party.Approval.N.{ObjectID, Approval, Desc}: inventory.gfx
// CreatureUtils.GetApprovalInfo, the bar's tooltip "Одобрение: +12 (Тёплое)").
// HYPOTHESIS: the list holds every companion met, not only the active party; the
// log line "approval ..." shows which.
void SpeakApproval(void* movie) {
    std::wstring txt;
    if (!GfxCall(movie, "DAOAccess.Approval", {}, &txt)) {
        Speak(L"Одобрение недоступно", true);
        return;
    }
    LogLine(L"approval " + txt);
    std::wstring say;
    for (const std::wstring& line : SplitW(txt, L'\n')) {
        auto f = SplitW(line, L'\t');
        if (f.size() < 4 || f[0].empty()) continue;
        int r = _wtoi(f[2].c_str());
        std::wstring name = f[1].empty() ? L"спутник " + f[0] : f[1];
        say += name + L": " + (r > 0 ? L"+" : L"") + std::to_wstring(r) + (f[3].empty() ? L"" : L", " + f[3]) + L". ";
    }
    Speak(say.empty() ? L"Спутников с одобрением нет" : L"Одобрение. " + say, true);
}

}  // namespace scan
