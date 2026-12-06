#pragma once

namespace license {
constexpr auto Host = L"metabf.duckdns.org";
constexpr auto Route = L"/metasoru/api/v1/activate";
constexpr auto PublicPoint = "c382706755dbb641b3289c7606e18915162787e183237ccb7b05532a1249049b3b267"
                             "945d0d54ac8699110a56d1e0cd46ada42a0dc23448810345ae85618283c";
constexpr UINT ActivationComplete = WM_APP + 24;

static std::string Device() {
    wchar_t machine[96]{};
    DWORD size = sizeof(machine);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Cryptography", L"MachineGuid",
        RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, machine, &size) != ERROR_SUCCESS || !machine[0]) return {};
    return Sha256Hex("MetaSoru device v1\n" + Narrow(machine));
}

static bool DecodeHex(std::string_view text, BYTE* bytes, size_t count) {
    if (text.size() != count * 2) return false;
    const auto digit = [](char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    };
    for (size_t i = 0; i < count; ++i) {
        const int hi = digit(text[i * 2]), lo = digit(text[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        bytes[i] = (BYTE)(hi * 16 + lo);
    }
    return true;
}

static bool Verify(const std::string& signature, const std::string& device, std::string_view publicPoint = PublicPoint) {
    struct PublicBlob { BCRYPT_ECCKEY_BLOB header; BYTE coordinates[64]; };
    PublicBlob blob{ { BCRYPT_ECDSA_PUBLIC_P256_MAGIC, 32 }, {} };
    BYTE signedBytes[64], digest[32];
    if (device.size() != 64 || !DecodeHex(signature, signedBytes, sizeof(signedBytes)) ||
        !DecodeHex(publicPoint, blob.coordinates, sizeof(blob.coordinates)) ||
        !DecodeHex(Sha256Hex("MetaSoru license v1\n" + device), digest, sizeof(digest))) return false;

    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_KEY_HANDLE pub = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) != 0) return false;
    const bool ok = BCryptImportKeyPair(alg, nullptr, BCRYPT_ECCPUBLIC_BLOB, &pub,
        reinterpret_cast<PUCHAR>(&blob), sizeof(blob), 0) == 0 &&
        BCryptVerifySignature(pub, nullptr, digest, sizeof(digest), signedBytes, sizeof(signedBytes), 0) == 0;
    if (pub) BCryptDestroyKey(pub);
    BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}

static std::string ReadReceipt(const std::wstring& path) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};
    char receipt[129];
    DWORD length = 0;
    const bool ok = ReadFile(file, receipt, sizeof(receipt), &length, nullptr) && length == 128;
    CloseHandle(file);
    return ok ? std::string(receipt, length) : std::string();
}

static bool SaveReceipt(const std::wstring& path, const std::string& signature) {
    const std::wstring temp = path + L".tmp";
    SHCreateDirectoryExW(nullptr, path.substr(0, path.find_last_of(L'\\')).c_str(), nullptr);
    if (!StageFile(temp, signature)) return false;
    if (MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temp.c_str());
    return false;
}

struct CloseHttp { void operator()(void* handle) const { WinHttpCloseHandle(handle); } };
using HttpHandle = std::unique_ptr<void, CloseHttp>;

