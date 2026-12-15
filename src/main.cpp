#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <cwctype>

namespace {
constexpr wchar_t kClassName[] = L"XYRONITE.MainWindow";
constexpr wchar_t kTitle[] = L"XYRONITE";
enum : int { kCatalog = 100, kOutfit = 101, kName = 102, kAdd = 103, kRemove = 104, kSave = 105, kLoad = 106, kLaunch = 107, kStatus = 108, kSearch = 109, kImport = 110 };


struct Item { std::wstring category; std::wstring name; };
std::vector<Item> g_catalog = {
    {L"Outfit", L"Demo Outfit — Vanguard"},
    {L"Back Bling", L"Demo Back Bling — Signal Pack"},
    {L"Pickaxe", L"Demo Pickaxe — Pulse Tool"},
    {L"Emote", L"Demo Emote — Victory Move"}
};
std::vector<int> g_selected;
HWND g_catalogBox{}, g_outfitBox{}, g_nameEdit{}, g_searchEdit{}, g_status{};
std::vector<int> g_visibleIndices;
HFONT g_font{};

std::filesystem::path DataDirectory() {
    PWSTR raw = nullptr;
    std::filesystem::path path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &raw)) && raw) {
        path = std::filesystem::path(raw) / L"XYRONITE";
        CoTaskMemFree(raw);
        std::error_code ec;
        std::filesystem::create_directories(path, ec);
    }
    return path;
}
std::filesystem::path PresetFile() { return DataDirectory() / L"presets.txt"; }

