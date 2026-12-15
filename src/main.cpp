#include <windows.h>
#include <commctrl.h>
#include <string>

namespace {
constexpr wchar_t kWindowClass[] = L"XYRONITE.MainWindow";
constexpr wchar_t kWindowTitle[] = L"XYRONITE";
constexpr int kTitleId = 1001;
constexpr int kStatusId = 1002;
constexpr int kLockerId = 1003;
constexpr int kPresetsId = 1004;

HFONT g_uiFont = nullptr;

void SetFont(HWND control) {
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_uiFont), TRUE);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        g_uiFont = CreateFontW(
            -18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI"
        );

        HWND title = CreateWindowExW(
            0, L"STATIC", L"XYRONITE",
            WS_CHILD | WS_VISIBLE,
            32, 28, 420, 44,
            window, reinterpret_cast<HMENU>(kTitleId),
            GetModuleHandleW(nullptr), nullptr
        );
        SetFont(title);

        HWND subtitle = CreateWindowExW(
            0, L"STATIC",
            L"Cosmetic library  /  Outfit presets  /  Launcher",
            WS_CHILD | WS_VISIBLE,
            34, 76, 560, 28,
            window, nullptr, GetModuleHandleW(nullptr), nullptr
        );
        SetFont(subtitle);

        HWND locker = CreateWindowExW(
            0, L"BUTTON", L"Open cosmetic library",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            34, 132, 220, 42,
            window, reinterpret_cast<HMENU>(kLockerId),
            GetModuleHandleW(nullptr), nullptr
        );
        SetFont(locker);

        HWND presets = CreateWindowExW(
            0, L"BUTTON", L"Manage presets",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            270, 132, 180, 42,
            window, reinterpret_cast<HMENU>(kPresetsId),
            GetModuleHandleW(nullptr), nullptr
        );
        SetFont(presets);

        HWND status = CreateWindowExW(
            0, L"STATIC",
            L"Foundation build 0.1.0  |  Catalogue and preset modules are next.",
            WS_CHILD | WS_VISIBLE,
            34, 206, 650, 28,
            window, reinterpret_cast<HMENU>(kStatusId),
            GetModuleHandleW(nullptr), nullptr
        );
        SetFont(status);
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case kLockerId:
            MessageBoxW(
                window,
                L"The cosmetic library module is not connected yet.",
                L"XYRONITE",
                MB_OK | MB_ICONINFORMATION
            );
            return 0;
        case kPresetsId:
            MessageBoxW(
                window,
                L"The local preset manager is the next module to implement.",
                L"XYRONITE",
                MB_OK | MB_ICONINFORMATION
            );
            return 0;
        }
        break;

    case WM_DESTROY:
        if (g_uiFont) {
            DeleteObject(g_uiFont);
            g_uiFont = nullptr;
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&controls);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kWindowClass;

    if (!RegisterClassExW(&windowClass)) {
        MessageBoxW(nullptr, L"Could not register the XYRONITE window class.", kWindowTitle, MB_OK | MB_ICONERROR);
        return 1;
    }

    HWND window = CreateWindowExW(
        0, kWindowClass, kWindowTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 760, 360,
        nullptr, nullptr, instance, nullptr
    );

    if (!window) {
        MessageBoxW(nullptr, L"Could not create the XYRONITE window.", kWindowTitle, MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return static_cast<int>(message.wParam);
}
