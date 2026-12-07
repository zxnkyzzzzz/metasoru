#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <timeapi.h>
#include <mmsystem.h>
#include <winhttp.h>
#include <bcrypt.h>
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#include <cstdint>
#include <cstdio>
#include <cwctype>
#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>
#include <deque>
#include <iostream>
#include <cmath>
#include <chrono>
#include <thread>
#include <optional>
#include <future>
#include <climits>
#include <memory>
#include <cstring>
#include <cwchar>
#include <exception>
using std::min;
using std::max;
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#include "json.hpp"
using json = nlohmann::json;
#include "profile_resources.h"

struct Offsets {
    uintptr_t VisualEngine_Pointer       = 0;
    uintptr_t VisualEngine_FakeDataModel = 0;
    uintptr_t FDM_Pointer                = 0;
    uintptr_t FDM_RealDM                 = 0;
    uintptr_t Instance_NameContainer     = 0;
    uintptr_t Instance_Name              = 0;
    uintptr_t Instance_ClassDescriptor   = 0;
    uintptr_t Instance_ClassName         = 0;
    uintptr_t ChildrenStart              = 0;
    uintptr_t ChildrenEnd                = 0;
    uintptr_t DM_Workspace               = 0;
    uintptr_t WS_CurrentCamera           = 0;
    uintptr_t LocalPlayer                = 0;
    uintptr_t ModelInstance              = 0;
    uintptr_t Humanoid_HumanoidRootPart  = 0;
    uintptr_t BasePart_Primitive         = 0;
    uintptr_t Primitive_Position         = 0;
    uintptr_t Primitive_AssemblyLinearVelocity = 0;
    uintptr_t StringLength               = 16;
};
static Offsets OFF;
static const Offsets BUILTIN_OFFSETS = {
    0x8792a18, 0xaf0, 0x8d06600, 0x1f8, 0x68, 0x0, 0x18, 0x8,
    0x70, 0x8, 0x148, 0x4a0, 0x118, 0x2a0, 0x460, 0x178, 0xd4, 0xe0, 16
};
static bool g_offsetsLoaded = false;
static std::wstring g_offsetsVersion;
static std::wstring g_versionNote;
static std::wstring g_lastOffsetsError;

struct OffsetsSource { const wchar_t* host; const wchar_t* path; };
static const OffsetsSource OFFSETS_SOURCES[] = {
    { L"offsets.imtheo.lol", L"/offsets.json" },
    { L"raw.githubusercontent.com", L"/NtReadVirtualMemory/Roblox-Offsets-Website/main/offsets.json" },
};

constexpr double MATCH_RADIUS = 50.0;
constexpr double TELEPORT_JUMP_MIN = 8.0;
constexpr DWORD SORU_MATCH_WINDOW_MS = 500;
constexpr DWORD R_WINDOW_MS = 800;
constexpr DWORD TRIGGER_COOLDOWN_MS = 400;
constexpr DWORD HISTORY_MS = 2000;
constexpr int POLL_IDLE_MS = 48;
constexpr int POLL_ARMED_MS = 4;
constexpr DWORD STALE_REATTACH_MS = 3000;
constexpr DWORD PENDING_TIMEOUT_MS = 250;
constexpr DWORD OFFSETS_RECHECK_MS = 5000;
constexpr DWORD V4_COOLDOWN_MAX_MS = 150;
constexpr DWORD SOUND_DEDUPE_MS = 100;
constexpr DWORD SORU_VK = 'R';
constexpr ULONG_PTR SORU_INPUT_TAG = 0x53524F55;
constexpr DWORD DEFAULT_MODE_VK = VK_CAPITAL;
constexpr DWORD VK_NUMPAD_ENTER = 0x100;
constexpr DWORD SHORTCUT_KEY_LIMIT = VK_NUMPAD_ENTER + 1;
constexpr DWORD ShortcutFirst(DWORD shortcut) { return LOWORD(shortcut); }
constexpr DWORD ShortcutSecond(DWORD shortcut) { return HIWORD(shortcut); }
constexpr DWORD MakeShortcut(DWORD first, DWORD second) { return first | (second << 16); }
constexpr UINT TIP_MS = 700;
constexpr UINT STATUS_TIP_MS = 1500;
constexpr uint64_t MAX_CHILDREN = 65536;
constexpr uintptr_t ATTR_COMPONENTS_OFFSET = 0x38;
constexpr uint64_t ATTR_ENTRY_STRIDE = 0x58;
constexpr uintptr_t ATTR_ENTRY_VALUE = 0x18;
constexpr uint64_t ATTR_MAX_COMPONENTS = 512;
constexpr DWORD ATTR_CALIBRATE_EVERY_MS = 2000;
constexpr DWORD ATTR_RECHECK_MS = 1000;
constexpr DWORD ATTR_AFTER_FIRE_MS = 300;
constexpr const char* ATTR_SORU_TICK = "LastSoruTick";
constexpr const char* ATTR_SORU_POSITION = "LastSoruPosition";

constexpr bool VERBOSE = false;
#define DBG(expr) do { if constexpr (VERBOSE) { std::cout << expr; } } while (0)

static const char MODE_LETTERS[] = "XZCV";
constexpr unsigned ModeBit(char c) { return 1u << (unsigned)(c - 'A'); }
constexpr unsigned ALL_MODES = ModeBit('X') | ModeBit('Z') | ModeBit('C') | ModeBit('V');
static std::atomic<char> g_mode{ 0 };
static std::atomic<unsigned> g_modeMask{ ALL_MODES };
constexpr int ACCENT_COUNT = 7;
constexpr int TIP_STYLES = 4;
constexpr int IND_CHOICES = 5;
struct Range { int lo, hi, step, def; };
constexpr Range RANGE_TIP_MS   = { 300, 2000, 100, 700 };
constexpr Range RANGE_R_MS     = { 200, 2000, 50, (int)R_WINDOW_MS };
constexpr Range RANGE_MATCH_MS = { 100, 1500, 50, (int)SORU_MATCH_WINDOW_MS };
constexpr Range RANGE_COOL_MS  = { 100, 1500, 50, (int)TRIGGER_COOLDOWN_MS };
constexpr Range RANGE_FX_MS    = { 0, 200, 5, 15 };
constexpr Range RANGE_SANG_MS  = { 18, 100, 1, 18 };
struct MacroKey { DWORD vk; const wchar_t* label; };
constexpr MacroKey MACRO_KEYS[] = {
    { 'Z', L"Z" }, { 'X', L"X" }, { 'C', L"C" }, { 'V', L"V" },
    { 'F', L"F" }, { 'Y', L"Y" }, { VK_LBUTTON, L"M1" }, { 'R', L"R" },
    { 'Q', L"Q" },
};
constexpr int MACRO_COUNT = (int)(sizeof(MACRO_KEYS) / sizeof(MACRO_KEYS[0]));
constexpr unsigned ALL_MACROS = (1u << MACRO_COUNT) - 1;
constexpr std::array<DWORD, MACRO_COUNT> DefaultRepeatKeys() {
    std::array<DWORD, MACRO_COUNT> keys{};
    for (int i = 0; i < MACRO_COUNT; ++i) keys[i] = MACRO_KEYS[i].vk;
    return keys;
}
enum MacroSpeed { MACRO_PACED, MACRO_FAST, MACRO_SUPER_FAST, MACRO_SPEED_COUNT };
constexpr std::array<int, MACRO_SPEED_COUNT> MACRO_PRESET_MS{34, 14, 10};
constexpr Range RANGE_REPEAT_MS{MACRO_PRESET_MS[MACRO_SUPER_FAST], 100, 1, MACRO_PRESET_MS[MACRO_PACED]};
constexpr auto REPEAT_TAP_SPACING = std::chrono::milliseconds(RANGE_REPEAT_MS.lo);
static int MacroPreset(int delayMs) {
    for (int i = 0; i < MACRO_SPEED_COUNT; ++i)
        if (MACRO_PRESET_MS[i] == delayMs) return i;
    return -1;
}
static int LoadRepeatDelay(int preset, uint64_t savedMs) {
    // v1.0.14 saved 12 ms for Super fast. Follow the updated preset on upgrade.
    if (preset == MACRO_SUPER_FAST && savedMs == 12) return MACRO_PRESET_MS[MACRO_SUPER_FAST];
    if (savedMs >= RANGE_REPEAT_MS.lo && savedMs <= RANGE_REPEAT_MS.hi) return (int)savedMs;
    return MACRO_PRESET_MS[preset];
}
constexpr unsigned REPEAT_INDEX_BITS = 8;
constexpr UINT_PTR REPEAT_INDEX_MASK = (1u << REPEAT_INDEX_BITS) - 1;

struct Opts {
    int tipStyle = 0;
    int tipMs = RANGE_TIP_MS.def;
    int indicator = 0;
    int rWindowMs = RANGE_R_MS.def;
    int matchMs = RANGE_MATCH_MS.def;
    int cooldownMs = RANGE_COOL_MS.def;
    bool statusTip = true;
    bool rememberPos = false;
    bool autoUpdate = true;
    int accent = 0;
    bool useAttr = true;
    bool modeSwitchEnabled = true;
    bool includeOff = true;
    DWORD hideKey = 0;
    unsigned macros = 0;
    std::array<DWORD, MACRO_COUNT> repeatKeys = DefaultRepeatKeys();
    int repeatDelayMs = RANGE_REPEAT_MS.def;
    bool stopRepeatsOnSwitch = true;
    int macroConfig = -1;
    DWORD macroToggleKey = 0;
    bool macroTogglePopup = true;
    bool macroToggleSound = true;
    bool resumeHeldRepeats = false;
    DWORD fxKey = 0;
    DWORD sangKey = 0;
    bool fxEnabled = true;
    bool sangEnabled = true;
    int fxDelayMs = RANGE_FX_MS.def;
    int sangDelayMs = RANGE_SANG_MS.def;
};
static Opts g_opts;
static int g_winX = INT_MIN, g_winY = INT_MIN;
static std::atomic<int> g_rWindowMs{ RANGE_R_MS.def }, g_matchMs{ RANGE_MATCH_MS.def }, g_cooldownMs{ RANGE_COOL_MS.def };
static std::atomic<bool> g_autoUpdateOn{ true };
static std::atomic<bool> g_useAttrOn{ true };
struct Stats {
    std::atomic<unsigned> detected{ 0 };
    std::atomic<unsigned> sent[4] = { {0}, {0}, {0}, {0} };
    std::atomic<unsigned> sentOther{ 0 };
    std::atomic<unsigned> ignoredOff{ 0 };
    std::atomic<unsigned> ignoredFocus{ 0 };
    std::atomic<DWORD> lastTick{ 0 };
    std::atomic<char> lastMode{ 0 };
    std::atomic<int> lastGapMs{ 0 };
    std::atomic<DWORD> start{ 0 };
};
static Stats g_stats;
static void ResetStats() {
    g_stats.detected = 0;
    for (auto& s : g_stats.sent) s = 0;
    g_stats.sentOther = 0;
    g_stats.ignoredOff = 0;
    g_stats.ignoredFocus = 0;
    g_stats.lastTick = 0;
    g_stats.lastMode = 0;
    g_stats.lastGapMs = 0;
    g_stats.start = GetTickCount();
}
static std::atomic<DWORD> g_modeVk{ DEFAULT_MODE_VK };
static std::atomic<bool> g_modeSwitchEnabled{ true };
static std::atomic<DWORD> g_hideVk{ 0 };
static bool g_taskbarHidden = false;
static bool g_keyConfigured = false;

static std::string ModeName(char m) { return m ? std::string(1, m) : std::string("OFF"); }
static bool IsClassicMode(char c) {
    return c == 'X' || c == 'Z' || c == 'C' || c == 'V';
}
static bool ModeEnabled(char m, unsigned mask) {
    if (m >= 'a' && m <= 'z') m = (char)(m - 32);
    if (m < 'A' || m > 'Z' || m == 'R') return false;
    return (mask & ModeBit(m)) != 0;
}
static int AppendModes(char* out, int cap, unsigned mask) {
    int n = 0;
    for (int i = 0; i < 4; i++)
        if (n < cap && ModeEnabled(MODE_LETTERS[i], mask)) out[n++] = MODE_LETTERS[i];
    for (char c = 'A'; c <= 'Z'; ++c)
        if (n < cap && !IsClassicMode(c) && ModeEnabled(c, mask)) out[n++] = c;
    return n;
}
static char FirstMode(unsigned mask) {
    char letters[26];
    int n = AppendModes(letters, 26, mask);
    return n ? letters[0] : 0;
}
static int ExtraCount(unsigned mask) {
    int n = 0;
    for (char c = 'A'; c <= 'Z'; ++c)
        if (!IsClassicMode(c) && ModeEnabled(c, mask)) n++;
    return n;
}
static char ExtraLetter(unsigned mask, int index) {
    int n = 0;
    for (char c = 'A'; c <= 'Z'; ++c) {
        if (IsClassicMode(c) || !ModeEnabled(c, mask)) continue;
        if (n++ == index) return c;
    }
    return 0;
}
static std::wstring CycleText() {
    char letters[26];
    int n = AppendModes(letters, 26, g_modeMask.load());
    std::wstring s = g_opts.includeOff ? L"OFF" : L"";
    for (int i = 0; i < n; i++) {
        if (!s.empty()) s += L" -> ";
        s += (wchar_t)letters[i];
    }
    return s;
}

static std::atomic<DWORD> g_robloxPid{ 0 };
static std::atomic<DWORD> g_lastRPress{ 0 };

static std::string Narrow(const std::wstring& w) {
    std::string s;
    s.reserve(w.size());
    for (wchar_t c : w) s += (c < 128) ? (char)c : '?';
    return s;
}
static std::wstring TrimW(std::wstring s) {
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r' || s.back() == L' ' || s.back() == L'\t')) s.pop_back();
    size_t start = s.find_first_not_of(L" \t\r\n");
    return start == std::wstring::npos ? L"" : s.substr(start);
}
static std::wstring NormVersion(std::wstring v) {
    v = TrimW(v);
    while (!v.empty() && (v.front() == L'"' || v.front() == L'\'')) v.erase(v.begin());
    while (!v.empty() && (v.back() == L'"' || v.back() == L'\'')) v.pop_back();
    v = TrimW(v);
    for (auto& c : v) c = (wchar_t)towlower(c);
    if (v.rfind(L"version-", 0) == 0) v = v.substr(8);
    return v;
}
static bool SameVersion(const std::wstring& a, const std::wstring& b) {
    return !a.empty() && !b.empty() && NormVersion(a) == NormVersion(b);
}

constexpr UINT WM_APP_CYCLE_MODE = WM_APP + 1;
constexpr UINT WM_APP_STATUS     = WM_APP + 2;
constexpr UINT WM_APP_TRAY       = WM_APP + 3;
constexpr UINT WM_APP_KEY_CAPTURED = WM_APP + 4;
constexpr UINT WM_APP_REFRESH = WM_APP + 5;
constexpr UINT WM_APP_FIRED = WM_APP + 6;
constexpr UINT WM_APP_UPDATE_STATUS = WM_APP + 7;
constexpr UINT WM_APP_UPDATE_READY = WM_APP + 8;
constexpr UINT WM_APP_TOGGLE_TASKBAR = WM_APP + 9;
constexpr UINT WM_APP_OPEN_SETTINGS = WM_APP + 10;
constexpr UINT WM_APP_TOGGLE_MACROS = WM_APP + 11;
constexpr UINT WM_APP_CHECK_UPDATE = WM_APP + 12;
constexpr UINT WM_APP_HOOK_READY = WM_APP + 13;
constexpr UINT WM_APP_SCREENSHOT_INPUT = WM_APP + 14;
static HWND g_mainHwnd = nullptr;
static HWND g_kbHwnd = nullptr;
static std::atomic<bool> g_kbIsFg{ false };
static std::atomic<bool> g_kbCapturing{ false };
static std::atomic<unsigned> g_captureSession{ 0 };
static std::atomic<DWORD> g_macroToggleVk{ 0 }, g_fxVk{ 0 }, g_sangVk{ 0 };
static std::atomic<bool> g_fxEnabled{ true }, g_sangEnabled{ true };
static std::atomic<DWORD> g_repeatKeys[MACRO_COUNT];
static std::atomic<unsigned> g_repeatMask{ 0 };
static std::atomic<bool> g_stopRepeatsOnSwitch{ true };
static std::atomic<int> g_repeatDelayMs{ RANGE_REPEAT_MS.def };
static std::atomic<bool> g_resumeHeldRepeats{ false };
static std::atomic<int> g_fxDelayMs{ RANGE_FX_MS.def };
static std::atomic<int> g_sangDelayMs{ RANGE_SANG_MS.def };
static std::atomic<bool> g_profilePromptOpen{ false };
static std::mutex g_statusMutex;
static std::wstring g_status = L"Waiting for Roblox";

static void SetStatus(const std::wstring& s, int popup = 0) {
    {
        std::lock_guard<std::mutex> lock(g_statusMutex);
        g_status = s;
    }
    std::cout << Narrow(s) << "\n";
    if (g_mainHwnd) PostMessageW(g_mainHwnd, WM_APP_STATUS, popup, 0);
}
static std::wstring GetStatus() {
    std::lock_guard<std::mutex> lock(g_statusMutex);
    return g_status;
}

typedef LONG (NTAPI *NtReadVirtualMemoryFn)(HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
static NtReadVirtualMemoryFn g_ntRead = nullptr;
static void InitNtRead() {
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    if (!nt) nt = LoadLibraryW(L"ntdll.dll");
    if (nt) g_ntRead = (NtReadVirtualMemoryFn)GetProcAddress(nt, "NtReadVirtualMemory");
}
static bool RPM(HANDLE hProc, uintptr_t addr, void* buf, size_t size) {
    if (!g_ntRead) InitNtRead();
    if (g_ntRead) {
        SIZE_T got = 0;
        if (g_ntRead(hProc, (PVOID)addr, buf, size, &got) >= 0 && got == size) return true;
    }
    SIZE_T bytesRead = 0;
    return ReadProcessMemory(hProc, (LPCVOID)addr, buf, size, &bytesRead) && bytesRead == size;
}
static uint64_t ReadPtr(HANDLE hProc, uintptr_t addr) {
    uint64_t v = 0;
    if (!RPM(hProc, addr, &v, sizeof(v))) return 0;
    return v;
}
static bool IsPlausiblePtr(uint64_t v) {
    return v >= 0x10000 && v < 0x800000000000ULL && v != 0x7FFFFFFFFFFFFFFFULL;
}
static std::string ReadRbxString(HANDLE hProc, uint64_t addr) {
    if (!IsPlausiblePtr(addr)) return "";
    const uintptr_t lenOff = (OFF.StringLength >= 8 && OFF.StringLength <= 32) ? OFF.StringLength : 16;
    const uintptr_t capOff = lenOff + 8;
    uint8_t raw[40] = { 0 };
    const size_t need = (size_t)(capOff + 8);
    if (need > sizeof(raw)) return "";
    if (!RPM(hProc, addr, raw, need)) return "";
    uint64_t strLen, capacity;
    memcpy(&strLen, raw + lenOff, 8);
    memcpy(&capacity, raw + capOff, 8);
    if (strLen == 0 || strLen > 128) return "";
    auto extractAscii = [](const uint8_t* p, size_t maxLen) -> std::string {
        std::string out;
        for (size_t i = 0; i < maxLen; i++) {
            uint8_t ch = p[i];
            if (ch == 0 || ch < 32 || ch > 126) break;
            out += (char)ch;
        }
        return out;
    };
    if (capacity <= 15) return extractAscii(raw, (size_t)std::min<uint64_t>(strLen, 15));
    if (strLen > capacity || capacity > 4096) return "";
    uint64_t strPtr;
    memcpy(&strPtr, raw, 8);
    if (!IsPlausiblePtr(strPtr)) return "";
    size_t readLen = (size_t)std::min<uint64_t>(strLen, 127);
    std::vector<uint8_t> buf(readLen);
    if (!RPM(hProc, strPtr, buf.data(), readLen)) return "";
    return extractAscii(buf.data(), readLen);
}
static std::string ReadName(HANDLE hProc, uint64_t instance) {
    if (!OFF.Instance_NameContainer) {
        uint64_t namePtr = ReadPtr(hProc, instance + OFF.Instance_Name);
        if (!namePtr) return "";
        std::string nm = ReadRbxString(hProc, namePtr);
        return nm.empty() ? ReadRbxString(hProc, namePtr + 8) : nm;
    }
    uint64_t container = ReadPtr(hProc, instance + OFF.Instance_NameContainer);
    if (!container) return "";
    return ReadRbxString(hProc, container + OFF.Instance_Name);
}
static std::string ReadClassName(HANDLE hProc, uint64_t instance) {
    if (!OFF.Instance_ClassDescriptor || !OFF.Instance_ClassName) return "";
    uint64_t desc = ReadPtr(hProc, instance + OFF.Instance_ClassDescriptor);
    if (!IsPlausiblePtr(desc)) return "";
    uint64_t namePtr = ReadPtr(hProc, desc + OFF.Instance_ClassName);
    if (!IsPlausiblePtr(namePtr)) return "";
    return ReadRbxString(hProc, namePtr);
}

static uint64_t g_childStride = 0x10;
static uint64_t g_childSlot = 0;
static uintptr_t g_childBaseOff = 0;
static int g_childEndMode = 0;
static bool g_childrenIndirect = true;

static void SetChildLayout() {
    g_childBaseOff = OFF.ChildrenStart;
    g_childEndMode = 0;
    g_childrenIndirect = true;
    g_childStride = 0x10;
    g_childSlot = 0;
}

struct ChildSpan {
    uint64_t start = 0;
    uint64_t end = 0;
    uint64_t endAddr = 0;
    uintptr_t baseOff = 0;
    int endMode = 0;
    bool indirect = false;
    int named = 0;
    bool ok = false;
};

static ChildSpan ProbeChildren(HANDLE hProc, uint64_t parent, uintptr_t baseOff, int endMode, bool indirect) {
    ChildSpan sp;
    if (!baseOff) baseOff = OFF.ChildrenStart;
    uint64_t s = ReadPtr(hProc, parent + baseOff);
    if (!IsPlausiblePtr(s)) return sp;
    if (indirect) {
        uint64_t endOff = OFF.ChildrenEnd ? OFF.ChildrenEnd : 8;
        uint64_t b = ReadPtr(hProc, s);
        sp.endAddr = s + endOff;
        uint64_t e = ReadPtr(hProc, sp.endAddr);
        if (!IsPlausiblePtr(b) || e <= b) return sp;
        sp.start = b;
        sp.end = e;
        sp.ok = true;
        return sp;
    }
    sp.endAddr = endMode ? parent + OFF.ChildrenEnd : parent + baseOff + OFF.ChildrenEnd;
    uint64_t e = ReadPtr(hProc, sp.endAddr);
    if (e <= s) return sp;
    sp.start = s;
    sp.end = e;
    sp.ok = true;
    return sp;
}

static bool ReadChildRange(HANDLE hProc, uint64_t parent, uint64_t& start, uint64_t& count) {
    start = 0;
    count = 0;
    ChildSpan sp = ProbeChildren(hProc, parent, g_childBaseOff, g_childEndMode, g_childrenIndirect);
    if (!sp.ok) return true;
    if ((sp.end - sp.start) / g_childStride > MAX_CHILDREN) return false;
    start = sp.start;
    count = (sp.end - sp.start) / g_childStride;
    return true;
}
static std::vector<uint64_t> GetChildren(HANDLE hProc, uint64_t parent) {
    std::vector<uint64_t> kids;
    uint64_t start, count;
    if (!ReadChildRange(hProc, parent, start, count) || count == 0) return kids;
    size_t perEntry = (size_t)(g_childStride / 8);
    size_t slot = (size_t)(g_childSlot / 8);
    std::vector<uint64_t> raw((size_t)count * perEntry);
    if (!RPM(hProc, start, raw.data(), raw.size() * sizeof(uint64_t))) return kids;
    for (size_t i = 0; i + perEntry <= raw.size(); i += perEntry) {
        uint64_t v = raw[i + slot];
        if (v) kids.push_back(v);
    }
    return kids;
}
static uint64_t FindChild(HANDLE hProc, uint64_t parent, const std::string& targetName) {
    for (uint64_t c : GetChildren(hProc, parent))
        if (ReadName(hProc, c) == targetName) return c;
    return 0;
}
static uint64_t FindChildOfClass(HANDLE hProc, uint64_t parent, const std::string& className) {
    for (uint64_t c : GetChildren(hProc, parent))
        if (ReadClassName(hProc, c) == className) return c;
    return 0;
}
static bool DataModelHasChildren(HANDLE hProc, uint64_t dm) {
    uint64_t ptr = ReadPtr(hProc, dm + OFF.ChildrenStart);
    if (!IsPlausiblePtr(ptr)) return false;
    uint64_t s = ReadPtr(hProc, ptr);
    uint64_t e = ReadPtr(hProc, ptr + (OFF.ChildrenEnd ? OFF.ChildrenEnd : 8));
    return IsPlausiblePtr(s) && IsPlausiblePtr(e) && e > s;
}
static uint64_t ResolveDataModel(HANDLE hProc, uint64_t base) {
    if (OFF.VisualEngine_Pointer && OFF.VisualEngine_FakeDataModel && OFF.FDM_RealDM) {
        uint64_t ve = ReadPtr(hProc, base + OFF.VisualEngine_Pointer);
        if (IsPlausiblePtr(ve)) {
            uint64_t fdm = ReadPtr(hProc, ve + OFF.VisualEngine_FakeDataModel);
            if (IsPlausiblePtr(fdm)) {
                uint64_t dm = ReadPtr(hProc, fdm + OFF.FDM_RealDM);
                if (IsPlausiblePtr(dm) && DataModelHasChildren(hProc, dm)) return dm;
            }
        }
    }
    if (OFF.FDM_Pointer && OFF.FDM_RealDM) {
        uint64_t fdm = ReadPtr(hProc, base + OFF.FDM_Pointer);
        if (IsPlausiblePtr(fdm)) {
            uint64_t dm = ReadPtr(hProc, fdm + OFF.FDM_RealDM);
            if (IsPlausiblePtr(dm) && DataModelHasChildren(hProc, dm)) return dm;
        }
    }
    return 0;
}
static bool OffsetsTraversable(HANDLE hProc, uint64_t base) {
    SetChildLayout();
    uint64_t dm = ResolveDataModel(hProc, base);
    if (!dm) return false;
    return FindChildOfClass(hProc, dm, "Players") != 0 || FindChild(hProc, dm, "Players") != 0;
}
enum SoruSound { SOUND_NONE = 0, SOUND_SORU, SOUND_V4 };
static SoruSound FindSoruSound(HANDLE hProc, uint64_t part) {
    for (uint64_t c : GetChildren(hProc, part)) {
        std::string nm = ReadName(hProc, c);
        if (nm == "Soru") return SOUND_SORU;
        if (nm == "DodgeQuick") return SOUND_V4;
    }
    return SOUND_NONE;
}
static bool GetInstancePosition(HANDLE hProc, uint64_t instance, float& x, float& y, float& z) {
    uint64_t primAddr = ReadPtr(hProc, instance + OFF.BasePart_Primitive);
    if (!primAddr) return false;
    float pos[3];
    if (!RPM(hProc, primAddr + OFF.Primitive_Position, pos, sizeof(pos))) return false;
    x = pos[0]; y = pos[1]; z = pos[2];
    return true;
}

static int CountNamedChildren(HANDLE hProc, const ChildSpan& sp, int& namedEven, int& namedOdd) {
    namedEven = namedOdd = 0;
    if (!sp.ok) return 0;
    const uint64_t n = std::min<uint64_t>((sp.end - sp.start) / 8, 128);
    for (uint64_t i = 0; i < n; i++) {
        uint64_t c = ReadPtr(hProc, sp.start + i * 8);
        if (c && !ReadName(hProc, c).empty()) ++(i % 2 ? namedOdd : namedEven);
    }
    return namedEven + namedOdd;
}
static void ScoreSpan(HANDLE hProc, ChildSpan& sp) {
    int even = 0, odd = 0;
    sp.named = CountNamedChildren(hProc, sp, even, odd);
}
static uint64_t ScanChildByName(HANDLE hProc, const ChildSpan& sp, const char* name, uint64_t& hitIndex) {
    hitIndex = 0;
    const uint64_t qwords = std::min<uint64_t>((sp.end - sp.start) / 8, 256);
    if (!qwords) return 0;
    std::vector<uint64_t> raw((size_t)qwords);
    if (!RPM(hProc, sp.start, raw.data(), (size_t)qwords * sizeof(uint64_t))) return 0;
    for (uint64_t i = 0; i < qwords; i++) {
        uint64_t c = raw[(size_t)i];
        if (!IsPlausiblePtr(c)) continue;
        if (ReadName(hProc, c) == name) {
            hitIndex = i;
            return c;
        }
    }
    return 0;
}

static std::vector<ChildSpan> CollectChildSpans(HANDLE hProc, uint64_t obj) {
    std::vector<ChildSpan> out;
    std::vector<uintptr_t> offs = { OFF.ChildrenStart };
    for (uintptr_t d = 1; d <= 2; d++) {
        offs.push_back(OFF.ChildrenStart + 8 * d);
        if (OFF.ChildrenStart > 8 * d) offs.push_back(OFF.ChildrenStart - 8 * d);
    }
    auto add = [&](uint64_t s, uint64_t e, uintptr_t off, int mode, bool ind) {
        if (!IsPlausiblePtr(s) || e <= s) return;
        if ((e - s) / 8 > MAX_CHILDREN) return;
        ChildSpan sp;
        sp.start = s;
        sp.end = e;
        sp.baseOff = off;
        sp.endMode = mode;
        sp.indirect = ind;
        sp.ok = true;
        out.push_back(sp);
    };
    for (uintptr_t off : offs) {
        uint64_t s = ReadPtr(hProc, obj + off);
        if (!IsPlausiblePtr(s)) continue;
        add(s, ReadPtr(hProc, obj + off + OFF.ChildrenEnd), off, 0, false);
        if (OFF.ChildrenEnd > off) add(s, ReadPtr(hProc, obj + OFF.ChildrenEnd), off, 1, false);
        add(ReadPtr(hProc, s), ReadPtr(hProc, s + 8), off, 0, true);
    }
    return out;
}

static int CountContainers(HANDLE hProc, uint64_t obj) {
    int n = 0;
    for (uintptr_t off = 0x08; off <= 0x300; off += 8) {
        uint64_t c = ReadPtr(hProc, obj + off);
        if (!IsPlausiblePtr(c)) continue;
        uint64_t b = ReadPtr(hProc, c);
        uint64_t e = ReadPtr(hProc, c + 8);
        if (IsPlausiblePtr(b) && e > b && (e - b) / 8 <= 4096) n++;
    }
    return n;
}

struct ChildHit {
    uint64_t players = 0;
    uint64_t workspace = 0;
    uintptr_t baseOff = 0;
    uint64_t stride = 8;
};

static bool BruteChildren(HANDLE hProc, uint64_t obj, ChildHit& hit) {
    for (uintptr_t off = 0x08; off <= 0x300; off += 8) {
        uint64_t c = ReadPtr(hProc, obj + off);
        if (!IsPlausiblePtr(c)) continue;
        uint64_t b = ReadPtr(hProc, c);
        uint64_t e = ReadPtr(hProc, c + 8);
        if (!IsPlausiblePtr(b) || e <= b) continue;
        const uint64_t span = e - b;
        for (uint64_t stride : { 0x10ULL, 8ULL }) {
            const uint64_t n = span / stride;
            if (n == 0 || n > 512) continue;
            const size_t per = (size_t)(stride / 8);
            std::vector<uint64_t> raw((size_t)std::min<uint64_t>(n, 128) * per);
            if (!RPM(hProc, b, raw.data(), raw.size() * sizeof(uint64_t))) continue;
            uint64_t p = 0, w = 0;
            for (size_t i = 0; i + per <= raw.size(); i += per) {
                uint64_t v = raw[i];
                if (!IsPlausiblePtr(v)) continue;
                std::string nm = ReadName(hProc, v);
                if (nm == "Players") p = v;
                else if (nm == "Workspace") w = v;
                if (p && w) break;
            }
            if (p && w) {
                hit.players = p;
                hit.workspace = w;
                hit.baseOff = off;
                hit.stride = stride;
                return true;
            }
        }
    }
    return false;
}

static bool ResolveDataModelChildren(HANDLE hProc, uint64_t dataModel, uint64_t& players, uint64_t& workspace,
                                     std::wstring& diag, int& spanCount) {
    players = 0;
    workspace = 0;
    spanCount = 0;
    const std::string dmName = ReadName(hProc, dataModel);

    uint64_t wsDirect = 0;
    if (OFF.DM_Workspace) {
        wsDirect = ReadPtr(hProc, dataModel + OFF.DM_Workspace);
        if (wsDirect && ReadName(hProc, wsDirect) != "Workspace") wsDirect = 0;
    }

    std::vector<ChildSpan> spans = CollectChildSpans(hProc, dataModel);
    spanCount = (int)spans.size();
    if (spans.empty()) {
        wchar_t b[96];
        swprintf(b, 96, L"dm='%hs' no child span", dmName.empty() ? "?" : dmName.c_str());
        diag = b;
        return false;
    }
    for (ChildSpan& sp : spans) ScoreSpan(hProc, sp);
    std::stable_sort(spans.begin(), spans.end(), [](const ChildSpan& a, const ChildSpan& b) { return a.named > b.named; });

    int tried = 0;
    for (ChildSpan& sp : spans) {
        if (tried++ >= 10) break;
        if (sp.named < 1) break;
        uint64_t pIdx = 0, wIdx = 0;
        uint64_t p = ScanChildByName(hProc, sp, "Players", pIdx);
        if (!p) continue;
        uint64_t w = ScanChildByName(hProc, sp, "Workspace", wIdx);
        if (!w) continue;
        players = p;
        workspace = wsDirect ? wsDirect : w;
        g_childBaseOff = sp.baseOff;
        g_childEndMode = sp.endMode;
        g_childrenIndirect = sp.indirect;
        if ((pIdx % 2) == (wIdx % 2)) {
            g_childStride = 0x10;
            g_childSlot = (pIdx % 2) * 8;
        } else {
            g_childStride = 8;
            g_childSlot = 0;
        }
        return true;
    }

    std::wstring names;
    {
        const uint64_t q = std::min<uint64_t>((spans[0].end - spans[0].start) / 8, 6);
        for (uint64_t i = 0; i < q; i++) {
            uint64_t c = ReadPtr(hProc, spans[0].start + i * 8);
            std::string nm = c ? ReadName(hProc, c) : "";
            if (!names.empty()) names += L",";
            names += nm.empty() ? std::wstring(L"?") : std::wstring(nm.begin(), nm.end());
        }
    }
    wchar_t head[160];
    swprintf(head, 160, L"dm='%hs' top=[%hs] cs=0x%llx ce=0x%llx Players/Workspace not found",
        dmName.empty() ? "?" : dmName.c_str(), Narrow(names).c_str(),
        (unsigned long long)OFF.ChildrenStart, (unsigned long long)OFF.ChildrenEnd);
    diag = head;
    return false;
}

struct WatchRoot {
    std::string label;
    uint64_t addr = 0;
    uint64_t count = 0;
    uint64_t listStart = 0;
    uint64_t endAddr = 0;
    bool init = false;
};
static bool CacheChildSpan(HANDLE hProc, WatchRoot& root, uint64_t& start, uint64_t& count) {
    ChildSpan sp = ProbeChildren(hProc, root.addr, g_childBaseOff, g_childEndMode, g_childrenIndirect);
    if (!sp.ok) {
        root.listStart = root.endAddr = 0;
        start = count = 0;
        return true;
    }
    if ((sp.end - sp.start) / g_childStride > MAX_CHILDREN) return false;
    root.listStart = sp.start;
    root.endAddr = sp.endAddr;
    start = sp.start;
    count = (sp.end - sp.start) / g_childStride;
    return true;
}
static std::vector<uint64_t> GetNewChildrenTail(HANDLE hProc, WatchRoot& root) {
    std::vector<uint64_t> kids;
    uint64_t start = root.listStart, count = 0;
    bool cached = false;
    if (root.endAddr && root.listStart) {
        uint64_t end = ReadPtr(hProc, root.endAddr);
        if (end >= root.listStart) {
            count = (end - root.listStart) / g_childStride;
            cached = count <= MAX_CHILDREN && (count + 64 >= root.count || !root.init);
        }
    }
    if (!cached && !CacheChildSpan(hProc, root, start, count)) return kids;
    if (cached) start = root.listStart;
    if (root.init && count > root.count) {
        uint64_t n = count - root.count;
        if (n > 64) n = 64;
        const size_t perEntry = (size_t)(g_childStride / 8);
        const size_t slot = (size_t)(g_childSlot / 8);
        if (perEntry == 0) { root.count = count; root.init = true; return kids; }
        std::vector<uint64_t> raw((size_t)n * perEntry);
        uint64_t at = start + root.count * g_childStride;
        if (!RPM(hProc, at, raw.data(), raw.size() * sizeof(uint64_t))) return kids;
        for (size_t i = 0; i + perEntry <= raw.size(); i += perEntry) {
            uint64_t v = raw[i + slot];
            if (v) kids.push_back(v);
        }
        root.count += n;
    } else {
        root.count = count;
    }
    root.init = true;
    return kids;
}

static std::vector<DWORD> EnumPIDsByName(const wchar_t* name, int* outTotalSeen = nullptr) {
    std::vector<DWORD> pids;
    if (outTotalSeen) *outTotalSeen = -1;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) return pids;
    if (outTotalSeen) *outTotalSeen = 0;
    PROCESSENTRY32W pe = { sizeof(pe) };
    if (Process32FirstW(hSnap, &pe)) {
        do {
            if (outTotalSeen) (*outTotalSeen)++;
            if (_wcsicmp(pe.szExeFile, name) == 0) pids.push_back(pe.th32ProcessID);
        } while (Process32NextW(hSnap, &pe));
    }
    CloseHandle(hSnap);
    if (pids.empty()) {
        HANDLE hLoose = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hLoose == INVALID_HANDLE_VALUE) return pids;
        PROCESSENTRY32W le = { sizeof(le) };
        if (Process32FirstW(hLoose, &le)) {
            do {
                if (_wcsicmp(le.szExeFile, L"RobloxStudioBeta.exe") == 0) continue;
                if (_wcsnicmp(le.szExeFile, L"Roblox", 6) == 0) pids.push_back(le.th32ProcessID);
            } while (Process32NextW(hLoose, &le));
        }
        CloseHandle(hLoose);
    }
    return pids;
}
static uint64_t GetModuleBase(DWORD pid, HANDLE hProc, const wchar_t* moduleName) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W me = { sizeof(me) };
        uint64_t base = 0;
        if (Module32FirstW(hSnap, &me)) {
            base = (uint64_t)me.modBaseAddr;
            do {
                if (_wcsicmp(me.szModule, moduleName) == 0) { base = (uint64_t)me.modBaseAddr; break; }
            } while (Module32NextW(hSnap, &me));
        }
        CloseHandle(hSnap);
        if (base) return base;
    }
    HMODULE mods[512];
    DWORD needed = 0;
    if (hProc && EnumProcessModulesEx(hProc, mods, sizeof(mods), &needed, LIST_MODULES_ALL)) {
        const size_t count = (std::min)((size_t)(needed / sizeof(HMODULE)), (size_t)512);
        for (size_t i = 0; i < count; i++) {
            wchar_t modName[MAX_PATH] = {};
            if (GetModuleBaseNameW(hProc, mods[i], modName, MAX_PATH) == 0) continue;
            if (_wcsicmp(modName, moduleName) != 0) continue;
            MODULEINFO info{};
            if (GetModuleInformation(hProc, mods[i], &info, sizeof(info)) && info.lpBaseOfDll)
                return (uint64_t)info.lpBaseOfDll;
        }
        MODULEINFO main{};
        if (count > 0 && GetModuleInformation(hProc, mods[0], &main, sizeof(main)) && main.lpBaseOfDll)
            return (uint64_t)main.lpBaseOfDll;
    }
    return 0;
}
static HANDLE OpenForRead(DWORD pid, DWORD& lastError) {
    const DWORD masks[] = {
        0x1F0FFF,
        PROCESS_ALL_ACCESS,
        PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION,
        PROCESS_VM_READ | PROCESS_QUERY_INFORMATION,
        PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ
    };
    for (DWORD mask : masks) {
        HANDLE h = OpenProcess(mask, FALSE, pid);
        if (h) return h;
        lastError = GetLastError();
    }
    return nullptr;
}
struct EnumWinCtx { DWORD pid; bool found; };
static BOOL CALLBACK HasWindowProc(HWND hwnd, LPARAM lparam) {
    auto* ctx = (EnumWinCtx*)lparam;
    DWORD winPid = 0;
    GetWindowThreadProcessId(hwnd, &winPid);
    if (winPid == ctx->pid && IsWindowVisible(hwnd) && GetWindow(hwnd, GW_OWNER) == nullptr) {
        ctx->found = true;
        return FALSE;
    }
    return TRUE;
}
static bool HasWindow(DWORD pid) {
    EnumWinCtx ctx{ pid, false };
    EnumWindows(HasWindowProc, (LPARAM)&ctx);
    return ctx.found;
}
static bool RobloxIsForeground(DWORD pid) {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD fgPid = 0;
    GetWindowThreadProcessId(fg, &fgPid);
    if (fgPid == pid) return true;
    HWND root = GetAncestor(fg, GA_ROOTOWNER);
    DWORD rootPid = 0;
    if (root) GetWindowThreadProcessId(root, &rootPid);
    return rootPid == pid;
}

static std::wstring GetRobloxVersionString(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return L"";
    wchar_t path[MAX_PATH] = {};
    DWORD size = MAX_PATH;
    bool ok = QueryFullProcessImageNameW(h, 0, path, &size);
    CloseHandle(h);
    if (!ok) return L"";
    std::wstring p(path);
    size_t pos = p.find(L"version-");
    if (pos == std::wstring::npos) return L"";
    size_t end = p.find(L'\\', pos);
    if (end == std::wstring::npos) end = p.size();
    return p.substr(pos, end - pos);
}

static bool HttpGetText(const std::wstring& host, const std::wstring& path, std::string& outBody) {
    HINTERNET hSession = WinHttpOpen(L"MetaSoru/1.0", WINHTTP_ACCESS_TYPE_NO_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return false;
    WinHttpSetTimeouts(hSession, 3000, 3000, 3000, 3000);

    HINTERNET hConnect = WinHttpConnect(hSession, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return false; }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return false; }

    bool ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
        && WinHttpReceiveResponse(hRequest, nullptr);

    if (ok) {
        DWORD status = 0, statusSize = sizeof(status);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
        if (status != 200) ok = false;
    }

    if (ok) {
        DWORD avail = 0;
        do {
            avail = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &avail)) break;
            if (avail == 0) break;
            std::vector<char> buf(avail);
            DWORD read = 0;
            if (!WinHttpReadData(hRequest, buf.data(), avail, &read)) break;
            outBody.append(buf.data(), read);
        } while (avail > 0);
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return ok && !outBody.empty();
}

static bool HttpGetTextBounded(const std::wstring& host, const std::wstring& path, std::string& outBody, int timeoutMs) {
    auto promise = std::make_shared<std::promise<std::pair<bool, std::string>>>();
    std::future<std::pair<bool, std::string>> fut = promise->get_future();

    std::thread([host, path, promise]() {
        std::string body;
        bool ok = HttpGetText(host, path, body);
        promise->set_value({ ok, std::move(body) });
    }).detach();

    if (fut.wait_for(std::chrono::milliseconds(timeoutMs)) != std::future_status::ready)
        return false;

    auto result = fut.get();
    outBody = std::move(result.second);
    return result.first;
}

constexpr const wchar_t* APP_VERSION = L"1.1.6";
constexpr const wchar_t* UPDATE_API_HOST = L"api.github.com";
constexpr const wchar_t* UPDATE_API_PATH = L"/repos/zxnkyzzzzz/metasoru/releases/latest";
constexpr const char* UPDATE_URL_PREFIX = "https://github.com/zxnkyzzzzz/metasoru/releases/download/";
constexpr const char* UPDATE_ASSET = "MetaSoru.exe";
constexpr ULONGLONG UPDATE_CHECK_EVERY_MS = 6ULL * 60 * 60 * 1000;
constexpr uint64_t UPDATE_MIN_BYTES = 100 * 1024;
constexpr uint64_t UPDATE_MAX_BYTES = 64ULL * 1024 * 1024;

static bool ParseVersion(const std::string& s, int out[3]) {
    out[0] = out[1] = out[2] = 0;
    size_t i = (!s.empty() && (s[0] == 'v' || s[0] == 'V')) ? 1 : 0;
    int part = 0;
    bool digits = false;
    for (; i < s.size() && part < 3; i++) {
        char c = s[i];
        if (c >= '0' && c <= '9') {
            out[part] = out[part] * 10 + (c - '0');
            digits = true;
            if (out[part] > 1000000) return false;
        } else if (c == '.' && digits) {
            part++;
            digits = false;
        } else {
            break;
        }
    }
    return digits || part > 0;
}
static bool IsNewerVersion(const std::string& latest, const std::string& current) {
    int a[3], b[3];
    if (!ParseVersion(latest, a) || !ParseVersion(current, b)) return false;
    for (int i = 0; i < 3; i++)
        if (a[i] != b[i]) return a[i] > b[i];
    return false;
}
static std::string Sha256Hex(const std::string& data) {
    UCHAR hash[32];
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, (PUCHAR)data.data(), (ULONG)data.size(), hash, sizeof(hash)) != 0)
        return "";
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (UCHAR c : hash) {
        out += hex[c >> 4];
        out += hex[c & 15];
    }
    return out;
}

struct UpdateInfo {
    bool ok = false;
    bool newer = false;
    std::string tag, url, digest;
    uint64_t size = 0;
    std::wstring error;
};
static std::string JsonStr(const json& o, const char* key) {
    auto it = o.find(key);
    return it != o.end() && it->is_string() ? it->get<std::string>() : std::string();
}
static UpdateInfo ParseLatestRelease(const std::string& body, const std::wstring& currentVersion) {
    UpdateInfo u;
    try {
        json j = json::parse(body);
        u.tag = JsonStr(j, "tag_name");
        auto assets = j.find("assets");
        if (assets != j.end() && assets->is_array()) {
            for (const json& a : *assets) {
                if (!a.is_object() || JsonStr(a, "name") != UPDATE_ASSET) continue;
                u.url = JsonStr(a, "browser_download_url");
                u.digest = JsonStr(a, "digest");
                auto sz = a.find("size");
                if (sz != a.end() && sz->is_number_unsigned()) u.size = sz->get<uint64_t>();
                break;
            }
        }
    } catch (const std::exception&) {
        u.error = L"unreadable response";
        return u;
    }
    int v[3];
    if (!ParseVersion(u.tag, v)) {
        u.error = L"release has no version tag";
        return u;
    }
    u.ok = true;
    u.newer = IsNewerVersion(u.tag, Narrow(currentVersion));
    if (u.newer && (u.url.rfind(UPDATE_URL_PREFIX, 0) != 0 || u.size < UPDATE_MIN_BYTES || u.size > UPDATE_MAX_BYTES)) {
        u.ok = false;
        u.error = L"release has no valid build";
    }
    return u;
}
static UpdateInfo QueryLatestRelease(const std::wstring& currentVersion) {
    std::string body;
    if (!HttpGetTextBounded(UPDATE_API_HOST, UPDATE_API_PATH, body, 12000)) {
        UpdateInfo u;
        u.error = L"can't reach GitHub";
        return u;
    }
    return ParseLatestRelease(body, currentVersion);
}
static bool DownloadUpdate(const UpdateInfo& u, std::string& data, std::wstring& err) {
    std::string rest = u.url.substr(8);
    size_t slash = rest.find('/');
    if (slash == std::string::npos) {
        err = L"bad download address";
        return false;
    }
    std::wstring host(rest.begin(), rest.begin() + slash), path(rest.begin() + slash, rest.end());
    data.clear();
    if (!HttpGetTextBounded(host, path, data, 90000)) {
        err = L"download failed";
        return false;
    }
    if (data.size() != u.size) {
        err = L"download is the wrong size";
        return false;
    }
    if (data.size() < 2 || data[0] != 'M' || data[1] != 'Z') {
        err = L"download is not an exe";
        return false;
    }
    static const std::string prefix = "sha256:";
    if (u.digest.rfind(prefix, 0) == 0) {
        std::string want = u.digest.substr(prefix.size());
        for (auto& c : want) c = (char)tolower((unsigned char)c);
        if (Sha256Hex(data) != want) {
            err = L"download failed the checksum";
            return false;
        }
    }
    return true;
}

static std::wstring SelfPath() {
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD cap = (DWORD)(sizeof(buf) / sizeof(buf[0]));
    DWORD n = GetModuleFileNameW(nullptr, buf, cap);
    return n && n < cap ? std::wstring(buf, n) : std::wstring();
}
static bool StageFile(const std::wstring& path, const std::string& data) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(f, data.data(), (DWORD)data.size(), &written, nullptr) && written == data.size();
    CloseHandle(f);
    if (!ok) DeleteFileW(path.c_str());
    return ok;
}
static bool SwapInUpdate(const std::wstring& self, std::wstring& err) {
    std::wstring staged = self + L".new", old = self + L".old";
    if (GetFileAttributesW(staged.c_str()) == INVALID_FILE_ATTRIBUTES) {
        err = L"the downloaded file is gone";
        return false;
    }
    DeleteFileW(old.c_str());
    if (!MoveFileExW(self.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        err = L"couldn't replace MetaSoru.exe";
        return false;
    }
    if (!MoveFileExW(staged.c_str(), self.c_str(), 0)) {
        err = L"can't move the new file into place";
        MoveFileExW(old.c_str(), self.c_str(), MOVEFILE_REPLACE_EXISTING);
        return false;
    }
    return true;
}

enum class UpdatePhase { Idle, Checking, Current, Downloading, Ready, Waiting, Installing, RestartRequired, Updated, Failed };
struct UpdateStatus {
    UpdatePhase phase = UpdatePhase::Idle;
    std::wstring message = std::wstring(L"Current version v") + APP_VERSION;
    bool manual = false;
};
static std::mutex g_updateMutex;
static UpdateStatus g_updateStatus;

static UpdateStatus ReadUpdateStatus() {
    std::lock_guard<std::mutex> lock(g_updateMutex);
    return g_updateStatus;
}
static void SetUpdateStatus(UpdatePhase phase, std::wstring message) {
    {
        std::lock_guard<std::mutex> lock(g_updateMutex);
        if (g_updateStatus.phase == phase && g_updateStatus.message == message) return;
        g_updateStatus.phase = phase;
        g_updateStatus.message = std::move(message);
    }
    if (g_mainHwnd) PostMessageW(g_mainHwnd, WM_APP_UPDATE_STATUS, 0, 0);
}
static bool UpdateReady(UpdatePhase phase) {
    return phase == UpdatePhase::Ready || phase == UpdatePhase::Waiting;
}
static const wchar_t* UpdateButtonLabel(UpdatePhase phase) {
    switch (phase) {
    case UpdatePhase::Checking: return L"Checking...";
    case UpdatePhase::Downloading: return L"Downloading...";
    case UpdatePhase::Installing: return L"Installing...";
    case UpdatePhase::Ready: case UpdatePhase::Waiting: return L"Install update";
    case UpdatePhase::RestartRequired: return L"Restart needed";
    default: return L"Check for updates";
    }
}
static bool BeginUpdateCheck(bool manual) {
    bool start = false;
    bool retryInstall = false;
    {
        std::lock_guard<std::mutex> lock(g_updateMutex);
        const auto phase = g_updateStatus.phase;
        if (phase == UpdatePhase::Idle || phase == UpdatePhase::Current || phase == UpdatePhase::Failed || phase == UpdatePhase::Updated) {
            g_updateStatus = { UpdatePhase::Checking, L"Checking GitHub for updates...", manual };
            start = true;
        } else if (manual) {
            g_updateStatus.manual = true;
            retryInstall = UpdateReady(phase);
        }
    }
    if (g_mainHwnd && (start || retryInstall))
        PostMessageW(g_mainHwnd, start ? WM_APP_UPDATE_STATUS : WM_APP_UPDATE_READY, 0, 0);
    return start;
}
static void RunUpdateCheck() try {
    UpdateInfo u = QueryLatestRelease(APP_VERSION);
    if (!u.ok) {
        SetUpdateStatus(UpdatePhase::Failed, L"Update check failed (" + u.error + L").");
        return;
    }
    if (!u.newer) {
        SetUpdateStatus(UpdatePhase::Current, std::wstring(L"You're up to date (v") + APP_VERSION + L").");
        return;
    }
    SetUpdateStatus(UpdatePhase::Downloading, L"Downloading MetaSoru " + std::wstring(u.tag.begin(), u.tag.end()) + L"...");
    std::wstring self = SelfPath(), err;
    std::string data;
    if (self.empty() || !DownloadUpdate(u, data, err)) {
        SetUpdateStatus(UpdatePhase::Failed, L"Update failed (" + (err.empty() ? std::wstring(L"can't locate MetaSoru.exe") : err) + L").");
        return;
    }
    if (!StageFile(self + L".new", data)) {
        SetUpdateStatus(UpdatePhase::Failed, L"Couldn't save the download beside MetaSoru.exe.");
        return;
    }
    SetUpdateStatus(UpdatePhase::Ready, L"Update downloaded.");
    if (g_mainHwnd) PostMessageW(g_mainHwnd, WM_APP_UPDATE_READY, 0, 0);
} catch (const std::exception&) {
    SetUpdateStatus(UpdatePhase::Failed, L"The update check couldn't finish. Try again.");
}
static void StartUpdateCheck() {
    if (!BeginUpdateCheck(true)) return;
    try { std::thread(RunUpdateCheck).detach(); }
    catch (const std::exception&) { SetUpdateStatus(UpdatePhase::Failed, L"The update check couldn't start. Try again."); }
}
static void CleanPreviousUpdateFiles() {
    std::wstring self = SelfPath();
    if (!self.empty()) {
        DeleteFileW((self + L".old").c_str());
        DeleteFileW((self + L".new").c_str());
    }
}
static void UpdateLoop() {
    std::this_thread::sleep_for(std::chrono::seconds(8));
    ULONGLONG last = 0;
    bool first = true;
    for (;;) {
        ULONGLONG now = GetTickCount64();
        if (g_autoUpdateOn.load() && (first || now - last >= UPDATE_CHECK_EVERY_MS)) {
            if (BeginUpdateCheck(false)) RunUpdateCheck();
            last = now;
            first = false;
        }
        std::this_thread::sleep_for(std::chrono::minutes(5));
    }
}

static std::optional<uintptr_t> GetOffsetField(const json& data, const char* cls, const char* field) {
    const json* root = &data;
    auto offsets = data.find("Offsets");
    if (offsets != data.end() && offsets->is_object()) root = &*offsets;
    auto entry = root->find(cls);
    if (entry == root->end() || !entry->is_object()) return std::nullopt;
    auto value = entry->find(field);
    if (value == entry->end()) return std::nullopt;
    if (value->is_number_integer()) return value->get<uintptr_t>();
    if (value->is_string()) {
        const std::string s = value->get<std::string>();
        try {
            size_t used = 0;
            uintptr_t v = (uintptr_t)std::stoull(s, &used, 0);
            if (used == s.size()) return v;
        } catch (...) {}
    }
    return std::nullopt;
}

static bool ParseOffsetsJson(const std::string& body, const Offsets& base, Offsets& out, std::wstring& outVersion) {
    try {
        json data = json::parse(body);

        Offsets fresh = base;
        bool missing = false;
        auto take = [&](const char* cls, const char* field, uintptr_t& dst, bool required) {
            auto v = GetOffsetField(data, cls, field);
            if (!v) {
                if (required) { missing = true; std::cout << "  falta campo: " << cls << "::" << field << "\n"; }
                return;
            }
            dst = *v;
        };
        take("VisualEngine", "Pointer", fresh.VisualEngine_Pointer, true);
        take("VisualEngine", "FakeDataModel", fresh.VisualEngine_FakeDataModel, true);
        take("FakeDataModel", "Pointer", fresh.FDM_Pointer, true);
        take("FakeDataModel", "RealDataModel", fresh.FDM_RealDM, true);
        take("Instance", "ChildrenStart", fresh.ChildrenStart, true);
        take("Instance", "ChildrenEnd", fresh.ChildrenEnd, true);
        take("Instance", "NameContainer", fresh.Instance_NameContainer, true);
        take("Instance", "Name", fresh.Instance_Name, true);
        take("Instance", "ClassDescriptor", fresh.Instance_ClassDescriptor, true);
        take("Instance", "ClassName", fresh.Instance_ClassName, true);
        take("DataModel", "Workspace", fresh.DM_Workspace, false);
        take("Workspace", "CurrentCamera", fresh.WS_CurrentCamera, false);
        take("Player", "LocalPlayer", fresh.LocalPlayer, true);
        take("Player", "ModelInstance", fresh.ModelInstance, true);
        take("Humanoid", "HumanoidRootPart", fresh.Humanoid_HumanoidRootPart, false);
        take("BasePart", "Primitive", fresh.BasePart_Primitive, true);
        take("Primitive", "Position", fresh.Primitive_Position, true);
        take("Primitive", "AssemblyLinearVelocity", fresh.Primitive_AssemblyLinearVelocity, false);
        if (auto v = GetOffsetField(data, "Misc", "StringLength")) fresh.StringLength = *v;
        if (fresh.StringLength < 8 || fresh.StringLength > 32) fresh.StringLength = 16;

        if (missing) return false;

        outVersion.clear();
        auto ver = data.find("Roblox Version");
        if (ver != data.end() && ver->is_string()) {
            std::string v = ver->get<std::string>();
            outVersion.assign(v.begin(), v.end());
        }
        out = fresh;
        return true;
    } catch (const std::exception& e) {
        std::cout << "  offsets.json invalido: " << e.what() << "\n";
        return false;
    }
}

static std::wstring GetMachineId() {
    wchar_t buf[64] = {};
    DWORD size = sizeof(buf);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Cryptography", L"MachineGuid",
        RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS)
        return buf;
    wchar_t name[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD nameLen = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameW(name, &nameLen);
    return name;
}
static std::wstring HashToHex(const std::wstring& s) {
    uint64_t h = 1469598103934665603ULL;
    for (wchar_t c : s) { h ^= (uint64_t)c; h *= 1099511628211ULL; }
    wchar_t hex[17];
    swprintf(hex, 17, L"%016llx", h);
    return hex;
}
static std::wstring GetCacheDir() {
    wchar_t* localAppData = nullptr;
    if (SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData) != S_OK || !localAppData)
        return L"";
    std::wstring base = localAppData;
    CoTaskMemFree(localAppData);
    return base + L"\\" + HashToHex(GetMachineId());
}
static std::wstring ExeDir() {
    std::wstring p = SelfPath();
    size_t s = p.find_last_of(L'\\');
    return s == std::wstring::npos ? std::wstring() : p.substr(0, s);
}
static std::wstring OffsetsCacheFile() {
    std::wstring d = ExeDir();
    return d.empty() ? std::wstring() : d + L"\\duyanh_offsets_cache.json";
}
static bool ReadFileAllW(const std::wstring& path, std::string& outBody) {
    if (path.empty()) return false;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD size = GetFileSize(f, nullptr);
    if (size == INVALID_FILE_SIZE) { CloseHandle(f); return false; }
    outBody.resize(size);
    DWORD read = 0;
    bool ok = ReadFile(f, outBody.data(), size, &read, nullptr) && read == size;
    CloseHandle(f);
    return ok;
}
static void WriteFileAllW(const std::wstring& path, const std::string& body) {
    if (path.empty()) return;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(f, body.data(), (DWORD)body.size(), &written, nullptr);
    CloseHandle(f);
}

static bool IsModifierVk(DWORD vk) {
    switch (vk) {
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
    case VK_MENU: case VK_LMENU: case VK_RMENU:
    case VK_LWIN: case VK_RWIN:
        return true;
    }
    return false;
}
static bool IsWinKey(DWORD key) { return key == VK_LWIN || key == VK_RWIN; }
static bool IsShiftKey(DWORD key) { return key == VK_SHIFT || key == VK_LSHIFT || key == VK_RSHIFT; }
static bool IsScreenshotBinding(DWORD binding) {
    const DWORD first = ShortcutFirst(binding), second = ShortcutSecond(binding);
    return first == VK_SNAPSHOT || second == VK_SNAPSHOT ||
        (IsWinKey(first) && (IsShiftKey(second) || second == VK_SPACE)) ||
        (IsShiftKey(first) && IsWinKey(second));
}
static bool IsShortcutKey(DWORD vk) {
    return vk > 0 && vk < SHORTCUT_KEY_LIMIT && vk != 0xff && vk != VK_PACKET && vk != VK_PROCESSKEY;
}
static bool IsShortcut(DWORD shortcut) {
    const DWORD first = ShortcutFirst(shortcut), second = ShortcutSecond(shortcut);
    return IsShortcutKey(first) && (!second || (IsShortcutKey(second) && first != second));
}
static std::wstring KeyName(DWORD vk) {
    switch (vk) {
    case VK_NUMPAD_ENTER: return L"Numpad Enter";
    case VK_LBUTTON: return L"Mouse 1";
    case VK_RBUTTON: return L"Mouse 2";
    case VK_MBUTTON: return L"Mouse 3";
    case VK_LSHIFT: return L"Left Shift";
    case VK_RSHIFT: return L"Right Shift";
    case VK_LCONTROL: return L"Left Ctrl";
    case VK_RCONTROL: return L"Right Ctrl";
    case VK_LMENU: return L"Left Alt";
    case VK_RMENU: return L"Right Alt";
    case VK_LWIN: return L"Left Win";
    case VK_RWIN: return L"Right Win";
    }
    if (vk == VK_XBUTTON1) return L"Mouse 4";
    if (vk == VK_XBUTTON2) return L"Mouse 5";
    if (vk == VK_PAUSE) return L"Pause";
    if (vk == VK_NUMLOCK) return L"Num Lock";
    if (vk == VK_SNAPSHOT) return L"Print Screen";
    UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC_EX);
    LONG lp = (LONG)((sc & 0xFF) << 16);
    if ((sc & 0xFF00) == 0xE000 || (sc & 0xFF00) == 0xE100) lp |= 1 << 24;
    wchar_t buf[64] = {};
    if ((sc & 0xFF) && GetKeyNameTextW(lp, buf, 64) > 0) return buf;
    wchar_t hex[16];
    swprintf(hex, 16, L"VK 0x%02X", (unsigned)vk);
    return hex;
}
static std::wstring ShortcutName(DWORD shortcut, bool compact = false) {
    const auto label = [compact](DWORD key) {
        if (compact) {
            switch (key) {
            case VK_LSHIFT: return std::wstring(L"L Shift");
            case VK_RSHIFT: return std::wstring(L"R Shift");
            case VK_LCONTROL: return std::wstring(L"L Ctrl");
            case VK_RCONTROL: return std::wstring(L"R Ctrl");
            case VK_LMENU: return std::wstring(L"L Alt");
            case VK_RMENU: return std::wstring(L"R Alt");
            case VK_LWIN: return std::wstring(L"L Win");
            case VK_RWIN: return std::wstring(L"R Win");
            case VK_LBUTTON: return std::wstring(L"M1");
            case VK_RBUTTON: return std::wstring(L"M2");
            case VK_MBUTTON: return std::wstring(L"M3");
            case VK_XBUTTON1: return std::wstring(L"M4");
            case VK_XBUTTON2: return std::wstring(L"M5");
            case VK_NUMPAD_ENTER: return std::wstring(L"Num Enter");
            }
        }
        return KeyName(key);
    };
    std::wstring name = label(ShortcutFirst(shortcut));
    if (DWORD second = ShortcutSecond(shortcut)) name += L" + " + label(second);
    return name;
}
static std::wstring ModeKeyStatus() {
    return g_opts.modeSwitchEnabled ? L"Mode key: " + ShortcutName(g_modeVk.load()) : L"Mode key disabled";
}
static std::wstring SettingsPath() {
    std::wstring dir = GetCacheDir();
    return dir.empty() ? L"" : dir + L"\\settings.cfg";
}
struct MacroConfig {
    std::wstring name;
    unsigned macros;
    int repeatDelayMs;
};
static bool MatchesMacroConfig(const Opts& opts, const MacroConfig& config) {
    return opts.macros == config.macros && opts.repeatDelayMs == config.repeatDelayMs;
}
constexpr int MAX_MACRO_CONFIGS = 64;
constexpr int MAX_MACRO_CONFIG_NAME = 40;
static std::vector<MacroConfig> g_macroConfigs;

static int FindMacroConfig(const std::vector<MacroConfig>& configs, const std::wstring& name) {
    for (int i = 0; i < (int)configs.size(); ++i)
        if (CompareStringOrdinal(configs[i].name.c_str(), -1, name.c_str(), -1, TRUE) == CSTR_EQUAL) return i;
    return -1;
}
static std::string MacroNameToUtf8(const std::wstring& name) {
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name.data(), (int)name.size(), nullptr, 0, nullptr, nullptr);
    if (!size) return {};
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name.data(), (int)name.size(), result.data(), size, nullptr, nullptr);
    return result;
}
static bool IsMacroConfigName(const std::wstring& name) {
    return !name.empty() && name.size() <= MAX_MACRO_CONFIG_NAME &&
        std::none_of(name.begin(), name.end(), [](wchar_t c) { return c < L' ' || c == 0x7f; }) &&
        !MacroNameToUtf8(name).empty();
}
static std::wstring MacroNameFromUtf8(const std::string& name) {
    if (name.empty() || name.size() > MAX_MACRO_CONFIG_NAME * 4) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.data(), (int)name.size(), nullptr, 0);
    if (!size) return {};
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.data(), (int)name.size(), result.data(), size);
    return TrimW(std::move(result));
}
static std::vector<MacroConfig> ParseMacroConfigs(const std::string& body) {
    constexpr char prefix[] = "\nMacroProfiles=";
    const size_t marker = body.find(prefix);
    if (marker == std::string::npos) return {};
    const size_t start = marker + sizeof(prefix) - 1;
    const auto profiles = json::parse(body.substr(start, body.find('\n', start) - start), nullptr, false);
    if (!profiles.is_array() || profiles.size() > MAX_MACRO_CONFIGS) return {};
    std::vector<MacroConfig> result;
    for (const auto& entry : profiles) {
        if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string() ||
            !entry.contains("macros") || !entry["macros"].is_number_unsigned() ||
            !entry.contains("speed") || !entry["speed"].is_number_unsigned()) return {};
        auto name = MacroNameFromUtf8(entry["name"].get_ref<const std::string&>());
        const auto macros = entry["macros"].get<uint64_t>(), speed = entry["speed"].get<uint64_t>();
        if (!IsMacroConfigName(name) || FindMacroConfig(result, name) >= 0 || macros > ALL_MACROS || speed >= MACRO_SPEED_COUNT) return {};
        const auto delay = entry.find("repeatDelayMs");
        const auto ms = delay != entry.end() && delay->is_number_unsigned() ? delay->get<uint64_t>() : 0;
        result.push_back({ std::move(name), (unsigned)macros, LoadRepeatDelay((int)speed, ms) });
    }
    return result;
}

static std::string SerializeSettings(DWORD vk, unsigned mask, const Opts& o, const std::vector<MacroConfig>& configs) {
    char modeChars[26];
    std::string modes(modeChars, modeChars + AppendModes(modeChars, 26, mask));
    std::string s = "ModeKey=" + std::to_string(vk) + "\nModes=" + modes +
        "\nModeSwitchEnabled=" + (o.modeSwitchEnabled ? "1" : "0") +
        "\nIncludeOff=" + (o.includeOff ? "1" : "0") +
        "\nMode=" + std::to_string((int)g_mode.load()) +
        "\nTipStyle=" + std::to_string(o.tipStyle) + "\nTipMs=" + std::to_string(o.tipMs) +
        "\nIndicator=" + std::to_string(o.indicator) + "\nRWindow=" + std::to_string(o.rWindowMs) +
        "\nMatchWindow=" + std::to_string(o.matchMs) + "\nCooldown=" + std::to_string(o.cooldownMs) +
        "\nStatusTip=" + (o.statusTip ? "1" : "0") + "\nRememberPos=" + (o.rememberPos ? "1" : "0") +
        "\nAutoUpdate=" + (o.autoUpdate ? "1" : "0") + "\nAccent=" + std::to_string(o.accent) + "\nAccentN=7" +
        "\nUseAttr=" + (o.useAttr ? "1" : "0") + "\nHideKey=" + std::to_string(o.hideKey) +
        "\nMacros=" + std::to_string(o.macros) + "\nMacroSpeed=" + std::to_string(std::max(0, MacroPreset(o.repeatDelayMs))) +
        "\nRepeatDelayMs=" + std::to_string(o.repeatDelayMs) +
        "\nStopRepeatsOnSwitch=" + (o.stopRepeatsOnSwitch ? "1" : "0") +
        "\nMacroToggleKey=" + std::to_string(o.macroToggleKey) +
        "\nMacroTogglePopup=" + (o.macroTogglePopup ? "1" : "0") +
        "\nMacroToggleSound=" + (o.macroToggleSound ? "1" : "0") +
        "\nResumeHeldRepeats=" + (o.resumeHeldRepeats ? "1" : "0") +
        "\nFxKey=" + std::to_string(o.fxKey) +
        "\nSangKey=" + std::to_string(o.sangKey) +
        "\nFxEnabled=" + (o.fxEnabled ? "1" : "0") +
        "\nSangEnabled=" + (o.sangEnabled ? "1" : "0") +
        "\nFxDelay=" + std::to_string(o.fxDelayMs) + "\nSangDelay=" + std::to_string(o.sangDelayMs) + "\n";
    for (int i = 0; i < MACRO_COUNT; ++i)
        s += "RepeatKey" + std::to_string(i) + "=" + std::to_string(o.repeatKeys[i]) + "\n";
    if (o.rememberPos && g_winX != INT_MIN && g_winY != INT_MIN)
        s += "WinX=" + std::to_string(g_winX) + "\nWinY=" + std::to_string(g_winY) + "\n";
    if (!configs.empty()) {
        json profiles = json::array();
        for (const auto& config : configs)
            profiles.push_back({ {"name", MacroNameToUtf8(config.name)}, {"macros", config.macros},
                {"speed", std::max(0, MacroPreset(config.repeatDelayMs))}, {"repeatDelayMs", config.repeatDelayMs} });
        s += "MacroConfigIndex=" + std::to_string(o.macroConfig) + "\nMacroProfiles=" + profiles.dump() + "\n";
    }
    return s;
}
static bool OptsEqual(const Opts& a, const Opts& b) {
    return a.tipStyle == b.tipStyle && a.tipMs == b.tipMs && a.indicator == b.indicator && a.rWindowMs == b.rWindowMs &&
           a.matchMs == b.matchMs && a.cooldownMs == b.cooldownMs && a.statusTip == b.statusTip &&
           a.rememberPos == b.rememberPos && a.autoUpdate == b.autoUpdate && a.accent == b.accent && a.useAttr == b.useAttr && a.hideKey == b.hideKey &&
           a.modeSwitchEnabled == b.modeSwitchEnabled && a.includeOff == b.includeOff &&
           a.macros == b.macros && a.repeatDelayMs == b.repeatDelayMs && a.macroToggleKey == b.macroToggleKey && a.fxKey == b.fxKey && a.sangKey == b.sangKey &&
           a.fxEnabled == b.fxEnabled && a.sangEnabled == b.sangEnabled &&
           a.stopRepeatsOnSwitch == b.stopRepeatsOnSwitch &&
           a.macroTogglePopup == b.macroTogglePopup && a.macroToggleSound == b.macroToggleSound &&
           a.resumeHeldRepeats == b.resumeHeldRepeats &&
           a.repeatKeys == b.repeatKeys &&
           a.fxDelayMs == b.fxDelayMs && a.sangDelayMs == b.sangDelayMs && a.macroConfig == b.macroConfig;
}
static bool ParseInt(const std::string& body, const char* key, long& v) {
    size_t p = body.find(key);
    if (p == std::string::npos) return false;
    const char* s = body.c_str() + p + strlen(key);
    char* end = nullptr;
    long x = strtol(s, &end, 10);
    if (end == s) return false;
    v = x;
    return true;
}
static int ParseRanged(const std::string& body, const char* key, const Range& r) {
    long v = 0;
    return ParseInt(body, key, v) && v >= r.lo && v <= r.hi ? (int)v : r.def;
}
static bool ParseFlag(const std::string& body, const char* key, bool def) {
    size_t p = body.find(key);
    if (p == std::string::npos) return def;
    char c = p + strlen(key) < body.size() ? body[p + strlen(key)] : 0;
    return c == '1' ? true : c == '0' ? false : def;
}
static bool ParseSettings(const std::string& body, DWORD& vk, unsigned& mask, char& mode, Opts& o) {
    size_t p = body.find("ModeKey=");
    if (p == std::string::npos) return false;
    DWORD k = (DWORD)strtoul(body.c_str() + p + 8, nullptr, 10);
    if (!IsShortcut(k)) return false;
    vk = IsScreenshotBinding(k) ? DEFAULT_MODE_VK : k;
    mask = ALL_MODES;
    size_t m = body.find("Modes=");
    if (m != std::string::npos) {
        unsigned parsed = 0;
        for (size_t i = m + 6; i < body.size() && body[i] != '\r' && body[i] != '\n'; i++) {
            char c = body[i];
            if (c >= 'a' && c <= 'z') c = (char)(c - 32);
            if (c >= 'A' && c <= 'Z' && c != 'R') parsed |= ModeBit(c);
        }
        if (parsed) mask = parsed;
    }
    mode = 0;
    size_t mvPos = body.find("\nMode=");
    if (mvPos != std::string::npos) {
        char cand = (char)strtol(body.c_str() + mvPos + 6, nullptr, 10);
        if (cand >= 'a' && cand <= 'z') cand = (char)(cand - 32);
        if (ModeEnabled(cand, mask)) mode = cand;
    }
    o = Opts();
    o.statusTip = ParseFlag(body, "StatusTip=", o.statusTip);
    o.rememberPos = ParseFlag(body, "RememberPos=", o.rememberPos);
    o.autoUpdate = true;
    o.useAttr = ParseFlag(body, "UseAttr=", o.useAttr);
    o.modeSwitchEnabled = ParseFlag(body, "\nModeSwitchEnabled=", o.modeSwitchEnabled);
    o.includeOff = ParseFlag(body, "\nIncludeOff=", o.includeOff);
    o.fxEnabled = ParseFlag(body, "\nFxEnabled=", o.fxEnabled);
    o.sangEnabled = ParseFlag(body, "\nSangEnabled=", o.sangEnabled);
    o.stopRepeatsOnSwitch = ParseFlag(body, "\nStopRepeatsOnSwitch=", o.stopRepeatsOnSwitch);
    o.macroTogglePopup = ParseFlag(body, "\nMacroTogglePopup=", o.macroTogglePopup);
    o.macroToggleSound = ParseFlag(body, "\nMacroToggleSound=", o.macroToggleSound);
    o.resumeHeldRepeats = ParseFlag(body, "\nResumeHeldRepeats=", o.resumeHeldRepeats);
    long v = 0;
    if (ParseInt(body, "TipStyle=", v) && v >= 0 && v < TIP_STYLES) o.tipStyle = (int)v;
    if (ParseInt(body, "Indicator=", v) && v >= 0 && v < IND_CHOICES) o.indicator = (int)v;
    if (ParseInt(body, "Accent=", v) && v >= 0) {
        long accentN = 0;
        if (!ParseInt(body, "AccentN=", accentN) && v >= 2) v++;
        if (v < ACCENT_COUNT) o.accent = (int)v;
    }
    if (ParseInt(body, "Macros=", v) && v >= 0 && v <= (long)ALL_MACROS) o.macros = (unsigned)v;
    const int preset = ParseInt(body, "MacroSpeed=", v) && v >= MACRO_PACED && v < MACRO_SPEED_COUNT ? (int)v : MACRO_PACED;
    const auto savedRepeatMs = ParseInt(body, "\nRepeatDelayMs=", v) && v > 0 ? (uint64_t)v : 0;
    o.repeatDelayMs = LoadRepeatDelay(preset, savedRepeatMs);
    const auto readKey = [&](const char* name, DWORD& slot) {
        long value = 0;
        if (!ParseInt(body, name, value) || value <= 0) return;
        const DWORD binding = (DWORD)value;
        if (IsShortcut(binding) && !IsScreenshotBinding(binding) && binding != vk && binding != o.hideKey && binding != o.macroToggleKey &&
            binding != o.fxKey && binding != o.sangKey) slot = binding;
    };
    readKey("\nHideKey=", o.hideKey);
    readKey("\nMacroToggleKey=", o.macroToggleKey);
    readKey("\nFxKey=", o.fxKey);
    readKey("\nSangKey=", o.sangKey);
    for (int i = 0; i < MACRO_COUNT; ++i) {
        const auto key = "\nRepeatKey" + std::to_string(i) + "=";
        if (ParseInt(body, key.c_str(), v) && v > 0 && IsShortcut((DWORD)v) && !IsScreenshotBinding((DWORD)v))
            o.repeatKeys[i] = (DWORD)v;
    }
    o.fxDelayMs = ParseRanged(body, "\nFxDelay=", RANGE_FX_MS);
    o.sangDelayMs = ParseRanged(body, "\nSangDelay=", RANGE_SANG_MS);
    if (ParseInt(body, "\nMacroConfigIndex=", v) && v >= 0 && v < MAX_MACRO_CONFIGS) o.macroConfig = (int)v;
    o.tipMs = ParseRanged(body, "TipMs=", RANGE_TIP_MS);
    o.rWindowMs = ParseRanged(body, "RWindow=", RANGE_R_MS);
    o.matchMs = ParseRanged(body, "MatchWindow=", RANGE_MATCH_MS);
    o.cooldownMs = ParseRanged(body, "Cooldown=", RANGE_COOL_MS);
    return true;
}
static void ParseWindowPos(const std::string& body, int& x, int& y) {
    long vx = 0, vy = 0;
    if (ParseInt(body, "WinX=", vx) && ParseInt(body, "WinY=", vy)) { x = (int)vx; y = (int)vy; }
    else { x = INT_MIN; y = INT_MIN; }
}
static void SyncTiming(const Opts& o) {
    g_modeSwitchEnabled.store(o.modeSwitchEnabled);
    g_rWindowMs.store(o.rWindowMs);
    g_matchMs.store(o.matchMs);
    g_cooldownMs.store(o.cooldownMs);
    g_autoUpdateOn.store(o.autoUpdate);
    g_macroToggleVk.store(o.macroToggleKey);
    g_fxVk.store(o.fxKey);
    g_sangVk.store(o.sangKey);
    g_fxEnabled.store(o.fxEnabled);
    g_sangEnabled.store(o.sangEnabled);
    for (int i = 0; i < MACRO_COUNT; ++i) g_repeatKeys[i].store(o.repeatKeys[i]);
    g_repeatMask.store(o.macros);
    g_stopRepeatsOnSwitch.store(o.stopRepeatsOnSwitch);
    g_repeatDelayMs.store(o.repeatDelayMs);
    g_resumeHeldRepeats.store(o.resumeHeldRepeats);
    g_fxDelayMs.store(o.fxDelayMs);
    g_sangDelayMs.store(o.sangDelayMs);
    g_useAttrOn.store(o.useAttr);
}
static bool LoadSettings() {
    std::string body;
    DWORD vk = 0;
    unsigned mask = ALL_MODES;
    char mode = 0;
    Opts o;
    if (!ReadFileAllW(SettingsPath(), body)) return false;
    const std::string values = body.substr(0, body.find("\nMacroProfiles="));
    if (!ParseSettings(values, vk, mask, mode, o)) return false;
    g_macroConfigs = ParseMacroConfigs(body);
    if (o.macroConfig >= (int)g_macroConfigs.size()) o.macroConfig = -1;
    if (o.macroConfig >= 0 && !MatchesMacroConfig(o, g_macroConfigs[o.macroConfig])) o.macroConfig = -1;
    g_modeVk.store(vk);
    g_modeMask.store(mask);
    if (mode && ModeEnabled(mode, mask)) g_mode.store(mode);
    g_opts = o;
    g_hideVk.store((DWORD)o.hideKey);
    SyncTiming(o);
    ParseWindowPos(values, g_winX, g_winY);
    return true;
}
static bool WriteSettings(DWORD vk, unsigned mask, const Opts& opts, const std::vector<MacroConfig>& configs) {
    const std::wstring dir = GetCacheDir();
    if (dir.empty()) return false;
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    const std::wstring path = dir + L"\\settings.cfg", temp = path + L".tmp";
    if (!StageFile(temp, SerializeSettings(vk, mask, opts, configs))) return false;
    if (MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temp.c_str());
    return false;
}
static void SaveSettings() {
    WriteSettings(g_modeVk.load(), g_modeMask.load(), g_opts, g_macroConfigs);
}

static std::wstring JsonVersion(const std::string& body) {
    try {
        json j = json::parse(body);
        auto it = j.find("Roblox Version");
        if (it == j.end() || !it->is_string()) return L"";
        std::string v = it->get<std::string>();
        return std::wstring(v.begin(), v.end());
    } catch (...) {
        return L"";
    }
}
static void SaveOffsetsCache(const std::wstring& ver, const std::string& body) {
    std::wstring p = OffsetsCacheFile();
    if (p.empty()) return;
    std::string out = body;
    try {
        json j = json::parse(body);
        std::string v(ver.begin(), ver.end());
        j["Roblox Version"] = v;
        out = j.dump(2);
    } catch (...) {}
    WriteFileAllW(p, out);
}

static bool TryApplyOffsets(HANDLE hProc, uint64_t base, const std::string& body, std::wstring& outVer) {
    Offsets prev = OFF;
    Offsets fresh;
    std::wstring ver;
    if (!ParseOffsetsJson(body, prev, fresh, ver)) {
        OFF = prev;
        return false;
    }
    OFF = fresh;
    if (!OffsetsTraversable(hProc, base)) {
        OFF = prev;
        return false;
    }
    outVer = ver;
    return true;
}

static bool RefreshOffsets(HANDLE hProc, uint64_t base, const std::wstring& runningVer, std::wstring& err) {
    err.clear();
    if (runningVer.empty()) {
        err = L"Roblox version unknown";
        return false;
    }
    Offsets before = OFF;

    std::string cached;
    if (ReadFileAllW(OffsetsCacheFile(), cached)) {
        std::wstring cv = JsonVersion(cached);
        if (!cv.empty() && SameVersion(cv, runningVer)) {
            std::wstring ver;
            if (TryApplyOffsets(hProc, base, cached, ver)) {
                g_offsetsLoaded = true;
                g_offsetsVersion = ver;
                std::cout << "  offsets: cache verified (" << Narrow(ver) << ")\n";
                return true;
            }
            std::cout << "  cache verify failed, refetching\n";
        }
    }

    bool reachable = false;
    std::vector<std::string> mismatched;
    for (const OffsetsSource& src : OFFSETS_SOURCES) {
        std::string body;
        std::wstring url = std::wstring(src.host) + src.path;
        std::cout << "  fetching " << Narrow(url) << "\n";
        if (!HttpGetTextBounded(src.host, src.path, body, 8000) || body.empty()) {
            std::cout << "  unreachable\n";
            continue;
        }
        reachable = true;
        std::wstring srcVer = JsonVersion(body);
        if (srcVer.empty()) {
            std::cout << "  no version field, skipped\n";
            continue;
        }
        if (SameVersion(srcVer, runningVer)) {
            std::wstring ver;
            if (TryApplyOffsets(hProc, base, body, ver)) {
                SaveOffsetsCache(runningVer, body);
                g_offsetsLoaded = true;
                g_offsetsVersion = ver;
                std::cout << "  offsets: exact match verified (" << Narrow(ver) << ")\n";
                return true;
            }
            std::cout << "  exact match but traversal failed\n";
            continue;
        }
        mismatched.push_back(body);
        std::cout << "  version mismatch: dump " << Narrow(srcVer) << " vs running " << Narrow(runningVer) << "\n";
    }

    for (const std::string& body : mismatched) {
        std::wstring srcVer = JsonVersion(body);
        std::wstring ver;
        if (TryApplyOffsets(hProc, base, body, ver)) {
            SaveOffsetsCache(runningVer, body);
            g_offsetsLoaded = true;
            g_offsetsVersion = ver;
            std::cout << "  dump " << Narrow(srcVer) << " verified by traversal, using it\n";
            return true;
        }
        std::cout << "  dump " << Narrow(srcVer) << " rejected (traversal failed)\n";
    }

    OFF = BUILTIN_OFFSETS;
    SetChildLayout();
    if (OffsetsTraversable(hProc, base)) {
        g_offsetsLoaded = true;
        g_offsetsVersion = runningVer;
        std::cout << "  built-in offsets verified against live Players\n";
        return true;
    }
    OFF = before;
    g_offsetsLoaded = false;
    err = reachable ? L"version mismatch and traversal failed" : L"no offsets source reachable";
    return false;
}

static bool EnsureOffsetsFor(HANDLE hProc, uint64_t base, const std::wstring& clientVersion, std::wstring& err) {
    if (g_offsetsLoaded && (clientVersion.empty() || SameVersion(g_offsetsVersion, clientVersion))) return true;
    static std::wstring lastClient;
    static DWORD lastCheck = 0;
    static bool lastOk = false;
    static bool tried = false;

    const DWORD now = GetTickCount();
    if (tried && clientVersion == lastClient && (DWORD)(now - lastCheck) < OFFSETS_RECHECK_MS) {
        err = g_lastOffsetsError;
        return lastOk;
    }
    tried = true;
    lastClient = clientVersion;
    lastCheck = now;
    lastOk = RefreshOffsets(hProc, base, clientVersion, err);
    g_lastOffsetsError = err;
    return lastOk && g_offsetsLoaded;
}

struct AttachState {
    bool ok = false;
    HANDLE hProcess = nullptr;
    DWORD pid = 0;
    std::wstring version;
    uint64_t players = 0;
    uint64_t character = 0;
    std::vector<WatchRoot> roots;
};

static std::wstring g_lastAttachError = L"not tried yet";

static AttachState AttachRoblox() {
    AttachState r;
    int totalSeen = -1;
    std::vector<DWORD> candidates = EnumPIDsByName(L"RobloxPlayerBeta.exe", &totalSeen);
    if (candidates.empty()) {
        g_lastAttachError = totalSeen < 0
            ? L"process snapshot failed (blocked by AV/security software?)"
            : L"RobloxPlayerBeta.exe not running";
        return r;
    }

    std::vector<DWORD> withWindow, withoutWindow;
    for (DWORD pid : candidates) {
        if (HasWindow(pid)) withWindow.push_back(pid); else withoutWindow.push_back(pid);
    }
    std::vector<DWORD>& ordered = !withWindow.empty() ? withWindow : withoutWindow;

    for (DWORD pid : ordered) {
        std::wstring clientVersion = GetRobloxVersionString(pid);
        if (clientVersion.empty()) clientVersion = L"unknown";

        DWORD openErr = 0;
        HANDLE h = OpenForRead(pid, openErr);
        if (!h) {
            g_lastAttachError = L"OpenProcess denied (error " + std::to_wstring(openErr) + L", try running as admin)";
            continue;
        }

        uint64_t modBase = GetModuleBase(pid, h, L"RobloxPlayerBeta.exe");
        if (!modBase) {
            g_lastAttachError = L"module base not found (pid " + std::to_wstring(pid) + L")";
            CloseHandle(h);
            continue;
        }

        std::wstring offErr;
        if (!EnsureOffsetsFor(h, modBase, clientVersion, offErr)) {
            g_lastAttachError = offErr.empty() ? std::wstring(L"offsets not verified") : offErr;
            CloseHandle(h);
            continue;
        }
        SetChildLayout();

        uint64_t dataModel = ResolveDataModel(h, modBase);
        if (!dataModel) {
            g_lastAttachError = L"DataModel not resolved";
            CloseHandle(h);
            continue;
        }

        uint64_t players = FindChild(h, dataModel, "Players");
        if (!players) players = FindChildOfClass(h, dataModel, "Players");
        if (!IsPlausiblePtr(players)) {
            g_lastAttachError = L"Players not found";
            CloseHandle(h);
            continue;
        }

        uint64_t localPlayer = ReadPtr(h, players + OFF.LocalPlayer);
        if (!IsPlausiblePtr(localPlayer)) {
            g_lastAttachError = L"LocalPlayer invalid";
            CloseHandle(h);
            continue;
        }

        uint64_t workspace = 0;
        if (OFF.DM_Workspace) {
            uint64_t ws = ReadPtr(h, dataModel + OFF.DM_Workspace);
            if (IsPlausiblePtr(ws) && ReadName(h, ws) == "Workspace") workspace = ws;
        }
        if (!workspace) workspace = FindChild(h, dataModel, "Workspace");

        uint64_t character = ReadPtr(h, localPlayer + OFF.ModelInstance);

        g_lastAttachError = L"OK";
        r.ok = true;
        r.hProcess = h;
        r.pid = pid;
        r.version = clientVersion;
        r.players = players;
        r.character = IsPlausiblePtr(character) ? character : 0;

        uint64_t worldOrigin = workspace ? FindChild(h, workspace, "_WorldOrigin") : 0;
        std::vector<std::pair<std::string, uint64_t>> rootDefs;
        if (worldOrigin) rootDefs.push_back({"_WorldOrigin", worldOrigin});
        if (workspace) rootDefs.push_back({"Workspace", workspace});
        for (uint64_t base : { worldOrigin, workspace }) {
            if (!base) continue;
            for (const char* nm : { "InteractiveEffects", "Sounds" }) {
                uint64_t c = FindChild(h, base, nm);
                if (c) rootDefs.push_back({nm, c});
            }
        }
        for (auto& def : rootDefs) {
            if (!def.second) {
                DBG("[DBG] root '" << def.first << "' NO encontrada\n");
                continue;
            }
            DBG("[DBG] root '" << def.first << "' = 0x" << std::hex << def.second << std::dec << "\n");
            WatchRoot wr;
            wr.label = def.first;
            wr.addr = def.second;
            GetNewChildrenTail(h, wr);
            r.roots.push_back(wr);
        }
        return r;
    }
    return r;
}

static AttachState WaitForAttach(bool announce) {
    std::wstring lastShown;
    for (;;) {
        AttachState a = AttachRoblox();
        if (a.ok) {
            DBG("[DBG] pid " << a.pid << ", roots vigiladas: " << a.roots.size() << "\n");
            std::wstring ver = (a.version.empty() || a.version == L"unknown") ? std::wstring(L"unknown version") : a.version;
            SetStatus(a.character ? L"Connected (" + ver + L")" : L"Connected (character not spawned)", announce);
            return a;
        }
        if (g_lastAttachError != lastShown) {
            lastShown = g_lastAttachError;
            SetStatus(L"Waiting: " + lastShown);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}

struct PosSample { float x, y, z; DWORD t; };

struct CharCache { uint64_t character = 0; uint64_t hrp = 0; uint64_t prim = 0; };

static bool GetMyPosition(HANDLE hProc, uint64_t players, CharCache& cc, float& x, float& y, float& z) {
    uint64_t localPlayer = ReadPtr(hProc, players + OFF.LocalPlayer);
    uint64_t character = localPlayer ? ReadPtr(hProc, localPlayer + OFF.ModelInstance) : 0;
    if (!character) { cc = {}; return false; }
    if (character != cc.character || !cc.hrp) {
        cc.character = character;
        cc.hrp = FindChild(hProc, character, "HumanoidRootPart");
        cc.prim = 0;
    }
    if (cc.hrp && !cc.prim) cc.prim = ReadPtr(hProc, cc.hrp + OFF.BasePart_Primitive);
    if (cc.prim) {
        float pos[3];
        if (RPM(hProc, cc.prim + OFF.Primitive_Position, pos, sizeof(pos))) {
            x = pos[0]; y = pos[1]; z = pos[2];
            return true;
        }
        cc.prim = 0;
    }
    if (cc.hrp && GetInstancePosition(hProc, cc.hrp, x, y, z)) {
        cc.prim = ReadPtr(hProc, cc.hrp + OFF.BasePart_Primitive);
        return true;
    }
    cc.hrp = 0;
    cc.prim = 0;
    return false;
}

struct AttrComponent { uint64_t value; uint16_t id; };
struct AttrStorage {
    uint64_t data = 0;
    uint32_t kind = 0;
    uint32_t count = 0;
    std::vector<uint32_t> slots;
};
struct AttrLayout {
    bool ok = false;
    uintptr_t componentsOffset = ATTR_COMPONENTS_OFFSET;
    uint16_t attributeId = 0;
};
struct SoruAttr {
    AttrLayout layout;
    uint64_t character = 0;
    uint64_t wrapper = 0;
    uint64_t data = 0;
    uint32_t kind = 0;
    uint32_t count = 0;
    uint64_t tickAddr = 0;
    uint64_t posAddr = 0;
    bool baseline = false;
    bool present = false;
    double tick = 0;
    float pos[3] = {};
    DWORD nextCalibrate = 0;
    DWORD nextRecheck = 0;
};

static std::vector<AttrComponent> ReadAttrComponents(HANDLE hProc, uint64_t instance, uintptr_t offset) {
    std::vector<AttrComponent> out;
    uint64_t block = ReadPtr(hProc, instance + offset);
    if (!IsPlausiblePtr(block)) return out;
    uint64_t begin = ReadPtr(hProc, block), end = ReadPtr(hProc, block + 8);
    if (!IsPlausiblePtr(begin) || end <= begin) return out;
    uint64_t span = end - begin;
    if (span % 0x10 || span > 0x10 * ATTR_MAX_COMPONENTS) return out;
    std::vector<uint64_t> raw((size_t)(span / 8));
    if (!RPM(hProc, begin, raw.data(), (size_t)span)) return out;
    for (size_t i = 0; i + 1 < raw.size(); i += 2)
        out.push_back({ raw[i], (uint16_t)(raw[i + 1] & 0xFFFF) });
    return out;
}

static bool ReadAttrStorage(HANDLE hProc, uint64_t wrapper, AttrStorage& st) {
    st = AttrStorage();
    if (!IsPlausiblePtr(wrapper)) return false;
    uint8_t raw[0x80];
    if (!RPM(hProc, wrapper, raw, sizeof(raw))) return false;
    uint32_t kind = 0, count = 0;
    uint64_t data = 0;
    memcpy(&kind, raw, 4);
    if (kind == 0) {
        memcpy(&data, raw + 0x8, 8);
        memcpy(&count, raw + 0x10, 4);
    } else if (kind == 1) {
        memcpy(&count, raw + 0x8, 4);
        memcpy(&data, raw + 0x18, 8);
    } else {
        return false;
    }
    if (count > 100000 || (count && !IsPlausiblePtr(data))) return false;
    st.kind = kind;
    st.data = data;
    st.count = count;
    if (!count) return true;
    if (kind == 0) {
        for (uint32_t i = 0; i < count; i++) st.slots.push_back(i);
        return true;
    }
    uint64_t buckets = 0;
    uint32_t mask = 0, exponent = 0;
    memcpy(&buckets, raw + 0x10, 8);
    memcpy(&mask, raw + 0x20, 4);
    memcpy(&exponent, raw + 0x24, 4);
    if (!mask || mask >= (1u << 20) || (mask & (mask + 1))) return false;
    if (exponent < 1 || exponent > 12 || !IsPlausiblePtr(buckets)) return false;
    std::vector<uint32_t> words((size_t)1 << exponent);
    if (!RPM(hProc, buckets, words.data(), words.size() * sizeof(uint32_t))) return false;
    for (uint32_t w : words)
        if (w != 0xFFFFFFFFu && w != 0x7FFFFFFFu) st.slots.push_back(w & mask);
    std::sort(st.slots.begin(), st.slots.end());
    st.slots.erase(std::unique(st.slots.begin(), st.slots.end()), st.slots.end());
    return st.slots.size() == count;
}

static bool ReadAttrEntries(HANDLE hProc, const AttrStorage& st, std::vector<uint8_t>& block) {
    if (st.slots.empty()) return false;
    size_t bytes = (size_t)(st.slots.back() + 1) * ATTR_ENTRY_STRIDE;
    if (bytes > 8 * 1024 * 1024) return false;
    block.assign(bytes, 0);
    return RPM(hProc, st.data, block.data(), bytes);
}

static std::string AttrEntryName(HANDLE hProc, const uint8_t* entry) {
    uint64_t node = 0;
    memcpy(&node, entry, 8);
    return ReadRbxString(hProc, node);
}

static std::string AttrEntryType(HANDLE hProc, const uint8_t* entry) {
    uint64_t desc = 0;
    memcpy(&desc, entry + 8, 8);
    if (!IsPlausiblePtr(desc)) return "";
    return ReadRbxString(hProc, ReadPtr(hProc, desc + 8));
}

static bool IsAttrType(const std::string& t) {
    static const char* const kTypes[] = { "bool", "double", "float", "string", "Vector2", "Vector3", "Color3", "UDim", "UDim2",
        "Font", "BrickColor", "Rect2D", "NumberRange", "NumberSequence", "ColorSequence", "CoordinateFrame" };
    for (const char* k : kTypes)
        if (t == k) return true;
    return false;
}

static int ScoreAttrStorage(HANDLE hProc, uint64_t wrapper) {
    AttrStorage st;
    std::vector<uint8_t> block;
    if (!ReadAttrStorage(hProc, wrapper, st) || st.slots.size() < 3 || !ReadAttrEntries(hProc, st, block)) return 0;
    int good = 0;
    for (uint32_t slot : st.slots) {
        const uint8_t* entry = block.data() + (size_t)slot * ATTR_ENTRY_STRIDE;
        if (!AttrEntryName(hProc, entry).empty() && IsAttrType(AttrEntryType(hProc, entry))) good++;
    }
    return good * 5 >= (int)st.slots.size() * 4 ? good : 0;
}

static bool CalibrateAttr(HANDLE hProc, uint64_t character, AttrLayout& out) {
    std::vector<uintptr_t> offsets = { ATTR_COMPONENTS_OFFSET };
    for (uintptr_t o = 0x20; o <= 0x80; o += 8)
        if (o != ATTR_COMPONENTS_OFFSET) offsets.push_back(o);
    int bestScore = 0;
    AttrLayout best;
    for (uintptr_t off : offsets) {
        for (const AttrComponent& c : ReadAttrComponents(hProc, character, off)) {
            int score = ScoreAttrStorage(hProc, c.value);
            if (score > bestScore) {
                bestScore = score;
                best.componentsOffset = off;
                best.attributeId = c.id;
            }
        }
        if (bestScore >= 3 && off == ATTR_COMPONENTS_OFFSET) break;
    }
    if (bestScore < 3) return false;
    best.ok = true;
    out = best;
    return true;
}

static void LocateSoruAttr(HANDLE hProc, SoruAttr& a) {
    a.wrapper = a.data = 0;
    a.kind = a.count = 0;
    a.tickAddr = a.posAddr = 0;
    for (const AttrComponent& c : ReadAttrComponents(hProc, a.character, a.layout.componentsOffset)) {
        if (c.id != a.layout.attributeId) continue;
        AttrStorage st;
        std::vector<uint8_t> block;
        if (!ReadAttrStorage(hProc, c.value, st)) return;
        a.wrapper = c.value;
        a.data = st.data;
        a.kind = st.kind;
        a.count = st.count;
        if (!ReadAttrEntries(hProc, st, block)) return;
        for (uint32_t slot : st.slots) {
            const uint8_t* entry = block.data() + (size_t)slot * ATTR_ENTRY_STRIDE;
            std::string name = AttrEntryName(hProc, entry);
            if (name != ATTR_SORU_TICK && name != ATTR_SORU_POSITION) continue;
            std::string type = AttrEntryType(hProc, entry);
            uint64_t at = st.data + (uint64_t)slot * ATTR_ENTRY_STRIDE + ATTR_ENTRY_VALUE;
            if (name == ATTR_SORU_TICK && type == "double") a.tickAddr = at;
            else if (name == ATTR_SORU_POSITION && type == "Vector3") a.posAddr = at;
        }
        return;
    }
}

static bool PollSoruAttr(HANDLE hProc, SoruAttr& a, DWORD now, bool& fired) {
    fired = false;
    if (!a.layout.ok) {
        if ((LONG)(now - a.nextCalibrate) < 0) return false;
        a.nextCalibrate = now + ATTR_CALIBRATE_EVERY_MS;
        if (!CalibrateAttr(hProc, a.character, a.layout)) return false;
        a.wrapper = 0;
    }
    bool due = (LONG)(now - a.nextRecheck) >= 0;
    bool stale = !a.wrapper || !a.tickAddr;
    if (!stale && due) {
        uint8_t raw[0x20];
        if (!RPM(hProc, a.wrapper, raw, sizeof(raw))) {
            stale = true;
        } else {
            uint32_t kind = 0, count = 0;
            uint64_t data = 0;
            memcpy(&kind, raw, 4);
            if (kind == 0) {
                memcpy(&data, raw + 0x8, 8);
                memcpy(&count, raw + 0x10, 4);
            } else {
                memcpy(&count, raw + 0x8, 4);
                memcpy(&data, raw + 0x18, 8);
            }
            stale = kind != a.kind || count != a.count || data != a.data;
        }
    }
    if (!stale && due) {
        a.nextRecheck = now + ATTR_RECHECK_MS;
        bool found = false;
        for (const AttrComponent& c : ReadAttrComponents(hProc, a.character, a.layout.componentsOffset)) {
            if (c.id != a.layout.attributeId) continue;
            found = true;
            stale = c.value != a.wrapper;
            break;
        }
        if (!found) stale = true;
    }
    if (stale) {
        LocateSoruAttr(hProc, a);
        a.nextRecheck = now + ATTR_RECHECK_MS;
        if (!a.wrapper) return true;
    }
    double tick = 0;
    float pos[3] = {};
    bool have = false, readFailed = false;
    if (a.tickAddr) {
        if (RPM(hProc, a.tickAddr, &tick, sizeof(tick))) have = true;
        else readFailed = true;
    }
    if (a.posAddr) {
        if (RPM(hProc, a.posAddr, pos, sizeof(pos))) have = true;
        else readFailed = true;
    }
    if (readFailed) {
        a.wrapper = 0;
        return true;
    }
    if (!a.baseline) {
        a.baseline = true;
        a.present = have;
        if (have) {
            a.tick = tick;
            memcpy(a.pos, pos, sizeof(pos));
        }
        return true;
    }
    if (!have) {
        a.present = false;
        return true;
    }
    bool changed = !a.present || memcmp(&tick, &a.tick, sizeof(tick)) != 0 || memcmp(pos, a.pos, sizeof(pos)) != 0;
    a.present = true;
    a.tick = tick;
    memcpy(a.pos, pos, sizeof(pos));
    fired = changed;
    return true;
}

static double Dist3(float ax, float ay, float az, float bx, float by, float bz) {
    double dx = (double)ax - bx, dy = (double)ay - by, dz = (double)az - bz;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
static double MinDistToHistory(const std::deque<PosSample>& hist, float ex, float ey, float ez) {
    double best = 1e18;
    for (auto& p : hist) best = std::min(best, Dist3(ex, ey, ez, p.x, p.y, p.z));
    return best;
}

static void SendKeyPress(char key) {
    WORD vk = (WORD)key;
    WORD scan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    INPUT down{};
    down.type = INPUT_KEYBOARD;
    down.ki.wVk = vk;
    down.ki.wScan = scan;
    down.ki.dwFlags = KEYEVENTF_SCANCODE;
    down.ki.dwExtraInfo = SORU_INPUT_TAG;
    INPUT up = down;
    up.ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP;
    if (SendInput(1, &down, sizeof(INPUT)) != 1) {
        std::cout << "  SendInput fallo, GetLastError=" << GetLastError() << "\n";
        return;
    }
    Sleep(8);
    SendInput(1, &up, sizeof(INPUT));
}

static HWND g_tipHwnd = nullptr;
static TTTOOLINFOW g_tipInfo = {};
static std::wstring g_tipText;
constexpr UINT_PTR TIMER_HIDE_TIP = 1;

static void InitTooltip() {
    g_tipHwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, TOOLTIPS_CLASSW, nullptr,
        WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP | TTS_NOFADE | TTS_NOANIMATE,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        g_mainHwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    g_tipInfo.cbSize = sizeof(g_tipInfo);
    g_tipInfo.uFlags = TTF_TRACK | TTF_ABSOLUTE;
    g_tipInfo.hwnd = g_mainHwnd;
    g_tipInfo.lpszText = (LPWSTR)L"";
    SendMessageW(g_tipHwnd, TTM_ADDTOOLW, 0, (LPARAM)&g_tipInfo);
    SendMessageW(g_tipHwnd, TTM_SETMAXTIPWIDTH, 0, 600);
}

static void HideTip() {
    KillTimer(g_mainHwnd, TIMER_HIDE_TIP);
    SendMessageW(g_tipHwnd, TTM_TRACKACTIVATE, FALSE, (LPARAM)&g_tipInfo);
    ShowWindow(g_tipHwnd, SW_HIDE);
}

static void ShowTip(const std::wstring& text, UINT ms) {
    if (!g_tipHwnd) return;
    g_tipText = text;
    g_tipInfo.lpszText = g_tipText.data();
    SendMessageW(g_tipHwnd, TTM_UPDATETIPTEXTW, 0, (LPARAM)&g_tipInfo);

    POINT pt; GetCursorPos(&pt);
    DWORD size = (DWORD)SendMessageW(g_tipHwnd, TTM_GETBUBBLESIZE, 0, (LPARAM)&g_tipInfo);
    int w = LOWORD(size), h = HIWORD(size);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
    int x = pt.x + 16, y = pt.y + 16;
    if (x + w > mi.rcMonitor.right) x = mi.rcMonitor.right - w;
    if (y + h > mi.rcMonitor.bottom) y = pt.y - h - 4;
    x = std::max(x, (int)mi.rcMonitor.left);
    y = std::max(y, (int)mi.rcMonitor.top);

    SendMessageW(g_tipHwnd, TTM_TRACKPOSITION, 0, MAKELPARAM(x, y));
    SendMessageW(g_tipHwnd, TTM_TRACKACTIVATE, TRUE, (LPARAM)&g_tipInfo);
    SetWindowPos(g_tipHwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SetTimer(g_mainHwnd, TIMER_HIDE_TIP, ms, nullptr);
}

struct MacroFeedbackWave {
    static constexpr DWORD sampleRate = 22050;
    static constexpr DWORD sampleCount = sampleRate * 85 / 1000;
    DWORD riff = mmioFOURCC('R', 'I', 'F', 'F');
    DWORD riffSize = 36 + sampleCount * sizeof(int16_t);
    DWORD wave = mmioFOURCC('W', 'A', 'V', 'E');
    DWORD fmt = mmioFOURCC('f', 'm', 't', ' ');
    DWORD fmtSize = 16;
    WORD format = WAVE_FORMAT_PCM;
    WORD channels = 1;
    DWORD rate = sampleRate;
    DWORD byteRate = sampleRate * sizeof(int16_t);
    WORD blockAlign = sizeof(int16_t);
    WORD bits = 16;
    DWORD data = mmioFOURCC('d', 'a', 't', 'a');
    DWORD dataSize = sampleCount * sizeof(int16_t);
    int16_t samples[sampleCount]{};

    explicit MacroFeedbackWave(double frequency) {
        constexpr double tau = 6.283185307179586;
        constexpr DWORD fadeSamples = sampleRate / 125;
        for (DWORD i = 0; i < sampleCount; ++i) {
            const DWORD edge = std::min(i, sampleCount - 1 - i);
            const double envelope = std::min(1.0, double(edge) / fadeSamples);
            samples[i] = (int16_t)(5200.0 * envelope * std::sin(tau * frequency * i / sampleRate));
        }
    }
};
static_assert(offsetof(MacroFeedbackWave, samples) == 44, "PCM samples must follow the WAV header");

static void ShowMacroToggleFeedback(bool paused) {
    if (g_opts.macroTogglePopup)
        ShowTip(paused ? L"MetaSoru\nMacros paused" : L"MetaSoru\nMacros on", STATUS_TIP_MS);
    if (g_opts.macroToggleSound) {
        static const MacroFeedbackWave pauseTone(350), resumeTone(880);
        const auto& tone = paused ? pauseTone : resumeTone;
        PlaySoundW(reinterpret_cast<LPCWSTR>(&tone), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
}

static NOTIFYICONDATAW g_nid = {};
static UINT g_taskbarCreatedMsg = 0;
constexpr UINT IDM_EXIT = 1;
constexpr UINT IDM_CHANGE_KEY = 2;
constexpr UINT IDM_UPDATE = 3;
constexpr UINT IDM_ATTR = 4;
constexpr UINT IDM_MODE_BASE = 10;
constexpr int IDI_MEOW = 1;
constexpr int IDR_ART_FLAKES = 201;
constexpr int IDR_ART_FROST = 202;
constexpr int IDR_ART_GARLAND = 203;
constexpr int IDR_ART_LODGE = 204;
constexpr int IDR_ART_VIOLET = 205;

static void UpdateTray(DWORD action) {
    std::string mode = ModeName(g_mode.load());
    std::wstring tip = L"MetaSoru - Mode: " + std::wstring(mode.begin(), mode.end()) +
        L"\n" + ModeKeyStatus() + L"\n" + GetStatus();
    wcsncpy_s(g_nid.szTip, tip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(action, &g_nid);
}

static void AddTrayIcon() {
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_mainHwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_APP_TRAY;
    if (FAILED(LoadIconMetric(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_MEOW), LIM_SMALL, &g_nid.hIcon)))
        g_nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    UpdateTray(NIM_ADD);
}

struct KbAccent { COLORREF base, hi; const wchar_t* name; };
static const KbAccent KB_ACCENTS[ACCENT_COUNT] = {
    { RGB(150, 198, 236), RGB(214, 232, 248), L"Midnight Frost" },
    { RGB(78, 150, 104),  RGB(150, 204, 156), L"Evergreen Lodge" },
    { RGB(168, 80, 255),  RGB(214, 170, 255), L"Violet" },
    { RGB(132, 108, 220), RGB(190, 166, 245), L"Aurora" },
    { RGB(214, 122, 64),  RGB(245, 176, 96),  L"Ember" },
    { RGB(120, 176, 196), RGB(206, 232, 238), L"Glacier" },
    { RGB(206, 206, 214), RGB(255, 255, 255), L"Noir" },
};
static ULONG_PTR g_gdipToken = 0;
static void EnsureGdiplus() {
    if (g_gdipToken) return;
    Gdiplus::GdiplusStartupInput in;
    Gdiplus::GdiplusStartup(&g_gdipToken, &in, nullptr);
}
static int TipPx(int v) {
    static int dpi = 0;
    if (!dpi) {
        HDC s = GetDC(nullptr);
        dpi = GetDeviceCaps(s, LOGPIXELSX);
        ReleaseDC(nullptr, s);
    }
    return MulDiv(v, dpi, 96);
}
static Gdiplus::Color TipCol(COLORREF c, BYTE a = 255) { return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c)); }
static COLORREF TipMix(COLORREF a, COLORREF b, float t) {
    auto ch = [&](int x, int y) { return (int)(x + (y - x) * t + 0.5f); };
    return RGB(ch(GetRValue(a), GetRValue(b)), ch(GetGValue(a), GetGValue(b)), ch(GetBValue(a), GetBValue(b)));
}
static void TipPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = r * 2.0f;
    p.AddArc(x, y, d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    p.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
}
static COLORREF TipOnAccent(COLORREF c) {
    int lum = (GetRValue(c) * 30 + GetGValue(c) * 59 + GetBValue(c) * 11) / 100;
    return lum < 150 ? RGB(246, 246, 250) : TipMix(c, RGB(0, 0, 0), 0.82f);
}
static std::wstring ModeLabel(char m) { return m ? std::wstring(1, (wchar_t)m) : std::wstring(L"OFF"); }
static void TipShadow(Gdiplus::Graphics& g, float x, float y, float w, float h, float r) {
    for (int i = 5; i >= 1; i--) {
        float e = (float)TipPx(i) * 1.4f;
        Gdiplus::GraphicsPath p;
        TipPath(p, x - e, y - e + TipPx(2), w + 2 * e, h + 2 * e, r + e);
        Gdiplus::SolidBrush b(Gdiplus::Color(14, 0, 0, 0));
        g.FillPath(&b, &p);
    }
}
static Gdiplus::Bitmap* TipNewBitmap(int bw, int bh, int M, Gdiplus::Graphics** g) {
    auto* bmp = new Gdiplus::Bitmap(bw + 2 * M, bh + 2 * M, PixelFormat32bppPARGB);
    *g = new Gdiplus::Graphics(bmp);
    (*g)->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    (*g)->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    return bmp;
}
static void TipDrawText(Gdiplus::Graphics& g, const std::wstring& text, Gdiplus::RectF r, float px, COLORREF c) {
    Gdiplus::FontFamily fam(L"Segoe UI");
    Gdiplus::Font font(&fam, px, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    Gdiplus::SolidBrush b(TipCol(c));
    g.DrawString(text.c_str(), -1, &font, r, &fmt, &b);
}

static Gdiplus::Bitmap* TipRenderPill(char mode, const KbAccent& ac, int M) {
    int bw = TipPx(mode ? 66 : 84), bh = TipPx(34);
    Gdiplus::Graphics* gp;
    Gdiplus::Bitmap* bmp = TipNewBitmap(bw, bh, M, &gp);
    Gdiplus::Graphics& g = *gp;
    float x = (float)M, y = (float)M, w = (float)bw, h = (float)bh, r = h / 2;
    TipShadow(g, x, y, w, h, r);
    Gdiplus::GraphicsPath body;
    TipPath(body, x, y, w, h, r);
    Gdiplus::LinearGradientBrush fill(Gdiplus::RectF(x, y, w, h), TipCol(RGB(26, 26, 30), 247), TipCol(RGB(13, 13, 16), 247),
        Gdiplus::LinearGradientModeVertical);
    g.FillPath(&fill, &body);
    Gdiplus::GraphicsPath edge;
    TipPath(edge, x + 0.5f, y + 0.5f, w - 1, h - 1, r);
    Gdiplus::Pen pen(mode ? TipCol(ac.base, 175) : TipCol(RGB(58, 58, 66)), 1.0f);
    g.DrawPath(&pen, &edge);
    Gdiplus::Pen hi(TipCol(RGB(255, 255, 255), 26), 1.0f);
    g.DrawLine(&hi, x + r, y + 1.5f, x + w - r, y + 1.5f);
    float cx = x + TipPx(17), cy = y + h / 2, dr = (float)TipPx(4);
    COLORREF dot = mode ? ac.base : RGB(122, 122, 130);
    Gdiplus::SolidBrush halo(TipCol(dot, 55)), db(TipCol(dot));
    g.FillEllipse(&halo, cx - dr * 2, cy - dr * 2, dr * 4, dr * 4);
    g.FillEllipse(&db, cx - dr, cy - dr, dr * 2, dr * 2);
    TipDrawText(g, ModeLabel(mode), Gdiplus::RectF(x + TipPx(28), y, w - TipPx(28) - TipPx(10), h),
        (float)TipPx(mode ? 17 : 14), mode ? RGB(246, 246, 248) : RGB(152, 152, 160));
    delete gp;
    return bmp;
}
static Gdiplus::Bitmap* TipRenderHud(char mode, unsigned mask, const KbAccent& ac, int M) {
    std::vector<char> chips = { 0 };
    char letters[26];
    int letterCount = AppendModes(letters, 26, mask);
    for (int i = 0; i < letterCount; i++) chips.push_back(letters[i]);
    int pad = TipPx(8), gap = TipPx(6), chH = TipPx(28), bh = TipPx(44), bw = pad * 2 + gap * ((int)chips.size() - 1);
    for (char c : chips) bw += TipPx(c ? 36 : 48);
    Gdiplus::Graphics* gp;
    Gdiplus::Bitmap* bmp = TipNewBitmap(bw, bh, M, &gp);
    Gdiplus::Graphics& g = *gp;
    float x = (float)M, y = (float)M, w = (float)bw, h = (float)bh, r = h / 2;
    TipShadow(g, x, y, w, h, r);
    Gdiplus::GraphicsPath body;
    TipPath(body, x, y, w, h, r);
    Gdiplus::LinearGradientBrush fill(Gdiplus::RectF(x, y, w, h), TipCol(RGB(24, 24, 28), 244), TipCol(RGB(12, 12, 15), 244),
        Gdiplus::LinearGradientModeVertical);
    g.FillPath(&fill, &body);
    Gdiplus::GraphicsPath edge;
    TipPath(edge, x + 0.5f, y + 0.5f, w - 1, h - 1, r);
    Gdiplus::Pen pen(TipCol(RGB(255, 255, 255), 22), 1.0f);
    g.DrawPath(&pen, &edge);
    float cx = x + pad;
    for (char c : chips) {
        float cw = (float)TipPx(c ? 36 : 48), cy = y + (h - chH) / 2;
        Gdiplus::GraphicsPath chip;
        TipPath(chip, cx, cy, cw, (float)chH, chH / 2.0f);
        bool active = c == mode;
        if (active) {
            Gdiplus::GraphicsPath glow;
            TipPath(glow, cx - 2, cy - 2, cw + 4, (float)chH + 4, chH / 2.0f + 2);
            Gdiplus::Pen gpn(TipCol(ac.base, 70), 3.0f);
            g.DrawPath(&gpn, &glow);
            Gdiplus::LinearGradientBrush cf(Gdiplus::RectF(cx, cy, cw, (float)chH), TipCol(ac.hi), TipCol(ac.base),
                Gdiplus::LinearGradientModeVertical);
            g.FillPath(&cf, &chip);
        } else {
            Gdiplus::SolidBrush cf(TipCol(RGB(255, 255, 255), 12));
            g.FillPath(&cf, &chip);
        }
        TipDrawText(g, ModeLabel(c), Gdiplus::RectF(cx, cy, cw, (float)chH), (float)TipPx(13),
            active ? TipOnAccent(ac.base) : RGB(148, 148, 156));
        cx += cw + gap;
    }
    delete gp;
    return bmp;
}
static Gdiplus::Bitmap* TipRenderKeycap(char mode, const KbAccent& ac, int M) {
    int bw = TipPx(88), face = TipPx(64), depth = TipPx(9), bh = face + depth;
    Gdiplus::Graphics* gp;
    Gdiplus::Bitmap* bmp = TipNewBitmap(bw, bh, M, &gp);
    Gdiplus::Graphics& g = *gp;
    float x = (float)M, y = (float)M, w = (float)bw, r = (float)TipPx(16);
    TipShadow(g, x, y + TipPx(4), w, (float)bh - TipPx(4), r);
    for (int i = 6; i >= 1; i--) {
        float e = (float)TipPx(i);
        Gdiplus::GraphicsPath p;
        TipPath(p, x - e + 0.5f, y - e + 0.5f, w + 2 * e - 1, (float)bh + 2 * e - 1, r + e);
        Gdiplus::Pen pn(TipCol(mode ? ac.base : RGB(112, 112, 120), (BYTE)(mode ? 70 / i : 24 / i)), 1.0f);
        g.DrawPath(&pn, &p);
    }
    Gdiplus::GraphicsPath side;
    TipPath(side, x, y + TipPx(6), w, (float)bh - TipPx(6), r);
    Gdiplus::SolidBrush sb(TipCol(RGB(8, 8, 10)));
    g.FillPath(&sb, &side);
    Gdiplus::Pen sp(TipCol(RGB(52, 52, 60), 170), 1.0f);
    g.DrawPath(&sp, &side);
    Gdiplus::GraphicsPath fp;
    TipPath(fp, x, y, w, (float)face, r);
    Gdiplus::LinearGradientBrush ff(Gdiplus::RectF(x, y, w, (float)face), TipCol(RGB(40, 40, 46)), TipCol(RGB(22, 22, 27)),
        Gdiplus::LinearGradientModeVertical);
    g.FillPath(&ff, &fp);
    Gdiplus::Pen hi(TipCol(RGB(255, 255, 255), 40), 1.0f);
    g.DrawLine(&hi, x + TipPx(14), y + 1.5f, x + w - TipPx(14), y + 1.5f);
    Gdiplus::GraphicsPath ep;
    TipPath(ep, x + 0.5f, y + 0.5f, w - 1, (float)face - 1, r);
    Gdiplus::Pen epn(mode ? TipCol(ac.base) : TipCol(RGB(74, 74, 84)), 1.6f);
    g.DrawPath(&epn, &ep);
    TipDrawText(g, ModeLabel(mode), Gdiplus::RectF(x, y, w, (float)face), (float)TipPx(mode ? 38 : 25),
        mode ? RGB(246, 246, 248) : RGB(158, 158, 168));
    delete gp;
    return bmp;
}
static void TipPlace(int style, int winW, int winH, int M, int& x, int& y) {
    POINT pt;
    GetCursorPos(&pt);
    HMONITOR mon = MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTONEAREST);
    if (style == 1) mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(mon, &mi);
    int bw = winW - 2 * M, bh = winH - 2 * M, bx, by;
    if (style == 1) {
        bx = pt.x + TipPx(18);
        by = pt.y + TipPx(18);
        if (bx + bw > mi.rcMonitor.right) bx = mi.rcMonitor.right - bw;
        if (by + bh > mi.rcMonitor.bottom) by = pt.y - bh - TipPx(6);
    } else {
        int wkW = mi.rcWork.right - mi.rcWork.left, wkH = mi.rcWork.bottom - mi.rcWork.top;
        bx = mi.rcWork.left + (wkW - bw) / 2;
        by = style == 2 ? mi.rcWork.top + wkH * 7 / 100 : mi.rcWork.top + wkH * 72 / 100 - bh / 2;
    }
    x = bx - M;
    y = by - M;
}

constexpr UINT_PTR TIMER_POP = 3;
static HWND g_popHwnd = nullptr;
static HBITMAP g_popBmp = nullptr;
static int g_popW = 0, g_popH = 0, g_popX = 0, g_popY = 0;
static float g_popAlpha = 0;
static DWORD g_popHoldUntil = 0;
static bool g_popOk = true;

static void PopApply() {
    if (!g_popHwnd || !g_popBmp) return;
    float e = g_popAlpha * g_popAlpha * (3.0f - 2.0f * g_popAlpha);
    int slide = (int)((1.0f - e) * TipPx(8) + 0.5f);
    HDC sdc = GetDC(nullptr);
    HDC mdc = CreateCompatibleDC(sdc);
    HGDIOBJ old = SelectObject(mdc, g_popBmp);
    POINT dst = { g_popX, g_popY + slide }, src = { 0, 0 };
    SIZE sz = { g_popW, g_popH };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)(255 * e + 0.5f), AC_SRC_ALPHA };
    g_popOk = UpdateLayeredWindow(g_popHwnd, sdc, &dst, &sz, mdc, &src, 0, &bf, ULW_ALPHA) != FALSE;
    SelectObject(mdc, old);
    DeleteDC(mdc);
    ReleaseDC(nullptr, sdc);
}
static void HidePop() {
    g_popAlpha = 0;
    g_popHoldUntil = 0;
    if (!g_popHwnd) return;
    KillTimer(g_popHwnd, TIMER_POP);
    ShowWindow(g_popHwnd, SW_HIDE);
}
static void PopTick() {
    float target = (LONG)(g_popHoldUntil - GetTickCount()) > 0 ? 1.0f : 0.0f;
    if (target > g_popAlpha) g_popAlpha = std::min(target, g_popAlpha + 0.2f);
    else g_popAlpha = std::max(target, g_popAlpha - 0.12f);
    if (g_popAlpha <= 0.0f && target == 0.0f) { HidePop(); return; }
    PopApply();
}
static LRESULT CALLBACK PopWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER && wp == TIMER_POP) { PopTick(); return 0; }
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcW(hwnd, msg, wp, lp);
}
static Gdiplus::Bitmap* TipRender(int style, char mode, int accent, unsigned mask, int M) {
    EnsureGdiplus();
    const KbAccent& ac = KB_ACCENTS[std::clamp(accent, 0, ACCENT_COUNT - 1)];
    if (style == 1) return TipRenderPill(mode, ac, M);
    if (style == 2) return TipRenderHud(mode, mask, ac, M);
    if (style == 3) return TipRenderKeycap(mode, ac, M);
    return nullptr;
}
static void ShowModeTipStyle(int style, char mode, int accent, unsigned mask, int ms) {
    int M = TipPx(12);
    Gdiplus::Bitmap* bmp = TipRender(style, mode, accent, mask, M);
    if (!bmp) {
        HidePop();
        std::wstring tip;
        for (char c : ModeName(mode)) tip += (wchar_t)towlower((wint_t)(unsigned char)c);
        ShowTip(tip, (UINT)ms);
        return;
    }
    HideTip();
    if (g_popBmp) DeleteObject(g_popBmp);
    g_popBmp = nullptr;
    bmp->GetHBITMAP(Gdiplus::Color(0, 0, 0, 0), &g_popBmp);
    g_popW = (int)bmp->GetWidth();
    g_popH = (int)bmp->GetHeight();
    delete bmp;
    TipPlace(style, g_popW, g_popH, M, g_popX, g_popY);
    if (!g_popHwnd) {
        HINSTANCE hi = GetModuleHandleW(nullptr);
        WNDCLASSW wc = {};
        wc.lpfnWndProc = PopWndProc;
        wc.hInstance = hi;
        wc.lpszClassName = L"SoruAutoXPop";
        RegisterClassW(&wc);
        g_popHwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
            L"SoruAutoXPop", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, hi, nullptr);
        if (!g_popHwnd) return;
    }
    g_popHoldUntil = GetTickCount() + (DWORD)ms;
    PopApply();
    ShowWindow(g_popHwnd, SW_SHOWNOACTIVATE);
    SetWindowPos(g_popHwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SetTimer(g_popHwnd, TIMER_POP, 32, nullptr);
}
static void ShowModeTip(char mode) {
    ShowModeTipStyle(g_opts.tipStyle, mode, g_opts.accent, g_modeMask.load(), g_opts.tipMs);
}

constexpr UINT_PTR TIMER_IND = 4;
static HWND g_indHwnd = nullptr;
static HBITMAP g_indBmp = nullptr;
static int g_indW = 0, g_indH = 0, g_indX = INT_MIN, g_indY = INT_MIN;
static float g_indAlpha = 0;
static int g_indCorner = 0, g_indAccent = 0;
static char g_indMode = 0;
static DWORD g_indForceUntil = 0;
static bool g_indOk = true;
constexpr float IND_OPACITY = 0.9f;

static Gdiplus::Bitmap* TipRenderIndicator(char mode, const KbAccent& ac, int M) {
    int bw = TipPx(mode ? 54 : 68), bh = TipPx(28);
    Gdiplus::Graphics* gp;
    Gdiplus::Bitmap* bmp = TipNewBitmap(bw, bh, M, &gp);
    Gdiplus::Graphics& g = *gp;
    float x = (float)M, y = (float)M, w = (float)bw, h = (float)bh, r = h / 2;
    TipShadow(g, x, y, w, h, r);
    Gdiplus::GraphicsPath body;
    TipPath(body, x, y, w, h, r);
    Gdiplus::LinearGradientBrush fill(Gdiplus::RectF(x, y, w, h), TipCol(RGB(24, 24, 28), 240), TipCol(RGB(12, 12, 15), 240),
        Gdiplus::LinearGradientModeVertical);
    g.FillPath(&fill, &body);
    Gdiplus::GraphicsPath edge;
    TipPath(edge, x + 0.5f, y + 0.5f, w - 1, h - 1, r);
    Gdiplus::Pen pen(mode ? TipCol(ac.base, 150) : TipCol(RGB(56, 56, 64)), 1.0f);
    g.DrawPath(&pen, &edge);
    float cx = x + TipPx(15), cy = y + h / 2, dr = TipPx(7) / 2.0f;
    COLORREF dot = mode ? ac.base : RGB(122, 122, 130);
    Gdiplus::SolidBrush halo(TipCol(dot, 55)), db(TipCol(dot));
    g.FillEllipse(&halo, cx - dr * 2, cy - dr * 2, dr * 4, dr * 4);
    g.FillEllipse(&db, cx - dr, cy - dr, dr * 2, dr * 2);
    TipDrawText(g, ModeLabel(mode), Gdiplus::RectF(x + TipPx(24), y, w - TipPx(24) - TipPx(8), h),
        (float)TipPx(mode ? 15 : 13), mode ? RGB(246, 246, 248) : RGB(152, 152, 160));
    delete gp;
    return bmp;
}
static void IndPlace() {
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTONEAREST), &mi);
    int M = TipPx(12), m = TipPx(18), bw = g_indW - 2 * M, bh = g_indH - 2 * M;
    bool right = g_indCorner == 2 || g_indCorner == 4, bottom = g_indCorner == 3 || g_indCorner == 4;
    int bx = right ? mi.rcWork.right - m - bw : mi.rcWork.left + m;
    int by = bottom ? mi.rcWork.bottom - m - bh : mi.rcWork.top + m;
    g_indX = bx - M;
    g_indY = by - M;
}
static void IndApply() {
    if (!g_indHwnd || !g_indBmp) return;
    HDC sdc = GetDC(nullptr);
    HDC mdc = CreateCompatibleDC(sdc);
    HGDIOBJ old = SelectObject(mdc, g_indBmp);
    POINT dst = { g_indX, g_indY }, src = { 0, 0 };
    SIZE sz = { g_indW, g_indH };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)(255 * g_indAlpha + 0.5f), AC_SRC_ALPHA };
    g_indOk = UpdateLayeredWindow(g_indHwnd, sdc, &dst, &sz, mdc, &src, 0, &bf, ULW_ALPHA) != FALSE;
    SelectObject(mdc, old);
    DeleteDC(mdc);
    ReleaseDC(nullptr, sdc);
}
static void IndTick() {
    bool want = g_indCorner != 0 && ((LONG)(g_indForceUntil - GetTickCount()) > 0 ||
        (g_robloxPid.load() && RobloxIsForeground(g_robloxPid.load())));
    float target = want ? IND_OPACITY : 0.0f;
    float before = g_indAlpha;
    if (target > g_indAlpha) g_indAlpha = std::min(target, g_indAlpha + 0.1f);
    else g_indAlpha = std::max(target, g_indAlpha - 0.07f);
    if (fabsf(g_indAlpha - target) < 0.02f) g_indAlpha = target;
    if (g_indAlpha > 0.0f) {
        int ox = g_indX, oy = g_indY;
        IndPlace();
        if (g_indAlpha != before || ox != g_indX || oy != g_indY) IndApply();
        if (!IsWindowVisible(g_indHwnd)) ShowWindow(g_indHwnd, SW_SHOWNOACTIVATE);
    } else if (before > 0.0f) {
        ShowWindow(g_indHwnd, SW_HIDE);
    }
    bool moving = g_indAlpha != target;
    SetTimer(g_indHwnd, TIMER_IND, moving ? 48 : 1000, nullptr);
}
static LRESULT CALLBACK IndWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER && wp == TIMER_IND) { IndTick(); return 0; }
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcW(hwnd, msg, wp, lp);
}
static void IndicatorSet(int corner, char mode, int accent) {
    bool changed = corner != g_indCorner || mode != g_indMode || accent != g_indAccent || (corner && !g_indBmp);
    g_indCorner = corner;
    g_indMode = mode;
    g_indAccent = accent;
    if (!corner && !g_indHwnd) return;
    if (!g_indHwnd) {
        HINSTANCE hi = GetModuleHandleW(nullptr);
        WNDCLASSW wc = {};
        wc.lpfnWndProc = IndWndProc;
        wc.hInstance = hi;
        wc.lpszClassName = L"SoruAutoXInd";
        RegisterClassW(&wc);
        g_indHwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
            L"SoruAutoXInd", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, hi, nullptr);
        if (!g_indHwnd) return;
    }
    if (corner && changed) {
        EnsureGdiplus();
        int M = TipPx(12);
        std::unique_ptr<Gdiplus::Bitmap> bmp(TipRenderIndicator(mode, KB_ACCENTS[std::clamp(accent, 0, ACCENT_COUNT - 1)], M));
        if (g_indBmp) DeleteObject(g_indBmp);
        g_indBmp = nullptr;
        bmp->GetHBITMAP(Gdiplus::Color(0, 0, 0, 0), &g_indBmp);
        g_indW = (int)bmp->GetWidth();
        g_indH = (int)bmp->GetHeight();
        IndPlace();
        if (g_indAlpha > 0.0f) IndApply();
    }
    SetTimer(g_indHwnd, TIMER_IND, 48, nullptr);
}
static void IndicatorMode(char mode) { IndicatorSet(g_indCorner, mode, g_indAccent); }
static void IndicatorPreview(int corner, char mode, int accent) {
    g_indForceUntil = GetTickCount() + 2500;
    IndicatorSet(corner, mode, accent);
}

static char NextMode(char cur, unsigned mask, bool includeOff) {
    char order[27]{};
    const int first = includeOff ? 1 : 0;
    const int n = first + AppendModes(order + first, 26, mask);
    for (int i = 0; i < n; i++)
        if (order[i] == cur) return order[(i + 1) % n];
    return order[first];
}
static void AnnounceMode(char next) {
    g_mode.store(next);
    std::cout << "[modo] -> " << ModeName(next) << "\n";
    ShowModeTip(next);
    IndicatorMode(next);
    UpdateTray(NIM_MODIFY);
    SaveSettings();
    if (g_kbHwnd) PostMessageW(g_kbHwnd, WM_APP_REFRESH, 0, 0);
}
static void CycleMode() {
    if (g_modeSwitchEnabled.load()) AnnounceMode(NextMode(g_mode.load(), g_modeMask.load(), g_opts.includeOff));
}

static DWORD g_soruScan = 0;

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
using MacroClock = std::chrono::steady_clock;
constexpr ULONG_PTR MACRO_INPUT_TAG = 0x4D534D43;

// Repeat macros use a down+up pair in one SendInput for each tap,
// and only the key the player chose to macro is swallowed. Every other key is
// passed through, so other moves still work. Keyboard macros run in any
// foreground app. M1 runs only while Roblox is the foreground window.
// Repeat and sequence timing state lives on the macro thread.
struct HeldMacro {
    bool held = false;      // physical key/button is still down
    bool take = false;      // we swallowed the physical press for this hold
    HWND window = nullptr;
    bool down = false;      // true only if a tap was cut off mid-send
    unsigned generation = 0;
    MacroClock::time_point nextEdge{};
};
static HeldMacro g_heldMacros[MACRO_COUNT];
static MacroClock::time_point g_nextRepeatTap{};
static HANDLE g_macroTimer = nullptr;
static DWORD g_macroThreadId = 0;
static HANDLE g_macroThread = nullptr;
static HANDLE g_macroReady = nullptr;
static std::atomic<bool> g_macroAsync{ false };
static std::atomic<uint8_t> g_macroSwallow[MACRO_COUNT]{};
static std::atomic<unsigned> g_repeatGeneration{ 1 };
constexpr UINT WM_MACRO_DOWN = WM_APP + 40;
constexpr UINT WM_MACRO_UP = WM_APP + 41;
constexpr UINT WM_MACRO_HALT = WM_APP + 42;
constexpr UINT WM_MACRO_FX = WM_APP + 43;
constexpr UINT WM_MACRO_SANG = WM_APP + 44;
constexpr UINT WM_MACRO_TAKEOVER = WM_APP + 45;
constexpr DWORD SHORTCUT_RELEASED = 0x80000000u;
constexpr std::chrono::milliseconds SANG_HOLD{ 28 }, SANG_GAP{ RANGE_SANG_MS.def };
enum class SangEdge { Press, Release, Tap };
struct SangStep { DWORD vk; SangEdge edge; std::chrono::milliseconds delay; bool useHandoffDelay = false; };
constexpr SangStep SANG_STEPS[] = {
    { VK_LBUTTON, SangEdge::Press, SANG_HOLD }, { VK_LBUTTON, SangEdge::Release, SANG_GAP },
    { VK_LBUTTON, SangEdge::Press, SANG_HOLD }, { VK_LBUTTON, SangEdge::Release, SANG_GAP, true },
    { '1', SangEdge::Tap, SANG_GAP, true },
    { 'C', SangEdge::Press, SANG_HOLD }, { 'C', SangEdge::Release, SANG_GAP },
    { 'C', SangEdge::Press, SANG_HOLD }, { 'C', SangEdge::Release, {} },
};
struct SangRun {
    HWND window = nullptr;
    DWORD trigger = 0, held = 0;
    size_t index = 0;
    MacroClock::time_point next{};
    std::chrono::milliseconds handoffDelay{ RANGE_SANG_MS.def };
};
static SangRun g_sang;
static HWND g_fxWindow = nullptr;
static DWORD g_fxTrigger = 0;
static MacroClock::time_point g_fxNext{};
struct SequenceRequest {
    DWORD binding = 0;
    HWND window = nullptr;
    MacroClock::time_point next{}, deadline{};
};
static SequenceRequest g_sequenceRequests[2];
static HHOOK g_mouseHook = nullptr;
static HINSTANCE g_hookInst = nullptr;
static std::atomic<bool> g_macrosPaused{ false };
static HWND g_macroFgOverride = nullptr;
static UINT (WINAPI *g_sendInput)(UINT, LPINPUT, int) = &SendInput;

static UINT MacroSend(UINT count, INPUT* inputs) {
    return g_sendInput(count, inputs, sizeof(INPUT));
}
static HWND MacroForeground() {
    return g_macroFgOverride ? g_macroFgOverride : GetForegroundWindow();
}

static HANDLE CreateMacroTimer() {
    constexpr DWORD access = TIMER_MODIFY_STATE | SYNCHRONIZE;
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, access);
    return timer ? timer : CreateWaitableTimerExW(nullptr, nullptr, 0, access);
}
static void ScheduleMacroTick(MacroClock::time_point when) {
    if (!g_macroTimer) return;
    using TimerTicks = std::chrono::duration<LONGLONG, std::ratio<1, 10'000'000>>;
    LARGE_INTEGER delay{};
    delay.QuadPart = -std::max<LONGLONG>(1, std::chrono::ceil<TimerTicks>(when - MacroClock::now()).count());
    SetWaitableTimer(g_macroTimer, &delay, 0, nullptr, nullptr, FALSE);
}
static bool MacroModifiersDown() {
    return (GetAsyncKeyState(VK_CONTROL) | GetAsyncKeyState(VK_MENU) |
            GetAsyncKeyState(VK_LWIN) | GetAsyncKeyState(VK_RWIN)) & 0x8000;
}
static bool SequenceModifiersDown() {
    return MacroModifiersDown() || (GetAsyncKeyState(VK_SHIFT) & 0x8000);
}
// Any other program's window. Our own settings window is never a macro target.
static bool IsMacroWindow(HWND window) {
    DWORD pid = 0;
    if (!window) return false;
    if (g_kbHwnd && (window == g_kbHwnd || GetAncestor(window, GA_ROOT) == g_kbHwnd)) return false;
    GetWindowThreadProcessId(window, &pid);
    return pid && pid != GetCurrentProcessId();
}
static bool MacroInRoblox(HWND window) {
    DWORD pid = g_robloxPid.load();
    if (!pid || !window) return false;
    DWORD wpid = 0;
    GetWindowThreadProcessId(window, &wpid);
    if (wpid == pid) return true;
    HWND root = GetAncestor(window, GA_ROOTOWNER);
    DWORD rootPid = 0;
    if (root) GetWindowThreadProcessId(root, &rootPid);
    return rootPid == pid;
}
static bool MacroTargetOk(DWORD vk, HWND window) {
    if (!IsMacroWindow(window)) return false;
    if (vk == VK_LBUTTON && !MacroInRoblox(window)) return false;
    return true;
}
static bool MacroEnabled(int index) {
    const unsigned mask = g_macroAsync.load(std::memory_order_relaxed) ? g_repeatMask.load() : g_opts.macros;
    return !g_macrosPaused && (mask & (1u << index));
}
static INPUT MacroInput(DWORD vk, bool release) {
    INPUT input{};
    if (vk == VK_LBUTTON) {
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = release ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN;
        input.mi.dwExtraInfo = MACRO_INPUT_TAG;
    } else {
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = (WORD)vk;
        input.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
        input.ki.dwFlags = KEYEVENTF_SCANCODE | (release ? KEYEVENTF_KEYUP : 0);
        input.ki.dwExtraInfo = MACRO_INPUT_TAG;
    }
    return input;
}
static void ReleaseMacroKey(DWORD vk) {
    INPUT up = MacroInput(vk, true);
    MacroSend(1, &up);
}
// One complete tap. Returns false if the key may have been left down.
static bool SendMacroTap(DWORD vk) {
    INPUT pair[2] = { MacroInput(vk, false), MacroInput(vk, true) };
    const UINT sent = MacroSend(2, pair);
    if (sent == 2) return true;
    if (sent == 1) ReleaseMacroKey(vk);
    return false;
}
static void StopMacro(HeldMacro& state, DWORD vk) {
    if (state.down) ReleaseMacroKey(vk);
    state.down = false;
    state.window = nullptr;   // held/take stay set so the physical release is still swallowed
}
static void StopSang() {
    if (g_sang.held) ReleaseMacroKey(g_sang.held);
    g_sang = {};
}
static bool SangUsesRepeatKey(DWORD vk) {
    return g_sang.window && (vk == VK_LBUTTON || vk == 'C');
}
static void StopMacroRepeats() {
    g_fxWindow = nullptr;
    for (SequenceRequest& request : g_sequenceRequests) request = {};
    StopSang();
    if (g_macroTimer) CancelWaitableTimer(g_macroTimer);
    for (int i = 0; i < MACRO_COUNT; ++i) {
        StopMacro(g_heldMacros[i], MACRO_KEYS[i].vk);
        g_macroSwallow[i].store(0);
    }
}
static bool SendMacroStep(HeldMacro& state, DWORD vk) {
    const bool worker = g_macroAsync.load(std::memory_order_relaxed);
    if (worker && state.generation != g_repeatGeneration.load()) {
        StopMacro(state, vk);
        return false;
    }
    if (!SendMacroTap(vk)) {
        StopMacro(state, vk);
        return false;
    }
    state.down = false;
    const int delayMs = worker ? g_repeatDelayMs.load() : g_opts.repeatDelayMs;
    // Measure from this tap so a late timer never sends a burst to catch up.
    const auto sentAt = MacroClock::now();
    state.nextEdge = sentAt + std::chrono::milliseconds(delayMs);
    if (worker) g_nextRepeatTap = sentAt + REPEAT_TAP_SPACING;
    return true;
}
// The hook only decides whether to swallow. Sending the tap happens on the macro
// thread, because SendInput inside a low-level hook stalls every key on the machine.
static bool TrackMacroAsync(int index, bool down, bool takeOver = false) {
    if (index < 0 || !g_macroThreadId) return false;
    const DWORD vk = MACRO_KEYS[index].vk;
    if (!down) {
        if (!g_macroSwallow[index].exchange(0)) return false;
        PostThreadMessageW(g_macroThreadId, WM_MACRO_UP, (WPARAM)index, 0);
        return true;
    }
    if (g_macroSwallow[index].load()) return true;
    if (!MacroEnabled(index) || MacroModifiersDown()) return false;
    const HWND foreground = MacroForeground();
    if (!MacroTargetOk(vk, foreground)) return false;
    POINT cursor{};
    if (vk == VK_LBUTTON && (!GetCursorPos(&cursor) || GetAncestor(WindowFromPoint(cursor), GA_ROOT) != foreground)) return false;
    g_macroSwallow[index].store(1);
    const WPARAM start = ((WPARAM)g_repeatGeneration.load() << REPEAT_INDEX_BITS) | (WPARAM)index;
    if (!PostThreadMessageW(g_macroThreadId, takeOver ? WM_MACRO_TAKEOVER : WM_MACRO_DOWN, start, (LPARAM)foreground)) {
        g_macroSwallow[index].store(0);
        return false;
    }
    return true;
}
// Returns true when the hook must swallow this physical event.
// Only the macro key itself is swallowed, and only while that macro is running.
static bool TrackMacro(DWORD vk, bool down, const POINT* pointer = nullptr) {
    for (int i = 0; i < MACRO_COUNT; ++i) {
        if (MACRO_KEYS[i].vk != vk) continue;
        HeldMacro& state = g_heldMacros[i];
        if (!down) {
            if (!state.held) return false;
            const bool swallow = state.take;
            if (state.down) ReleaseMacroKey(vk);
            state = {};
            return swallow;
        }
        if (state.held) return state.take;
        if (!MacroEnabled(i) || MacroModifiersDown()) return false;
        const HWND foreground = MacroForeground();
        if (!MacroTargetOk(vk, foreground)) return false;
        if (pointer && GetAncestor(WindowFromPoint(*pointer), GA_ROOT) != foreground) return false;
        state = {};
        state.held = true;
        state.take = true;
        state.window = foreground;
        if (!SendMacroStep(state, vk)) {
            state = {};
            return false;
        }
        ScheduleMacroTick(state.nextEdge);
        return true;
    }
    return false;
}
static void ScheduleNextMacroTick() {
    auto next = g_fxWindow ? g_fxNext : MacroClock::time_point::max();
    if (g_sang.window) next = std::min(next, g_sang.next);
    for (const SequenceRequest& request : g_sequenceRequests)
        if (request.window) next = std::min(next, request.next);
    for (const HeldMacro& state : g_heldMacros)
        if (state.window) next = std::min(next, std::max(state.nextEdge, g_nextRepeatTap));
    if (next != MacroClock::time_point::max()) ScheduleMacroTick(next);
}
static void StartFx(DWORD trigger, HWND target) {
    if (g_fxWindow || !g_macroTimer || !g_fxEnabled.load() || g_macrosPaused || g_fxVk.load() != trigger ||
        target != MacroForeground() || !IsMacroWindow(target) || SequenceModifiersDown()) return;
    if (!SendMacroTap('F')) return;
    g_fxWindow = target;
    g_fxTrigger = trigger;
    int wait = g_fxDelayMs.load();
    if (wait < RANGE_FX_MS.lo) wait = RANGE_FX_MS.lo;
    if (wait > RANGE_FX_MS.hi) wait = RANGE_FX_MS.hi;
    g_fxNext = MacroClock::now() + std::chrono::milliseconds(wait);
    ScheduleNextMacroTick();
}
static bool CursorOverMacroTarget(HWND window) {
    POINT cursor{};
    return GetCursorPos(&cursor) && GetAncestor(WindowFromPoint(cursor), GA_ROOT) == window;
}
static void AdvanceSang(HWND foreground, bool modifiers, MacroClock::time_point now) {
    if (g_sang.window != foreground || modifiers || !g_sangEnabled.load() || g_macrosPaused ||
        g_sang.trigger != g_sangVk.load() || !MacroTargetOk(VK_LBUTTON, foreground)) {
        StopSang();
        return;
    }
    if (now < g_sang.next) return;
    const SangStep& step = SANG_STEPS[g_sang.index];
    if (step.vk == VK_LBUTTON && step.edge == SangEdge::Press && !CursorOverMacroTarget(foreground)) {
        StopSang();
        return;
    }
    if (step.edge == SangEdge::Tap) {
        if (!SendMacroTap(step.vk)) { StopSang(); return; }
    } else {
        const bool up = step.edge == SangEdge::Release;
        INPUT input = MacroInput(step.vk, up);
        if (MacroSend(1, &input) != 1) { StopSang(); return; }
        g_sang.held = up ? 0 : step.vk;
    }
    if (++g_sang.index == _countof(SANG_STEPS)) g_sang = {};
    else g_sang.next = MacroClock::now() + (step.useHandoffDelay ? g_sang.handoffDelay : step.delay);
}
static void StartSang(DWORD trigger, HWND target) {
    if (g_sang.window || !g_macroTimer || !g_sangEnabled.load() || trigger != g_sangVk.load() ||
        SequenceModifiersDown() ||
        ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState('C')) & 0x8000)) return;
    g_sang = { target, trigger };
    g_sang.handoffDelay = std::chrono::milliseconds(std::clamp(g_sangDelayMs.load(), RANGE_SANG_MS.lo, RANGE_SANG_MS.hi));
    AdvanceSang(MacroForeground(), MacroModifiersDown(), MacroClock::now());
    ScheduleNextMacroTick();
}
static void StartSequence(bool sang, DWORD binding, HWND target) {
    if (sang) StartSang(binding, target);
    else StartFx(binding, target);
}
static void QueueSequence(bool sang, DWORD binding, HWND target) {
    if (!(binding & SHORTCUT_RELEASED)) {
        StartSequence(sang, binding, target);
        return;
    }
    // The low-level keyboard hook runs before Windows publishes the key-up state.
    const auto now = MacroClock::now();
    g_sequenceRequests[sang] = { binding & ~SHORTCUT_RELEASED, target, now + std::chrono::milliseconds(4),
                                 now + std::chrono::milliseconds(100) };
    ScheduleNextMacroTick();
}
static void TickMacros() {
    const HWND foreground = MacroForeground();
    const bool modifiers = MacroModifiersDown();
    const auto now = MacroClock::now();
    for (int i = 0; i < 2; ++i) {
        SequenceRequest& request = g_sequenceRequests[i];
        if (!request.window || now < request.next) continue;
        if (request.window != foreground || now >= request.deadline) request = {};
        else if (SequenceModifiersDown()) request.next = now + std::chrono::milliseconds(4);
        else {
            const SequenceRequest ready = request;
            request = {};
            StartSequence(i != 0, ready.binding, ready.window);
        }
    }
    if (g_fxWindow) {
        if (g_fxWindow != foreground || modifiers || g_fxTrigger != g_fxVk.load() || !g_fxEnabled.load() || g_macrosPaused)
            g_fxWindow = nullptr;
        else if (now >= g_fxNext) {
            g_fxWindow = nullptr;
            SendMacroTap('X');
        }
    }
    if (g_sang.window) AdvanceSang(foreground, modifiers, now);
    const bool worker = g_macroAsync.load(std::memory_order_relaxed);
    int nextRepeat = -1;
    for (int i = 0; i < MACRO_COUNT; ++i) {
        HeldMacro& state = g_heldMacros[i];
        if (!state.window) continue;
        const DWORD vk = MACRO_KEYS[i].vk;
        if (worker && !g_macroSwallow[i].load()) {
            StopMacro(state, vk);
            continue;
        }
        if (state.window != foreground || modifiers || !MacroEnabled(i) || !MacroTargetOk(vk, foreground)) {
            StopMacro(state, vk);
            continue;
        }
        if (vk == VK_LBUTTON) {
            POINT cursor{};
            if (!GetCursorPos(&cursor) || GetAncestor(WindowFromPoint(cursor), GA_ROOT) != state.window) {
                StopMacro(state, vk);
                continue;
            }
        }
        if (SangUsesRepeatKey(vk)) state.nextEdge = g_sang.next;
        else if (state.nextEdge <= now) {
            if (!worker) SendMacroStep(state, vk);
            else if (nextRepeat < 0 || state.nextEdge < g_heldMacros[nextRepeat].nextEdge) nextRepeat = i;
        }
    }
    if (nextRepeat >= 0 && g_nextRepeatTap <= now)
        SendMacroStep(g_heldMacros[nextRepeat], MACRO_KEYS[nextRepeat].vk);
    ScheduleNextMacroTick();
}

struct MacroTestEvent { DWORD vk; bool up; bool mouse; };
static std::vector<MacroTestEvent> g_macroTestLog;
static UINT WINAPI MacroTestSend(UINT count, LPINPUT inputs, int) {
    for (UINT i = 0; i < count; ++i) {
        if (inputs[i].type == INPUT_KEYBOARD) {
            g_macroTestLog.push_back({ inputs[i].ki.wVk, (inputs[i].ki.dwFlags & KEYEVENTF_KEYUP) != 0, false });
            if (!(inputs[i].ki.dwFlags & KEYEVENTF_SCANCODE) || inputs[i].ki.wScan == 0) return i;
        } else if (inputs[i].type == INPUT_MOUSE) {
            if (inputs[i].mi.dwFlags & MOUSEEVENTF_LEFTDOWN)
                g_macroTestLog.push_back({ VK_LBUTTON, false, true });
            if (inputs[i].mi.dwFlags & MOUSEEVENTF_LEFTUP)
                g_macroTestLog.push_back({ VK_LBUTTON, true, true });
        }
    }
    return count;
}
static bool MacroTestPairs(DWORD vk, bool mouse) {
    bool wantUp = false;
    int n = 0;
    for (const MacroTestEvent& e : g_macroTestLog) {
        if (e.vk != vk || e.mouse != mouse) continue;
        if (e.up != wantUp) return false;
        wantUp = !wantUp;
        ++n;
    }
    return n > 0 && !wantUp;
}
static int RunMacroSelfTest() {
    AllocConsole();
    FILE* out = nullptr;
    freopen_s(&out, "CONOUT$", "w", stdout);
    auto fail = [](const char* msg) {
        printf("FAIL %s\n", msg);
        return 1;
    };
    HWND other = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (!other) other = GetShellWindow();
    if (!IsMacroWindow(other)) return fail("no external window to target");

    g_sendInput = MacroTestSend;
    g_opts.macros = 1u;                 // Z only
    g_opts.repeatDelayMs = MACRO_PRESET_MS[MACRO_PACED];
    g_opts.macroToggleKey = 0;
    g_macrosPaused = false;
    g_modeVk.store(VK_CAPITAL);
    g_hideVk.store(0);
    for (HeldMacro& s : g_heldMacros) s = {};

    WNDCLASSW wc = {};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"MetaSoruMacroTest";
    RegisterClassW(&wc);
    HWND ours = CreateWindowExW(0, wc.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, wc.hInstance, nullptr);

    g_macroFgOverride = ours;
    g_macroTestLog.clear();
    if (TrackMacro('Z', true)) return fail("macro ran inside our own window");
    if (!g_macroTestLog.empty()) return fail("our window produced input");

    g_macroFgOverride = other;
    if (TrackMacro('C', true)) return fail("disabled key was swallowed");
    if (!g_macroTestLog.empty()) return fail("disabled key produced input");
    if (TrackMacro('C', false)) return fail("disabled release was swallowed");

    if (!TrackMacro('Z', true)) return fail("enabled key did not start");
    if (!MacroTestPairs('Z', false)) return fail("first Z tap was not down then up");
    const size_t first = g_macroTestLog.size();
    if (TrackMacro('X', true) || TrackMacro('X', false)) return fail("another move was swallowed");
    if (g_macroTestLog.size() != first) return fail("another move produced input");
    g_heldMacros[0].nextEdge = MacroClock::now() - std::chrono::milliseconds(1);
    TickMacros();
    if (!MacroTestPairs('Z', false)) return fail("repeat left Z held");
    if (g_macroTestLog.size() < first + 2) return fail("repeat did not tap");
    if (!TrackMacro('Z', false)) return fail("release was not swallowed");
    const size_t afterRelease = g_macroTestLog.size();
    g_heldMacros[0].nextEdge = MacroClock::now() - std::chrono::milliseconds(1);
    TickMacros();
    if (g_macroTestLog.size() != afterRelease) return fail("macro kept going after release");
    if (!MacroTestPairs('Z', false)) return fail("Z sequence did not end released");

    g_opts.repeatDelayMs = MACRO_PRESET_MS[MACRO_SUPER_FAST];
    g_macroTestLog.clear();
    if (!TrackMacro('Z', true)) return fail("super fast did not start");
    int downs = 0, ups = 0;
    for (const MacroTestEvent& e : g_macroTestLog) {
        if (e.vk != 'Z') return fail("super fast sent the wrong key");
        if (e.up) ++ups; else ++downs;
    }
    if (downs != 1 || ups != 1) return fail("super fast did not send exactly one tap");
    TrackMacro('Z', false);

    g_opts.macros = 1u << 6;            // M1
    g_opts.repeatDelayMs = MACRO_PRESET_MS[MACRO_FAST];
    g_macroTestLog.clear();
    for (HeldMacro& s : g_heldMacros) s = {};
    if (TrackMacro(VK_LBUTTON, true, nullptr)) return fail("M1 ran outside Roblox");
    DWORD savedPid = g_robloxPid.load();
    DWORD trayPid = 0;
    GetWindowThreadProcessId(other, &trayPid);
    g_robloxPid.store(trayPid);
    POINT miss{ -10000, -10000 };
    if (TrackMacro(VK_LBUTTON, true, &miss)) return fail("click outside the window was swallowed");
    if (!TrackMacro(VK_LBUTTON, true, nullptr)) return fail("M1 macro did not start in Roblox");
    if (!MacroTestPairs(VK_LBUTTON, true)) return fail("M1 was not a click down then up");
    TrackMacro(VK_LBUTTON, false, nullptr);
    g_robloxPid.store(savedPid);

    g_opts.macros = 1u;
    g_macrosPaused = true;
    g_macroTestLog.clear();
    for (HeldMacro& s : g_heldMacros) s = {};
    if (TrackMacro('Z', true)) return fail("paused macro swallowed the key");

    DestroyWindow(ours);
    g_macroFgOverride = nullptr;
    g_sendInput = &SendInput;
    g_opts.macros = 0;
    g_macrosPaused = false;
    printf("PASS macro taps stay released, other keys pass through, and M1 stays in Roblox\n");
    return 0;
}


enum ShortcutAction { SHORTCUT_MODE, SHORTCUT_HIDE, SHORTCUT_PAUSE, SHORTCUT_FX, SHORTCUT_SANG, SHORTCUT_REPEAT };
struct ShortcutMatch { DWORD binding = 0; int action = 0; };
struct InputKeyState {
    uint64_t order = 0;
    HWND foreground = nullptr;
    unsigned captureSession = 0;
    bool swallowed = false;
    bool delayedModifier = false;
    bool modifierUsed = false;
    bool passRelease = false;
};
struct DeferredSequence { DWORD binding = 0; HWND window = nullptr; };
static InputKeyState g_inputKeys[SHORTCUT_KEY_LIMIT];
static uint64_t g_inputOrder = 0;
static ShortcutMatch g_pendingSingle;
static DWORD g_activeRepeats[MACRO_COUNT]{};
static DeferredSequence g_deferredSequences[2];
static std::atomic<unsigned> g_pauseChange{ 0 };

static void CancelRobloxRepeats() {
    if (!g_stopRepeatsOnSwitch.load() || !g_repeatMask.load() || !MacroInRoblox(MacroForeground())) return;
    ++g_repeatGeneration;
    for (int i = 0; i < MACRO_COUNT; ++i) {
        if (!g_activeRepeats[i]) continue;
        TrackMacroAsync(i, false);
        g_activeRepeats[i] = 0;
    }
}
static bool IsHotbarKey(DWORD key) {
    return (key >= '0' && key <= '9') || (key >= VK_NUMPAD0 && key <= VK_NUMPAD9);
}

static DWORD ActiveShortcut(int action) {
    switch (action) {
    case SHORTCUT_MODE: return g_modeSwitchEnabled.load() ? g_modeVk.load() : 0;
    case SHORTCUT_HIDE: return g_hideVk.load();
    case SHORTCUT_PAUSE: return g_macroToggleVk.load();
    case SHORTCUT_FX: return g_fxEnabled.load() && !g_macrosPaused ? g_fxVk.load() : 0;
    case SHORTCUT_SANG: return g_sangEnabled.load() && !g_macrosPaused ? g_sangVk.load() : 0;
    }
    const int index = action - SHORTCUT_REPEAT;
    return MacroEnabled(index) ? g_repeatKeys[index].load() : 0;
}
static bool ShortcutUses(DWORD binding, DWORD key) {
    return ShortcutFirst(binding) == key || ShortcutSecond(binding) == key;
}
static bool ShortcutIsDown(DWORD binding) {
    const DWORD second = ShortcutSecond(binding);
    return g_inputKeys[ShortcutFirst(binding)].order || (second && g_inputKeys[second].order);
}
static bool SequenceNeedsRelease(bool sang, DWORD binding) {
    for (DWORD key : {ShortcutFirst(binding), ShortcutSecond(binding)}) {
        if (IsModifierVk(key)) return true;
        if (sang ? (key == VK_LBUTTON || key == '1' || key == 'C') : (key == 'F' || key == 'X')) return true;
    }
    return false;
}
static bool RunShortcut(ShortcutMatch match) {
    if (!match.binding || ActiveShortcut(match.action) != match.binding) return false;
    switch (match.action) {
    case SHORTCUT_MODE:
        return g_mainHwnd && PostMessageW(g_mainHwnd, WM_APP_CYCLE_MODE, match.binding, 0);
    case SHORTCUT_HIDE:
        return g_mainHwnd && PostMessageW(g_mainHwnd, WM_APP_TOGGLE_TASKBAR, match.binding, 0);
    case SHORTCUT_PAUSE:
        return g_mainHwnd && PostMessageW(g_mainHwnd, WM_APP_TOGGLE_MACROS, match.binding, (LPARAM)MacroForeground());
    case SHORTCUT_FX: case SHORTCUT_SANG: {
        const bool sang = match.action == SHORTCUT_SANG;
        const HWND target = MacroForeground();
        if (!g_macroAsync.load() || !IsMacroWindow(target) ||
            (sang && (!MacroInRoblox(target) || !CursorOverMacroTarget(target)))) return false;
        if (SequenceNeedsRelease(sang, match.binding) && ShortcutIsDown(match.binding)) {
            g_deferredSequences[sang] = { match.binding, target };
            return true;
        }
        const DWORD binding = SequenceNeedsRelease(sang, match.binding) ? match.binding | SHORTCUT_RELEASED : match.binding;
        return PostThreadMessageW(g_macroThreadId, sang ? WM_MACRO_SANG : WM_MACRO_FX, binding, (LPARAM)target);
    }
    }
    const int index = match.action - SHORTCUT_REPEAT;
    if (MACRO_KEYS[index].vk == VK_LBUTTON) CancelRobloxRepeats();
    if (!TrackMacroAsync(index, true)) return false;
    g_activeRepeats[index] = match.binding;
    return true;
}
static bool ReplayModifier(DWORD key, bool tap) {
    INPUT input[2] = { MacroInput(key, false), MacroInput(key, true) };
    for (INPUT& event : input) {
        if (key == VK_RCONTROL || key == VK_RMENU || key == VK_LWIN || key == VK_RWIN)
            event.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    }
    const UINT count = tap ? 2u : 1u;
    return MacroSend(count, input) == count;
}
static void RestoreUnmatchedModifiers() {
    for (const DWORD key : {VK_LSHIFT, VK_RSHIFT, VK_LCONTROL, VK_RCONTROL, VK_LMENU, VK_RMENU, VK_LWIN, VK_RWIN}) {
        InputKeyState& state = g_inputKeys[key];
        if (state.delayedModifier && !state.modifierUsed && ReplayModifier(key, false)) {
            state.delayedModifier = false;
            state.swallowed = false;
        }
    }
}
static void StopRepeatsUsingKey(DWORD key) {
    for (int i = 0; i < MACRO_COUNT; ++i) {
        if (!g_activeRepeats[i] || !ShortcutUses(g_activeRepeats[i], key)) continue;
        TrackMacroAsync(i, false);
        g_activeRepeats[i] = 0;
    }
}
static void TrackShortcutRelease(DWORD key, InputKeyState released, bool settings) {
    StopRepeatsUsingKey(key);
    for (int i = 0; i < 2; ++i) {
        DeferredSequence& request = g_deferredSequences[i];
        if (!request.binding || ShortcutIsDown(request.binding)) continue;
        const int action = i ? SHORTCUT_SANG : SHORTCUT_FX;
        if (!settings && request.window == MacroForeground() && ActiveShortcut(action) == request.binding)
            PostThreadMessageW(g_macroThreadId, i ? WM_MACRO_SANG : WM_MACRO_FX,
                request.binding | SHORTCUT_RELEASED, (LPARAM)request.window);
        request = {};
    }
    bool ranSingle = false;
    if (g_pendingSingle.binding == key) {
        ranSingle = !settings && RunShortcut(g_pendingSingle);
        g_pendingSingle = {};
    }
    if (released.delayedModifier && !released.modifierUsed && !ranSingle) ReplayModifier(key, true);
}

static void ResumeHeldRepeats(unsigned change, HWND target) {
    if (change != g_pauseChange.load() || g_macrosPaused || !g_resumeHeldRepeats.load() ||
        !g_macroAsync.load() || !target || target != MacroForeground() || !MacroInRoblox(target)) return;
    for (int i = 0; i < MACRO_COUNT; ++i) {
        const DWORD vk = MACRO_KEYS[i].vk;
        InputKeyState& key = g_inputKeys[vk];
        if (!key.order || key.foreground != target || (key.swallowed && !key.passRelease) ||
            ActiveShortcut(SHORTCUT_REPEAT + i) != vk || g_activeRepeats[i] ||
            !TrackMacroAsync(i, true, true)) continue;
        g_activeRepeats[i] = vk;
        key.swallowed = true;
        // The original physical press reached the game. Preserve its release
        // in case focus changes or the worker cannot send the synthetic release.
        key.passRelease = true;
    }
}
static void TrackShortcutPress(DWORD key, InputKeyState& state) {
    g_pendingSingle = {};
    ShortcutMatch single, chord;
    bool prefix = false, repeatPrefix = false;
    uint64_t newest = 0;
    for (int action = SHORTCUT_MODE; action < SHORTCUT_REPEAT + MACRO_COUNT; ++action) {
        const DWORD binding = ActiveShortcut(action);
        if (!binding) continue;
        const DWORD first = ShortcutFirst(binding), second = ShortcutSecond(binding);
        if (first == key) {
            if (second) { prefix = true; repeatPrefix |= action >= SHORTCUT_REPEAT; }
            else if (!single.binding) single = { binding, action };
        } else if (second == key && g_inputKeys[first].order > newest) {
            chord = { binding, action };
            newest = g_inputKeys[first].order;
        }
    }
    if (chord.binding && RunShortcut(chord)) {
        InputKeyState& first = g_inputKeys[ShortcutFirst(chord.binding)];
        if (first.delayedModifier) first.modifierUsed = true;
        state.swallowed = true;
        return;
    }
    RestoreUnmatchedModifiers();
    if (repeatPrefix && IsModifierVk(key)) {
        state.delayedModifier = true;
        state.swallowed = true;
    }
    if (!single.binding || SequenceModifiersDown()) return;
    if (single.action < SHORTCUT_REPEAT && (prefix || IsModifierVk(key))) {
        g_pendingSingle = single;
        return;
    }
    if (RunShortcut(single)) {
        // Standalone mouse clicks keep their ordinary desktop behavior, except
        // when they are the actual trigger for a repeat macro.
        const bool normalClick = key == VK_LBUTTON || key == VK_RBUTTON;
        state.swallowed = single.action >= SHORTCUT_REPEAT || (!normalClick && single.action != SHORTCUT_HIDE) ||
                          key == VK_XBUTTON1 || key == VK_XBUTTON2;
        state.delayedModifier = false;
    }
}

static bool ScreenshotModifierDown(DWORD left, DWORD right) {
    return g_inputKeys[left].order || g_inputKeys[right].order ||
        ((GetAsyncKeyState(left) | GetAsyncKeyState(right)) & 0x8000);
}
static bool IsWindowsScreenshotInput(DWORD key) {
    if (key == VK_SNAPSHOT) return true;
    if (!IsWinKey(key) && !IsShiftKey(key) && key != 'S' && key != VK_SPACE) return false;
    const bool win = ScreenshotModifierDown(VK_LWIN, VK_RWIN);
    if (key == VK_SPACE) return win;
    const bool shift = ScreenshotModifierDown(VK_LSHIFT, VK_RSHIFT);
    return (win && shift) || (IsWinKey(key) && shift) || (IsShiftKey(key) && win);
}
static void PassWindowsScreenshotInput(DWORD key, bool settings) {
    g_pendingSingle = {};
    for (DWORD modifier : {VK_LWIN, VK_RWIN, VK_LSHIFT, VK_RSHIFT, VK_LMENU, VK_RMENU}) {
        if (modifier == key || (key != VK_SNAPSHOT && (modifier == VK_LMENU || modifier == VK_RMENU))) continue;
        InputKeyState& state = g_inputKeys[modifier];
        if (!state.order) continue;
        StopRepeatsUsingKey(modifier);
        if (state.swallowed && ReplayModifier(modifier, false)) {
            state.swallowed = false;
            state.delayedModifier = false;
            state.captureSession = 0;
        }
    }
    if (settings && g_kbCapturing.load())
        PostMessageW(g_kbHwnd, WM_APP_SCREENSHOT_INPUT, g_captureSession.load(), 0);
}

static bool TrackShortcutInput(DWORD key, bool down) {
    if (!IsShortcutKey(key)) return false;
    InputKeyState& state = g_inputKeys[key];
    const bool settings = g_kbHwnd && g_kbIsFg.load(std::memory_order_relaxed);
    if (key == VK_SNAPSHOT) {
        PassWindowsScreenshotInput(key, settings);
        return false;
    }
    if (!down) {
        const InputKeyState released = state;
        state = {};
        TrackShortcutRelease(key, released, settings);
        if (settings && released.captureSession && g_kbCapturing.load())
            PostMessageW(g_kbHwnd, WM_APP_KEY_CAPTURED, key, released.captureSession * 2 + 1);
        return released.swallowed && !released.passRelease;
    }
    if (state.order) return state.swallowed;
    state.order = ++g_inputOrder;
    if (IsWindowsScreenshotInput(key)) {
        PassWindowsScreenshotInput(key, settings);
        return false;
    }
    if (!settings) {
        if (g_macrosPaused && g_resumeHeldRepeats.load()) state.foreground = MacroForeground();
        if (IsHotbarKey(key)) CancelRobloxRepeats();
        TrackShortcutPress(key, state);
        return state.swallowed;
    }
    if (g_profilePromptOpen.load() || !g_kbCapturing.load() || key == VK_LBUTTON) return false;
    const unsigned session = g_captureSession.load();
    if (!PostMessageW(g_kbHwnd, WM_APP_KEY_CAPTURED, key, session * 2)) return false;
    state.captureSession = session;
    state.swallowed = true;
    return true;
}

static DWORD KeyboardShortcutKey(const KBDLLHOOKSTRUCT& key) {
    if (key.vkCode == VK_RETURN && (key.flags & LLKHF_EXTENDED)) return VK_NUMPAD_ENTER;
    if (key.vkCode == VK_SHIFT) return MapVirtualKeyW(key.scanCode, MAPVK_VSC_TO_VK_EX);
    if (key.vkCode == VK_CONTROL) return key.flags & LLKHF_EXTENDED ? VK_RCONTROL : VK_LCONTROL;
    if (key.vkCode == VK_MENU) return key.flags & LLKHF_EXTENDED ? VK_RMENU : VK_LMENU;
    return key.vkCode;
}
static LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp) {
    if (code != HC_ACTION) return CallNextHookEx(nullptr, code, wp, lp);
    const auto& key = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(lp);
    if (key.dwExtraInfo == MACRO_INPUT_TAG || key.dwExtraInfo == SORU_INPUT_TAG || (key.flags & LLKHF_INJECTED))
        return CallNextHookEx(nullptr, code, wp, lp);
    const bool down = wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN;
    if (down && (key.vkCode == SORU_VK || (g_soruScan && key.scanCode == g_soruScan && !(key.flags & LLKHF_EXTENDED)))) {
        DWORD pid = g_robloxPid.load();
        if (pid && RobloxIsForeground(pid)) g_lastRPress.store(GetTickCount());
    }
    if (TrackShortcutInput(KeyboardShortcutKey(key), down)) return 1;
    return CallNextHookEx(nullptr, code, wp, lp);
}
static LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp) {
    if (code != HC_ACTION) return CallNextHookEx(nullptr, code, wp, lp);
    const auto& mouse = *reinterpret_cast<const MSLLHOOKSTRUCT*>(lp);
    if (mouse.dwExtraInfo == MACRO_INPUT_TAG || (mouse.flags & LLMHF_INJECTED))
        return CallNextHookEx(nullptr, code, wp, lp);
    DWORD key = 0;
    switch (wp) {
    case WM_MOUSEWHEEL:
        CancelRobloxRepeats();
        break;
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: key = VK_LBUTTON; break;
    case WM_RBUTTONDOWN: case WM_RBUTTONUP: key = VK_RBUTTON; break;
    case WM_MBUTTONDOWN: case WM_MBUTTONUP: key = VK_MBUTTON; break;
    case WM_XBUTTONDOWN: case WM_XBUTTONUP:
        if (HIWORD(mouse.mouseData) == XBUTTON1) key = VK_XBUTTON1;
        else if (HIWORD(mouse.mouseData) == XBUTTON2) key = VK_XBUTTON2;
        break;
    }
    const bool down = wp == WM_LBUTTONDOWN || wp == WM_RBUTTONDOWN || wp == WM_MBUTTONDOWN || wp == WM_XBUTTONDOWN;
    if (key && TrackShortcutInput(key, down)) return 1;
    return CallNextHookEx(nullptr, code, wp, lp);
}

static void ForceCapsLockOff() {
    if (!(GetKeyState(VK_CAPITAL) & 1)) return;
    INPUT in[2] = {};
    in[0].type = INPUT_KEYBOARD;
    in[0].ki.wVk = VK_CAPITAL;
    in[1] = in[0];
    in[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, in, sizeof(INPUT));
}

static std::atomic<DWORD> g_hookThreadId{ 0 };
constexpr UINT WM_HOOK_STOP = WM_APP + 31;
constexpr UINT WM_HOOK_RESUME_HELD = WM_APP + 32;

static void RequestMacroStop() {
    if (g_macroThreadId) PostThreadMessageW(g_macroThreadId, WM_HOOK_STOP, 0, 0);
}
static void ApplySettings(DWORD vk, unsigned mask, const Opts& opts) {
    g_modeVk.store(vk);
    g_modeMask.store(mask);
    bool useAttr = g_opts.useAttr;
    g_opts = opts;
    g_opts.useAttr = useAttr;
    g_opts.autoUpdate = true;
    g_hideVk.store((DWORD)g_opts.hideKey);
    SyncTiming(g_opts);
    RequestMacroStop();
    g_keyConfigured = true;
    SaveSettings();
    char cur = g_mode.load();
    if (cur && !ModeEnabled(cur, mask)) g_mode.store(FirstMode(mask));
    if (g_opts.modeSwitchEnabled && vk == VK_CAPITAL) ForceCapsLockOff();
    IndicatorSet(opts.indicator, g_mode.load(), opts.accent);
    UpdateTray(NIM_MODIFY);
}

static COLORREF KB_BG_TOP     = RGB(14, 14, 16);
static COLORREF KB_BG_BOT     = RGB(14, 14, 16);
static COLORREF KB_SIDEBAR    = RGB(17, 17, 21);
static COLORREF KB_CARD       = RGB(22, 22, 26);
static COLORREF KB_CARD_HI    = RGB(28, 28, 33);
constexpr COLORREF KB_TEXT       = RGB(244, 244, 246);
static COLORREF KB_TEXT_DIM   = RGB(158, 158, 168);
static COLORREF KB_TEXT_FAINT = RGB(110, 110, 120);
static COLORREF KB_LINE       = RGB(38, 38, 44);
static COLORREF KB_CHIP       = RGB(26, 26, 31);
static COLORREF KB_TRACK      = RGB(44, 44, 51);
constexpr COLORREF KB_ERROR      = RGB(255, 108, 108);
constexpr COLORREF KB_WARN       = RGB(248, 186, 92);
constexpr COLORREF KB_OK         = RGB(112, 214, 162);
static COLORREF KB_CAP_TOP    = RGB(38, 38, 44);
static COLORREF KB_CAP_BOT    = RGB(22, 22, 27);
static COLORREF KB_CAP_SIDE   = RGB(8, 8, 10);
static COLORREF KB_SAVE_C     = RGB(198, 224, 246);
constexpr DWORD KB_DWMWA_CORNER = 33;
constexpr DWORD KB_DWMWA_BORDER_COLOR = 34;

static bool KbSideTheme(int) { return false; }
static bool KbSide();
static void KbApplyPalette(int theme) {
    struct Pal { COLORREF bg, side, card, hi, dim, faint, line, chip, track, save; };
    const Pal pals[ACCENT_COUNT] = {
        { RGB(15, 30, 58),  RGB(15, 30, 58),  RGB(22, 44, 82),  RGB(30, 58, 102), RGB(186, 206, 228), RGB(140, 166, 198), RGB(58, 90, 132),  RGB(28, 54, 98),  RGB(36, 66, 112), RGB(198, 224, 246) },
        { RGB(12, 28, 22),  RGB(10, 24, 19),  RGB(18, 42, 32),  RGB(26, 58, 44),  RGB(186, 214, 196), RGB(140, 176, 156), RGB(46, 84, 64),   RGB(24, 52, 40),  RGB(32, 64, 48),  RGB(214, 86, 112) },
        { RGB(8, 6, 16),    RGB(8, 6, 16),    RGB(20, 12, 34),  RGB(36, 18, 58),  RGB(214, 196, 236), RGB(168, 146, 198), RGB(72, 46, 112),  RGB(28, 16, 48),  RGB(40, 22, 64),  RGB(186, 130, 255) },
        { RGB(18, 14, 40),  RGB(18, 14, 40),  RGB(32, 24, 64),  RGB(44, 32, 84),  RGB(206, 196, 232), RGB(160, 148, 196), RGB(72, 58, 120),  RGB(36, 28, 72),  RGB(48, 36, 90),  RGB(176, 150, 240) },
        { RGB(32, 16, 14),  RGB(26, 14, 12),  RGB(48, 26, 20),  RGB(64, 34, 24),  RGB(230, 200, 184), RGB(186, 150, 132), RGB(110, 64, 46),  RGB(58, 30, 22),  RGB(72, 36, 26),  RGB(232, 120, 64) },
        { RGB(16, 32, 40),  RGB(16, 32, 40),  RGB(22, 48, 58),  RGB(30, 62, 74),  RGB(190, 220, 226), RGB(140, 176, 186), RGB(52, 96, 110),  RGB(26, 56, 68),  RGB(34, 70, 84),  RGB(186, 226, 232) },
        { RGB(12, 12, 14),  RGB(16, 16, 18),  RGB(22, 22, 26),  RGB(32, 32, 38),  RGB(176, 176, 184), RGB(120, 120, 128), RGB(48, 48, 54),   RGB(28, 28, 34),  RGB(40, 40, 46),  RGB(230, 230, 236) },
    };
    const Pal& p = pals[std::clamp(theme, 0, ACCENT_COUNT - 1)];
    KB_BG_TOP = KB_BG_BOT = p.bg;
    KB_SIDEBAR = p.side;
    KB_CARD = p.card;
    KB_CARD_HI = p.hi;
    KB_TEXT_DIM = p.dim;
    KB_TEXT_FAINT = p.faint;
    KB_LINE = p.line;
    KB_CHIP = p.chip;
    KB_TRACK = p.track;
    KB_SAVE_C = p.save;
    KB_CAP_TOP = p.hi;
    KB_CAP_BOT = p.card;
    KB_CAP_SIDE = p.side;
}
constexpr int KB_CLIENT_W = 900, KB_CLIENT_H = 580, KB_TITLE_H = 52;
constexpr int KB_SIDEBAR_W = 200;
constexpr int KB_FOOTER_H = 36;
static int KbContentX() { return KbSide() ? 220 : 28; }
static int KbContentR() { return KB_CLIENT_W - 28; }
static int KbContentW() { return KbContentR() - KbContentX(); }
constexpr float KB_RADIUS = 10.0f;
constexpr UINT_PTR KB_TIMER_SLOW = 5;
constexpr int KB_TABS = 6;
enum {
    KB_NONE = 0, KB_MIN, KB_CLOSE, KB_CANCEL, KB_SAVE,
    KB_TAB_0, KB_TAB_1, KB_TAB_2, KB_TAB_3, KB_TAB_4, KB_TAB_5,
    KB_MODE_OFF, KB_MODE_X, KB_MODE_Z, KB_MODE_C, KB_MODE_V, KB_MODE_ADD,
    KB_EXTRA_0, KB_EXTRA_1, KB_EXTRA_2, KB_EXTRA_3, KB_EXTRA_4, KB_EXTRA_5,
    KB_EXTRA_6, KB_EXTRA_7, KB_EXTRA_8, KB_EXTRA_9, KB_EXTRA_10, KB_EXTRA_11,
    KB_EXTRA_12, KB_EXTRA_13, KB_EXTRA_14, KB_EXTRA_15, KB_EXTRA_16, KB_EXTRA_17,
    KB_EXTRA_18, KB_EXTRA_19, KB_EXTRA_20, KB_EXTRA_21,
    KB_MODE_SWITCH, KB_CHANGE, KB_HIDEKEY,
    KB_STY_0, KB_STY_1, KB_STY_2, KB_STY_3, KB_SLD_TIP,
    KB_IND_0, KB_IND_1, KB_IND_2, KB_IND_3, KB_IND_4,
    KB_SLD_R, KB_SLD_MATCH, KB_SLD_COOL, KB_TIMING_RESET,
    KB_SW_STATUS, KB_SW_REMEMBER, KB_SW_UPDATE, KB_CHECK_UPD,
    KB_ACC_0, KB_ACC_1, KB_ACC_2, KB_ACC_3, KB_ACC_4, KB_ACC_5, KB_ACC_6, KB_RESET,
    KB_STATS_RESET,
    KB_MAC_0, KB_MAC_1, KB_MAC_2, KB_MAC_3, KB_MAC_4, KB_MAC_5, KB_MAC_6, KB_MAC_7, KB_MAC_8,
    KB_REPEAT_0, KB_REPEAT_LAST = KB_REPEAT_0 + MACRO_COUNT - 1,
    KB_STOP_REPEATS_ON_SWITCH,
    KB_MSPD_0, KB_MSPD_1, KB_MSPD_2, KB_REPEATWAIT, KB_MKEY, KB_PAUSE_POPUP, KB_PAUSE_SOUND, KB_RESUME_HELD,
    KB_FXKEY, KB_FXWAIT, KB_SANGKEY, KB_FX_SWITCH, KB_SANG_SWITCH,
    KB_PROFILE_PICK, KB_PROFILE_CREATE, KB_PROFILE_SAVE, KB_PROFILE_DELETE,
    KB_CAPTURE_LEFT, KB_CAPTURE_CLEAR,
    KB_NELEM
};
enum { KB_MSG_NOTE = 0, KB_MSG_NEW, KB_MSG_ERROR };
enum { CAP_MODE, CAP_HIDE, CAP_PAUSE, CAP_FX, CAP_SANG, CAP_REPEAT, CAP_LETTER };
static_assert(KB_MAC_8 - KB_MAC_0 + 1 == MACRO_COUNT, "one chip per repeat macro");
static const wchar_t* KB_TAB_NAMES[KB_TABS] = { L"Keybind", L"Tooltips", L"Timing", L"General", L"Stats", L"Macros" };
struct KbSliderDef { int id; const Range* range; int Opts::* field; const wchar_t* title; const wchar_t* sub; bool seconds; };
static const KbSliderDef KB_SLIDERS[4] = {
    { KB_SLD_TIP,   &RANGE_TIP_MS,   &Opts::tipMs,      L"Popup duration", nullptr,                                            true  },
    { KB_SLD_R,     &RANGE_R_MS,     &Opts::rWindowMs,  L"R window",       L"How long after pressing R a Soru still counts", false },
    { KB_SLD_MATCH, &RANGE_MATCH_MS, &Opts::matchMs,    L"Sound match",    L"Max gap between your teleport and the Soru sound", false },
    { KB_SLD_COOL,  &RANGE_COOL_MS,  &Opts::cooldownMs, L"Cooldown",       L"Minimum time between two key presses",         false },
};

static int g_kbDpi = 96;
static bool g_kbFirstRun = false;
static bool g_kbRound = false;
static int g_kbTab = 0;
static DWORD g_kbPending = 0;
static DWORD g_kbCaptureFirst = 0;
static int g_kbRepeatIndex = 0;
static bool g_kbCaptureLeftDown = false;
static int g_kbCapTarget = CAP_MODE;
static unsigned g_kbMask = 0;
static Opts g_kbOpts;
static bool KbSide() { return false; }
static std::wstring g_kbMsg;
static int g_kbMsgKind = KB_MSG_NOTE;
static int g_kbHover = KB_NONE, g_kbDown = KB_NONE;
static int g_kbDrag = KB_NONE;
static float g_kbHot[KB_NELEM] = {};
static bool g_kbTrackingMouse = false;
static HFONT g_kbFontSmall = nullptr, g_kbFontTiny = nullptr, g_kbFontChip = nullptr, g_kbFontKey = nullptr,
             g_kbFontBtn = nullptr, g_kbFontNum = nullptr, g_kbFontTitle = nullptr, g_kbFontLabel = nullptr;
static HICON g_kbIcon = nullptr;
static HWND g_kbSangDelayEdit = nullptr;
constexpr int IDC_SANG_DELAY = 1006;
static const wchar_t* KB_NOTE = L"This key is captured while MetaSoru runs.";
static const wchar_t* KB_FIRST_NOTE = L"Caps Lock is the default. Click Change key to switch.";

static int KbPx(int v) { return MulDiv(v, g_kbDpi, 96); }
static int KbSliderIdx(int id) { for (int i = 0; i < 4; i++) if (KB_SLIDERS[i].id == id) return i; return -1; }
static int KbTabOf(int id) {
    if (id >= KB_MODE_OFF && id <= KB_CHANGE) return 0;
    if (id >= KB_STY_0 && id <= KB_IND_4) return 1;
    if (id >= KB_SLD_R && id <= KB_TIMING_RESET) return 2;
    if (id == KB_HIDEKEY || (id >= KB_SW_STATUS && id <= KB_RESET)) return 3;
    if (id == KB_STATS_RESET) return 4;
    if (id >= KB_MAC_0 && id <= KB_PROFILE_DELETE) return 5;
    return -1;
}
static RECT KbTabRect(int i) {
    if (!KbSide()) {
        int x = 24 + i * 112;
        return { KbPx(x), KbPx(56), KbPx(x + 104), KbPx(90) };
    }
    return { KbPx(14), KbPx(76 + i * 44), KbPx(186), KbPx(76 + i * 44 + 36) };
}
static RECT KbCard(int top, int bottom) {
    return { KbPx(KbContentX()), KbPx(top), KbPx(KbContentR()), KbPx(bottom) };
}
static int ModeCardBottom();
static void KbKeybindCards(RECT& key, RECT& mode) {
    if (KbSide()) {
        key = KbCard(128, 232);
        mode = KbCard(248, 352);
    } else {
        int gap = 16;
        int w = (KbContentW() - gap) / 2;
        int x = KbContentX();
        key = { KbPx(x), KbPx(146), KbPx(x + w), KbPx(264) };
        mode = { KbPx(x + w + gap), KbPx(146), KbPx(KbContentR()), ModeCardBottom() };
    }
}
static int ModeCardBottom() {
    int rows = (ExtraCount(g_kbMask) + 8) / 8;
    return KbPx(248 + rows * 38);
}
static RECT KbAutoSoruNotice() { return KbCard(374, 438); }
static RECT KbExtraRect(int index) {
    RECT key, mode;
    KbKeybindCards(key, mode);
    const int cols = 8;
    int w = KbPx(34), h = KbPx(30), gap = KbPx(6);
    int col = index % cols, row = index / cols;
    int x = mode.left + KbPx(16) + col * (w + gap);
    int y = mode.top + KbPx(100) + row * (h + gap);
    return { x, y, x + w, y + h };
}
static RECT KbChipRect(int i) {
    RECT key, mode;
    KbKeybindCards(key, mode);
    const int n = 5;
    int pad = KbPx(16), gap = KbPx(8);
    int inner = (mode.right - mode.left) - pad * 2 - gap * (n - 1);
    int w = std::max(1, inner / n);
    int x = mode.left + pad + i * (w + gap);
    return { x, mode.top + KbPx(50), x + w, mode.top + KbPx(90) };
}
static RECT KbSpread(int i, int n, int y, int h) {
    int pad = 16, gap = 8;
    int inner = KbContentW() - pad * 2 - gap * (n - 1);
    int w = std::max(1, inner / n);
    int x = KbContentX() + pad + i * (w + gap);
    return { KbPx(x), KbPx(y), KbPx(x + w), KbPx(y + h) };
}
static RECT KbMacChipRect(int i) {
    const int cols = 5;
    int pad = 16, gap = 8;
    int w = (KbContentW() - pad * 2 - gap * (cols - 1)) / cols;
    int x = KbContentX() + pad + (i % cols) * (w + gap);
    int y = 148 + (i / cols) * 46;
    return { KbPx(x), KbPx(y), KbPx(x + w), KbPx(y + 36) };
}
static RECT KbRepeatKeyRect(int index) {
    RECT binding = KbMacChipRect(index);
    binding.left += KbPx(38);
    InflateRect(&binding, -KbPx(3), -KbPx(4));
    return binding;
}
static int KbShortcutPanelWidth() { return (KbContentW() - 24) / 3; }
static int KbSangPanelLeft() { return KbContentR() - KbShortcutPanelWidth(); }
static int KbFxPanelRight() { return KbSangPanelLeft() - 12; }
static int KbFxPanelLeft() { return KbFxPanelRight() - KbShortcutPanelWidth(); }
static RECT KbMacroWaitTrack(int id) {
    if (id == KB_REPEATWAIT)
        return { KbPx(KbContentX() + 16), KbPx(344), KbPx(KbFxPanelLeft() - 28), KbPx(350) };
    return { KbPx(KbFxPanelLeft() + 16), KbPx(344), KbPx(KbFxPanelRight() - 16), KbPx(350) };
}
static RECT KbSangDelayRect() {
    const int left = KbSangPanelLeft() + 16;
    return { KbPx(left + 45), KbPx(338), KbPx(left + 87), KbPx(355) };
}
static RECT KbMSpdRect(int i) {
    constexpr int widthGap = 8;
    const int first = KbContentX() + 16;
    const int width = (KbFxPanelLeft() - 12 - 16 - first - 2 * widthGap) / 3;
    const int left = first + i * (width + widthGap);
    return { KbPx(left), KbPx(312), KbPx(left + width), KbPx(337) };
}
static RECT KbSegRect(int i) { return KbSpread(i, 4, 148, 36); }
static RECT KbIndRect(int i) { return KbSpread(i, 5, 306, 36); }
static RECT KbSliderRow(int id) {
    int top = 268;
    switch (id) {
    case KB_SLD_TIP: top = 192; break;
    case KB_SLD_R: top = 128; break;
    case KB_SLD_MATCH: top = 198; break;
    }
    return { KbPx(KbContentX() + 16), KbPx(top), KbPx(KbContentR() - 16), KbPx(top + 48) };
}
static RECT KbTrack(int id) {
    int y = 306;
    switch (id) {
    case KB_SLD_TIP: y = 226; break;
    case KB_SLD_R: y = 166; break;
    case KB_SLD_MATCH: y = 236; break;
    }
    return { KbPx(KbContentX() + 16), KbPx(y - 3), KbPx(KbContentR() - 16), KbPx(y + 3) };
}
static RECT KbGenRow(int row) {
    int y = row < 3 ? 128 + row * 48 : 320;
    return { KbPx(KbContentX() + 16), KbPx(y), KbPx(KbContentR() - 16), KbPx(y + 42) };
}
static RECT KbSwitchRect(int row) {
    RECT r = KbGenRow(row);
    int cy = (r.top + r.bottom) / 2;
    int w = KbPx(52), h = KbPx(22);
    return { r.right - w - KbPx(8), cy - h / 2, r.right - KbPx(8), cy + h / 2 };
}
static RECT KbSwatchRect(int i) {
    int x = KbContentX() + 16 + i * 44;
    return { KbPx(x), KbPx(320), KbPx(x + 28), KbPx(348) };
}
constexpr int KB_MACRO_PANEL_TOP = 372, KB_MACRO_PANEL_BOTTOM = 451;
constexpr int KB_MACRO_CONTROL_TOP = 398, KB_MACRO_CONTROL_BOTTOM = 426;
static int KbMacroKeyPanelRight() { return KbContentX() + 256; }
static int KbProfilePanelLeft() { return KbMacroKeyPanelRight() + 12; }
static RECT KbProfileRect(int id) {
    constexpr int width = 96, gap = 8;
    const int actionLeft = KbContentR() - 16 - 3 * width - 2 * gap;
    const int left = id == KB_PROFILE_PICK ? KbProfilePanelLeft() + 16 : actionLeft + (id - KB_PROFILE_CREATE) * (width + gap);
    const int right = id == KB_PROFILE_PICK ? actionLeft - gap : left + width;
    return { KbPx(left), KbPx(KB_MACRO_CONTROL_TOP), KbPx(right), KbPx(KB_MACRO_CONTROL_BOTTOM) };
}
static RECT KbRect(int id) {
    if (id >= KB_EXTRA_0 && id <= KB_EXTRA_21) {
        int i = id - KB_EXTRA_0;
        if (i >= ExtraCount(g_kbMask)) return {};
        return KbExtraRect(i);
    }
    if (id >= KB_PROFILE_PICK && id <= KB_PROFILE_DELETE) return KbProfileRect(id);
    if (id >= KB_REPEAT_0 && id <= KB_REPEAT_LAST) return KbRepeatKeyRect(id - KB_REPEAT_0);
    switch (id) {
    case KB_CAPTURE_LEFT: return { KbPx(KbContentR() - 230), KbPx(454), KbPx(KbContentR() - 86), KbPx(478) };
    case KB_CAPTURE_CLEAR: return { KbPx(KbContentR() - 78), KbPx(454), KbPx(KbContentR()), KbPx(478) };
    case KB_MIN:          return { KbPx(KB_CLIENT_W - 72), KbPx(18), KbPx(KB_CLIENT_W - 54), KbPx(34) };
    case KB_CLOSE:        return { KbPx(KB_CLIENT_W - 46), KbPx(12), KbPx(KB_CLIENT_W - 16), KbPx(42) };
    case KB_CHANGE: {
        RECT key, mode;
        KbKeybindCards(key, mode);
        return { key.right - KbPx(150), key.top + KbPx(50), key.right - KbPx(18), key.bottom - KbPx(18) };
    }
    case KB_MODE_SWITCH: {
        RECT key, mode;
        KbKeybindCards(key, mode);
        return { key.right - KbPx(70), key.top + KbPx(11), key.right - KbPx(18), key.top + KbPx(35) };
    }
    case KB_HIDEKEY:      return { KbPx(KbContentR() - 168), KbPx(384), KbPx(KbContentR() - 16), KbPx(416) };
    case KB_CANCEL:       return { KbPx(KB_CLIENT_W - 236), KbPx(KB_CLIENT_H - KB_FOOTER_H - 52), KbPx(KB_CLIENT_W - 140), KbPx(KB_CLIENT_H - KB_FOOTER_H - 16) };
    case KB_SAVE:         return { KbPx(KB_CLIENT_W - 128), KbPx(KB_CLIENT_H - KB_FOOTER_H - 52), KbPx(KB_CLIENT_W - 28), KbPx(KB_CLIENT_H - KB_FOOTER_H - 16) };
    case KB_TIMING_RESET: return { KbPx(KbContentX() + 16), KbPx(352), KbPx(KbContentX() + 280), KbPx(376) };
    case KB_RESET:        return { KbPx(KbContentX() + 16), KbPx(424), KbPx(KbContentX() + 300), KbPx(448) };
    case KB_STATS_RESET:  return { KbPx(KbContentR() - 148), KbPx(400), KbPx(KbContentR() - 16), KbPx(424) };
    case KB_TAB_0: case KB_TAB_1: case KB_TAB_2: case KB_TAB_3: case KB_TAB_4: case KB_TAB_5:
        return KbTabRect(id - KB_TAB_0);
    case KB_MAC_0: case KB_MAC_1: case KB_MAC_2: case KB_MAC_3: case KB_MAC_4: case KB_MAC_5: case KB_MAC_6: case KB_MAC_7: case KB_MAC_8:
    {
        RECT label = KbMacChipRect(id - KB_MAC_0);
        label.right = label.left + KbPx(38);
        return label;
    }
    case KB_MSPD_0: case KB_MSPD_1: case KB_MSPD_2:
        return KbMSpdRect(id - KB_MSPD_0);
    case KB_STOP_REPEATS_ON_SWITCH: {
        const RECT slot = KbMacChipRect(MACRO_COUNT);
        return { slot.right - KbPx(50), slot.top + KbPx(5), slot.right - KbPx(6), slot.bottom - KbPx(5) };
    }
    case KB_FXKEY:        return { KbPx(KbFxPanelRight() - 110), KbPx(315), KbPx(KbFxPanelRight() - 12), KbPx(337) };
    case KB_SANGKEY:      return { KbPx(KbContentR() - 110), KbPx(315), KbPx(KbContentR() - 12), KbPx(337) };
    case KB_FX_SWITCH:   return { KbPx(KbFxPanelRight() - 64), KbPx(291), KbPx(KbFxPanelRight() - 12), KbPx(312) };
    case KB_SANG_SWITCH: return { KbPx(KbContentR() - 64), KbPx(291), KbPx(KbContentR() - 12), KbPx(312) };
    case KB_REPEATWAIT: case KB_FXWAIT: {
        RECT t = KbMacroWaitTrack(id);
        return { t.left, t.top - KbPx(6), t.right, t.bottom + KbPx(7) };
    }
    case KB_MKEY:         return { KbPx(KbContentX() + 16), KbPx(KB_MACRO_CONTROL_TOP),
                                   KbPx(KbContentX() + 120), KbPx(KB_MACRO_CONTROL_BOTTOM) };
    case KB_PAUSE_POPUP: case KB_PAUSE_SOUND: {
        const int right = KbMacroKeyPanelRight() - 16 - (id == KB_PAUSE_POPUP ? 60 : 0);
        return { KbPx(right - 50), KbPx(KB_MACRO_CONTROL_TOP), KbPx(right), KbPx(KB_MACRO_CONTROL_BOTTOM) };
    }
    case KB_RESUME_HELD:
        return { KbPx(KbContentR() - 69), KbPx(242), KbPx(KbContentR() - 20), KbPx(264) };
    case KB_MODE_OFF: case KB_MODE_X: case KB_MODE_Z: case KB_MODE_C: case KB_MODE_V:
        return KbChipRect(id - KB_MODE_OFF);
    case KB_MODE_ADD:
        return KbExtraRect(ExtraCount(g_kbMask));
    case KB_STY_0: case KB_STY_1: case KB_STY_2: case KB_STY_3:
        return KbSegRect(id - KB_STY_0);
    case KB_IND_0: case KB_IND_1: case KB_IND_2: case KB_IND_3: case KB_IND_4:
        return KbIndRect(id - KB_IND_0);
    case KB_SLD_TIP: case KB_SLD_R: case KB_SLD_MATCH: case KB_SLD_COOL: {
        RECT t = KbTrack(id);
        return { t.left - KbPx(10), t.top - KbPx(9), t.right + KbPx(10), t.bottom + KbPx(9) };
    }
    case KB_SW_STATUS: return KbGenRow(0);
    case KB_SW_REMEMBER: return KbGenRow(1);
    case KB_SW_UPDATE: return KbSwitchRect(2);
    case KB_CHECK_UPD: {
        RECT sw = KbSwitchRect(2);
        return { sw.left - KbPx(168), sw.top, sw.left - KbPx(10), sw.bottom };
    }
    case KB_ACC_0: case KB_ACC_1: case KB_ACC_2: case KB_ACC_3: case KB_ACC_4: case KB_ACC_5: case KB_ACC_6:
        return KbSwatchRect(id - KB_ACC_0);
    }
    return {};
}
static bool KbVisible(int id) {
    if (id == KB_CAPTURE_LEFT || id == KB_CAPTURE_CLEAR) {
        if (!g_kbCapturing || g_kbCapTarget == CAP_LETTER) return false;
        return id == KB_CAPTURE_LEFT || g_kbCapTarget != CAP_MODE;
    }
    int t = KbTabOf(id);
    return t < 0 || t == g_kbTab;
}
static bool KbProfileEnabled(int id) {
    if (id == KB_PROFILE_PICK) return !g_macroConfigs.empty();
    if (id == KB_PROFILE_CREATE) return g_macroConfigs.size() < MAX_MACRO_CONFIGS;
    if (id == KB_PROFILE_SAVE || id == KB_PROFILE_DELETE) return g_kbOpts.macroConfig >= 0;
    return true;
}
static int KbHit(int x, int y) {
    POINT pt = { x, y };
    for (int id = KB_MIN; id < KB_NELEM; id++) {
        if (!KbVisible(id) || !KbProfileEnabled(id)) continue;
        RECT r = KbRect(id);
        if (PtInRect(&r, pt)) return id;
    }
    return KB_NONE;
}
static HFONT KbFont(int px, int weight) {
    return CreateFontW(-KbPx(px), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}
static int KbTextW(HDC dc, const std::wstring& text, HFONT font) {
    SelectObject(dc, font);
    SIZE sz = {};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &sz);
    return sz.cx;
}
static COLORREF KbMix(COLORREF a, COLORREF b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    auto ch = [&](int x, int y) { return (int)(x + (y - x) * t + 0.5f); };
    return RGB(ch(GetRValue(a), GetRValue(b)), ch(GetGValue(a), GetGValue(b)), ch(GetBValue(a), GetBValue(b)));
}
static COLORREF AccBase() { return KB_ACCENTS[g_kbOpts.accent].base; }
static COLORREF AccHi() { return KB_ACCENTS[g_kbOpts.accent].hi; }
static COLORREF AccOn() {
    COLORREF b = AccBase();
    int lum = (GetRValue(b) * 30 + GetGValue(b) * 59 + GetBValue(b) * 11) / 100;
    return lum < 150 ? RGB(246, 246, 250) : KbMix(b, RGB(0, 0, 0), 0.82f);
}
static Gdiplus::Color KbCol(COLORREF c, BYTE alpha = 255) {
    return Gdiplus::Color(alpha, GetRValue(c), GetGValue(c), GetBValue(c));
}
static Gdiplus::RectF KbRectF(const RECT& rc) {
    return Gdiplus::RectF((float)rc.left, (float)rc.top, (float)(rc.right - rc.left), (float)(rc.bottom - rc.top));
}
static void KbRoundPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    if (r < 1.0f) { p.AddRectangle(Gdiplus::RectF(x, y, w, h)); return; }
    float d = r * 2.0f;
    p.AddArc(x, y, d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    p.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
}
static void KbFillRound(Gdiplus::Graphics& g, const RECT& rc, float r, const Gdiplus::Brush& brush) {
    Gdiplus::GraphicsPath p;
    Gdiplus::RectF f = KbRectF(rc);
    KbRoundPath(p, f.X, f.Y, f.Width, f.Height, r);
    g.FillPath(&brush, &p);
}
static void KbFillRound(Gdiplus::Graphics& g, const RECT& rc, float r, COLORREF c, BYTE alpha = 255) {
    Gdiplus::SolidBrush b(KbCol(c, alpha));
    KbFillRound(g, rc, r, b);
}
static void KbStrokeRound(Gdiplus::Graphics& g, const RECT& rc, float r, COLORREF c, BYTE alpha = 255, float width = 1.0f) {
    Gdiplus::GraphicsPath p;
    KbRoundPath(p, rc.left + 0.5f, rc.top + 0.5f, (float)(rc.right - rc.left) - 1.0f, (float)(rc.bottom - rc.top) - 1.0f, r);
    Gdiplus::Pen pen(KbCol(c, alpha), width);
    g.DrawPath(&pen, &p);
}
static void KbText(HDC dc, const std::wstring& text, RECT rc, HFONT font, COLORREF color, UINT align) {
    SelectObject(dc, font);
    SetTextColor(dc, color);
    DrawTextW(dc, text.c_str(), -1, &rc, align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}
static void KbTextWrap(HDC dc, const std::wstring& text, RECT rc, HFONT font, COLORREF color) {
    SelectObject(dc, font);
    SetTextColor(dc, color);
    RECT calc = rc;
    DrawTextW(dc, text.c_str(), -1, &calc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
    int th = calc.bottom - calc.top, bh = rc.bottom - rc.top;
    if (th < bh) { rc.top += (bh - th) / 2; rc.bottom = rc.top + th; }
    DrawTextW(dc, text.c_str(), -1, &rc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_END_ELLIPSIS);
}
static std::wstring KbShortReason(const std::wstring& s) {
    if (!s.empty() && s[0] == L'[') {
        size_t close = s.find(L']');
        if (close != std::wstring::npos && close > 1) return s.substr(1, close - 1);
    }
    auto has = [&](const wchar_t* needle) { return s.find(needle) != std::wstring::npos; };
    if (has(L"not tried")) return L"starting";
    if (has(L"no offsets source")) return L"no offsets source";
    if (has(L"version mismatch")) return L"version mismatch";
    if (has(L"not running")) return L"Roblox not running";
    if (has(L"snapshot failed")) return L"process list blocked";
    if (has(L"offsets not")) return L"offsets not verified";
    if (has(L"OpenProcess")) return L"access denied";
    if (has(L"module base")) return L"module not found";
    if (has(L"DataModel")) return L"DataModel not resolved";
    if (has(L"Players")) return L"Players not found";
    if (has(L"LocalPlayer")) return L"LocalPlayer invalid";
    if (has(L"character not spawned")) return L"character not spawned";
    if (s.size() <= 34) return s;
    return s.substr(0, 33) + L"...";
}
static void KbLiveStatus(std::wstring& text, COLORREF& dot) {
    std::wstring s = GetStatus();
    if (s.rfind(L"Connected", 0) == 0) {
        dot = KB_OK;
        text = s.size() > 11 ? s.substr(11) : std::wstring(L"Connected");
        if (text.empty()) text = L"Connected";
        return;
    }
    if (s.rfind(L"Waiting", 0) == 0) {
        dot = KB_WARN;
        std::wstring reason = s.size() > 9 ? s.substr(9) : std::wstring();
        text = reason.empty() ? std::wstring(L"Waiting for Roblox") : (L"Waiting: " + KbShortReason(reason));
        return;
    }
    text = L"Reconnecting";
    dot = KB_WARN;
}
static int KbActiveModeChip() {
    const char mode = g_mode.load();
    if (!mode) return 0;
    for (int i = 0; i < 4; ++i) if (MODE_LETTERS[i] == mode) return i + 1;
    return -1;
}
static float KbSliderNorm(int idx, int v) {
    const Range& r = *KB_SLIDERS[idx].range;
    return (float)(v - r.lo) / (float)(r.hi - r.lo);
}
static int KbSliderFromT(int idx, float t) {
    const Range& r = *KB_SLIDERS[idx].range;
    int steps = (r.hi - r.lo) / r.step;
    return r.lo + (int)floorf(std::clamp(t, 0.0f, 1.0f) * steps + 0.5f) * r.step;
}
static std::wstring KbSliderText(int idx, int v) {
    wchar_t buf[32];
    if (KB_SLIDERS[idx].seconds) swprintf(buf, 32, L"%.1f s", v / 1000.0);
    else swprintf(buf, 32, L"%d ms", v);
    return buf;
}
static std::wstring KbAgo(DWORD ms) {
    wchar_t buf[32];
    if (ms < 1500) return L"just now";
    if (ms < 60000) swprintf(buf, 32, L"%lu s ago", (unsigned long)(ms / 1000));
    else if (ms < 3600000) swprintf(buf, 32, L"%lu min ago", (unsigned long)(ms / 60000));
    else swprintf(buf, 32, L"%lu h ago", (unsigned long)(ms / 3600000));
    return buf;
}
static bool KbTabDirty(int tab) {
    switch (tab) {
    case 0: return g_kbPending != g_modeVk.load() || g_kbMask != g_modeMask.load() || g_kbOpts.hideKey != g_opts.hideKey ||
                   g_kbOpts.modeSwitchEnabled != g_opts.modeSwitchEnabled || g_kbOpts.includeOff != g_opts.includeOff;
    case 5: return g_kbOpts.macros != g_opts.macros || g_kbOpts.repeatDelayMs != g_opts.repeatDelayMs ||
                   g_kbOpts.macroTogglePopup != g_opts.macroTogglePopup || g_kbOpts.macroToggleSound != g_opts.macroToggleSound ||
                   g_kbOpts.resumeHeldRepeats != g_opts.resumeHeldRepeats ||
                   g_kbOpts.stopRepeatsOnSwitch != g_opts.stopRepeatsOnSwitch ||
                   g_kbOpts.repeatKeys != g_opts.repeatKeys ||
                   g_kbOpts.macroToggleKey != g_opts.macroToggleKey || g_kbOpts.macroConfig != g_opts.macroConfig ||
                   g_kbOpts.fxKey != g_opts.fxKey || g_kbOpts.fxDelayMs != g_opts.fxDelayMs || g_kbOpts.sangKey != g_opts.sangKey ||
                   g_kbOpts.sangDelayMs != g_opts.sangDelayMs ||
                   g_kbOpts.fxEnabled != g_opts.fxEnabled || g_kbOpts.sangEnabled != g_opts.sangEnabled;
    case 1: return g_kbOpts.tipStyle != g_opts.tipStyle || g_kbOpts.tipMs != g_opts.tipMs || g_kbOpts.indicator != g_opts.indicator;
    case 2: return g_kbOpts.rWindowMs != g_opts.rWindowMs || g_kbOpts.matchMs != g_opts.matchMs || g_kbOpts.cooldownMs != g_opts.cooldownMs;
    case 3: return g_kbOpts.statusTip != g_opts.statusTip || g_kbOpts.rememberPos != g_opts.rememberPos ||
                   g_kbOpts.autoUpdate != g_opts.autoUpdate || g_kbOpts.accent != g_opts.accent;
    }
    return false;
}

static void KbFlagShape(Gdiplus::Graphics& g, int id, bool enabled, COLORREF accent) {
    const RECT button = KbRect(id);
    const float radius = KbPx(8);
    const float hot = g_kbHot[id];
    KbFillRound(g, button, radius, KbMix(KbMix(KB_CHIP, accent, enabled ? 0.22f : 0.0f), KB_TEXT, hot * 0.08f));
    KbStrokeRound(g, button, radius, KbMix(enabled ? accent : KB_LINE, KB_TEXT_DIM, hot * 0.45f));
}
static void KbFlagText(HDC dc, int id, bool enabled, COLORREF accent) {
    KbText(dc, enabled ? L"On" : L"Off", KbRect(id), g_kbFontTiny, enabled ? accent : KB_TEXT_DIM, DT_CENTER);
}

static void KbSegmentedShapes(Gdiplus::Graphics& g, int n, RECT (*rectOf)(int), float pos, int hotBase, COLORREF acc, COLORREF accHi) {
    RECT first = rectOf(0), last = rectOf(n - 1);
    RECT box = { first.left, first.top, last.right, last.bottom };
    KbFillRound(g, box, KB_RADIUS, KB_CHIP);
    KbStrokeRound(g, box, KB_RADIUS, KB_LINE, 200);
    for (int i = 0; i < n; i++) {
        float hot = g_kbHot[hotBase + i];
        if (hot < 0.01f) continue;
        RECT sr = rectOf(i);
        InflateRect(&sr, -KbPx(2), -KbPx(2));
        KbFillRound(g, sr, KB_RADIUS - 2, RGB(255, 255, 255), (BYTE)(13 * hot));
    }
    if (pos < 0) return;
    int a = std::clamp((int)floorf(pos), 0, n - 1), b = std::min(a + 1, n - 1);
    float f = pos - (float)a;
    RECT sa = rectOf(a), sb = rectOf(b);
    RECT hl = { (int)(sa.left + (sb.left - sa.left) * f + 0.5f), sa.top, (int)(sa.right + (sb.right - sa.right) * f + 0.5f), sa.bottom };
    InflateRect(&hl, -KbPx(2), -KbPx(2));
    Gdiplus::LinearGradientBrush hb(KbRectF(hl), KbCol(accHi), KbCol(acc), Gdiplus::LinearGradientModeVertical);
    KbFillRound(g, hl, KB_RADIUS - 2, hb);
}
static void KbSliderShapes(Gdiplus::Graphics& g, int id, COLORREF acc, COLORREF accHi) {
    int idx = KbSliderIdx(id);
    RECT t = KbTrack(id);
    float p = KbSliderNorm(idx, g_kbOpts.*KB_SLIDERS[idx].field), hot = g_kbHot[id];
    bool drag = g_kbDrag == id;
    float x = t.left + (t.right - t.left) * p, cy = (t.top + t.bottom) / 2.0f;
    KbFillRound(g, t, (float)KbPx(3), RGB(255, 255, 255), 26);
    RECT f = { t.left, t.top, (LONG)x, t.bottom };
    if (f.right - f.left > 2) {
        Gdiplus::LinearGradientBrush fb(KbRectF(f), KbCol(acc), KbCol(accHi), Gdiplus::LinearGradientModeHorizontal);
        KbFillRound(g, f, (float)KbPx(3), fb);
    }
    float r = (float)KbPx(7) + KbPx(1) * (drag ? 1.0f : hot);
    if (hot > 0.01f || drag) {
        Gdiplus::SolidBrush halo(KbCol(acc, (BYTE)(drag ? 70 : 50 * hot)));
        g.FillEllipse(&halo, x - r * 1.9f, cy - r * 1.9f, r * 3.8f, r * 3.8f);
    }
    Gdiplus::SolidBrush knob(KbCol(RGB(250, 245, 248)));
    g.FillEllipse(&knob, x - r, cy - r, r * 2, r * 2);
    Gdiplus::Pen ring(KbCol(acc), 2.0f);
    g.DrawEllipse(&ring, x - r + 1.0f, cy - r + 1.0f, r * 2 - 2.0f, r * 2 - 2.0f);
}

struct KbPaintCache {
    HDC dc = nullptr, bgDC = nullptr;
    HBITMAP bmp = nullptr, bgBmp = nullptr;
    HGDIOBJ old = nullptr, bgOld = nullptr;
    int w = 0, h = 0;
    COLORREF bgAcc = 0, bgHi = 0;
    bool bgOk = false, frameOk = false;
    int bgTheme = -1;
    void Ensure(HDC ref, int W, int H) {
        if (!dc) dc = CreateCompatibleDC(ref);
        if (!bgDC) bgDC = CreateCompatibleDC(ref);
        if (!bmp || w != W || h != H) {
            if (bmp) { SelectObject(dc, old); DeleteObject(bmp); }
            if (bgBmp) { SelectObject(bgDC, bgOld); DeleteObject(bgBmp); }
            bmp = CreateCompatibleBitmap(ref, W, H);
            old = SelectObject(dc, bmp);
            bgBmp = CreateCompatibleBitmap(ref, W, H);
            bgOld = SelectObject(bgDC, bgBmp);
            w = W; h = H; bgOk = frameOk = false;
        }
    }
    void Free() {
        if (dc) { SelectObject(dc, GetStockObject(SYSTEM_FONT)); if (bmp) SelectObject(dc, old); DeleteDC(dc); }
        if (bgDC) { if (bgBmp) SelectObject(bgDC, bgOld); DeleteDC(bgDC); }
        if (bmp) DeleteObject(bmp);
        if (bgBmp) DeleteObject(bgBmp);
        dc = bgDC = nullptr; bmp = bgBmp = nullptr; old = bgOld = nullptr; w = h = 0; bgOk = frameOk = false;
    }
};
static KbPaintCache g_kbPaint;

static void KbFlake(Gdiplus::Graphics& g, float x, float y, float r, Gdiplus::Color c) {
    Gdiplus::Pen p(c, std::max(1.0f, r * 0.16f));
    p.SetStartCap(Gdiplus::LineCapRound);
    p.SetEndCap(Gdiplus::LineCapRound);
    for (int i = 0; i < 6; i++) {
        float a = i * 1.0472f;
        g.DrawLine(&p, x, y, x + cosf(a) * r, y + sinf(a) * r);
    }
}
static void KbGift(Gdiplus::Graphics& g, float x, float y, float w, float h, COLORREF box, COLORREF ribbon) {
    Gdiplus::GraphicsPath p;
    KbRoundPath(p, x, y, w, h, 3);
    Gdiplus::SolidBrush b(KbCol(box));
    g.FillPath(&b, &p);
    Gdiplus::Pen rib(KbCol(ribbon), std::max(2.0f, h * 0.09f));
    g.DrawLine(&rib, x + w * 0.5f, y, x + w * 0.5f, y + h);
    g.DrawLine(&rib, x + 2, y + h * 0.38f, x + w - 2, y + h * 0.38f);
    g.FillEllipse(&Gdiplus::SolidBrush(KbCol(ribbon)), x + w * 0.5f - 7, y - 4, 7.0f, 7.0f);
    g.FillEllipse(&Gdiplus::SolidBrush(KbCol(ribbon)), x + w * 0.5f - 1, y - 4, 7.0f, 7.0f);
}
static void KbTree(Gdiplus::Graphics& g, float x, float base, float s, bool hat, bool snowy) {
    Gdiplus::SolidBrush trunk(KbCol(snowy ? RGB(150, 118, 86) : RGB(112, 74, 46)));
    g.FillRectangle(&trunk, x - 6 * s, base - 16 * s, 12 * s, 16 * s);
    COLORREF leafA = snowy ? RGB(226, 240, 250) : RGB(42, 122, 74);
    COLORREF leafB = snowy ? RGB(176, 210, 234) : RGB(30, 92, 60);
    const float width[3] = { 62, 46, 30 };
    const float lift[3] = { 14, 46, 76 };
    for (int i = 0; i < 3; i++) {
        float tw = width[i] * s, th = 48 * s;
        float ty = base - lift[i] * s - th;
        Gdiplus::PointF tri[3] = { { x, ty }, { x - tw, ty + th }, { x + tw, ty + th } };
        g.FillPolygon(&Gdiplus::SolidBrush(KbCol(i == 1 ? leafB : leafA)), tri, 3);
        if (!snowy) {
            Gdiplus::PointF cap[3] = { { x, ty + 2 }, { x - tw * 0.45f, ty + th * 0.38f }, { x + tw * 0.22f, ty + th * 0.28f } };
            g.FillPolygon(&Gdiplus::SolidBrush(Gdiplus::Color(200, 248, 252, 255)), cap, 3);
        }
    }
    COLORREF balls[] = { RGB(214, 64, 72), RGB(240, 196, 72), RGB(90, 150, 220), RGB(240, 240, 244) };
    const float ox[6] = { -18, 14, -6, 20, -14, 4 };
    const float oy[6] = { -30, -38, -58, -52, -80, -86 };
    for (int i = 0; i < 6; i++)
        g.FillEllipse(&Gdiplus::SolidBrush(KbCol(balls[i % 4])), x + ox[i] * s, base + oy[i] * s, 7 * s, 7 * s);
    float top = base - (lift[2] + 48) * s;
    if (hat) {
        Gdiplus::SolidBrush red(KbCol(RGB(196, 46, 52)));
        Gdiplus::SolidBrush fur(KbCol(RGB(250, 250, 252)));
        Gdiplus::PointF hatp[3] = { { x - 16 * s, top + 6 * s }, { x + 18 * s, top + 4 * s }, { x + 4 * s, top - 26 * s } };
        g.FillPolygon(&red, hatp, 3);
        g.FillEllipse(&fur, x - 18 * s, top - 2 * s, 38 * s, 11 * s);
        g.FillEllipse(&fur, x - 2 * s, top - 30 * s, 13 * s, 13 * s);
    } else {
        Gdiplus::PointF st[10];
        for (int i = 0; i < 5; i++) {
            float a = -1.5708f + i * 1.2566f;
            float a2 = a + 0.6283f;
            st[i * 2] = { x + cosf(a) * 10 * s, top + sinf(a) * 10 * s };
            st[i * 2 + 1] = { x + cosf(a2) * 4.2f * s, top + sinf(a2) * 4.2f * s };
        }
        g.FillPolygon(&Gdiplus::SolidBrush(KbCol(RGB(255, 214, 90))), st, 10);
    }
}
static void KbDeer(Gdiplus::Graphics& g, float x, float y, float s) {
    Gdiplus::SolidBrush fur(Gdiplus::Color(255, 196, 142, 86));
    Gdiplus::SolidBrush deep(Gdiplus::Color(255, 132, 86, 48));
    Gdiplus::SolidBrush cream(Gdiplus::Color(255, 244, 224, 190));
    auto leg = [&](float lx) {
        g.FillRectangle(&deep, lx, y - 2 * s, 5 * s, 18 * s);
    };
    leg(x - 16 * s); leg(x - 6 * s); leg(x + 16 * s); leg(x + 26 * s);
    g.FillEllipse(&fur, x - 26 * s, y - 32 * s, 58 * s, 28 * s);
    g.FillEllipse(&cream, x - 10 * s, y - 20 * s, 24 * s, 12 * s);
    g.FillEllipse(&fur, x + 22 * s, y - 46 * s, 13 * s, 24 * s);
    g.FillEllipse(&fur, x + 28 * s, y - 58 * s, 24 * s, 18 * s);
    g.FillEllipse(&cream, x + 46 * s, y - 50 * s, 10 * s, 8 * s);
    Gdiplus::PointF ear[3] = { { x + 32 * s, y - 56 * s }, { x + 28 * s, y - 72 * s }, { x + 42 * s, y - 58 * s } };
    g.FillPolygon(&deep, ear, 3);
    g.FillEllipse(&Gdiplus::SolidBrush(Gdiplus::Color(255, 42, 30, 24)), x + 40 * s, y - 52 * s, 3.2f * s, 3.6f * s);
    g.FillEllipse(&cream, x - 32 * s, y - 26 * s, 9 * s, 7 * s);
    Gdiplus::Pen ant(Gdiplus::Color(255, 122, 78, 48), std::max(1.3f, 1.4f * s));
    ant.SetStartCap(Gdiplus::LineCapRound);
    ant.SetEndCap(Gdiplus::LineCapRound);
    float hx = x + 36 * s, hy = y - 60 * s;
    g.DrawLine(&ant, hx, hy, hx - 2 * s, hy - 16 * s);
    g.DrawLine(&ant, hx - 2 * s, hy - 8 * s, hx - 12 * s, hy - 14 * s);
    g.DrawLine(&ant, hx - 2 * s, hy - 12 * s, hx + 4 * s, hy - 20 * s);
    g.DrawLine(&ant, hx + 8 * s, hy + 2 * s, hx + 14 * s, hy - 14 * s);
    g.FillEllipse(&Gdiplus::SolidBrush(Gdiplus::Color(160, 236, 206, 160)), x - 2 * s, y - 24 * s, 5 * s, 4 * s);
    g.FillEllipse(&Gdiplus::SolidBrush(Gdiplus::Color(160, 236, 206, 160)), x + 10 * s, y - 28 * s, 4 * s, 3.4f * s);
}
static void KbMoon(Gdiplus::Graphics& g, float x, float y, float r) {
    g.FillEllipse(&Gdiplus::SolidBrush(Gdiplus::Color(28, 220, 232, 248)), x - r * 1.8f, y - r * 1.8f, r * 3.6f, r * 3.6f);
    g.FillEllipse(&Gdiplus::SolidBrush(Gdiplus::Color(255, 238, 242, 236)), x - r, y - r, r * 2, r * 2);
    g.FillEllipse(&Gdiplus::SolidBrush(KbCol(KB_BG_TOP)), x - r * 0.05f, y - r * 1.05f, r * 1.55f, r * 1.7f);
}
static void KbPines(Gdiplus::Graphics& g, float x, float base, float s, COLORREF col) {
    Gdiplus::PointF tri[3] = { { x, base - 36 * s }, { x - 13 * s, base }, { x + 13 * s, base } };
    g.FillPolygon(&Gdiplus::SolidBrush(KbCol(col)), tri, 3);
}
static void KbGarland(Gdiplus::Graphics& g, float x0, float x1, float y, COLORREF needleCol) {
    Gdiplus::Pen needle(KbCol(needleCol), 6.0f);
    needle.SetStartCap(Gdiplus::LineCapRound);
    needle.SetEndCap(Gdiplus::LineCapRound);
    float mid = (x0 + x1) * 0.5f;
    g.DrawBezier(&needle, x0, y, x0 + 80, y + 14, mid - 40, y + 16, mid, y + 2);
    g.DrawBezier(&needle, mid, y + 2, mid + 50, y - 10, x1 - 80, y + 12, x1, y);
    COLORREF cols[] = { RGB(196, 52, 62), RGB(230, 190, 70), RGB(80, 150, 90), RGB(236, 236, 240) };
    for (int i = 0; i < 9; i++) {
        float t = (i + 0.5f) / 9.0f;
        float px = x0 + (x1 - x0) * t;
        float py = y + sinf(t * 6.2832f) * 6.0f + 3;
        g.FillEllipse(&Gdiplus::SolidBrush(KbCol(cols[i % 4])), px - 4, py, 9.0f, 11.0f);
    }
}
static void KbTabGlyph(Gdiplus::Graphics& g, int i, const RECT& r, COLORREF c) {
    float x = (float)r.left + (float)KbPx(12);
    float y = (r.top + r.bottom) / 2.0f;
    Gdiplus::Pen p(KbCol(c), 1.35f);
    p.SetStartCap(Gdiplus::LineCapRound);
    p.SetEndCap(Gdiplus::LineCapRound);
    float s = (float)KbPx(6);
    if (i == 0) {
        g.DrawRectangle(&p, x, y - s * 0.65f, s * 1.7f, s * 1.25f);
        g.DrawLine(&p, x + 2, y, x + s * 1.3f, y);
    } else if (i == 1) {
        g.DrawEllipse(&p, x, y - s * 0.9f, s * 1.5f, s * 1.15f);
        g.DrawLine(&p, x + s * 0.35f, y + s * 0.2f, x + s * 0.15f, y + s * 0.75f);
    } else if (i == 2) {
        g.DrawEllipse(&p, x, y - s, s * 1.7f, s * 1.7f);
        g.DrawLine(&p, x + s * 0.85f, y - s * 0.1f, x + s * 0.85f, y - s * 0.6f);
        g.DrawLine(&p, x + s * 0.85f, y - s * 0.1f, x + s * 1.25f, y + s * 0.15f);
    } else if (i == 3) {
        float cx = x + s * 0.85f, cy = y;
        g.DrawEllipse(&p, cx - s * 0.45f, cy - s * 0.45f, s * 0.9f, s * 0.9f);
        for (int k = 0; k < 6; k++) {
            float a = k * 1.0472f;
            g.DrawLine(&p, cx + cosf(a) * s * 0.55f, cy + sinf(a) * s * 0.55f, cx + cosf(a) * s, cy + sinf(a) * s);
        }
    } else if (i == 4) {
        g.DrawLine(&p, x, y + s * 0.55f, x, y - s * 0.15f);
        g.DrawLine(&p, x + s * 0.55f, y + s * 0.55f, x + s * 0.55f, y - s * 0.7f);
        g.DrawLine(&p, x + s * 1.1f, y + s * 0.55f, x + s * 1.1f, y + s * 0.05f);
    } else {
        g.DrawLine(&p, x + s * 0.15f, y + s * 0.55f, x + s * 0.85f, y - s * 0.7f);
        g.DrawLine(&p, x + s * 0.45f, y, x + s * 1.35f, y);
    }
}
static Gdiplus::Bitmap* KbArtBmp(int id) {
    static Gdiplus::Bitmap* cache[5] = {};
    static IStream* streams[5] = {};
    int idx = id - IDR_ART_FLAKES;
    if (idx < 0 || idx > 4) return nullptr;
    if (cache[idx]) return cache[idx];
    HRSRC res = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return nullptr;
    DWORD n = SizeofResource(nullptr, res);
    HGLOBAL src = LoadResource(nullptr, res);
    void* p = LockResource(src);
    if (!p || !n) return nullptr;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, n);
    if (!mem) return nullptr;
    void* dst = GlobalLock(mem);
    memcpy(dst, p, n);
    GlobalUnlock(mem);
    if (FAILED(CreateStreamOnHGlobal(mem, TRUE, &streams[idx]))) {
        GlobalFree(mem);
        return nullptr;
    }
    cache[idx] = Gdiplus::Bitmap::FromStream(streams[idx]);
    if (!cache[idx] || cache[idx]->GetLastStatus() != Gdiplus::Ok) {
        delete cache[idx];
        cache[idx] = nullptr;
    }
    return cache[idx];
}
static void KbDrawArt(Gdiplus::Graphics& g, int id, float x, float y, float w, float h, float srcH = 0.0f) {
    Gdiplus::Bitmap* bmp = KbArtBmp(id);
    if (!bmp || w < 2.0f || h < 2.0f) return;
    Gdiplus::InterpolationMode prev = g.GetInterpolationMode();
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    float sh = srcH > 0.0f ? srcH : (float)bmp->GetHeight();
    g.DrawImage(bmp, Gdiplus::RectF(x, y, w, h), 0.0f, 0.0f, (float)bmp->GetWidth(), sh, Gdiplus::UnitPixel);
    g.SetInterpolationMode(prev);
}
static void KbDrawThemeArt(Gdiplus::Graphics& g, int W, int H, int theme) {
    const float foot = (float)KbPx(KB_FOOTER_H);
    const float ground = (float)H - foot;
    if (theme == 0) {
        const float srcW = 630.0f, srcH = 78.0f;
        float left = (float)KbPx(188);
        float right = (float)W - (float)KbPx(96);
        float fw = std::max(1.0f, right - left);
        float fh = fw * (srcH / srcW);
        KbDrawArt(g, IDR_ART_FLAKES, left, (float)KbPx(1), fw, fh, srcH);
        float sh = (float)W * (190.0f / 720.0f);
        float sceneTop = ground - sh;
        uint32_t rng = 0xC0FFEEu;
        auto rnd = [&]() { rng = rng * 1664525u + 1013904223u; return rng; };
        float fieldTop = (float)KbPx(64);
        float fieldBot = sceneTop - (float)KbPx(4);
        if (fieldBot > fieldTop) {
            for (int i = 0; i < 78; i++) {
                float x = (rnd() % 1000) / 1000.0f * (float)(W - KbPx(20)) + (float)KbPx(10);
                float y = fieldTop + (rnd() % 1000) / 1000.0f * (fieldBot - fieldTop);
                BYTE a = (BYTE)(100 + (rnd() % 120));
                if ((rnd() % 5) == 0) {
                    float r = (float)(2 + (int)(rnd() % 4));
                    KbFlake(g, x, y, r, Gdiplus::Color(a, 232, 242, 252));
                } else {
                    float r = (rnd() % 3) == 0 ? 2.4f : 1.4f;
                    g.FillEllipse(&Gdiplus::SolidBrush(Gdiplus::Color(a, 255, 255, 255)), x, y, r, r);
                }
            }
        }
        KbDrawArt(g, IDR_ART_FROST, 0.0f, sceneTop, (float)W, sh);
        return;
    }
    if (theme == 1) {
        float gx = (float)KbPx(220);
        float gw = (float)W - gx - (float)KbPx(150);
        KbDrawArt(g, IDR_ART_GARLAND, gx, 0.0f, gw, (float)KbPx(48), 78.0f);
        float tw = (float)KbPx(170);
        float th = tw * (222.0f / 213.0f);
        KbDrawArt(g, IDR_ART_LODGE, (float)KbPx(24), ground - th + (float)KbPx(6), tw, th);
        return;
    }
    if (theme == 2) {
        Gdiplus::Bitmap* bmp = KbArtBmp(IDR_ART_VIOLET);
        if (!bmp) return;
        float bw = (float)bmp->GetWidth(), bh = (float)bmp->GetHeight();
        float scale = std::max((float)W / bw, (float)H / bh);
        float dw = bw * scale, dh = bh * scale;
        float dx = ((float)W - dw) * 0.5f, dy = ((float)H - dh) * 0.5f;
        Gdiplus::InterpolationMode prev = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.DrawImage(bmp, Gdiplus::RectF(dx, dy, dw, dh));
        g.SetInterpolationMode(prev);
        return;
    }
    COLORREF ink = KB_ACCENTS[std::clamp(theme, 0, ACCENT_COUNT - 1)].hi;
    float x0 = (float)KbPx(220);
    float x1 = (float)W - (float)KbPx(150);
    float y = (float)KbPx(24);
    int lane = theme - 3;
    float wave = (float)KbPx(4 + (lane % 3) * 3);
    Gdiplus::Pen top(KbCol(ink, 110), lane % 2 ? 1.6f : 2.2f);
    top.SetStartCap(Gdiplus::LineCapRound);
    top.SetEndCap(Gdiplus::LineCapRound);
    g.DrawBezier(&top, x0, y, x0 + (x1 - x0) * 0.28f, y - wave, x0 + (x1 - x0) * 0.62f, y + wave, x1, y - wave * 0.3f);
    if (lane % 2 == 0) {
        Gdiplus::Pen top2(KbCol(ink, 60), 1.2f);
        top2.SetStartCap(Gdiplus::LineCapRound);
        top2.SetEndCap(Gdiplus::LineCapRound);
        g.DrawBezier(&top2, x0 + (float)KbPx(30), y + (float)KbPx(8), x1 * 0.55f, y - wave, x1 * 0.8f, y + wave, x1, y + (float)KbPx(4));
    }
    float drop = (float)KbPx(16 + lane * 10);
    Gdiplus::Pen low(KbCol(ink, 46), 5.0f);
    low.SetStartCap(Gdiplus::LineCapRound);
    low.SetEndCap(Gdiplus::LineCapRound);
    g.DrawBezier(&low, 0.0f, ground - (float)KbPx(36) - drop, W * 0.32f, ground - (float)KbPx(100), W * 0.68f, ground - (float)KbPx(8), (float)W, ground - (float)KbPx(54));
    Gdiplus::Pen low2(KbCol(ink, 32), 2.4f);
    low2.SetStartCap(Gdiplus::LineCapRound);
    low2.SetEndCap(Gdiplus::LineCapRound);
    g.DrawBezier(&low2, 0.0f, ground - (float)KbPx(80), W * 0.4f, ground - drop, W * 0.72f, ground - (float)KbPx(120), (float)W, ground - (float)KbPx(24));
}

static void KbPaint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC wdc = BeginPaint(hwnd, &ps);
    RECT cr;
    GetClientRect(hwnd, &cr);
    int W = cr.right, H = cr.bottom;
    KbPaintCache& pc = g_kbPaint;
    if (!wdc || W <= 0 || H <= 0) {
        EndPaint(hwnd, &ps);
        return;
    }
    pc.Ensure(wdc, W, H);
    const RECT& dirty = ps.rcPaint;
    const auto present = [&] {
        BitBlt(wdc, dirty.left, dirty.top, dirty.right - dirty.left, dirty.bottom - dirty.top,
            pc.dc, dirty.left, dirty.top, SRCCOPY);
        EndPaint(hwnd, &ps);
    };
    if (pc.frameOk) {
        present();
        return;
    }
    HDC dc = pc.dc;
    SetBkMode(dc, TRANSPARENT);

    const int tab = g_kbTab;
    KbApplyPalette(g_kbOpts.accent);
    const bool capMode = g_kbCapturing && g_kbCapTarget == CAP_MODE;
    const bool capHide = g_kbCapturing && g_kbCapTarget == CAP_HIDE;
    const bool capMacro = g_kbCapturing && g_kbCapTarget == CAP_PAUSE;
    const bool capFx = g_kbCapturing && g_kbCapTarget == CAP_FX;
    const bool capSang = g_kbCapturing && g_kbCapTarget == CAP_SANG;
    const bool capLetter = g_kbCapturing && g_kbCapTarget == CAP_LETTER;
    const COLORREF acc = AccBase(), accHi = AccHi();

    const std::wstring keyText = tab == 0 ? (capMode ? std::wstring(L"Recording") : ShortcutName(g_kbPending)) : std::wstring();
    const bool isNew = g_kbPending != g_modeVk.load();
    RECT face = {};

    const wchar_t* modeNames[5] = { L"Off", L"X", L"Z", L"C", L"V" };
    bool modeIncluded[5] = { g_kbOpts.includeOff };
    RECT chip[5];
    if (tab == 0) {
        chip[0] = KbChipRect(0);
        for (int i = 1; i < 5; i++) {
            chip[i] = KbChipRect(i);
            modeIncluded[i] = ModeEnabled(MODE_LETTERS[i - 1], g_kbMask);
        }
    }
    const int activeChip = tab == 0 ? KbActiveModeChip() : 0;

    unsigned sent[4]{}, sentTotal = 0, maxSent = 1, detected = 0, ignored = 0;
    RECT tile[3]{};
    if (tab == 4) {
        for (int i = 0; i < 4; ++i) {
            sent[i] = g_stats.sent[i];
            sentTotal += sent[i];
            maxSent = std::max(maxSent, sent[i]);
        }
        sentTotal += g_stats.sentOther.load();
        detected = g_stats.detected;
        ignored = g_stats.ignoredOff + g_stats.ignoredFocus;
        constexpr int gap = 16;
        const int tw = (KbContentW() - gap * 2) / 3;
        for (int k = 0; k < 3; ++k) {
            const int tx = KbContentX() + k * (tw + gap);
            tile[k] = { KbPx(tx), KbPx(112), KbPx(tx + tw), KbPx(176) };
        }
    }
    bool anyDirty = false;
    for (int i = 0; i < KB_TABS; i++) anyDirty |= KbTabDirty(i);

    const int theme = std::clamp(g_kbOpts.accent, 0, ACCENT_COUNT - 1);
    if (!pc.bgOk || pc.bgTheme != theme) {
        HDC sdc = pc.bgDC;
        {
            Gdiplus::Graphics g(sdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            Gdiplus::LinearGradientBrush bg(Gdiplus::Point(0, 0), Gdiplus::Point(0, H),
                KbCol(KB_BG_TOP), KbCol(KbMix(KB_BG_TOP, RGB(0, 0, 0), 0.22f)));
            g.FillRectangle(&bg, 0, 0, W, H);
            KbDrawThemeArt(g, W, H, theme);
            if (KbSideTheme(theme))
                g.FillRectangle(&Gdiplus::SolidBrush(KbCol(KB_LINE, 180)), KbPx(KB_SIDEBAR_W) - 1, KbPx(KB_TITLE_H), 1, H);
            {
                Gdiplus::FontFamily fam(L"Segoe UI");
                Gdiplus::Font font(&fam, (float)KbPx(18), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                Gdiplus::StringFormat fmt;
                fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                Gdiplus::SolidBrush tb(KbCol(KB_TEXT));
                g.DrawString(L"MetaSoru", -1, &font, Gdiplus::RectF((float)KbPx(52), 0, (float)KbPx(220), (float)KbPx(KB_TITLE_H)), &fmt, &tb);
            }
        }
        if (g_kbIcon) {
            int is = KbPx(22);
            DrawIconEx(sdc, KbPx(18), (KbPx(KB_TITLE_H) - is) / 2, g_kbIcon, is, is, 0, nullptr, DI_NORMAL);
        }
        pc.bgTheme = theme;
        pc.bgOk = true;
    }
    BitBlt(dc, 0, 0, W, H, pc.bgDC, 0, 0, SRCCOPY);

    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighSpeed);
        g.SetCompositingQuality(Gdiplus::CompositingQualityHighSpeed);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

        RECT cl = KbRect(KB_CLOSE);
        float hc = g_kbHot[KB_CLOSE];
        if (hc > 0.01f) KbFillRound(g, cl, (float)KbPx(9), RGB(226, 72, 88), (BYTE)(255 * hc));
        {
            float cx = (cl.left + cl.right) / 2.0f, cy = (cl.top + cl.bottom) / 2.0f, s = (float)KbPx(5);
            Gdiplus::Pen x(KbCol(KbMix(KB_TEXT_DIM, RGB(255, 255, 255), hc)), (float)KbPx(1) * 1.3f);
            x.SetStartCap(Gdiplus::LineCapRound);
            x.SetEndCap(Gdiplus::LineCapRound);
            g.DrawLine(&x, cx - s, cy - s, cx + s, cy + s);
            g.DrawLine(&x, cx - s, cy + s, cx + s, cy - s);
            float hm = g_kbHot[KB_MIN];
            RECT mn = KbRect(KB_MIN);
            if (hm > 0.01f) KbFillRound(g, mn, (float)KbPx(6), RGB(255, 255, 255), (BYTE)(22 * hm));
            float mx = (mn.left + mn.right) / 2.0f, my = (mn.top + mn.bottom) / 2.0f, hs = (float)KbPx(4);
            Gdiplus::Pen m(KbCol(KbMix(KB_TEXT_DIM, RGB(255, 255, 255), hm)), 1.6f);
            m.SetStartCap(Gdiplus::LineCapRound);
            m.SetEndCap(Gdiplus::LineCapRound);
            g.DrawLine(&m, mx - hs, my, mx + hs, my);
        }

        for (int i = 0; i < KB_TABS; i++) {
            float active = i == tab ? 1.0f : 0.0f;
            float hot = g_kbHot[KB_TAB_0 + i];
            RECT r = KbTabRect(i);
            if (!KbSide()) {
                if (hot > 0.01f) KbFillRound(g, r, (float)KbPx(8), RGB(255, 255, 255), (BYTE)(10 * hot));
                if (active > 0.01f) {
                    RECT bar = { r.left + KbPx(10), r.bottom - KbPx(3), r.right - KbPx(10), r.bottom };
                    KbFillRound(g, bar, 1.5f, KB_TEXT, (BYTE)(230 * active));
                }
            } else {
                if (hot > 0.01f && active < 0.5f) KbFillRound(g, r, KB_RADIUS, RGB(255, 255, 255), (BYTE)(10 * hot));
                if (active > 0.01f) KbFillRound(g, r, KB_RADIUS, KbMix(KB_CARD_HI, acc, 0.35f), (BYTE)(255 * active));
            }
            if (KbSide()) {
                float activeG = i == tab ? 1.0f : 0.0f;
                COLORREF gc = KbMix(KB_TEXT_FAINT, KB_TEXT, std::max(activeG, hot));
                KbTabGlyph(g, i, r, gc);
            }
            if (KbTabDirty(i)) {
                Gdiplus::SolidBrush dot(KbCol(acc));
                float dx = (float)(r.right - KbPx(12)), dy = (r.top + r.bottom) / 2.0f;
                g.FillEllipse(&dot, dx - KbPx(2), dy - KbPx(2), (float)KbPx(4), (float)KbPx(4));
            }
        }

        if (KbSide()) {
            Gdiplus::SolidBrush sep(KbCol(KB_LINE, 140));
            g.FillRectangle(&sep, 0, H - KbPx(KB_FOOTER_H), W, 1);
        }

        if (tab == 0) {
            RECT keyCard, modeCard;
            KbKeybindCards(keyCard, modeCard);
            KbFillRound(g, keyCard, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, keyCard, KB_RADIUS, KB_LINE, 200);
            KbFillRound(g, modeCard, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, modeCard, KB_RADIUS, KB_LINE, 200);
            const RECT notice = KbAutoSoruNotice();
            KbFillRound(g, notice, KB_RADIUS, KbMix(KB_CARD, KB_WARN, 0.10f));
            KbStrokeRound(g, notice, KB_RADIUS, KB_WARN, 210);
            face = { keyCard.left + KbPx(18), keyCard.top + KbPx(46), keyCard.left + KbPx(196), keyCard.bottom - KbPx(16) };
            KbFillRound(g, face, (float)KbPx(8), capMode ? KbMix(KB_CHIP, acc, 0.28f) : KB_CHIP);
            KbStrokeRound(g, face, (float)KbPx(8), capMode || isNew ? acc : KB_LINE, 220, capMode ? 1.5f : 1.0f);
            KbFlagShape(g, KB_MODE_SWITCH, g_kbOpts.modeSwitchEnabled, acc);
            RECT b = KbRect(KB_CHANGE);
            float t = g_kbHot[KB_CHANGE];
            bool down = g_kbHover == KB_CHANGE && g_kbDown == KB_CHANGE;
            if (capMode) {
                KbFillRound(g, b, (float)KbPx(8), KbMix(KB_CHIP, acc, 0.22f));
                KbStrokeRound(g, b, (float)KbPx(8), acc);
            } else {
                KbFillRound(g, b, (float)KbPx(8), RGB(255, 255, 255), (BYTE)(down ? 4 : 8 + 14 * t));
                KbStrokeRound(g, b, (float)KbPx(8), KbMix(KB_LINE, KB_TEXT_DIM, 0.7f * t));
            }
            for (int i = 0; i < 5; i++) {
                float on = modeIncluded[i] ? 1.0f : 0.0f;
                float hot = g_kbHot[KB_MODE_OFF + i];
                COLORREF fill = KbMix(KbMix(KB_CHIP, RGB(255, 255, 255), 0.06f * hot), KbMix(KB_CHIP, acc, 0.22f), on);
                COLORREF edge = KbMix(KbMix(KB_LINE, KB_TEXT_DIM, hot), acc, on);
                KbFillRound(g, chip[i], (float)KbPx(8), fill);
                KbStrokeRound(g, chip[i], (float)KbPx(8), edge, (BYTE)(160 + 80 * on));
            }
            {
                const int extras = ExtraCount(g_kbMask);
                for (int i = 0; i <= extras; i++) {
                    bool add = i == extras;
                    float on = add ? (capLetter ? 1.0f : 0.0f) : 1.0f;
                    float hot = g_kbHot[add ? KB_MODE_ADD : KB_EXTRA_0 + i];
                    RECT r = KbExtraRect(i);
                    COLORREF fill = KbMix(KbMix(KB_CHIP, RGB(255, 255, 255), 0.06f * hot), KbMix(KB_CHIP, acc, 0.22f), on);
                    COLORREF edge = KbMix(KbMix(KB_LINE, KB_TEXT_DIM, hot), acc, on);
                    KbFillRound(g, r, (float)KbPx(8), fill);
                    KbStrokeRound(g, r, (float)KbPx(8), edge, (BYTE)(160 + 80 * on));
                }
            }
        } else if (tab == 1) {

            RECT cardA = KbCard(108, 248);
            KbFillRound(g, cardA, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardA, KB_RADIUS, KB_LINE, 220);
            RECT cardB = KbCard(264, 372);
            KbFillRound(g, cardB, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardB, KB_RADIUS, KB_LINE, 220);
            KbSegmentedShapes(g, TIP_STYLES, KbSegRect, g_kbOpts.tipStyle, KB_STY_0, acc, accHi);
            KbSliderShapes(g, KB_SLD_TIP, acc, accHi);
            KbSegmentedShapes(g, IND_CHOICES, KbIndRect, g_kbOpts.indicator, KB_IND_0, acc, accHi);
            for (int i = 1; i < IND_CHOICES; i++) {
                RECT s = KbIndRect(i);
                float closeness = std::clamp(1.0f - fabsf(g_kbOpts.indicator - (float)i), 0.0f, 1.0f);
                COLORREF c = KbMix(KbMix(KB_TEXT_FAINT, KB_TEXT_DIM, g_kbHot[KB_IND_0 + i]), AccOn(), closeness);
                float cx = (s.left + s.right) / 2.0f, cy = (s.top + s.bottom) / 2.0f, gw = (float)KbPx(22), gh = (float)KbPx(14);
                Gdiplus::GraphicsPath screen;
                KbRoundPath(screen, cx - gw / 2, cy - gh / 2, gw, gh, KbPx(5) / 2.0f);
                Gdiplus::Pen pen(KbCol(c), 1.3f);
                g.DrawPath(&pen, &screen);
                bool right = i == 2 || i == 4, bottom = i == 3 || i == 4;
                float dx = right ? cx + gw / 2 - KbPx(5) : cx - gw / 2 + KbPx(5), dy = bottom ? cy + gh / 2 - KbPx(5) : cy - gh / 2 + KbPx(5);
                Gdiplus::SolidBrush dot(KbCol(c));
                g.FillEllipse(&dot, dx - KbPx(2), dy - KbPx(2), (float)KbPx(4), (float)KbPx(4));
            }
        } else if (tab == 2) {
            RECT cardA = KbCard(108, 392);
            KbFillRound(g, cardA, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardA, KB_RADIUS, KB_LINE, 220);
            for (int i = 1; i < 4; i++) KbSliderShapes(g, KB_SLIDERS[i].id, acc, accHi);
        } else if (tab == 3) {
            RECT cardA = KbCard(108, 268);
            KbFillRound(g, cardA, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardA, KB_RADIUS, KB_LINE, 220);
            RECT cardB = KbCard(284, 456);
            KbFillRound(g, cardB, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardB, KB_RADIUS, KB_LINE, 220);
            const bool switches[] = { g_kbOpts.statusTip, g_kbOpts.rememberPos, g_kbOpts.autoUpdate };
            for (int row = 0; row < 3; row++) {
                RECT sw = KbSwitchRect(row);
                float t = switches[row], rad = (sw.bottom - sw.top) / 2.0f;
                KbFillRound(g, sw, rad, KbMix(RGB(88, 98, 112), acc, t));
                float d = (float)KbPx(16);
                float kx = sw.left + KbPx(3) + ((sw.right - sw.left) - KbPx(6) - d) * t, ky = (sw.top + sw.bottom) / 2.0f - d / 2;
                Gdiplus::SolidBrush knob(KbCol(RGB(244, 244, 246)));
                g.FillEllipse(&knob, kx, ky, d, d);
            }
            {
                RECT cb = KbRect(KB_CHECK_UPD);
                float ct = g_kbHot[KB_CHECK_UPD];
                bool cdown = g_kbHover == KB_CHECK_UPD && g_kbDown == KB_CHECK_UPD;
                KbFillRound(g, cb, (float)KbPx(8), RGB(255, 255, 255), (BYTE)(cdown ? 6 : 10 + 16 * ct));
                KbStrokeRound(g, cb, (float)KbPx(8), KbMix(KB_LINE, acc, 0.35f + 0.65f * ct));
            }
            for (int i = 0; i < ACCENT_COUNT; i++) {
                RECT sr = KbSwatchRect(i);
                float hot = g_kbHot[KB_ACC_0 + i];
                int grow = (int)(KbPx(1) * hot + 0.5f);
                InflateRect(&sr, grow, grow);
                Gdiplus::SolidBrush sb(KbCol(KB_ACCENTS[i].base));
                g.FillEllipse(&sb, (float)sr.left, (float)sr.top, (float)(sr.right - sr.left), (float)(sr.bottom - sr.top));
                Gdiplus::Pen outline(KbCol(RGB(255, 255, 255), 46), 1.0f);
                g.DrawEllipse(&outline, (float)sr.left + 0.5f, (float)sr.top + 0.5f, (float)(sr.right - sr.left) - 1, (float)(sr.bottom - sr.top) - 1);
                if (i == g_kbOpts.accent) {
                    InflateRect(&sr, KbPx(3), KbPx(3));
                    Gdiplus::Pen rp(KbCol(RGB(255, 255, 255), 230), 1.6f);
                    g.DrawEllipse(&rp, (float)sr.left + 0.5f, (float)sr.top + 0.5f, (float)(sr.right - sr.left) - 1, (float)(sr.bottom - sr.top) - 1);
                }
            }
            {
                RECT hb = KbRect(KB_HIDEKEY);
                float ht = g_kbHot[KB_HIDEKEY];
                bool hdown = g_kbHover == KB_HIDEKEY && g_kbDown == KB_HIDEKEY;
                if (capHide) {
                    KbFillRound(g, hb, (float)KbPx(8), KbMix(KB_CHIP, acc, 0.22f));
                    KbStrokeRound(g, hb, (float)KbPx(8), acc);
                } else {
                    KbFillRound(g, hb, (float)KbPx(8), RGB(255, 255, 255), (BYTE)(hdown ? 4 : 8 + 14 * ht));
                    KbStrokeRound(g, hb, (float)KbPx(8), KbMix(KB_LINE, KB_TEXT_DIM, 0.7f * ht));
                }
            }
        } else if (tab == 4) {
            for (int k = 0; k < 3; k++) {
                KbFillRound(g, tile[k], KB_RADIUS, KB_CARD);
                KbStrokeRound(g, tile[k], KB_RADIUS, KB_LINE, 220);
            }
            RECT cardA = KbCard(192, 400);
            KbFillRound(g, cardA, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardA, KB_RADIUS, KB_LINE, 220);
            for (int i = 0; i < 4; i++) {
                int y = 224 + i * 28;
                RECT lc = { KbPx(KbContentX() + 16), KbPx(y), KbPx(KbContentX() + 52), KbPx(y + 18) };
                KbFillRound(g, lc, (float)KbPx(6), KbMix(KB_CHIP, acc, 0.2f));
                KbStrokeRound(g, lc, (float)KbPx(6), acc, 190);
                RECT track = { KbPx(KbContentX() + 68), KbPx(y + 6), KbPx(KbContentR() - 72), KbPx(y + 12) };
                KbFillRound(g, track, (float)KbPx(3), RGB(255, 255, 255), 18);
                RECT fill = { track.left, track.top, track.left + (LONG)((track.right - track.left) * ((float)sent[i] / maxSent)), track.bottom };
                if (fill.right - fill.left > 2) {
                    Gdiplus::LinearGradientBrush fb(KbRectF(fill), KbCol(acc), KbCol(accHi), Gdiplus::LinearGradientModeHorizontal);
                    KbFillRound(g, fill, (float)KbPx(3), fb);
                }
            }
        }

        else {
            RECT cardA = KbCard(108, 272);
            KbFillRound(g, cardA, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardA, KB_RADIUS, KB_LINE, 220);
            RECT cardB = KbCard(284, 358), fxCard = cardB, sangCard = cardB;
            cardB.right = KbPx(KbFxPanelLeft() - 12);
            fxCard.left = KbPx(KbFxPanelLeft());
            fxCard.right = KbPx(KbFxPanelRight());
            sangCard.left = KbPx(KbSangPanelLeft());
            KbFillRound(g, cardB, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardB, KB_RADIUS, KB_LINE, 220);
            KbFillRound(g, fxCard, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, fxCard, KB_RADIUS, KB_LINE, 220);
            KbFillRound(g, sangCard, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, sangCard, KB_RADIUS, KB_LINE, 220);
            RECT cardC = KbCard(KB_MACRO_PANEL_TOP, KB_MACRO_PANEL_BOTTOM);
            RECT profileCard = cardC;
            cardC.right = KbPx(KbMacroKeyPanelRight());
            profileCard.left = KbPx(KbProfilePanelLeft());
            KbFillRound(g, cardC, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, cardC, KB_RADIUS, KB_LINE, 220);
            KbFlagShape(g, KB_PAUSE_POPUP, g_kbOpts.macroTogglePopup, acc);
            KbFlagShape(g, KB_PAUSE_SOUND, g_kbOpts.macroToggleSound, acc);
            KbFillRound(g, profileCard, KB_RADIUS, KB_CARD);
            KbStrokeRound(g, profileCard, KB_RADIUS, KB_LINE, 220);
            for (int id = KB_PROFILE_PICK; id <= KB_PROFILE_DELETE; ++id) {
                const RECT button = KbRect(id);
                const float hot = KbProfileEnabled(id) ? g_kbHot[id] : 0.0f;
                KbFillRound(g, button, (float)KbPx(7), KbMix(KB_CHIP, KB_CARD_HI, hot));
                KbStrokeRound(g, button, (float)KbPx(7), KbMix(KB_LINE, KB_TEXT_DIM, hot * 0.55f));
            }
            for (int i = 0; i < MACRO_COUNT; i++) {
                RECT c = KbMacChipRect(i);
                float on = ((g_kbOpts.macros >> i) & 1u), hot = g_kbHot[KB_MAC_0 + i];
                COLORREF fill = KbMix(KbMix(KB_CHIP, RGB(255, 255, 255), 0.07f * hot), KbMix(KB_CHIP, acc, 0.2f), on);
                COLORREF edge = KbMix(KbMix(KB_LINE, RGB(96, 96, 106), hot), acc, on);
                KbFillRound(g, c, KB_RADIUS, fill);
                KbStrokeRound(g, c, KB_RADIUS, edge, (BYTE)(170 + 85 * on));
                const int id = KB_REPEAT_0 + i;
                const bool capture = g_kbCapturing && g_kbCapTarget == CAP_REPEAT && g_kbRepeatIndex == i;
                KbFlagShape(g, id, capture, acc);
            }
            KbFlagShape(g, KB_STOP_REPEATS_ON_SWITCH, g_kbOpts.stopRepeatsOnSwitch, acc);
            KbFlagShape(g, KB_RESUME_HELD, g_kbOpts.resumeHeldRepeats, acc);
            KbSegmentedShapes(g, MACRO_SPEED_COUNT, KbMSpdRect, MacroPreset(g_kbOpts.repeatDelayMs), KB_MSPD_0, acc, accHi);
            for (const int id : {KB_REPEATWAIT, KB_FXWAIT}) {
                const auto& range = id == KB_REPEATWAIT ? RANGE_REPEAT_MS : RANGE_FX_MS;
                const int delay = id == KB_REPEATWAIT ? g_kbOpts.repeatDelayMs : g_kbOpts.fxDelayMs;
                RECT t = KbMacroWaitTrack(id);
                float p = (float)(delay - range.lo) / (range.hi - range.lo);
                float x = t.left + (t.right - t.left) * p;
                float cy = (t.top + t.bottom) / 2.0f;
                KbFillRound(g, t, (float)KbPx(3), RGB(255, 255, 255), 26);
                RECT filled = { t.left, t.top, (LONG)x, t.bottom };
                if (filled.right - filled.left > 2) {
                    Gdiplus::LinearGradientBrush fb(KbRectF(filled), KbCol(acc), KbCol(accHi), Gdiplus::LinearGradientModeHorizontal);
                    KbFillRound(g, filled, (float)KbPx(3), fb);
                }
                float r = (float)KbPx(6);
                Gdiplus::SolidBrush knob(KbCol(RGB(250, 245, 248)));
                g.FillEllipse(&knob, x - r, cy - r, r * 2, r * 2);
                Gdiplus::Pen ring(KbCol(acc), 1.6f);
                g.DrawEllipse(&ring, x - r + 1.0f, cy - r + 1.0f, r * 2 - 2.0f, r * 2 - 2.0f);
            }
            KbFlagShape(g, KB_FX_SWITCH, g_kbOpts.fxEnabled, acc);
            KbFlagShape(g, KB_SANG_SWITCH, g_kbOpts.sangEnabled, acc);
            for (int id : {KB_MKEY, KB_FXKEY, KB_SANGKEY}) {
                const RECT button = KbRect(id);
                const float hover = g_kbHot[id];
                const bool down = g_kbHover == id && g_kbDown == id;
                if (id == KB_MKEY ? capMacro : id == KB_FXKEY ? capFx : capSang) {
                    KbFillRound(g, button, (float)KbPx(8), KbMix(KB_CHIP, acc, 0.22f));
                    KbStrokeRound(g, button, (float)KbPx(8), acc);
                } else {
                    KbFillRound(g, button, (float)KbPx(8), RGB(255, 255, 255), (BYTE)(down ? 4 : 7 + 15 * hover));
                    KbStrokeRound(g, button, (float)KbPx(8), KbMix(KB_LINE, KB_TEXT_DIM, 0.7f * hover));
                }
            }
        }

        for (int id : {KB_CAPTURE_LEFT, KB_CAPTURE_CLEAR}) {
            if (KbVisible(id)) KbFlagShape(g, id, false, acc);
        }
        if (g_kbCapturing || g_kbMsgKind == KB_MSG_ERROR || (tab == 5 && g_kbMsgKind != KB_MSG_NOTE)) {
            RECT notice = { KbPx(KbContentX()), KbPx(454), KbPx(KbContentR()), KbPx(478) };
            if (KbVisible(KB_CAPTURE_LEFT)) notice.right = KbRect(KB_CAPTURE_LEFT).left - KbPx(8);
            KbFillRound(g, notice, KbPx(7), KB_CARD, 247);
        }
        for (int id : { KB_CANCEL, KB_SAVE }) {
            RECT b = KbRect(id);
            float t = g_kbHot[id];
            bool down = g_kbHover == id && g_kbDown == id;
            if (id == KB_SAVE) {
                COLORREF c1 = KbMix(KB_SAVE_C, RGB(255, 255, 255), 0.18f * t);
                COLORREF c2 = KbMix(KB_SAVE_C, RGB(0, 0, 0), 0.12f);
                if (down) { c1 = KbMix(c1, RGB(0, 0, 0), 0.12f); c2 = KbMix(c2, RGB(0, 0, 0), 0.12f); }
                Gdiplus::LinearGradientBrush sb(KbRectF(b), KbCol(c1), KbCol(c2), Gdiplus::LinearGradientModeVertical);
                KbFillRound(g, b, (float)KbPx(8), sb);
            } else {
                KbFillRound(g, b, (float)KbPx(8), RGB(255, 255, 255), (BYTE)(down ? 4 : 7 + 15 * t));
                KbStrokeRound(g, b, (float)KbPx(8), KbMix(KB_LINE, KB_TEXT_DIM, 0.7f * t));
            }
        }

        if (g_kbRound) KbStrokeRound(g, cr, (float)KbPx(10), KB_LINE, 235);
    }

    for (int i = 0; i < KB_TABS; i++) {
        RECT r = KbTabRect(i);
        RECT tr = KbSide() ? RECT{ r.left + KbPx(36), r.top, r.right - KbPx(8), r.bottom } : r;
        float active = i == tab ? 1.0f : 0.0f;
        KbText(dc, KB_TAB_NAMES[i], tr, g_kbFontBtn,
            KbMix(KbMix(KB_TEXT_FAINT, KB_TEXT_DIM, g_kbHot[KB_TAB_0 + i]), KB_TEXT, active),
            KbSide() ? DT_LEFT : DT_CENTER);
    }
    int headY = 100;
    RECT contentLbl = { KbPx(KbContentX()), KbPx(headY), KbPx(KbContentR()), KbPx(headY + 36) };
    if (tab == 0) {
        RECT keyCard, modeCard;
        KbKeybindCards(keyCard, modeCard);
        KbText(dc, L"Mode switch key", contentLbl, g_kbFontTitle, KB_TEXT, DT_LEFT);
        const RECT notice = KbAutoSoruNotice();
        const int noticeLeft = notice.left + KbPx(18), noticeRight = notice.right - KbPx(18);
        KbText(dc, L"Before using Auto Soru", { noticeLeft, notice.top + KbPx(8), noticeRight, notice.top + KbPx(30) },
            g_kbFontBtn, KB_WARN, DT_LEFT);
        KbText(dc, L"Close other macro utilities and AutoHotkey scripts. They can interfere with Auto Soru.",
            { noticeLeft, notice.top + KbPx(30), noticeRight, notice.bottom - KbPx(7) }, g_kbFontBtn, KB_TEXT, DT_LEFT);
        KbText(dc, L"Mode switch", { keyCard.left + KbPx(18), keyCard.top + KbPx(12), keyCard.right - KbPx(16), keyCard.top + KbPx(34) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, keyText, face, g_kbFontBtn, capMode ? accHi : g_kbOpts.modeSwitchEnabled ? KB_TEXT : KB_TEXT_DIM, DT_CENTER);
        KbFlagText(dc, KB_MODE_SWITCH, g_kbOpts.modeSwitchEnabled, accHi);
        KbText(dc, capMode ? L"Cancel binding" : L"Change key", KbRect(KB_CHANGE), g_kbFontBtn,
            capMode ? accHi : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_CHANGE]), DT_CENTER);
        KbText(dc, L"Enabled modes", { modeCard.left + KbPx(18), modeCard.top + KbPx(8), modeCard.right - KbPx(16), modeCard.top + KbPx(26) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, L"Click Off to include or skip it. Use + to add a letter.", { modeCard.left + KbPx(18), modeCard.top + KbPx(26), modeCard.right - KbPx(8), modeCard.top + KbPx(46) }, g_kbFontTiny, KB_TEXT_FAINT, DT_LEFT);
        for (int i = 0; i < 5; i++) {
            COLORREF c = KbMix(KbMix(KB_TEXT_FAINT, KB_TEXT, g_kbHot[KB_MODE_OFF + i]), accHi, modeIncluded[i] ? 1.0f : 0.0f);
            if (i == activeChip && modeIncluded[i]) c = KB_TEXT;
            KbText(dc, modeNames[i], chip[i], g_kbFontChip, c, DT_CENTER);
        }
        {
            const int extras = ExtraCount(g_kbMask);
            for (int i = 0; i < extras; i++) {
                char letter = ExtraLetter(g_kbMask, i);
                wchar_t label[2] = { (wchar_t)letter, 0 };
                COLORREF c = g_mode.load() == letter ? KB_TEXT : KbMix(accHi, KB_TEXT, g_kbHot[KB_EXTRA_0 + i]);
                KbText(dc, label, KbExtraRect(i), g_kbFontChip, c, DT_CENTER);
            }
            KbText(dc, capLetter ? L"..." : L"+", KbExtraRect(extras), g_kbFontChip,
                capLetter ? accHi : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_MODE_ADD]), DT_CENTER);
        }
    } else if (tab == 1) {
        static const wchar_t* STYLE_NAME[TIP_STYLES] = { L"Plain", L"Pill", L"Strip", L"Keycap" };
        RECT rs = KbSliderRow(KB_SLD_TIP);
        KbText(dc, L"STYLE", { KbPx(KbContentX() + 16), KbPx(122), KbPx(KbContentR() - 16), KbPx(138) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        for (int i = 0; i < TIP_STYLES; i++) {
            float closeness = std::clamp(1.0f - fabsf(g_kbOpts.tipStyle - (float)i), 0.0f, 1.0f);
            COLORREF c = KbMix(KbMix(KB_TEXT_FAINT, KB_TEXT_DIM, g_kbHot[KB_STY_0 + i]), AccOn(), closeness);
            KbText(dc, STYLE_NAME[i], KbSegRect(i), g_kbFontChip, c, DT_CENTER);
        }
        KbText(dc, L"Popup duration", { rs.left, rs.top + 4, rs.right - KbPx(90), rs.top + 20 }, g_kbFontBtn, KB_TEXT, DT_LEFT);
        KbText(dc, KbSliderText(0, g_kbOpts.tipMs), { rs.right - KbPx(90), rs.top + 4, rs.right, rs.top + 20 },
            g_kbFontBtn, accHi, DT_RIGHT);
        KbText(dc, L"INDICATOR", { KbPx(KbContentX() + 16), KbPx(276), KbPx(KbContentR() - 16), KbPx(292) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, L"A small pill that stays while Roblox is focused.",
            { KbPx(KbContentX() + 16), KbPx(292), KbPx(KbContentR() - 16), KbPx(304) }, g_kbFontTiny, KB_TEXT_FAINT, DT_LEFT);
        {
            float closeness = std::clamp(1.0f - fabsf(g_kbOpts.indicator - 0.0f), 0.0f, 1.0f);
            COLORREF c = KbMix(KbMix(KB_TEXT_FAINT, KB_TEXT_DIM, g_kbHot[KB_IND_0]), AccOn(), closeness);
            KbText(dc, L"Off", KbIndRect(0), g_kbFontChip, c, DT_CENTER);
        }
    } else if (tab == 2) {
        for (int i = 1; i < 4; i++) {
            const KbSliderDef& d = KB_SLIDERS[i];
            RECT rr = KbSliderRow(d.id);
            KbText(dc, d.title, { rr.left, rr.top + 4, rr.right - KbPx(90), rr.top + 20 }, g_kbFontBtn, KB_TEXT, DT_LEFT);
            KbText(dc, KbSliderText(i, g_kbOpts.*d.field), { rr.right - KbPx(90), rr.top + 4, rr.right, rr.top + 20 },
                g_kbFontBtn, accHi, DT_RIGHT);
            KbText(dc, d.sub, { rr.left, rr.top + 20, rr.right, rr.top + 34 }, g_kbFontTiny, KB_TEXT_FAINT, DT_LEFT);
        }
        KbText(dc, L"Restore timing defaults", KbRect(KB_TIMING_RESET), g_kbFontSmall,
            KbMix(KB_TEXT_FAINT, accHi, g_kbHot[KB_TIMING_RESET]), DT_LEFT);
    } else if (tab == 3) {
        RECT r0 = KbGenRow(0), r1 = KbGenRow(1), r2 = KbGenRow(2);
        const UpdateStatus update = ReadUpdateStatus();
        const COLORREF updateColor = update.phase == UpdatePhase::Failed ? KB_ERROR :
            update.phase == UpdatePhase::Waiting || update.phase == UpdatePhase::RestartRequired ? KB_WARN : KB_TEXT_DIM;
        KbText(dc, L"Status notices", { r0.left, r0.top + 4, KbSwitchRect(0).left - KbPx(10), r0.top + 22 }, g_kbFontBtn, KB_TEXT, DT_LEFT);
        KbText(dc, L"Tips when it starts and connects",
            { r0.left, r0.top + 22, KbSwitchRect(0).left - KbPx(10), r0.top + 36 }, g_kbFontTiny, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, L"Remember position", { r1.left, r1.top + 4, KbSwitchRect(1).left - KbPx(10), r1.top + 22 }, g_kbFontBtn, KB_TEXT, DT_LEFT);
        KbText(dc, L"Open this window where you left it",
            { r1.left, r1.top + 22, KbSwitchRect(1).left - KbPx(10), r1.top + 36 }, g_kbFontTiny, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, L"Auto update from GitHub", { r2.left, r2.top + 4, KbRect(KB_CHECK_UPD).left - KbPx(8), r2.top + 22 }, g_kbFontBtn, KB_TEXT, DT_LEFT);
        KbText(dc, update.message,
            { r2.left, r2.top + 22, KbRect(KB_CHECK_UPD).left - KbPx(8), r2.top + 36 }, g_kbFontTiny, updateColor, DT_LEFT);
        KbText(dc, UpdateButtonLabel(update.phase), KbRect(KB_CHECK_UPD), g_kbFontTiny, KbMix(KB_TEXT, accHi, g_kbHot[KB_CHECK_UPD]), DT_CENTER);
        KbText(dc, L"THEME", { KbPx(KbContentX() + 16), KbPx(296), KbPx(KbContentR() - 16), KbPx(312) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, KB_ACCENTS[g_kbOpts.accent].name, { KbPx(KbContentX() + 180), KbPx(296), KbPx(KbContentR() - 16), KbPx(312) }, g_kbFontTiny, KB_TEXT_FAINT, DT_RIGHT);
        KbText(dc, L"Hide from taskbar", { KbPx(KbContentX() + 16), KbPx(384), KbPx(KbContentR() - 180), KbPx(416) }, g_kbFontBtn, KB_TEXT, DT_LEFT);
        KbText(dc, capHide ? std::wstring(L"Recording")
                           : (g_kbOpts.hideKey ? ShortcutName(g_kbOpts.hideKey) : std::wstring(L"None")),
            KbRect(KB_HIDEKEY), g_kbFontBtn,
            capHide ? accHi : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_HIDEKEY]), DT_CENTER);
        KbText(dc, L"Reset everything to defaults", KbRect(KB_RESET), g_kbFontSmall,
            KbMix(KB_TEXT_FAINT, accHi, g_kbHot[KB_RESET]), DT_LEFT);
    } else if (tab == 4) {
        static const wchar_t* TILE_LABEL[3] = { L"Detected", L"Sent", L"Ignored" };
        unsigned tileValue[3] = { detected, sentTotal, ignored };
        for (int k = 0; k < 3; k++) {
            RECT t = tile[k];
            KbText(dc, std::to_wstring(tileValue[k]), { t.left, t.top + 8, t.right, t.top + 40 }, g_kbFontNum, KB_TEXT, DT_CENTER);
            KbText(dc, TILE_LABEL[k], { t.left, t.top + 40, t.right, t.top + 56 }, g_kbFontTiny, KB_TEXT_FAINT, DT_CENTER);
        }
        KbText(dc, L"PER MODE", { KbPx(KbContentX() + 16), KbPx(198), KbPx(KbContentR() - 16), KbPx(214) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        for (int i = 0; i < 4; i++) {
            int y = 224 + i * 28;
            KbText(dc, std::wstring(1, (wchar_t)MODE_LETTERS[i]), { KbPx(KbContentX() + 16), KbPx(y), KbPx(KbContentX() + 52), KbPx(y + 18) }, g_kbFontChip, accHi, DT_CENTER);
            KbText(dc, std::to_wstring(sent[i]), { KbPx(KbContentR() - 64), KbPx(y), KbPx(KbContentR() - 16), KbPx(y + 18) }, g_kbFontBtn, KB_TEXT_DIM, DT_RIGHT);
        }
        DWORD lt = g_stats.lastTick;
        std::wstring dotSep = std::wstring(L"  ") + (wchar_t)0xB7 + L"  ";
        std::wstring last = !lt ? std::wstring(L"No key sent yet this session.")
            : std::wstring(L"Last: ") + std::wstring(1, (wchar_t)(g_stats.lastMode.load() ? g_stats.lastMode.load() : '?')) + dotSep +
              KbAgo(GetTickCount() - lt) + dotSep + L"gap " + std::to_wstring(g_stats.lastGapMs.load()) + L" ms";
        KbText(dc, last, { KbPx(KbContentX() + 16), KbPx(348), KbPx(KbContentR() - 16), KbPx(364) }, g_kbFontSmall, KB_TEXT_DIM, DT_LEFT);
        DWORD up = (GetTickCount() - g_stats.start.load()) / 1000;
        wchar_t clock[32];
        swprintf(clock, 32, L"Session %02lu:%02lu:%02lu", (unsigned long)(up / 3600), (unsigned long)(up / 60 % 60), (unsigned long)(up % 60));
        KbText(dc, clock, { KbPx(KbContentX() + 16), KbPx(364), KbPx(420), KbPx(380) }, g_kbFontSmall, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, L"Reset stats", KbRect(KB_STATS_RESET), g_kbFontSmall, KbMix(KB_TEXT_FAINT, accHi, g_kbHot[KB_STATS_RESET]), DT_RIGHT);
    }

    else {
        static const wchar_t* SPEED_NAME[MACRO_SPEED_COUNT] = { L"Paced", L"Fast", L"Super fast" };
        KbText(dc, L"SPAM KEYS", { KbPx(KbContentX() + 16), KbPx(122), KbPx(KbContentR() - 16), KbPx(138) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        for (int i = 0; i < MACRO_COUNT; i++) {
            KbText(dc, MACRO_KEYS[i].label, KbRect(KB_MAC_0 + i), g_kbFontChip,
                KbMix(KbMix(KB_TEXT_FAINT, KB_TEXT_DIM, g_kbHot[KB_MAC_0 + i]), accHi, ((g_kbOpts.macros >> i) & 1u)), DT_CENTER);
            const int id = KB_REPEAT_0 + i;
            const bool capture = g_kbCapturing && g_kbCapTarget == CAP_REPEAT && g_kbRepeatIndex == i;
            const DWORD binding = g_kbOpts.repeatKeys[i];
            KbText(dc, capture ? L"Recording" : ShortcutName(binding, ShortcutSecond(binding) != 0), KbRect(id), g_kbFontTiny,
                capture ? accHi : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[id]), DT_CENTER);
        }
        KbText(dc, L"Click a macro label to toggle it or its shortcut to rebind. M1 and Desync Sang C run in Roblox only.",
            { KbPx(KbContentX() + 16), KbPx(238), KbPx(KbContentR() - 16), KbPx(252) }, g_kbFontTiny, KB_TEXT_FAINT, DT_LEFT);
        const RECT stopSwitch = KbRect(KB_STOP_REPEATS_ON_SWITCH);
        RECT stopLabel = KbMacChipRect(MACRO_COUNT);
        stopLabel.right = stopSwitch.left - KbPx(6);
        KbText(dc, L"Stop on switch", stopLabel, g_kbFontTiny, KB_TEXT_DIM, DT_CENTER);
        KbFlagText(dc, KB_STOP_REPEATS_ON_SWITCH, g_kbOpts.stopRepeatsOnSwitch, accHi);
        KbText(dc, L"In Roblox, Stop on switch ends held repeats on slot keys, scroll, or a new M1 repeat.",
            { KbPx(KbContentX() + 16), KbPx(252), KbPx(KbContentR() - 16), KbPx(266) }, g_kbFontTiny, KB_TEXT_FAINT, DT_LEFT);
        const RECT resumeHeld = KbRect(KB_RESUME_HELD);
        KbText(dc, L"Take over held keys on resume", { resumeHeld.left - KbPx(205), resumeHeld.top, resumeHeld.left - KbPx(8), resumeHeld.bottom },
            g_kbFontTiny, KB_TEXT_DIM, DT_RIGHT);
        KbFlagText(dc, KB_RESUME_HELD, g_kbOpts.resumeHeldRepeats, accHi);
        KbText(dc, L"SPEED", { KbPx(KbContentX() + 16), KbPx(294), KbPx(KbContentR() - 16), KbPx(310) }, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, std::to_wstring(g_kbOpts.repeatDelayMs) + L" ms per tap",
            { KbPx(KbContentX() + 64), KbPx(294), KbPx(KbFxPanelLeft() - 28), KbPx(310) }, g_kbFontTiny, KB_TEXT_DIM, DT_RIGHT);
        const int speedPreset = MacroPreset(g_kbOpts.repeatDelayMs);
        for (int i = 0; i < MACRO_SPEED_COUNT; i++) {
            COLORREF c = speedPreset == i ? AccOn() : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_MSPD_0 + i]);
            KbText(dc, SPEED_NAME[i], KbMSpdRect(i), g_kbFontChip, c, DT_CENTER);
        }
        const int fxLeft = KbPx(KbFxPanelLeft() + 16);
        const RECT fxKey = KbRect(KB_FXKEY), fxSwitch = KbRect(KB_FX_SWITCH);
        KbText(dc, L"FX Control", { fxLeft, fxSwitch.top, fxSwitch.left - KbPx(8), fxSwitch.bottom },
            g_kbFontBtn, KB_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        wchar_t fxWait[40];
        swprintf(fxWait, 40, L"F  \u2192  %d ms  \u2192  X", g_kbOpts.fxDelayMs);
        KbText(dc, fxWait, { fxLeft, fxKey.top, fxKey.left - KbPx(8), fxKey.bottom },
            g_kbFontTiny, KB_TEXT_DIM, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        KbText(dc, capFx ? std::wstring(L"Recording") : (g_kbOpts.fxKey ? ShortcutName(g_kbOpts.fxKey) : L"Bind key"),
            fxKey, g_kbFontTiny, capFx ? accHi : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_FXKEY]), DT_CENTER);
        KbFlagText(dc, KB_FX_SWITCH, g_kbOpts.fxEnabled, accHi);
        const int sangLeft = KbPx(KbSangPanelLeft() + 16);
        const RECT sangKey = KbRect(KB_SANGKEY), sangSwitch = KbRect(KB_SANG_SWITCH);
        KbText(dc, L"Desync Sang C", { sangLeft, sangSwitch.top, sangSwitch.left - KbPx(8), sangSwitch.bottom }, g_kbFontBtn,
            KB_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        KbText(dc, L"M1 \u2192 1 \u2192 C", { sangLeft, sangKey.top, sangKey.left - KbPx(4), sangKey.bottom },
            g_kbFontTiny, KB_TEXT_DIM, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        const RECT sangDelay = KbSangDelayRect();
        KbText(dc, L"Delay", { sangLeft, sangDelay.top, sangDelay.left - KbPx(4), sangDelay.bottom },
            g_kbFontTiny, KB_TEXT_DIM, DT_LEFT);
        const std::wstring delayRange = L"ms (" + std::to_wstring(RANGE_SANG_MS.lo) + L"\u2013" + std::to_wstring(RANGE_SANG_MS.hi) + L")";
        KbText(dc, delayRange, { sangDelay.right + KbPx(6), sangDelay.top, sangKey.right, sangDelay.bottom },
            g_kbFontTiny, KB_TEXT_DIM, DT_LEFT);
        KbText(dc, capSang ? std::wstring(L"Recording") : (g_kbOpts.sangKey ? ShortcutName(g_kbOpts.sangKey) : L"Bind key"),
            sangKey, g_kbFontTiny, capSang ? accHi : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_SANGKEY]), DT_CENTER);
        KbFlagText(dc, KB_SANG_SWITCH, g_kbOpts.sangEnabled, accHi);
        const int chosen = g_kbOpts.macroConfig;
        const RECT caption = { KbPx(KbProfilePanelLeft() + 16), KbPx(377), KbPx(KbContentR() - 16), KbPx(395) };
        KbText(dc, L"BUILD CONFIG", caption, g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        KbText(dc, L"Choose a config, then click Save to apply",
            { caption.left, KbPx(428), caption.right, KbPx(447) }, g_kbFontTiny, KB_TEXT_DIM, DT_LEFT);
        RECT selector = KbRect(KB_PROFILE_PICK);
        selector.left += KbPx(10);
        selector.right -= KbPx(23);
        KbText(dc, chosen < 0 ? L"Custom settings" : g_macroConfigs[chosen].name, selector, g_kbFontBtn,
            KbProfileEnabled(KB_PROFILE_PICK) ? KB_TEXT : KB_TEXT_DIM, DT_LEFT);
        RECT arrow = KbRect(KB_PROFILE_PICK);
        arrow.left = arrow.right - KbPx(24);
        KbText(dc, L"\u2304", arrow, g_kbFontBtn, KB_TEXT_DIM, DT_CENTER);
        static const wchar_t* labels[] = { L"Create config", L"Save config", L"Delete config" };
        for (int id = KB_PROFILE_CREATE; id <= KB_PROFILE_DELETE; ++id)
            KbText(dc, labels[id - KB_PROFILE_CREATE], KbRect(id), g_kbFontBtn,
                KbProfileEnabled(id) ? KB_TEXT : KB_TEXT_FAINT, DT_CENTER);
        const int pauseLeft = KbPx(KbContentX() + 16), pauseRight = KbPx(KbMacroKeyPanelRight() - 16);
        KbText(dc, L"PAUSE / RESUME", { pauseLeft, caption.top, KbRect(KB_MKEY).right, caption.bottom },
            g_kbFontLabel, KB_TEXT_FAINT, DT_LEFT);
        for (int id : {KB_PAUSE_POPUP, KB_PAUSE_SOUND}) {
            const RECT button = KbRect(id);
            const bool popup = id == KB_PAUSE_POPUP;
            KbText(dc, popup ? L"POPUP" : L"SOUND", { button.left, caption.top, button.right, caption.bottom },
                g_kbFontLabel, KB_TEXT_FAINT, DT_CENTER);
            KbFlagText(dc, id, popup ? g_kbOpts.macroTogglePopup : g_kbOpts.macroToggleSound, accHi);
        }
        KbText(dc, capMacro ? std::wstring(L"Recording")
                            : (g_kbOpts.macroToggleKey ? ShortcutName(g_kbOpts.macroToggleKey) : std::wstring(L"None")),
            KbRect(KB_MKEY), g_kbFontTiny,
            capMacro ? accHi : KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_MKEY]), DT_CENTER);
        if (g_macrosPaused || (!g_opts.macros && !(g_opts.fxEnabled && g_opts.fxKey) && !(g_opts.sangEnabled && g_opts.sangKey)))
            KbText(dc, g_macrosPaused ? L"Macros are paused" : L"No active macros",
                { pauseLeft, KbPx(428), pauseRight, KbPx(447) }, g_kbFontTiny, g_macrosPaused ? KB_WARN : KB_TEXT_FAINT, DT_LEFT);
    }

    if (g_kbCapturing || g_kbMsgKind == KB_MSG_ERROR || (tab == 5 && g_kbMsgKind != KB_MSG_NOTE)) {
        const int right = KbVisible(KB_CAPTURE_LEFT) ? KbRect(KB_CAPTURE_LEFT).left - KbPx(10) : KbPx(KbContentR());
        KbText(dc, g_kbMsg, { KbPx(KbContentX() + 16), KbPx(454), right, KbPx(478) },
            g_kbFontTiny, g_kbMsgKind == KB_MSG_ERROR ? KB_ERROR : accHi, DT_LEFT);
    }
    if (KbVisible(KB_CAPTURE_LEFT))
        KbText(dc, L"Capture left click", KbRect(KB_CAPTURE_LEFT), g_kbFontTiny, KB_TEXT, DT_CENTER);
    if (KbVisible(KB_CAPTURE_CLEAR))
        KbText(dc, g_kbCapTarget == CAP_REPEAT ? L"Reset" : L"Clear", KbRect(KB_CAPTURE_CLEAR), g_kbFontTiny, KB_TEXT, DT_CENTER);
    if (anyDirty)
        KbText(dc, L"Unsaved changes", { KbPx(KbContentX()), KbPx(KB_CLIENT_H - KB_FOOTER_H - 48), KbPx(KbContentX() + 220), KbPx(KB_CLIENT_H - KB_FOOTER_H - 20) }, g_kbFontSmall, accHi, DT_LEFT);
    KbText(dc, L"Cancel", KbRect(KB_CANCEL), g_kbFontBtn, KbMix(KB_TEXT_DIM, KB_TEXT, g_kbHot[KB_CANCEL]), DT_CENTER);
    KbText(dc, L"Save", KbRect(KB_SAVE), g_kbFontBtn, AccOn(), DT_CENTER);

    {
        std::wstring stText;
        COLORREF stDot = KB_WARN;
        KbLiveStatus(stText, stDot);
        int fy = H - KbPx(KB_FOOTER_H);
        float dy = (float)(fy + KbPx(KB_FOOTER_H) / 2);
        Gdiplus::SolidBrush halo(KbCol(stDot, 60)), db(KbCol(stDot));
        float dx = (float)KbPx(24);
        Gdiplus::SolidBrush* haloP = &halo;
        (void)haloP;
        HDC tmpdc = dc;
        Gdiplus::Graphics gg(tmpdc);
        gg.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        gg.FillEllipse(&halo, dx - KbPx(5), dy - KbPx(5), (float)KbPx(10), (float)KbPx(10));
        gg.FillEllipse(&db, dx - KbPx(3), dy - KbPx(3), (float)KbPx(6), (float)KbPx(6));
        KbTextWrap(dc, stText, { KbPx(38), fy, KbPx(430), fy + KbPx(KB_FOOTER_H) }, g_kbFontTiny, KB_TEXT_DIM);
        KbText(dc, std::wstring(L"discord.gg/metabf for questions  ") + (wchar_t)0xB7 + L"  v" + APP_VERSION,
            { KbPx(360), fy, KbPx(KB_CLIENT_W - 20), fy + KbPx(KB_FOOTER_H) }, g_kbFontTiny, KB_TEXT_FAINT, DT_RIGHT);
    }

    pc.frameOk = true;
    present();
}

static void KbRefreshMsg() {
    if (g_kbCapturing) {
        g_kbMsg = g_kbCapTarget == CAP_LETTER ? L"Press the letter to add. Esc cancels."
            : g_kbCaptureFirst ? ShortcutName(g_kbCaptureFirst) + L" held. Press a second key or release to use it alone."
            : L"Press and release one key, or hold it and press a second. Click the picker again to cancel.";
        g_kbMsgKind = KB_MSG_NEW;
        return;
    }
    bool keyNew = g_kbPending != g_modeVk.load(), modesNew = g_kbMask != g_modeMask.load();
    bool optsNew = !OptsEqual(g_kbOpts, g_opts);
    g_kbMsg = keyNew && modesNew ? L"New key and modes. Save to apply."
            : keyNew             ? L"New key. Save to apply it."
            : modesNew           ? L"Modes changed. Save to apply."
            : optsNew            ? L"Settings changed. Save to apply."
            : g_kbFirstRun       ? KB_FIRST_NOTE
                                 : KB_NOTE;
    g_kbMsgKind = (keyNew || modesNew || optsNew) ? KB_MSG_NEW : KB_MSG_NOTE;
}
static void KbRepaint(HWND hwnd) {
    g_kbPaint.frameOk = false;
    if (!IsIconic(hwnd)) InvalidateRect(hwnd, nullptr, FALSE);
}
static int KbConfirmProfileAction(HWND hwnd, const wchar_t* message, const wchar_t* title, UINT flags) {
    g_profilePromptOpen.store(true);
    const int response = MessageBoxW(hwnd, message, title, flags);
    g_profilePromptOpen.store(false);
    return response;
}

static INT_PTR CALLBACK MacroProfileNameProc(HWND dialog, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        SetWindowLongPtrW(dialog, DWLP_USER, lp);
        SendDlgItemMessageW(dialog, IDC_MACRO_PROFILE_NAME, EM_SETLIMITTEXT, MAX_MACRO_CONFIG_NAME, 0);
        return TRUE;
    }
    if (msg != WM_COMMAND) return FALSE;
    if (LOWORD(wp) == IDCANCEL) { EndDialog(dialog, IDCANCEL); return TRUE; }
    if (LOWORD(wp) != IDOK) return FALSE;
    wchar_t buffer[MAX_MACRO_CONFIG_NAME + 1]{};
    GetDlgItemTextW(dialog, IDC_MACRO_PROFILE_NAME, buffer, _countof(buffer));
    auto name = TrimW(buffer);
    if (!IsMacroConfigName(name) || FindMacroConfig(g_macroConfigs, name) >= 0) {
        SetDlgItemTextW(dialog, IDC_MACRO_PROFILE_ERROR,
            name.empty() ? L"Enter a name for this config." : L"Choose a valid name that is not already in use.");
        SetFocus(GetDlgItem(dialog, IDC_MACRO_PROFILE_NAME));
        return TRUE;
    }
    *reinterpret_cast<std::wstring*>(GetWindowLongPtrW(dialog, DWLP_USER)) = std::move(name);
    EndDialog(dialog, IDOK);
    return TRUE;
}

static bool KbWriteMacroProfiles(HWND hwnd, std::vector<MacroConfig> configs, int active) {
    Opts saved = g_opts;
    saved.macroConfig = active;
    if (!WriteSettings(g_modeVk.load(), g_modeMask.load(), saved, configs)) {
        g_kbMsg = L"Could not save your configs. Try again.";
        g_kbMsgKind = KB_MSG_ERROR;
        KbRepaint(hwnd);
        return false;
    }
    g_opts.macroConfig = active;
    g_macroConfigs.swap(configs);
    return true;
}

static void KbPickMacroConfig(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    const int current = g_kbOpts.macroConfig;
    AppendMenuW(menu, MF_STRING | (current < 0 ? MF_CHECKED : 0), 1, L"Current settings");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    for (int i = 0; i < (int)g_macroConfigs.size(); ++i) {
        std::wstring label;
        for (wchar_t c : g_macroConfigs[i].name) { if (c == L'&') label += c; label += c; }
        AppendMenuW(menu, MF_STRING | (i == current ? MF_CHECKED : 0), i + 2, label.c_str());
    }
    POINT anchor{ KbRect(KB_PROFILE_PICK).left, KbRect(KB_PROFILE_PICK).bottom };
    ClientToScreen(hwnd, &anchor);
    g_profilePromptOpen.store(true);
    const int choice = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, anchor.x, anchor.y, 0, hwnd, nullptr);
    g_profilePromptOpen.store(false);
    DestroyMenu(menu);
    if (!choice) return;
    const int index = choice - 2;
    if (index == current) return;
    const unsigned existingMacros = current < 0 ? g_opts.macros : g_macroConfigs[current].macros;
    const int existingDelay = current < 0 ? g_opts.repeatDelayMs : g_macroConfigs[current].repeatDelayMs;
    if ((g_kbOpts.macros != existingMacros || g_kbOpts.repeatDelayMs != existingDelay) &&
        KbConfirmProfileAction(hwnd, L"Switch configs and discard your unsaved macro edits?", L"Switch config",
            MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) return;
    g_kbOpts.macroConfig = index;
    g_kbOpts.macros = index < 0 ? g_opts.macros : g_macroConfigs[index].macros;
    g_kbOpts.repeatDelayMs = index < 0 ? g_opts.repeatDelayMs : g_macroConfigs[index].repeatDelayMs;
    KbRefreshMsg();
    KbRepaint(hwnd);
}

static void KbEditMacroConfig(HWND hwnd, int button) {
    auto configs = g_macroConfigs;
    const int chosen = g_kbOpts.macroConfig;
    int active = g_opts.macroConfig;
    int next = chosen;
    if (button == KB_PROFILE_CREATE) {
        std::wstring name;
        g_profilePromptOpen.store(true);
        const INT_PTR result = DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_MACRO_PROFILE_NAME),
            hwnd, MacroProfileNameProc, reinterpret_cast<LPARAM>(&name));
        g_profilePromptOpen.store(false);
        if (result != IDOK) return;
        next = (int)configs.size();
        configs.push_back({ std::move(name), g_kbOpts.macros, g_kbOpts.repeatDelayMs });
    } else if (button == KB_PROFILE_SAVE) {
        configs[chosen].macros = g_kbOpts.macros;
        configs[chosen].repeatDelayMs = g_kbOpts.repeatDelayMs;
        if (active == chosen && !MatchesMacroConfig(g_opts, configs[chosen])) active = -1;
    } else {
        const std::wstring message = L"Delete the config \"" + configs[chosen].name + L"\"?";
        if (KbConfirmProfileAction(hwnd, message.c_str(), L"Delete config", MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) return;
        configs.erase(configs.begin() + chosen);
        if (active == chosen) active = -1;
        else if (active > chosen) --active;
        next = -1;
    }
    if (!KbWriteMacroProfiles(hwnd, std::move(configs), active)) return;
    g_kbOpts.macroConfig = next;
    g_kbMsg = button == KB_PROFILE_DELETE ? L"Config deleted." : L"Config saved. Click Save to apply it.";
    g_kbMsgKind = KB_MSG_NEW;
    KbRepaint(hwnd);
}

static void KbUpdateStatsTimer(HWND hwnd) {
    if (g_kbTab == 4 && !IsIconic(hwnd)) SetTimer(hwnd, KB_TIMER_SLOW, 1000, nullptr);
    else KillTimer(hwnd, KB_TIMER_SLOW);
}
static void KbSetTab(HWND hwnd, int tab) {
    if (g_kbTab == tab) return;
    g_kbTab = tab;
    if (g_kbSangDelayEdit) ShowWindow(g_kbSangDelayEdit, tab == 5 ? SW_SHOWNA : SW_HIDE);
    if (g_kbCapturing) { g_kbCapturing = false; KbRefreshMsg(); }
    g_kbHover = KB_NONE;
    for (float& hot : g_kbHot) hot = 0;
    KbUpdateStatsTimer(hwnd);
    KbRepaint(hwnd);
}
static void KbToggleCapture(HWND hwnd, int target, int index = 0) {
    const bool capture = !g_kbCapturing || g_kbCapTarget != target || (target == CAP_REPEAT && index != g_kbRepeatIndex);
    g_kbCapturing = false;
    ++g_captureSession;
    g_kbCaptureFirst = 0;
    g_kbCaptureLeftDown = false;
    g_kbCapTarget = target;
    g_kbRepeatIndex = index;
    g_kbCapturing = capture;
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbToggleMacro(HWND hwnd, int i) {
    const DWORD binding = g_kbOpts.repeatKeys[i];
    if (!(g_kbOpts.macros & (1u << i)) &&
        ((g_kbOpts.modeSwitchEnabled && binding == g_kbPending) || binding == g_kbOpts.hideKey ||
         binding == g_kbOpts.macroToggleKey || (g_kbOpts.fxEnabled && binding == g_kbOpts.fxKey) ||
         (g_kbOpts.sangEnabled && binding == g_kbOpts.sangKey))) {
        g_kbMsg = ShortcutName(binding) + L" is already assigned. Change this macro's trigger first.";
        g_kbMsgKind = KB_MSG_ERROR;
        KbRepaint(hwnd);
        return;
    }
    g_kbOpts.macros ^= 1u << i;
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbFinishBinding(HWND hwnd, DWORD binding) {
    DWORD* const shortcuts[] = { &g_kbPending, &g_kbOpts.hideKey, &g_kbOpts.macroToggleKey, &g_kbOpts.fxKey, &g_kbOpts.sangKey };
    DWORD* chosen = g_kbCapTarget == CAP_REPEAT ? &g_kbOpts.repeatKeys[g_kbRepeatIndex] : shortcuts[g_kbCapTarget];
    bool duplicate = false;
    if (binding) {
        for (const DWORD* other : shortcuts)
            duplicate |= other != chosen && *other == binding;
        if (g_kbCapTarget == CAP_REPEAT) {
            for (const DWORD& other : g_kbOpts.repeatKeys) duplicate |= &other != chosen && other == binding;
        } else {
            for (int i = 0; i < MACRO_COUNT; ++i)
                duplicate |= (g_kbOpts.macros & (1u << i)) && g_kbOpts.repeatKeys[i] == binding;
        }
    }
    g_kbCaptureFirst = 0;
    if (IsScreenshotBinding(binding)) {
        g_kbMsg = L"That shortcut is reserved for Windows capture.";
        g_kbMsgKind = KB_MSG_ERROR;
    } else if (duplicate) {
        g_kbMsg = ShortcutName(binding) + L" is already assigned. Try a different shortcut.";
        g_kbMsgKind = KB_MSG_ERROR;
    } else {
        *chosen = binding;
        g_kbCapturing = false;
        KbRefreshMsg();
    }
    KbRepaint(hwnd);
}
static void KbCaptureEdge(HWND hwnd, DWORD key, bool released) {
    if (!IsShortcutKey(key) || !g_kbCapturing) return;
    if (released) {
        if (g_kbCaptureFirst == key) KbFinishBinding(hwnd, key);
    } else if (!g_kbCaptureFirst) {
        g_kbCaptureFirst = key;
        KbRefreshMsg();
        KbRepaint(hwnd);
    } else if (g_kbCaptureFirst != key) {
        KbFinishBinding(hwnd, MakeShortcut(g_kbCaptureFirst, key));
    }
}
static void KbSetMacroSpeed(HWND hwnd, int i) {
    g_kbOpts.repeatDelayMs = MACRO_PRESET_MS[i];
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbToggleMode(HWND hwnd, int i) {
    unsigned next = g_kbMask ^ ModeBit(MODE_LETTERS[i]);
    if (next == 0) {
        g_kbMsg = L"Keep at least one mode on.";
        g_kbMsgKind = KB_MSG_ERROR;
    } else {
        g_kbMask = next;
        KbRefreshMsg();
    }
    KbRepaint(hwnd);
}
static void KbToggleFlag(HWND hwnd, bool& value) {
    value = !value;
    g_kbCapturing = false;
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbRemoveExtra(HWND hwnd, int index) {
    char letter = ExtraLetter(g_kbMask, index);
    if (!letter) return;
    unsigned next = g_kbMask & ~ModeBit(letter);
    if (next == 0) {
        g_kbMsg = L"Keep at least one mode on.";
        g_kbMsgKind = KB_MSG_ERROR;
    } else {
        g_kbMask = next;
        KbRefreshMsg();
    }
    KbRepaint(hwnd);
}
static void KbToggleSwitch(HWND hwnd, int which) {
    if (which == 2) {
        g_kbOpts.autoUpdate = true;
        KbRefreshMsg();
        KbRepaint(hwnd);
        return;
    }
    bool& v = which == 0 ? g_kbOpts.statusTip : g_kbOpts.rememberPos;
    v = !v;
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static char KbPreviewMode() {
    char m = g_mode.load();
    if (m && ModeEnabled(m, g_kbMask)) return m;
    return FirstMode(g_kbMask);
}
static void KbPreviewTip() {
    ShowModeTipStyle(g_kbOpts.tipStyle, KbPreviewMode(), g_kbOpts.accent, g_kbMask, g_kbOpts.tipMs);
}
static void KbSetStyle(HWND hwnd, int i) {
    g_kbOpts.tipStyle = i;
    KbPreviewTip();
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbSetIndicator(HWND hwnd, int i) {
    g_kbOpts.indicator = i;
    IndicatorPreview(i, g_mode.load(), g_kbOpts.accent);
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbSetAccent(HWND hwnd, int i) {
    if (i == g_kbOpts.accent) return;
    g_kbOpts.accent = i;
    if (g_kbOpts.tipStyle != 0) KbPreviewTip();
    if (g_kbOpts.indicator) IndicatorPreview(g_kbOpts.indicator, g_mode.load(), i);
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbDragTo(HWND hwnd, int x) {
    if (g_kbDrag == KB_REPEATWAIT || g_kbDrag == KB_FXWAIT) {
        const auto& range = g_kbDrag == KB_REPEATWAIT ? RANGE_REPEAT_MS : RANGE_FX_MS;
        int& current = g_kbDrag == KB_REPEATWAIT ? g_kbOpts.repeatDelayMs : g_kbOpts.fxDelayMs;
        RECT t = KbMacroWaitTrack(g_kbDrag);
        float n = (float)(x - t.left) / (float)std::max(1L, t.right - t.left);
        int steps = (range.hi - range.lo) / range.step;
        int v = range.lo + (int)floorf(std::clamp(n, 0.0f, 1.0f) * steps + 0.5f) * range.step;
        if (v == current) return;
        current = v;
        KbRefreshMsg();
        KbRepaint(hwnd);
        return;
    }
    int idx = KbSliderIdx(g_kbDrag);
    if (idx < 0) return;
    RECT t = KbTrack(g_kbDrag);
    int v = KbSliderFromT(idx, (float)(x - t.left) / (float)(t.right - t.left));
    int& field = g_kbOpts.*KB_SLIDERS[idx].field;
    if (v == field) return;
    field = v;
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbResetTiming(HWND hwnd) {
    g_kbOpts.rWindowMs = RANGE_R_MS.def;
    g_kbOpts.matchMs = RANGE_MATCH_MS.def;
    g_kbOpts.cooldownMs = RANGE_COOL_MS.def;
    KbRefreshMsg();
    KbRepaint(hwnd);
}
static void KbReset(HWND hwnd) {
    g_kbCapturing = false;
    g_kbPending = DEFAULT_MODE_VK;
    g_kbMask = ALL_MODES;
    const int oldInd = g_kbOpts.indicator;
    g_kbOpts = Opts();
    if (g_kbSangDelayEdit) SetWindowTextW(g_kbSangDelayEdit, std::to_wstring(g_kbOpts.sangDelayMs).c_str());
    if (g_kbOpts.indicator != oldInd) IndicatorPreview(g_kbOpts.indicator, g_mode.load(), g_kbOpts.accent);
    KbRefreshMsg();
    KbRepaint(hwnd);
}

static std::optional<int> KbReadSangDelay() {
    if (!g_kbSangDelayEdit) return g_kbOpts.sangDelayMs;
    wchar_t text[12]{};
    if (GetWindowTextLengthW(g_kbSangDelayEdit) >= (int)_countof(text)) return std::nullopt;
    const int length = GetWindowTextW(g_kbSangDelayEdit, text, _countof(text));
    if (!length) return std::nullopt;
    int number = 0;
    for (int i = 0; i < length; ++i) {
        if (text[i] < L'0' || text[i] > L'9') return std::nullopt;
        number = number * 10 + (text[i] - L'0');
        if (number > RANGE_SANG_MS.hi) return std::nullopt;
    }
    if (number < RANGE_SANG_MS.lo) return std::nullopt;
    return number;
}
static bool KbHasUnsavedSettings() {
    return g_kbPending != g_modeVk.load() || g_kbMask != g_modeMask.load() ||
        !OptsEqual(g_kbOpts, g_opts) || !KbReadSangDelay();
}

static LRESULT CALLBACK KeybindWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_kbFontSmall = KbFont(12, FW_NORMAL);
        g_kbFontTiny = KbFont(11, FW_NORMAL);
        g_kbFontChip = KbFont(12, FW_SEMIBOLD);
        g_kbFontKey = KbFont(30, FW_SEMIBOLD);
        g_kbFontBtn = KbFont(13, FW_SEMIBOLD);
        g_kbFontNum = KbFont(26, FW_SEMIBOLD);
        g_kbFontTitle = KbFont(22, FW_BOLD);
        g_kbFontLabel = KbFont(10, FW_SEMIBOLD);
        g_kbIcon = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_MEOW), IMAGE_ICON, KbPx(24), KbPx(24), 0);
        const RECT edit = KbSangDelayRect();
        g_kbSangDelayEdit = CreateWindowExW(0, L"EDIT", std::to_wstring(g_kbOpts.sangDelayMs).c_str(),
            WS_CHILD | WS_BORDER | WS_TABSTOP | ES_NUMBER | ES_CENTER | ES_AUTOHSCROLL,
            edit.left, edit.top, edit.right - edit.left, edit.bottom - edit.top,
            hwnd, (HMENU)(INT_PTR)IDC_SANG_DELAY, GetModuleHandleW(nullptr), nullptr);
        if (g_kbSangDelayEdit) {
            SendMessageW(g_kbSangDelayEdit, WM_SETFONT, (WPARAM)g_kbFontTiny, FALSE);
            SendMessageW(g_kbSangDelayEdit, EM_SETLIMITTEXT, 11, 0);
            if (g_kbTab == 5) ShowWindow(g_kbSangDelayEdit, SW_SHOWNA);
        }
        return 0;
    }
    case WM_CTLCOLOREDIT:
        if (g_kbSangDelayEdit && (HWND)lp == g_kbSangDelayEdit) {
            HDC dc = (HDC)wp;
            SetTextColor(dc, KB_TEXT);
            SetBkColor(dc, KB_CHIP);
            SetDCBrushColor(dc, KB_CHIP);
            return (LRESULT)GetStockObject(DC_BRUSH);
        }
        break;
    case WM_COMMAND:
        if (g_kbSangDelayEdit && (HWND)lp == g_kbSangDelayEdit) {
            if (HIWORD(wp) == EN_SETFOCUS) g_kbCapturing = false;
            else if (HIWORD(wp) == EN_CHANGE) {
                if (const auto delay = KbReadSangDelay()) g_kbOpts.sangDelayMs = *delay;
            }
            KbRefreshMsg();
            KbRepaint(hwnd);
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        KbPaint(hwnd);
        return 0;
    case WM_NCHITTEST: {
        POINT pt = { (int)(short)LOWORD(lp), (int)(short)HIWORD(lp) };
        ScreenToClient(hwnd, &pt);
        if (pt.y >= 0 && pt.y < KbPx(KB_TITLE_H) && KbHit(pt.x, pt.y) != KB_CLOSE && KbHit(pt.x, pt.y) != KB_MIN) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_SIZE:
        KbUpdateStatsTimer(hwnd);
        if (wp != SIZE_MINIMIZED) KbRepaint(hwnd);
        return 0;
    case WM_APP_REFRESH:
        KbRepaint(hwnd);
        return 0;
    case WM_APP_CHECK_UPDATE:
        if (g_kbTab != 3) KbSetTab(hwnd, 3);
        g_kbHot[KB_CHECK_UPD] = 1.0f;
        StartUpdateCheck();
        KbRepaint(hwnd);
        return 0;
    case WM_APP_SCREENSHOT_INPUT:
        if (g_kbCapturing && (unsigned)wp == g_captureSession.load()) {
            g_kbCaptureFirst = 0;
            KbRefreshMsg();
            KbRepaint(hwnd);
        }
        return 0;
    case WM_ACTIVATE:
        g_kbIsFg.store(LOWORD(wp) != WA_INACTIVE);
        if (LOWORD(wp) == WA_INACTIVE && g_kbCapturing) {
            g_kbCapturing = false;
            KbRefreshMsg();
            KbRepaint(hwnd);
        }
        break;
    case WM_APP_KEY_CAPTURED: {
        const int tab = (g_kbCapTarget == CAP_MODE || g_kbCapTarget == CAP_LETTER) ? 0 : g_kbCapTarget == CAP_HIDE ? 3 : 5;
        if (!g_kbCapturing || g_kbTab != tab || (unsigned)lp / 2 != g_captureSession.load()) return 0;
        const DWORD vk = (DWORD)wp;
        const bool released = (lp & 1) != 0;
        if (g_kbCapTarget == CAP_LETTER) {
            if (released) return 0;
            if (vk == VK_ESCAPE) {
                g_kbCapturing = false;
                KbRefreshMsg();
            } else if (vk >= 'A' && vk <= 'Z' && vk != SORU_VK) {
                unsigned bit = ModeBit((char)vk);
                if (g_kbMask & bit) {
                    g_kbMsg = std::wstring(1, (wchar_t)vk) + L" is already on.";
                    g_kbMsgKind = KB_MSG_NEW;
                } else {
                    g_kbMask |= bit;
                    KbRefreshMsg();
                }
                g_kbCapturing = false;
            } else {
                g_kbMsg = L"Press a letter. R stays the Soru key.";
                g_kbMsgKind = KB_MSG_ERROR;
            }
            KbRepaint(hwnd);
            return 0;
        }
        KbCaptureEdge(hwnd, vk, released);
        return 0;
    }
    case WM_TIMER:
        if (wp == KB_TIMER_SLOW && g_kbTab == 4 && !IsIconic(hwnd)) KbRepaint(hwnd);
        return 0;
    case WM_MOUSEMOVE: {
        if (g_kbDrag) {
            KbDragTo(hwnd, (int)(short)LOWORD(lp));
            return 0;
        }
        int hit = KbHit((int)(short)LOWORD(lp), (int)(short)HIWORD(lp));
        if (hit != g_kbHover) {
            g_kbHover = hit;
            for (int id = KB_MIN; id < KB_NELEM; ++id) g_kbHot[id] = id == hit ? 1.0f : 0.0f;
            KbRepaint(hwnd);
        }
        if (!g_kbTrackingMouse) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            g_kbTrackingMouse = TrackMouseEvent(&tme) != FALSE;
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        g_kbTrackingMouse = false;
        if (g_kbHover == KB_NONE) return 0;
        g_kbHover = KB_NONE;
        for (int id = KB_MIN; id < KB_NELEM; ++id) g_kbHot[id] = 0.0f;
        KbRepaint(hwnd);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && (g_kbHover || g_kbDrag)) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN: {
        int hit = KbHit((int)(short)LOWORD(lp), (int)(short)HIWORD(lp));
        if (hit == KB_CAPTURE_LEFT) {
            g_kbCaptureLeftDown = true;
            SetCapture(hwnd);
            KbCaptureEdge(hwnd, VK_LBUTTON, false);
            return 0;
        }
        if (hit == KB_REPEATWAIT || hit == KB_FXWAIT || KbSliderIdx(hit) >= 0) {
            g_kbDrag = hit;
            SetCapture(hwnd);
            KbDragTo(hwnd, (int)(short)LOWORD(lp));
            return 0;
        }
        g_kbDown = hit;
        if (g_kbDown) SetCapture(hwnd);
        KbRepaint(hwnd);
        return 0;
    }
    case WM_LBUTTONUP: {
        if (g_kbCaptureLeftDown) {
            g_kbCaptureLeftDown = false;
            if (GetCapture() == hwnd) ReleaseCapture();
            KbCaptureEdge(hwnd, VK_LBUTTON, true);
            return 0;
        }
        if (g_kbDrag) {
            int dragged = g_kbDrag;
            g_kbDrag = KB_NONE;
            if (GetCapture() == hwnd) ReleaseCapture();
            if (dragged == KB_SLD_TIP) KbPreviewTip();
            KbRepaint(hwnd);
            return 0;
        }
        int pressed = g_kbDown;
        g_kbDown = KB_NONE;
        if (GetCapture() == hwnd) ReleaseCapture();
        if (pressed && pressed == KbHit((int)(short)LOWORD(lp), (int)(short)HIWORD(lp))) {
            if (pressed >= KB_TAB_0 && pressed <= KB_TAB_5) KbSetTab(hwnd, pressed - KB_TAB_0);
            else if (pressed == KB_MODE_OFF) KbToggleFlag(hwnd, g_kbOpts.includeOff);
            else if (pressed >= KB_MODE_X && pressed <= KB_MODE_V) KbToggleMode(hwnd, pressed - KB_MODE_X);
            else if (pressed == KB_MODE_ADD) KbToggleCapture(hwnd, CAP_LETTER);
            else if (pressed >= KB_EXTRA_0 && pressed <= KB_EXTRA_21) KbRemoveExtra(hwnd, pressed - KB_EXTRA_0);
            else if (pressed >= KB_STY_0 && pressed <= KB_STY_3) KbSetStyle(hwnd, pressed - KB_STY_0);
            else if (pressed >= KB_IND_0 && pressed <= KB_IND_4) KbSetIndicator(hwnd, pressed - KB_IND_0);
            else if (pressed == KB_SW_STATUS) KbToggleSwitch(hwnd, 0);
            else if (pressed == KB_SW_REMEMBER) KbToggleSwitch(hwnd, 1);
            else if (pressed == KB_SW_UPDATE) KbToggleSwitch(hwnd, 2);
            else if (pressed == KB_CHECK_UPD) {
                StartUpdateCheck();
                KbRepaint(hwnd);
            }
            else if (pressed >= KB_ACC_0 && pressed <= KB_ACC_6) KbSetAccent(hwnd, pressed - KB_ACC_0);
            else if (pressed == KB_TIMING_RESET) KbResetTiming(hwnd);
            else if (pressed == KB_RESET) KbReset(hwnd);
            else if (pressed == KB_MODE_SWITCH) KbToggleFlag(hwnd, g_kbOpts.modeSwitchEnabled);
            else if (pressed == KB_CHANGE) KbToggleCapture(hwnd, CAP_MODE);
            else if (pressed == KB_HIDEKEY) KbToggleCapture(hwnd, CAP_HIDE);
            else if (pressed >= KB_MAC_0 && pressed <= KB_MAC_8) KbToggleMacro(hwnd, pressed - KB_MAC_0);
            else if (pressed >= KB_REPEAT_0 && pressed <= KB_REPEAT_LAST) KbToggleCapture(hwnd, CAP_REPEAT, pressed - KB_REPEAT_0);
            else if (pressed == KB_CAPTURE_CLEAR) KbFinishBinding(hwnd, g_kbCapTarget == CAP_REPEAT ? MACRO_KEYS[g_kbRepeatIndex].vk : 0);
            else if (pressed >= KB_MSPD_0 && pressed <= KB_MSPD_2) KbSetMacroSpeed(hwnd, pressed - KB_MSPD_0);
            else if (pressed == KB_MKEY) KbToggleCapture(hwnd, CAP_PAUSE);
            else if (pressed == KB_PAUSE_POPUP) KbToggleFlag(hwnd, g_kbOpts.macroTogglePopup);
            else if (pressed == KB_PAUSE_SOUND) KbToggleFlag(hwnd, g_kbOpts.macroToggleSound);
            else if (pressed == KB_RESUME_HELD) KbToggleFlag(hwnd, g_kbOpts.resumeHeldRepeats);
            else if (pressed == KB_FXKEY) KbToggleCapture(hwnd, CAP_FX);
            else if (pressed == KB_SANGKEY) KbToggleCapture(hwnd, CAP_SANG);
            else if (pressed == KB_FX_SWITCH) KbToggleFlag(hwnd, g_kbOpts.fxEnabled);
            else if (pressed == KB_SANG_SWITCH) KbToggleFlag(hwnd, g_kbOpts.sangEnabled);
            else if (pressed == KB_STOP_REPEATS_ON_SWITCH) KbToggleFlag(hwnd, g_kbOpts.stopRepeatsOnSwitch);
            else if (pressed == KB_PROFILE_PICK) KbPickMacroConfig(hwnd);
            else if (pressed >= KB_PROFILE_CREATE && pressed <= KB_PROFILE_DELETE) KbEditMacroConfig(hwnd, pressed);
            else if (pressed == KB_STATS_RESET) { ResetStats(); KbRepaint(hwnd); }
            else if (pressed == KB_MIN) ShowWindow(hwnd, SW_MINIMIZE);
            else {
                if (pressed == KB_SAVE) {
                    const auto delay = KbReadSangDelay();
                    if (!delay) {
                        KbSetTab(hwnd, 5);
                        SetFocus(g_kbSangDelayEdit);
                        SendMessageW(g_kbSangDelayEdit, EM_SETSEL, 0, -1);
                        g_kbMsg = L"Enter a whole number from " + std::to_wstring(RANGE_SANG_MS.lo) + L" to " +
                            std::to_wstring(RANGE_SANG_MS.hi) + L" ms for Desync Sang C.";
                        g_kbMsgKind = KB_MSG_ERROR;
                        KbRepaint(hwnd);
                        return 0;
                    }
                    g_kbOpts.sangDelayMs = *delay;
                    const int index = g_kbOpts.macroConfig;
                    if (index >= 0 && !MatchesMacroConfig(g_kbOpts, g_macroConfigs[index])) g_kbOpts.macroConfig = -1;
                    ApplySettings(g_kbPending, g_kbMask, g_kbOpts);
                    if (g_opts.statusTip)
                        ShowTip(ModeKeyStatus() + (g_opts.modeSwitchEnabled ? L"\n" + CycleText() : L""), STATUS_TIP_MS);
                }
                DestroyWindow(hwnd);
            }
            return 0;
        }
        KbRepaint(hwnd);
        return 0;
    }
    case WM_DESTROY:
        g_kbHwnd = nullptr;
        g_kbSangDelayEdit = nullptr;
        g_kbIsFg.store(false);
        if (g_mainHwnd) ShowWindow(g_mainHwnd, g_taskbarHidden ? SW_HIDE : SW_SHOWMINNOACTIVE);
        g_kbTrackingMouse = false;
        g_kbPaint.Free();
        for (HFONT* f : { &g_kbFontSmall, &g_kbFontTiny, &g_kbFontChip, &g_kbFontKey, &g_kbFontBtn, &g_kbFontNum,
                          &g_kbFontTitle, &g_kbFontLabel }) {
            if (*f) DeleteObject(*f);
            *f = nullptr;
        }
        if (g_kbIcon) DestroyIcon(g_kbIcon);
        g_kbIcon = nullptr;
        if (!g_keyConfigured) ApplySettings(g_modeVk.load(), g_modeMask.load(), g_opts);
        g_indForceUntil = 0;
        IndicatorSet(g_opts.indicator, g_mode.load(), g_opts.accent);
        if (g_opts.rememberPos) {
            RECT wr;
            WINDOWPLACEMENT placement{ sizeof(placement) };
            const BOOL positioned = IsIconic(hwnd) ? GetWindowPlacement(hwnd, &placement) : GetWindowRect(hwnd, &wr);
            if (positioned && IsIconic(hwnd)) wr = placement.rcNormalPosition;
            if (positioned && (wr.left != g_winX || wr.top != g_winY)) {
                g_winX = wr.left;
                g_winY = wr.top;
                SaveSettings();
            }
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void SyncTaskbar() {
    if (g_kbHwnd) {
        LONG_PTR ex = GetWindowLongPtrW(g_kbHwnd, GWL_EXSTYLE);
        if (g_taskbarHidden) ex |= WS_EX_TOOLWINDOW;
        else ex &= ~(LONG_PTR)WS_EX_TOOLWINDOW;
        SetWindowLongPtrW(g_kbHwnd, GWL_EXSTYLE, ex);
        SetWindowPos(g_kbHwnd, nullptr, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        if (g_mainHwnd) ShowWindow(g_mainHwnd, SW_HIDE);
        return;
    }
    if (g_mainHwnd) ShowWindow(g_mainHwnd, g_taskbarHidden ? SW_HIDE : SW_SHOWMINNOACTIVE);
}

static void OpenKeybindDialog(bool firstRun, int initialTab = 0) {
    if (g_kbHwnd) {
        if (g_mainHwnd) ShowWindow(g_mainHwnd, SW_HIDE);
        if (IsIconic(g_kbHwnd)) ShowWindow(g_kbHwnd, SW_RESTORE);
        else ShowWindow(g_kbHwnd, SW_SHOW);
        SetForegroundWindow(g_kbHwnd);
        return;
    }
    HINSTANCE hi = GetModuleHandleW(nullptr);
    EnsureGdiplus();
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc = {};
        wc.style = CS_DROPSHADOW;
        wc.lpfnWndProc = KeybindWndProc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(IDI_MEOW));
        if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        wc.hbrBackground = CreateSolidBrush(KB_BG_TOP);
        wc.lpszClassName = L"SoruAutoXKeybind";
        RegisterClassW(&wc);
        registered = true;
    }

    HDC screen = GetDC(nullptr);
    g_kbDpi = GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(nullptr, screen);

    g_kbFirstRun = firstRun;
    g_kbTab = initialTab;
    g_kbPending = g_modeVk.load();
    g_kbCapturing = false;
    g_kbMask = g_modeMask.load();
    g_kbOpts = g_opts;
    g_kbDrag = KB_NONE;
    g_kbMsg = firstRun ? KB_FIRST_NOTE : KB_NOTE;
    g_kbMsgKind = KB_MSG_NOTE;
    g_kbHover = g_kbDown = KB_NONE;
    for (float& hot : g_kbHot) hot = 0;

    int w = KbPx(KB_CLIENT_W), h = KbPx(KB_CLIENT_H);
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = wa.left + ((wa.right - wa.left) - w) / 2;
    int y = wa.top + ((wa.bottom - wa.top) - h) / 2;
    if (g_opts.rememberPos && g_winX != INT_MIN && g_winY != INT_MIN) {
        RECT want = { g_winX, g_winY, g_winX + w, g_winY + h };
        MONITORINFO mi = { sizeof(mi) };
        GetMonitorInfoW(MonitorFromRect(&want, MONITOR_DEFAULTTONEAREST), &mi);
        x = std::clamp(g_winX, (int)mi.rcWork.left, std::max((int)mi.rcWork.left, (int)mi.rcWork.right - w));
        y = std::clamp(g_winY, (int)mi.rcWork.top, std::max((int)mi.rcWork.top, (int)mi.rcWork.bottom - h));
    }
    g_kbHwnd = CreateWindowExW(g_taskbarHidden ? WS_EX_TOOLWINDOW : 0,
        L"SoruAutoXKeybind", L"MetaSoru", WS_POPUP | WS_MINIMIZEBOX | WS_CLIPCHILDREN, x, y, w, h, nullptr, nullptr, hi, nullptr);
    if (!g_kbHwnd) return;

    DWORD corner = 2;
    DWORD noBorder = 0xFFFFFFFE;
    g_kbRound = SUCCEEDED(DwmSetWindowAttribute(g_kbHwnd, KB_DWMWA_CORNER, &corner, sizeof(corner)));
    DwmSetWindowAttribute(g_kbHwnd, KB_DWMWA_BORDER_COLOR, &noBorder, sizeof(noBorder));

    if (g_mainHwnd) ShowWindow(g_mainHwnd, SW_HIDE);
    ShowWindow(g_kbHwnd, SW_SHOWNORMAL);
    SetForegroundWindow(g_kbHwnd);
    UpdateWindow(g_kbHwnd);
}

static void DetectionLoop() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    AttachState att = WaitForAttach(true);
    g_robloxPid.store(att.pid);

    std::deque<PosSample> history;
    CharCache cc;
    SoruAttr attr;
    bool attrActive = false;
    bool attrReported = false;
    uint64_t lastCharacter = 0;
    DWORD lastTrigger = 0;
    DWORD lastTeleport = 0;
    DWORD lastSoruSound = 0;
    bool lastSoundV4 = false;
    DWORD soundIgnoreUntil = 0;
    DWORD posFailSince = 0;
    std::vector<std::pair<uint64_t, DWORD>> pendingProxySounds;

    auto Reattach = [&](const wchar_t* reason, bool announce) {
        SetStatus(std::wstring(reason) + L", reconnecting...");
        g_robloxPid.store(0);
        CloseHandle(att.hProcess);
        att = WaitForAttach(announce);
        g_robloxPid.store(att.pid);
        history.clear();
        cc = {};
        attr = SoruAttr();
        attrActive = false;
        attrReported = false;
        lastCharacter = 0;
        lastTeleport = 0;
        lastSoruSound = 0;
        lastSoundV4 = false;
        soundIgnoreUntil = 0;
        posFailSince = 0;
        pendingProxySounds.clear();
    };

    auto NearMe = [&](float ex, float ey, float ez, float x, float y, float z) {
        return MinDistToHistory(history, ex, ey, ez) <= MATCH_RADIUS || Dist3(ex, ey, ez, x, y, z) <= MATCH_RADIUS;
    };

    auto Fire = [&](DWORD now, LONG gapMs, const std::string& how) {
        lastTrigger = now;
        lastTeleport = lastSoruSound = 0;
        soundIgnoreUntil = now + SOUND_DEDUPE_MS;
        char mode = g_mode.load();
        g_stats.detected++;
        if (!mode) {
            g_stats.ignoredOff++;
            if (g_mainHwnd) PostMessageW(g_mainHwnd, WM_APP_FIRED, 0, 0);
            return;
        }
        if (!RobloxIsForeground(att.pid)) {
            g_stats.ignoredFocus++;
            if (g_mainHwnd) PostMessageW(g_mainHwnd, WM_APP_FIRED, 0, 0);
            return;
        }
        if (g_macroThreadId)
            PostThreadMessageW(g_macroThreadId, WM_MACRO_HALT, (WPARAM)(DWORD)(unsigned char)mode, 0);
        else {
            for (int i = 0; i < MACRO_COUNT; ++i)
                if (MACRO_KEYS[i].vk == (DWORD)(unsigned char)mode && g_heldMacros[i].window)
                    StopMacro(g_heldMacros[i], MACRO_KEYS[i].vk);
        }
        SendKeyPress(mode);
        DBG("lo hizo -> " << ModeName(mode) << " (" << how << ")\n");
        bool counted = false;
        for (int i = 0; i < 4; i++)
            if (MODE_LETTERS[i] == mode) { g_stats.sent[i]++; counted = true; }
        if (!counted) g_stats.sentOther++;
        g_stats.lastMode = mode;
        g_stats.lastGapMs = (int)gapMs;
        g_stats.lastTick = now ? now : 1;
        if (g_mainHwnd) PostMessageW(g_mainHwnd, WM_APP_FIRED, 0, 0);
    };

    auto TryFire = [&](DWORD now) {
        const DWORD matchMs = (DWORD)g_matchMs.load(), rWindowMs = (DWORD)g_rWindowMs.load(), cooldownMs = (DWORD)g_cooldownMs.load();
        bool teleported = lastTeleport && (now - lastTeleport) <= matchMs;
        bool soruSound = lastSoruSound && (now - lastSoruSound) <= matchMs;
        DWORD lastRPress = g_lastRPress.load();
        LONG rDiff = (LONG)(now - lastRPress);
        DWORD rAge = rDiff > 0 ? (DWORD)rDiff : 0;
        const DWORD effCooldownMs = lastSoundV4 ? std::min<DWORD>(cooldownMs, V4_COOLDOWN_MAX_MS) : cooldownMs;
        bool cooldownOk = (now - lastTrigger) > effCooldownMs;
        DBG("  [DBG TryFire] teleported=" << teleported << " soruSound=" << soruSound
            << " rAge=" << rAge << "ms (max " << rWindowMs << ") cooldownOk=" << cooldownOk << "\n");
        if (!(teleported && soruSound && lastRPress && rAge <= rWindowMs && cooldownOk))
            return;

        LONG soundGap = (LONG)(lastSoruSound - lastTeleport);
        Fire(now, soundGap, "R hace " + std::to_string(rAge) + "ms, sonido Soru " + std::to_string(soundGap) + "ms despues del teleport");
    };

    auto TryFireAttr = [&](DWORD now) {
        const DWORD cooldownMs = (DWORD)g_cooldownMs.load();
        if ((now - lastTrigger) <= std::max<DWORD>(cooldownMs, ATTR_AFTER_FIRE_MS)) return;
        Fire(now, 0, "atributo LastSoru");
    };

    auto OnSoruSound = [&](uint64_t part, SoruSound kind, float x, float y, float z, DWORD now, bool allowNoPos) {
        if (soundIgnoreUntil && (LONG)(now - soundIgnoreUntil) < 0)
            return;
        float px, py, pz;
        if (GetInstancePosition(att.hProcess, part, px, py, pz)) {
            if (!NearMe(px, py, pz, x, y, z)) return;
        } else if (!allowNoPos) {
            return;
        }
        DBG("[DBG] sonido Soru cerca tuyo (" << (kind == SOUND_V4 ? "V4 DodgeQuick" : "Soru") << ")\n");
        lastSoruSound = now;
        lastSoundV4 = (kind == SOUND_V4);
        TryFire(now);
    };

    while (true) {
        if (WaitForSingleObject(att.hProcess, 0) != WAIT_TIMEOUT)
            Reattach(L"Roblox closed", true);

        DWORD now = GetTickCount();

        float x = 0, y = 0, z = 0;
        if (GetMyPosition(att.hProcess, att.players, cc, x, y, z)) {
            posFailSince = 0;

            if (cc.character != lastCharacter) {
                history.clear();
                lastCharacter = cc.character;
                attr.character = cc.character;
                attr.wrapper = 0;
                attr.baseline = false;
                attr.present = false;
            }

            if (g_useAttrOn.load()) {
                bool attrFired = false;
                attrActive = PollSoruAttr(att.hProcess, attr, now, attrFired) && attr.layout.ok;
                if (attrFired) TryFireAttr(now);
            } else {
                attrActive = false;
                attr.wrapper = 0;
                attr.baseline = false;
                attr.present = false;
            }
            if (attrActive != attrReported) {
                attrReported = attrActive;
                SetStatus(std::wstring(L"Connected (") + (att.version.empty() ? std::wstring(L"unknown version") : att.version) +
                          (attrActive ? L", LastSoru)" : L")"));
            }

            if (!history.empty()) {
                const PosSample& last = history.back();
                double jump = Dist3(x, y, z, last.x, last.y, last.z);
                if (jump >= TELEPORT_JUMP_MIN) {
                    DBG("[DBG] salto de posicion: " << jump << " studs\n");
                    lastTeleport = now;
                    TryFire(now);
                }
            }

            history.push_back({ x, y, z, now });
            while (!history.empty() && (now - history.front().t) > HISTORY_MS) history.pop_front();

            for (auto& root : att.roots) {
                bool container = root.label == "Sounds" || root.label == "InteractiveEffects";
                for (uint64_t c : GetNewChildrenTail(att.hProcess, root)) {
                    std::string nm = ReadName(att.hProcess, c);
                    DBG("[DBG] nuevo hijo en '" << root.label << "': '" << nm << "' (0x" << std::hex << c << std::dec << ")\n");

                    if (nm == "ProxySound")
                        pendingProxySounds.push_back({ c, now });
                    else if (nm == "Soru")
                        OnSoruSound(c, SOUND_SORU, x, y, z, now, container);
                }
            }

            if (!pendingProxySounds.empty()) {
                std::vector<std::pair<uint64_t, DWORD>> stillPending;
                for (auto& pe : pendingProxySounds) {
                    if (SoruSound kind = FindSoruSound(att.hProcess, pe.first)) {
                        OnSoruSound(pe.first, kind, x, y, z, now, true);
                    } else if (now - pe.second <= PENDING_TIMEOUT_MS) {
                        stillPending.push_back(pe);
                    }
                }
                pendingProxySounds = std::move(stillPending);
            }
        } else {
            if (posFailSince == 0) posFailSince = now;
            else if (now - posFailSince > STALE_REATTACH_MS)
                Reattach(L"Lost your position (server change?)", false);
        }

        DWORD rPress = g_lastRPress.load();
        DWORD rWindow = (DWORD)g_rWindowMs.load();
        DWORD match = (DWORD)g_matchMs.load();
        bool armed = (rPress && (DWORD)(now - rPress) <= rWindow)
            || (lastTeleport && (DWORD)(now - lastTeleport) <= match)
            || (lastSoruSound && (DWORD)(now - lastSoruSound) <= match)
            || !pendingProxySounds.empty();
        std::this_thread::sleep_for(std::chrono::milliseconds(armed ? POLL_ARMED_MS : POLL_IDLE_MS));
    }
}

constexpr UINT_PTR TIMER_UPDATE_RETRY = 3;

static void TryApplyUpdate() {
    const UpdateStatus update = ReadUpdateStatus();
    if (!UpdateReady(update.phase)) return;
    DWORD pid = g_robloxPid.load();
    if (pid && RobloxIsForeground(pid)) {
        SetUpdateStatus(UpdatePhase::Waiting, L"Update ready. It installs when you switch out of Roblox.");
        SetTimer(g_mainHwnd, TIMER_UPDATE_RETRY, 15000, nullptr);
        return;
    }
    if (g_kbHwnd && KbHasUnsavedSettings()) {
        SetUpdateStatus(UpdatePhase::Waiting, L"Update ready. Save or cancel your settings to install.");
        SetTimer(g_mainHwnd, TIMER_UPDATE_RETRY, 15000, nullptr);
        return;
    }
    KillTimer(g_mainHwnd, TIMER_UPDATE_RETRY);
    SetUpdateStatus(UpdatePhase::Installing, L"Installing the update. MetaSoru will restart.");
    std::wstring self = SelfPath(), err;
    if (self.empty() || !SwapInUpdate(self, err)) {
        if (!self.empty()) DeleteFileW((self + L".new").c_str());
        SetUpdateStatus(UpdatePhase::Failed, L"Update failed (" + (err.empty() ? std::wstring(L"can't locate MetaSoru.exe") : err) + L").");
        return;
    }
    std::wstring cmd = L"\"" + self + L"\" --updated";
    if (update.manual) cmd += L" --show-update-result";
    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(self.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        DestroyWindow(g_mainHwnd);
    } else {
        SetUpdateStatus(UpdatePhase::RestartRequired, L"Update installed. Close and reopen MetaSoru to finish.");
    }
}

static bool g_startupUpdated = false;

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SYSCOMMAND:
        if ((wp & 0xFFF0) == SC_MINIMIZE || (wp & 0xFFF0) == SC_RESTORE) {
            PostMessageW(hwnd, WM_APP_OPEN_SETTINGS, 0, 0);
            return 0;
        }
        break;
    case WM_APP_OPEN_SETTINGS:
        OpenKeybindDialog(false);
        return 0;
    case WM_APP_HOOK_READY:
        if (!wp) SetStatus(L"Keyboard hook failed: the mode key won't work", 2);
        else if (g_startupUpdated) ShowTip(std::wstring(L"MetaSoru updated\nv") + APP_VERSION, STATUS_TIP_MS * 2);
        else if (g_keyConfigured && g_opts.statusTip)
            ShowTip(L"MetaSoru running\n" + ModeKeyStatus() + (g_opts.modeSwitchEnabled ? L"\n" + CycleText() : L""), STATUS_TIP_MS);
        return 0;
    case WM_APP_TOGGLE_MACROS: {
        if ((DWORD)wp != g_macroToggleVk.load()) return 0;
        const bool paused = !g_macrosPaused.load();
        g_macrosPaused = paused;
        const unsigned change = ++g_pauseChange;
        if (paused) RequestMacroStop();
        else if (const DWORD hookId = g_hookThreadId.load(); hookId && g_resumeHeldRepeats.load())
            PostThreadMessageW(hookId, WM_HOOK_RESUME_HELD, change, lp);
        ShowMacroToggleFeedback(paused);
        if (g_kbHwnd) PostMessageW(g_kbHwnd, WM_APP_REFRESH, 0, 0);
        return 0;
    }
    case WM_APP_TOGGLE_TASKBAR:
        if ((DWORD)wp != g_hideVk.load()) return 0;
        g_taskbarHidden = !g_taskbarHidden;
        SyncTaskbar();
        if (g_opts.statusTip) ShowTip(g_taskbarHidden ? L"MetaSoru\nHidden from the taskbar" : L"MetaSoru\nShown in the taskbar", STATUS_TIP_MS);
        return 0;
    case WM_APP_CYCLE_MODE:
        if ((DWORD)wp == g_modeVk.load()) CycleMode();
        return 0;
    case WM_APP_STATUS:
        UpdateTray(NIM_MODIFY);
        if (wp == 2 || (wp && g_opts.statusTip)) ShowTip(L"MetaSoru\n" + GetStatus(), STATUS_TIP_MS);
        if (g_kbHwnd) PostMessageW(g_kbHwnd, WM_APP_REFRESH, 0, 0);
        return 0;
    case WM_APP_TRAY:
        if (LOWORD(lp) == WM_RBUTTONUP) {
            HMENU menu = CreatePopupMenu();
            AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, (L"MetaSoru " + std::wstring(APP_VERSION)).c_str());
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, ModeKeyStatus().c_str());
            HMENU modes = CreatePopupMenu();
            {
                char cur = g_mode.load();
                char letters[26];
                int n = AppendModes(letters, 26, g_modeMask.load());
                AppendMenuW(modes, MF_STRING | (cur == 0 ? MF_CHECKED : 0), IDM_MODE_BASE, L"OFF");
                for (int i = 0; i < n; i++) {
                    wchar_t label[2] = { (wchar_t)letters[i], 0 };
                    AppendMenuW(modes, MF_STRING | (cur == letters[i] ? MF_CHECKED : 0), IDM_MODE_BASE + 1 + i, label);
                }
            }
            AppendMenuW(menu, MF_POPUP, (UINT_PTR)modes, L"Set mode");
            AppendMenuW(menu, MF_STRING, IDM_CHANGE_KEY, L"Settings...");
            AppendMenuW(menu, MF_STRING | (g_opts.useAttr ? MF_CHECKED : 0), IDM_ATTR, L"LastSoru backup");
            AppendMenuW(menu, MF_STRING, IDM_UPDATE, L"Check for updates");
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(menu, MF_STRING, IDM_EXIT, L"Exit");
            POINT pt; GetCursorPos(&pt);
            SetForegroundWindow(hwnd);
            TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
            PostMessageW(hwnd, WM_NULL, 0, 0);
            DestroyMenu(menu);
        }
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == IDM_EXIT) DestroyWindow(hwnd);
        else if (LOWORD(wp) == IDM_CHANGE_KEY) OpenKeybindDialog(false);
        else if (LOWORD(wp) == IDM_UPDATE) {
            if (!g_kbHwnd) OpenKeybindDialog(false);
            if (g_kbHwnd) PostMessageW(g_kbHwnd, WM_APP_CHECK_UPDATE, 0, 0);
            else StartUpdateCheck();
        }
        else if (LOWORD(wp) == IDM_ATTR) {
            g_opts.useAttr = !g_opts.useAttr;
            g_useAttrOn.store(g_opts.useAttr);
            SaveSettings();
            ShowTip(g_opts.useAttr ? L"LastSoru backup on" : L"LastSoru backup off", STATUS_TIP_MS);
        }
        else if (LOWORD(wp) >= IDM_MODE_BASE && LOWORD(wp) <= IDM_MODE_BASE + 26) {
            int i = LOWORD(wp) - IDM_MODE_BASE;
            if (i == 0) AnnounceMode(0);
            else {
                char letters[26];
                int n = AppendModes(letters, 26, g_modeMask.load());
                if (i - 1 < n) AnnounceMode(letters[i - 1]);
            }
        }
        return 0;
    case WM_APP_FIRED:
        // The visible Stats tab refreshes on its own timer.
        return 0;
    case WM_APP_UPDATE_STATUS:
        if (g_kbHwnd) PostMessageW(g_kbHwnd, WM_APP_REFRESH, 0, 0);
        return 0;
    case WM_APP_UPDATE_READY:
        TryApplyUpdate();
        return 0;
    case WM_TIMER:
        if (wp == TIMER_HIDE_TIP) HideTip();
        else if (wp == TIMER_UPDATE_RETRY) TryApplyUpdate();
        return 0;
    case WM_DESTROY:
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        PostQuitMessage(0);
        return 0;
    }
    if (g_taskbarCreatedMsg && msg == g_taskbarCreatedMsg) {
        UpdateTray(NIM_ADD);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void ReplaceOldInstance() {
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\SoruAutoX_SingleInstance");
    if (!mutex || GetLastError() != ERROR_ALREADY_EXISTS) return;
    if (HWND old = FindWindowW(L"SoruAutoXMain", nullptr)) PostMessageW(old, WM_CLOSE, 0, 0);
    WaitForSingleObject(mutex, 3000);
}

static void MacroBegin(WPARAM start, HWND window, bool takeOver = false) {
    const int index = (int)(start & REPEAT_INDEX_MASK);
    const unsigned generation = (unsigned)(start >> REPEAT_INDEX_BITS);
    if (index >= MACRO_COUNT || generation != g_repeatGeneration.load() || !MacroEnabled(index) || MacroModifiersDown()) return;
    HeldMacro& state = g_heldMacros[index];
    if (state.held) return;
    const DWORD vk = MACRO_KEYS[index].vk;
    if (window != MacroForeground() || !MacroTargetOk(vk, window)) return;
    if (vk == VK_LBUTTON && !CursorOverMacroTarget(window)) return;
    if (takeOver) {
        if (!g_resumeHeldRepeats.load() || !g_macroSwallow[index].load() || !MacroInRoblox(window)) return;
        INPUT release = MacroInput(vk, true);
        if (MacroSend(1, &release) != 1) return;
    }
    state = {};
    state.held = true;
    state.take = true;
    state.window = window;
    state.generation = generation;
    if (SangUsesRepeatKey(vk)) state.nextEdge = g_sang.next;
    else if (MacroClock::now() < g_nextRepeatTap) state.nextEdge = MacroClock::now();
    else if (!SendMacroStep(state, vk)) {
        state = {};
        return;
    }
    ScheduleNextMacroTick();
}
static void MacroEnd(int index) {
    if (index < 0 || index >= MACRO_COUNT) return;
    StopMacro(g_heldMacros[index], MACRO_KEYS[index].vk);
    g_heldMacros[index] = {};
}
static void MacroHaltVk(DWORD vk) {
    for (int i = 0; i < MACRO_COUNT; ++i) {
        if (MACRO_KEYS[i].vk != vk) continue;
        g_macroSwallow[i].store(0);
        MacroEnd(i);
    }
}
static DWORD WINAPI MacroThreadProc(LPVOID) {
    g_macroThreadId = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    MSG warm{};
    PeekMessageW(&warm, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    g_macroTimer = CreateMacroTimer();
    if (g_macroReady) SetEvent(g_macroReady);
    for (;;) {
        DWORD r = MsgWaitForMultipleObjectsEx(g_macroTimer ? 1 : 0, g_macroTimer ? &g_macroTimer : nullptr,
            INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        if (g_macroTimer && r == WAIT_OBJECT_0) TickMacros();
        MSG msg;
        bool quit = false;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { quit = true; break; }
            if (msg.message == WM_MACRO_DOWN || msg.message == WM_MACRO_TAKEOVER)
                MacroBegin(msg.wParam, (HWND)msg.lParam, msg.message == WM_MACRO_TAKEOVER);
            else if (msg.message == WM_MACRO_UP) MacroEnd((int)msg.wParam);
            else if (msg.message == WM_MACRO_HALT) MacroHaltVk((DWORD)msg.wParam);
            else if (msg.message == WM_MACRO_FX || msg.message == WM_MACRO_SANG)
                QueueSequence(msg.message == WM_MACRO_SANG, (DWORD)msg.wParam, (HWND)msg.lParam);
            else if (msg.message == WM_HOOK_STOP) StopMacroRepeats();
            else {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        if (quit) break;
    }
    StopMacroRepeats();
    if (g_macroTimer) { CloseHandle(g_macroTimer); g_macroTimer = nullptr; }
    return 0;
}

static DWORD WINAPI HookThreadProc(LPVOID) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    MSG warm{};
    PeekMessageW(&warm, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    g_hookThreadId.store(GetCurrentThreadId());
    g_macroReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_macroThread = CreateThread(nullptr, 0, MacroThreadProc, nullptr, 0, nullptr);
    if (g_macroThread) WaitForSingleObject(g_macroReady, 5000);
    g_macroAsync.store(g_macroThreadId != 0);
    HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, KeyboardHook, g_hookInst, 0);
    PostMessageW(g_mainHwnd, WM_APP_HOOK_READY, hook != nullptr, 0);
    g_mouseHook = SetWindowsHookExW(WH_MOUSE_LL, MouseHook, g_hookInst, 0);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_HOOK_RESUME_HELD && !msg.hwnd) {
            ResumeHeldRepeats((unsigned)msg.wParam, (HWND)msg.lParam);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    g_macroAsync.store(false);
    if (g_macroThreadId) PostThreadMessageW(g_macroThreadId, WM_QUIT, 0, 0);
    if (g_macroThread) {
        WaitForSingleObject(g_macroThread, 3000);
        CloseHandle(g_macroThread);
        g_macroThread = nullptr;
    }
    if (g_macroReady) { CloseHandle(g_macroReady); g_macroReady = nullptr; }
    if (hook) UnhookWindowsHookEx(hook);
    if (g_mouseHook) { UnhookWindowsHookEx(g_mouseHook); g_mouseHook = nullptr; }
    return 0;
}

#include "license_client.h"

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR cmdLine, int) {
    if (cmdLine && wcsstr(cmdLine, L"--macro-self-test")) ExitProcess((UINT)RunMacroSelfTest());
    g_startupUpdated = cmdLine && wcsstr(cmdLine, L"--updated") != nullptr;
    SetProcessDPIAware();
    ReplaceOldInstance();
    if (!license::Require(hInst)) return 0;
    CleanPreviousUpdateFiles();
    if (g_startupUpdated) SetUpdateStatus(UpdatePhase::Updated, std::wstring(L"Updated to v") + APP_VERSION + L".");

    if constexpr (VERBOSE) {
        AllocConsole();
        FILE* f = nullptr;
        freopen_s(&f, "CONOUT$", "w", stdout);
    }

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_WIN95_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"SoruAutoXMain";
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_MEOW));
    RegisterClassW(&wc);
    g_mainHwnd = CreateWindowExW(WS_EX_APPWINDOW, L"SoruAutoXMain", L"MetaSoru", WS_POPUP | WS_MINIMIZEBOX,
        -32000, -32000, 1, 1, nullptr, nullptr, hInst, nullptr);
    {
        HICON iconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_MEOW), IMAGE_ICON,
            GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0);
        HICON iconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_MEOW), IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
        if (iconBig) SendMessageW(g_mainHwnd, WM_SETICON, ICON_BIG, (LPARAM)iconBig);
        if (iconSm) SendMessageW(g_mainHwnd, WM_SETICON, ICON_SMALL, (LPARAM)iconSm);
        SyncTaskbar();
    }

    g_keyConfigured = LoadSettings();
    if (!g_mode.load()) g_mode.store(FirstMode(g_modeMask.load()));
    ResetStats();
    const bool showUpdateResult = g_startupUpdated && wcsstr(cmdLine, L"--show-update-result");
    OpenKeybindDialog(!g_keyConfigured, showUpdateResult ? 3 : 0);

    g_taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");
    InitTooltip();
    AddTrayIcon();
    IndicatorSet(g_opts.indicator, g_mode.load(), g_opts.accent);
    if (g_modeSwitchEnabled.load() && g_modeVk.load() == VK_CAPITAL) ForceCapsLockOff();
    g_soruScan = MapVirtualKeyW(SORU_VK, MAPVK_VK_TO_VSC);
    g_hookInst = hInst;
    HANDLE hookThread = CreateThread(nullptr, 0, HookThreadProc, nullptr, 0, nullptr);
    if (!hookThread) PostMessageW(g_mainHwnd, WM_APP_HOOK_READY, FALSE, 0);

    std::thread(DetectionLoop).detach();
    std::thread(UpdateLoop).detach();

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (const DWORD id = g_hookThreadId.load()) PostThreadMessageW(id, WM_QUIT, 0, 0);
    if (hookThread) {
        WaitForSingleObject(hookThread, 3000);
        CloseHandle(hookThread);
    }
    ExitProcess(0);
}