static std::wstring Activate(const std::string& key, const std::string& device, const std::wstring& receipt) {
    const auto unavailable = L"Could not reach the activation server. Try again.";
    auto body = json({ {"key", key}, {"device", device} }).dump();
    const HttpHandle session(WinHttpOpen(L"MetaSoru activation/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session) return unavailable;
    WinHttpSetTimeouts(session.get(), 4000, 4000, 4000, 6000);
    const HttpHandle connection(WinHttpConnect(session.get(), Host, INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection) return unavailable;
    const HttpHandle request(WinHttpOpenRequest(connection.get(), L"POST", Route, nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (!request) return unavailable;
    DWORD disabled = WINHTTP_DISABLE_REDIRECTS;
    if (!WinHttpSetOption(request.get(), WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof(disabled)) ||
        !WinHttpSendRequest(request.get(), L"Content-Type: application/json\r\n", (DWORD)-1, body.data(),
            (DWORD)body.size(), (DWORD)body.size(), 0) || !WinHttpReceiveResponse(request.get(), nullptr)) return unavailable;

    DWORD status = 0, statusSize = sizeof(status);
    if (!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX)) return unavailable;
    if (status == 409) return L"This key is already activated on another PC.";
    if (status == 403) return L"This key is invalid. Check it and try again.";
    if (status != 200) return unavailable;

    std::string response;
    char chunk[512];
    for (;;) {
        DWORD read = 0;
        if (!WinHttpReadData(request.get(), chunk, sizeof(chunk), &read)) return unavailable;
        if (!read) break;
        if (response.size() + read > 1024) return L"The server returned an invalid activation.";
        response.append(chunk, read);
    }
    const auto reply = json::parse(response, nullptr, false);
    const std::string signature = reply.is_object() ? JsonStr(reply, "signature") : std::string();
    if (!Verify(signature, device)) return L"The server returned an invalid activation.";
    if (!SaveReceipt(receipt, signature)) return L"Could not save your activation on this PC. Try again.";
    return {};
}

struct DialogState {
    std::string device;
    std::wstring receipt;
    std::wstring error;
    std::thread worker;
    HFONT headingFont = nullptr;
    HICON icon = nullptr;
    HBRUSH background = nullptr;
    HBRUSH field = nullptr;
};

constexpr COLORREF Background = RGB(15, 15, 15);
constexpr COLORREF Field = RGB(29, 29, 29);
constexpr COLORREF Foreground = RGB(245, 245, 245);
constexpr COLORREF Secondary = RGB(178, 178, 178);
constexpr COLORREF Border = RGB(73, 73, 73);

static void DrawActivationButton(const DRAWITEMSTRUCT& button) {
    HDC dc = button.hDC;
    const RECT& bounds = button.rcItem;
    const auto flags = button.itemState;
    const bool primary = button.CtlID == IDOK;
    const bool disabled = (flags & ODS_DISABLED) != 0;
    const bool pressed = (flags & ODS_SELECTED) != 0;
    SetDCBrushColor(dc, primary && !disabled ? (pressed ? RGB(205, 205, 205) : Foreground)
                                             : (pressed ? Field : Background));
    FillRect(dc, &bounds, (HBRUSH)GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, !disabled && (flags & ODS_FOCUS) ? Secondary : Border);
    FrameRect(dc, &bounds, (HBRUSH)GetStockObject(DC_BRUSH));

    wchar_t text[32]{};
    GetWindowTextW(button.hwndItem, text, _countof(text));
    RECT label = bounds;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, disabled ? RGB(135, 135, 135) : (primary ? Background : Foreground));
    DrawTextW(dc, text, -1, &label, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (!disabled && (flags & ODS_FOCUS) && !(flags & ODS_NOFOCUSRECT)) {
        InflateRect(&label, -3, -3);
        DrawFocusRect(dc, &label);
    }
}

static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        SetWindowLongPtrW(hwnd, DWLP_USER, lp);
        auto& state = *reinterpret_cast<DialogState*>(lp);
        const BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
        DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &Background, sizeof(Background));
        DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR, &Foreground, sizeof(Foreground));
        state.background = CreateSolidBrush(Background);
        state.field = CreateSolidBrush(Field);

        RECT fontSize{ 0, 0, 0, 20 };
        MapDialogRect(hwnd, &fontSize);
        state.headingFont = CreateFontW(-fontSize.bottom, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        if (state.headingFont) SendDlgItemMessageW(hwnd, IDC_LICENSE_HEADING, WM_SETFONT, (WPARAM)state.headingFont, FALSE);
        RECT eye{ 0, 0, 20, 15 };
        MapDialogRect(hwnd, &eye);
        state.icon = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_MEOW),
            IMAGE_ICON, eye.right, eye.bottom, 0);
        SendDlgItemMessageW(hwnd, IDC_LICENSE_KEY, EM_SETLIMITTEXT, 64, 0);
        SendMessageW(hwnd, DM_SETDEFID, IDOK, 0);
        return TRUE;
    }
    auto* state = reinterpret_cast<DialogState*>(GetWindowLongPtrW(hwnd, DWLP_USER));
    if (!state) return FALSE;
    switch (msg) {
    case WM_CTLCOLORDLG:
        return (INT_PTR)state->background;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        const int id = GetDlgCtrlID((HWND)lp);
        if (id == IDC_LICENSE_KEY) {
            SetBkColor(dc, Field);
            SetTextColor(dc, Foreground);
            return (INT_PTR)state->field;
        }
        SetBkColor(dc, Background);
        SetTextColor(dc, id == IDC_LICENSE_HEADING || id == IDC_LICENSE_STATUS ? Foreground : Secondary);
        return (INT_PTR)state->background;
    }
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(hwnd, &paint);
        RECT input{ 21, 122, 297, 145 }, divider{ 21, 33, 297, 34 }, eye{ 21, 8, 41, 26 };
        MapDialogRect(hwnd, &input);
        MapDialogRect(hwnd, &divider);
        MapDialogRect(hwnd, &eye);
        FillRect(dc, &input, state->field);
        SetDCBrushColor(dc, Border);
        FrameRect(dc, &input, (HBRUSH)GetStockObject(DC_BRUSH));
        FillRect(dc, &divider, (HBRUSH)GetStockObject(DC_BRUSH));
        if (state->icon) DrawIconEx(dc, eye.left, eye.top, state->icon, eye.right - eye.left, eye.bottom - eye.top,
            0, nullptr, DI_NORMAL);
        EndPaint(hwnd, &paint);
        return TRUE;
    }
    case WM_DRAWITEM:
        if (wp != IDOK && wp != IDCANCEL) return FALSE;
        DrawActivationButton(*reinterpret_cast<const DRAWITEMSTRUCT*>(lp));
        return TRUE;
    case WM_NCDESTROY:
        if (state->headingFont) DeleteObject(state->headingFont);
        if (state->background) DeleteObject(state->background);
        if (state->field) DeleteObject(state->field);
        if (state->icon) DestroyIcon(state->icon);
        SetWindowLongPtrW(hwnd, DWLP_USER, 0);
        return FALSE;
    }
    if (msg == ActivationComplete) {
        state->worker.join();
        if (state->error.empty()) { EndDialog(hwnd, IDOK); return TRUE; }
        SetDlgItemTextW(hwnd, IDC_LICENSE_STATUS, state->error.c_str());
        for (int id : {IDOK, IDCANCEL, IDC_LICENSE_KEY}) EnableWindow(GetDlgItem(hwnd, id), TRUE);
        SetFocus(GetDlgItem(hwnd, IDC_LICENSE_KEY));
        return TRUE;
    }
    if (msg == WM_CLOSE || (msg == WM_COMMAND && LOWORD(wp) == IDCANCEL)) {
        if (!state->worker.joinable()) EndDialog(hwnd, IDCANCEL);
        return TRUE;
    }
    if (msg != WM_COMMAND || LOWORD(wp) != IDOK || state->worker.joinable()) return FALSE;
    wchar_t typed[65]{};
    GetDlgItemTextW(hwnd, IDC_LICENSE_KEY, typed, _countof(typed));
    std::string key = Narrow(TrimW(typed));
    for (char& c : key) if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    if (key.size() != 43 || key.rfind("MS-", 0) != 0 ||
        key.find_first_not_of("0123456789ABCDEF", 3) != std::string::npos) {
        SetDlgItemTextW(hwnd, IDC_LICENSE_STATUS, L"Enter the full key beginning with MS-.");
        return TRUE;
    }
    for (int id : {IDOK, IDCANCEL, IDC_LICENSE_KEY}) EnableWindow(GetDlgItem(hwnd, id), FALSE);
    SetDlgItemTextW(hwnd, IDC_LICENSE_STATUS, L"Activating this PC...");
    state->worker = std::thread([hwnd, state, key = std::move(key)] {
        try { state->error = Activate(key, state->device, state->receipt); }
        catch (const std::exception&) { state->error = L"Activation failed. Try again."; }
        PostMessageW(hwnd, ActivationComplete, 0, 0);
    });
    return TRUE;
}

static bool Require(HINSTANCE instance) {
    DialogState state;
    state.device = Device();
    const std::wstring dir = GetCacheDir();
    if (state.device.empty() || dir.empty()) {
        MessageBoxW(nullptr, L"MetaSoru could not identify this Windows installation or locate its settings folder.",
            L"MetaSoru activation", MB_OK | MB_ICONERROR);
        return false;
    }
    state.receipt = dir + L"\\license-v1.sig";
    if (Verify(ReadReceipt(state.receipt), state.device)) return true;
    const INT_PTR result = DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_METASORU_LICENSE), nullptr,
        DialogProc, reinterpret_cast<LPARAM>(&state));
    if (state.worker.joinable()) state.worker.join();
    return result == IDOK;
}
}