void Status(const std::wstring& text) { if (g_status) SetWindowTextW(g_status, text.c_str()); }
void RefreshOutfit() {
    SendMessageW(g_outfitBox, LB_RESETCONTENT, 0, 0);
    for (int index : g_selected) {
        if (index >= 0 && index < static_cast<int>(g_catalog.size()))
            SendMessageW(g_outfitBox, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(g_catalog[index].name.c_str()));
    }
}
void RefreshCatalog() {
    if (!g_catalogBox) return;
    wchar_t query[128]{};
    if (g_searchEdit) GetWindowTextW(g_searchEdit, query, 128);
    std::wstring needle(query);
    std::transform(needle.begin(), needle.end(), needle.begin(), towlower);
    g_visibleIndices.clear();
    SendMessageW(g_catalogBox, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < static_cast<int>(g_catalog.size()); ++i) {
        std::wstring haystack = g_catalog[i].category + L" " + g_catalog[i].name;
        std::transform(haystack.begin(), haystack.end(), haystack.begin(), towlower);
        if (!needle.empty() && haystack.find(needle) == std::wstring::npos) continue;
        const std::wstring label = g_catalog[i].category + L"  |  " + g_catalog[i].name;
        SendMessageW(g_catalogBox, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        g_visibleIndices.push_back(i);
    }
}
void SetFont(HWND control) { SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE); }
HWND MakeControl(HWND parent, const wchar_t* klass, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
    HWND control = CreateWindowExW(0, klass, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
        parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    SetFont(control);
    return control;
}
void AddSelected() {
    const LRESULT selected = SendMessageW(g_catalogBox, LB_GETCURSEL, 0, 0);
    if (selected == LB_ERR) { Status(L"Select an item in the library first."); return; }
    if (selected < 0 || selected >= static_cast<LRESULT>(g_visibleIndices.size())) return;
    const int index = g_visibleIndices[static_cast<size_t>(selected)];
    for (int existing : g_selected) {
        if (g_catalog[index].category == g_catalog[existing].category) {
            g_selected.erase(std::remove_if(g_selected.begin(), g_selected.end(), [&](int i) {
                return g_catalog[i].category == g_catalog[index].category;
            }), g_selected.end());
            break;
        }
    }
    g_selected.push_back(index);
    RefreshOutfit();
    Status(L"Added to your local preview.");
}
void RemoveSelected() {
    const LRESULT selected = SendMessageW(g_outfitBox, LB_GETCURSEL, 0, 0);
    if (selected == LB_ERR) { Status(L"Select an equipped item to remove."); return; }
    g_selected.erase(g_selected.begin() + selected);
    RefreshOutfit();
    Status(L"Removed from your local preview.");
}
void LoadSavedCatalogue() {
    const auto file = DataDirectory() / L"catalogue.csv";
    std::wifstream in(file);
    if (!in) return;
    std::wstring line;
    while (std::getline(in, line)) {
        if (line.empty() || line.rfind(L"category,", 0) == 0) continue;
        const size_t comma = line.find(L',');
        if (comma == std::wstring::npos) continue;
        const std::wstring category = line.substr(0, comma);
        const std::wstring name = line.substr(comma + 1);
        if (name.empty() || (category != L"Outfit" && category != L"Back Bling" &&
            category != L"Pickaxe" && category != L"Emote")) continue;
        const bool duplicate = std::any_of(g_catalog.begin(), g_catalog.end(), [&](const Item& item) {
            return item.category == category && item.name == name;
        });
        if (!duplicate) g_catalog.push_back({category, name});
    }
}
void ImportCatalogue() {
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = GetActiveWindow();
    dialog.lpstrFilter = L"CSV catalogue (*.csv)\\0*.csv\\0All files (*.*)\\0*.*\\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&dialog)) return;
    std::wifstream in(path);
    if (!in) { Status(L"Could not open that catalogue file."); return; }
    std::vector<Item> imported;
    std::wstring line;
    while (std::getline(in, line)) {
        if (line.empty() || line.rfind(L"category,", 0) == 0) continue;
        const size_t comma = line.find(L',');
        if (comma == std::wstring::npos) continue;
        std::wstring category = line.substr(0, comma);
        std::wstring name = line.substr(comma + 1);
        if (category.empty() || name.empty()) continue;
        if (category != L"Outfit" && category != L"Back Bling" &&
            category != L"Pickaxe" && category != L"Emote") continue;
        const bool duplicate = std::any_of(g_catalog.begin(), g_catalog.end(), [&](const Item& item) {
            return item.category == category && item.name == name;
        });
        if (!duplicate) imported.push_back({category, name});
    }
    if (imported.empty()) { Status(L"No new valid entries found. CSV columns: category,name"); return; }
    g_catalog.insert(g_catalog.end(), imported.begin(), imported.end());
    std::error_code copyError;
    std::filesystem::copy_file(path, DataDirectory() / L"catalogue.csv",
        std::filesystem::copy_options::overwrite_existing, copyError);
    RefreshCatalog();
    Status(std::to_wstring(imported.size()) + L" catalogue entries imported.");
}
void SavePreset() {
    wchar_t name[128]{};
    GetWindowTextW(g_nameEdit, name, 128);
    if (!name[0]) { Status(L"Enter a preset name before saving."); return; }
    const auto file = PresetFile();
    if (file.empty()) { Status(L"Could not access Local AppData."); return; }
    std::vector<std::vector<std::wstring>> blocks;
    {
        std::wifstream in(file);
        std::vector<std::wstring> current;
        std::wstring line;
        while (in && std::getline(in, line)) {
            if (line.rfind(L"P\t", 0) == 0 && !current.empty()) {
                blocks.push_back(std::move(current));
                current.clear();
            }
            current.push_back(line);
            if (line == L"E") { blocks.push_back(std::move(current)); current.clear(); }
        }
        if (!current.empty()) blocks.push_back(std::move(current));
    }
    std::wofstream out(file, std::ios::trunc);
    if (!out) { Status(L"Could not write the preset file."); return; }
    for (const auto& block : blocks) {
        if (!block.empty() && block.front() == L"P\t" + std::wstring(name)) continue;
        for (const auto& line : block) out << line << L"\n";
    }
    out << L"P\t" << name << L"\n";
    for (int index : g_selected)
        out << L"I\t" << g_catalog[index].category << L"\t" << g_catalog[index].name << L"\n";
    out << L"E\n";
    Status(L"Preset saved. Existing preset with this name was replaced.");
}
void LoadPreset() {
    const auto file = PresetFile();
    std::wifstream in(file);
    if (!in) { Status(L"No saved presets found on this PC yet."); return; }
    std::wstring line, requested;
    wchar_t name[128]{};
    GetWindowTextW(g_nameEdit, name, 128);
    requested = name;
    bool found = false, inside = false;
    std::vector<int> candidate;
    while (std::getline(in, line)) {
        if (line.rfind(L"P\t", 0) == 0) {
            if (inside && found) break;
            candidate.clear();
            inside = true;
            found = line.substr(2) == requested;
        } else if (inside && found && line.rfind(L"I\t", 0) == 0) {
            const size_t split = line.find(L'\t', 2);
            if (split != std::wstring::npos) {
                const std::wstring category = line.substr(2, split - 2);
                const std::wstring itemName = line.substr(split + 1);
                for (int i = 0; i < static_cast<int>(g_catalog.size()); ++i)
                    if (g_catalog[i].category == category && g_catalog[i].name == itemName)
                        candidate.push_back(i);
            } else {
                try {
                    int index = std::stoi(line.substr(2));
                    if (index >= 0 && index < static_cast<int>(g_catalog.size())) candidate.push_back(index);
                } catch (...) {}
            }
        } else if (inside && line == L"E" && found) break;
    }
    if (!found) { Status(L"Preset name not found. Enter its exact name."); return; }
    g_selected = std::move(candidate);
    RefreshOutfit();
    Status(L"Preset loaded into your local preview.");
}
LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        g_font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        MakeControl(window, L"STATIC", L"XYRONITE", 0, 28, 20, 400, 42, 1);
        MakeControl(window, L"STATIC", L"LOCAL COSMETIC LIBRARY  /  OUTFIT PRESETS", 0, 30, 61, 520, 25, 2);
        MakeControl(window, L"STATIC", L"LIBRARY", 0, 30, 108, 300, 24, 3);
        MakeControl(window, L"STATIC", L"YOUR OUTFIT PREVIEW", 0, 380, 108, 330, 24, 4);
        g_searchEdit = MakeControl(window, L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL, 30, 132, 320, 30, kSearch);
        SendMessageW(g_searchEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Search category or item..."));
        g_catalogBox = MakeControl(window, L"LISTBOX", L"", LBS_NOTIFY | WS_BORDER | WS_VSCROLL, 30, 170, 320, 186, kCatalog);
        g_outfitBox = MakeControl(window, L"LISTBOX", L"", LBS_NOTIFY | WS_BORDER | WS_VSCROLL, 380, 136, 330, 220, kOutfit);
        LoadSavedCatalogue();
        RefreshCatalog();
        MakeControl(window, L"BUTTON", L"Import CSV", BS_PUSHBUTTON, 190, 372, 120, 38, kImport);
        MakeControl(window, L"BUTTON", L"Add to outfit  →", BS_PUSHBUTTON, 30, 372, 150, 38, kAdd);
        MakeControl(window, L"BUTTON", L"Remove selected", BS_PUSHBUTTON, 380, 372, 155, 38, kRemove);
        MakeControl(window, L"STATIC", L"PRESET NAME", 0, 30, 438, 130, 24, 5);
        g_nameEdit = MakeControl(window, L"EDIT", L"My outfit", WS_BORDER | ES_AUTOHSCROLL, 30, 465, 270, 36, kName);
        MakeControl(window, L"BUTTON", L"Save preset", BS_PUSHBUTTON, 315, 465, 125, 36, kSave);
        MakeControl(window, L"BUTTON", L"Load preset", BS_PUSHBUTTON, 450, 465, 125, 36, kLoad);
        g_status = MakeControl(window, L"STATIC", L"Ready. Import a CSV with columns category,name to add your own catalogue.", 0, 30, 525, 700, 30, kStatus);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == kSearch && HIWORD(wParam) == EN_CHANGE) { RefreshCatalog(); return 0; }
        switch (LOWORD(wParam)) {
        case kAdd: AddSelected(); return 0;
        case kImport: ImportCatalogue(); return 0;
        case kRemove: RemoveSelected(); return 0;
        case kSave: SavePreset(); return 0;
        case kLoad: LoadPreset(); return 0;
        case kLaunch:
            Status(L"Fortnite launch integration is not configured. Use the official Epic launcher.");
            return 0;
        }
        break;
    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) return 1;
    HWND window = CreateWindowExW(0, kClassName, kTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 780, 640, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    ShowWindow(window, showCommand);
    UpdateWindow(window);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
