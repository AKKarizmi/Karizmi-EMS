// SPDX-License-Identifier: GPL-3.0-or-later
#include "signing_keys.h"
#include "keygen_resources.h"

#include <windows.h>
#include <shobjidl.h>
#include <botan/secmem.h>
#include <memory>

#ifdef _MSC_VER
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

namespace {
constexpr COLORREF Background = RGB(248, 246, 251);
constexpr COLORREF Text = RGB(38, 29, 48);
constexpr COLORREF Brand = RGB(92, 44, 125);

struct Dialog {
    std::filesystem::path destination;
    HBRUSH background = CreateSolidBrush(Background);
    HFONT heading = nullptr;

    ~Dialog() {
        if (heading) DeleteObject(heading);
        if (background) DeleteObject(background);
    }
};

struct ReleasePicker {
    void operator()(IFileOpenDialog* picker) const { picker->Release(); }
};

void browse(HWND window, Dialog& dialog) {
    IFileOpenDialog* raw = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&raw))))
        throw std::runtime_error("Could not open the folder picker.");
    std::unique_ptr<IFileOpenDialog, ReleasePicker> picker(raw);
    if (FAILED(picker->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST)) ||
        FAILED(picker->SetTitle(L"Choose a private key output folder")))
        throw std::runtime_error("Could not configure the folder picker.");
    const HRESULT result = picker->Show(window);
    if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return;
    if (FAILED(result)) throw std::runtime_error("Could not select the output folder.");

    IShellItem* item = nullptr;
    if (FAILED(picker->GetResult(&item))) throw std::runtime_error("Could not read the selected folder.");
    PWSTR path = nullptr;
    const HRESULT pathResult = item->GetDisplayName(SIGDN_FILESYSPATH, &path);
    item->Release();
    if (FAILED(pathResult)) throw std::runtime_error("Could not read the selected folder path.");
    const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> selected(path, CoTaskMemFree);
    dialog.destination = selected.get();
    SetDlgItemTextW(window, IDC_FOLDER, dialog.destination.c_str());
    SetFocus(GetDlgItem(window, IDC_PASSPHRASE));
}

Botan::secure_vector<uint8_t> readPassphrase(HWND window, int field) {
    Botan::secure_vector<wchar_t> input(257);
    const int length = GetDlgItemTextW(window, field, input.data(), static_cast<int>(input.size()));
    Botan::secure_vector<uint8_t> result;
    result.reserve(length);
    for (int index = 0; index < length; ++index) {
        if (input[index] < 32 || input[index] >= 127)
            throw std::runtime_error("Use printable ASCII characters in the passphrase.");
        result.push_back(static_cast<uint8_t>(input[index]));
    }
    return result;
}

void generate(HWND window, const Dialog& dialog) {
    if (dialog.destination.empty()) throw std::runtime_error("Choose an output folder.");
    SetDlgItemTextW(window, IDC_STATUS, L"Generating keys...");
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    const auto previousCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    try {
        const auto passphrase = readPassphrase(window, IDC_PASSPHRASE);
        const auto confirmation = readPassphrase(window, IDC_CONFIRMATION);
        karizmi::generateSigningKeys(dialog.destination / L"private-signing.pem",
                                     dialog.destination / L"public-verification.hex",
                                     passphrase, confirmation);
        SetDlgItemTextW(window, IDC_STATUS,
            L"Saved private-signing.pem and public-verification.hex in the selected folder.");
    } catch (...) {
        SetDlgItemTextW(window, IDC_STATUS, L"Key generation did not complete.");
        SetCursor(previousCursor);
        throw;
    }
    SetCursor(previousCursor);
    SetDlgItemTextW(window, IDC_PASSPHRASE, L"");
    SetDlgItemTextW(window, IDC_CONFIRMATION, L"");
}

INT_PTR CALLBACK dialogProc(HWND window, UINT message, WPARAM w, LPARAM l) {
    auto* dialog = reinterpret_cast<Dialog*>(GetWindowLongPtrW(window, DWLP_USER));
    switch (message) {
    case WM_INITDIALOG: {
        dialog = reinterpret_cast<Dialog*>(l);
        SetWindowLongPtrW(window, DWLP_USER, l);
        const auto instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window, GWLP_HINSTANCE));
        const auto icon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_KARIZMI));
        SendMessageW(window, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
        SendMessageW(window, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
        dialog->heading = CreateFontW(-MulDiv(16, GetDpiForWindow(window), 72), 0, 0, 0,
            FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        if (dialog->heading)
            SendDlgItemMessageW(window, IDC_HEADING, WM_SETFONT, reinterpret_cast<WPARAM>(dialog->heading), TRUE);
        SendDlgItemMessageW(window, IDC_PASSPHRASE, EM_SETLIMITTEXT, 256, 0);
        SendDlgItemMessageW(window, IDC_CONFIRMATION, EM_SETLIMITTEXT, 256, 0);
        SetFocus(GetDlgItem(window, IDC_BROWSE));
        return FALSE;
    }
    case WM_CTLCOLORDLG:
        return dialog ? reinterpret_cast<INT_PTR>(dialog->background) : FALSE;
    case WM_CTLCOLORSTATIC: {
        if (!dialog) return FALSE;
        const auto dc = reinterpret_cast<HDC>(w);
        SetBkColor(dc, Background);
        SetTextColor(dc, GetDlgCtrlID(reinterpret_cast<HWND>(l)) == IDC_HEADING ? Brand : Text);
        return reinterpret_cast<INT_PTR>(dialog->background);
    }
    case WM_CLOSE:
        EndDialog(window, 0);
        return TRUE;
    case WM_COMMAND:
        try {
            switch (LOWORD(w)) {
            case IDCANCEL: EndDialog(window, 0); return TRUE;
            case IDC_BROWSE: browse(window, *dialog); return TRUE;
            case IDOK: generate(window, *dialog); return TRUE;
            }
        } catch (const std::exception& error) {
            MessageBoxA(window, error.what(), "Karizmi EMS Key Generator", MB_OK | MB_ICONERROR);
            return TRUE;
        }
        break;
    }
    return FALSE;
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
        MessageBoxW(nullptr, L"Could not initialize the folder picker.", L"Karizmi EMS Key Generator", MB_OK | MB_ICONERROR);
        return 1;
    }
    Dialog dialog;
    const auto result = DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_KEYGEN), nullptr, dialogProc,
                                        reinterpret_cast<LPARAM>(&dialog));
    CoUninitialize();
    if (result == -1) {
        MessageBoxW(nullptr, L"Could not open the key generator.", L"Karizmi EMS Key Generator", MB_OK | MB_ICONERROR);
        return 1;
    }
    return 0;
}
