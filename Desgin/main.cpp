#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")

#include <sstream>
#include <string>
#include <vector>

#include "command.h"

namespace {

enum ControlId {
    ID_FACTORY_COMBO = 101,
    ID_PRODUCE_BTN,
    ID_MARKET_COMBO,
    ID_RESTOCK_BTN,
    ID_EXPORT_COMBO,
    ID_EXPORT_BTN,
    ID_CLEAR_BTN
};

const char* kProductNames[4] = {"Broom", "Chair", "Table", "Wardrobe"};

struct AppState {
    Inventory* inventory = nullptr;
    RemoteControl remote;
    FactoryController controller;
    vector<Factory*> factories;

    int activeFactory = 0;
    bool international = false;
    int profit = 0;
    int woodPercent = 100;
    int stock[4] = {0, 0, 0, 0};

    HWND hwndStatus = nullptr;
    HWND hwndWoodBar = nullptr;
    HWND hwndStock = nullptr;
    HWND hwndFactoryCombo = nullptr;
    HWND hwndMarketCombo = nullptr;
    HWND hwndExportCombo = nullptr;
    HWND hwndLog = nullptr;
    HFONT hFont = nullptr;
};

AppState* gApp = nullptr;

template <typename Fn>
string captureCout(Fn&& fn) {
    ostringstream oss;
    streambuf* oldBuf = cout.rdbuf(oss.rdbuf());
    fn();
    cout.rdbuf(oldBuf);
    return oss.str();
}

string toCrlf(const string& s) {
    string out;
    out.reserve(s.size() + 16);
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\n' && (i == 0 || s[i - 1] != '\r')) {
            out += "\r\n";
        } else {
            out += s[i];
        }
    }
    return out;
}

void appendLog(const string& msg) {
    if (msg.empty() || !gApp || !gApp->hwndLog) return;
    string text = toCrlf(msg);
    if (text.back() != '\n') text += "\r\n";

    int len = GetWindowTextLengthA(gApp->hwndLog);
    SendMessageA(gApp->hwndLog, EM_SETSEL, len, len);
    SendMessageA(gApp->hwndLog, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
}

string runCommand(Command* cmd) {
    string out = captureCout([&]() {
        gApp->remote.setCommand(cmd);
        gApp->remote.buttonWasPressed();
    });
    delete cmd;
    return out;
}

void refreshUI() {
    string details = captureCout([&]() { gApp->inventory->showDetails(); });
    istringstream iss(details);
    string line;
    while (getline(iss, line)) {
        if (line.rfind("Profit: ", 0) == 0) gApp->profit = stoi(line.substr(8));
        else if (line.rfind("Wood: ", 0) == 0) gApp->woodPercent = stoi(line.substr(6));
    }

    string status = "Profit: $" + to_string(gApp->profit) +
                    "   |   Wood: " + to_string(gApp->woodPercent) + "%" +
                    "   |   Factory: " + kProductNames[gApp->activeFactory] +
                    "   |   Market: " + (gApp->international ? "International (3x)" : "Egypt (1x)");
    SetWindowTextA(gApp->hwndStatus, status.c_str());

    SendMessageA(gApp->hwndWoodBar, PBM_SETPOS, gApp->woodPercent, 0);

    string stockLine = "Stock  ->   Broom: " + to_string(gApp->stock[0]) +
                       "   |   Chair: " + to_string(gApp->stock[1]) +
                       "   |   Table: " + to_string(gApp->stock[2]) +
                       "   |   Wardrobe: " + to_string(gApp->stock[3]);
    SetWindowTextA(gApp->hwndStock, stockLine.c_str());
}

HWND createCtrl(HWND parent, const char* cls, const char* text, DWORD style,
                int x, int y, int w, int h, int id = 0) {
    HWND hw = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                              x, y, w, h, parent,
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                              GetModuleHandleA(nullptr), nullptr);
    SendMessageA(hw, WM_SETFONT, reinterpret_cast<WPARAM>(gApp->hFont), TRUE);
    return hw;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        gApp->hFont = CreateFontA(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        gApp->hwndStatus = createCtrl(hwnd, "STATIC", "", 0, 16, 14, 510, 22);
        gApp->hwndWoodBar = createCtrl(hwnd, PROGRESS_CLASSA, "", PBS_SMOOTH, 16, 40, 510, 20);
        SendMessageA(gApp->hwndWoodBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

        gApp->hwndStock = createCtrl(hwnd, "STATIC", "", 0, 16, 70, 510, 22);

        createCtrl(hwnd, "STATIC", "Factory:", 0, 16, 108, 65, 24);
        gApp->hwndFactoryCombo = createCtrl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP,
                                            85, 105, 240, 150, ID_FACTORY_COMBO);
        SendMessageA(gApp->hwndFactoryCombo, CB_ADDSTRING, 0, (LPARAM)"Broom  (10% wood, $20)");
        SendMessageA(gApp->hwndFactoryCombo, CB_ADDSTRING, 0, (LPARAM)"Chair  (20% wood, $40)");
        SendMessageA(gApp->hwndFactoryCombo, CB_ADDSTRING, 0, (LPARAM)"Table  (30% wood, $60)");
        SendMessageA(gApp->hwndFactoryCombo, CB_ADDSTRING, 0, (LPARAM)"Wardrobe  (40% wood, $120)");
        SendMessageA(gApp->hwndFactoryCombo, CB_SETCURSEL, 0, 0);
        createCtrl(hwnd, "BUTTON", "Produce", BS_DEFPUSHBUTTON | WS_TABSTOP,
                   340, 104, 186, 28, ID_PRODUCE_BTN);

        createCtrl(hwnd, "STATIC", "Market:", 0, 16, 146, 65, 24);
        gApp->hwndMarketCombo = createCtrl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP,
                                           85, 143, 240, 120, ID_MARKET_COMBO);
        SendMessageA(gApp->hwndMarketCombo, CB_ADDSTRING, 0, (LPARAM)"Egypt (1x price)");
        SendMessageA(gApp->hwndMarketCombo, CB_ADDSTRING, 0, (LPARAM)"International (3x price)");
        SendMessageA(gApp->hwndMarketCombo, CB_SETCURSEL, 0, 0);
        createCtrl(hwnd, "BUTTON", "Restock Wood", WS_TABSTOP,
                   340, 142, 186, 28, ID_RESTOCK_BTN);

        createCtrl(hwnd, "STATIC", "Export:", 0, 16, 184, 65, 24);
        gApp->hwndExportCombo = createCtrl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP,
                                           85, 181, 240, 150, ID_EXPORT_COMBO);
        for (int i = 0; i < 4; ++i) {
            SendMessageA(gApp->hwndExportCombo, CB_ADDSTRING, 0, (LPARAM)kProductNames[i]);
        }
        SendMessageA(gApp->hwndExportCombo, CB_SETCURSEL, 0, 0);
        createCtrl(hwnd, "BUTTON", "Export Stock", WS_TABSTOP,
                   340, 180, 186, 28, ID_EXPORT_BTN);

        createCtrl(hwnd, "STATIC", "Activity Log:", 0, 16, 224, 150, 22);
        createCtrl(hwnd, "BUTTON", "Clear", WS_TABSTOP, 456, 220, 70, 24, ID_CLEAR_BTN);
        gApp->hwndLog = createCtrl(hwnd, "EDIT", "",
                                   ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL | WS_BORDER,
                                   16, 250, 510, 170);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == ID_FACTORY_COMBO && code == CBN_SELCHANGE) {
            int idx = static_cast<int>(SendMessageA(gApp->hwndFactoryCombo, CB_GETCURSEL, 0, 0));
            if (idx >= 0 && idx < 4) {
                gApp->activeFactory = idx;
                appendLog(runCommand(new SwitchFactoryCommand(&gApp->controller, gApp->factories[idx])));
                refreshUI();
            }
        } else if (id == ID_PRODUCE_BTN && code == BN_CLICKED) {
            string out = runCommand(new UseFactoryCommand(&gApp->controller));
            if (out.find("stored in inventory.") != string::npos) {
                gApp->stock[gApp->activeFactory] += 1;
            }
            appendLog(out);
            refreshUI();
        } else if (id == ID_MARKET_COMBO && code == CBN_SELCHANGE) {
            int idx = static_cast<int>(SendMessageA(gApp->hwndMarketCombo, CB_GETCURSEL, 0, 0));
            gApp->international = (idx == 1);
            ExportingBehavior* b = gApp->international
                ? static_cast<ExportingBehavior*>(new InternationalExp())
                : static_cast<ExportingBehavior*>(new EgyptExp());
            appendLog(runCommand(new SwitchExportCommand(gApp->inventory, b)));
            refreshUI();
        } else if (id == ID_RESTOCK_BTN && code == BN_CLICKED) {
            appendLog(runCommand(new RestockCommand(gApp->inventory)));
            refreshUI();
        } else if (id == ID_EXPORT_BTN && code == BN_CLICKED) {
            int idx = static_cast<int>(SendMessageA(gApp->hwndExportCombo, CB_GETCURSEL, 0, 0));
            if (idx >= 0 && idx < 4) {
                int oldProfit = gApp->profit;
                int count = gApp->stock[idx];
                string out = runCommand(new ExportCommand(gApp->inventory, kProductNames[idx]));
                gApp->stock[idx] = 0;
                refreshUI();
                if (!out.empty()) {
                    appendLog(out);
                } else if (count > 0) {
                    appendLog("Exported " + to_string(count) + " " + kProductNames[idx] +
                              "(s) for $" + to_string(gApp->profit - oldProfit) + ".");
                }
            }
        } else if (id == ID_CLEAR_BTN && code == BN_CLICKED) {
            SetWindowTextA(gApp->hwndLog, "");
        }
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        SetBkMode(hdc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
    }

    case WM_DESTROY:
        if (gApp && gApp->hFont) DeleteObject(gApp->hFont);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int main() {
    INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    AppState state;
    gApp = &state;
    state.inventory = Inventory::getInstance();
    state.factories.push_back(new BroomFactory());
    state.factories.push_back(new ChairFactory());
    state.factories.push_back(new TableFactory());
    state.factories.push_back(new WardrobeFactory());

    string initMsg = captureCout([&]() {
        state.controller.setFactoryBehavior(state.factories[0]);
    });

    HINSTANCE hInst = GetModuleHandleA(nullptr);
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = "WoodFactoryWindow";
    RegisterClassExA(&wc);

    HWND hwnd = CreateWindowExA(
        0, wc.lpszClassName, "Wood Factory Manager",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 558, 472,
        nullptr, nullptr, hInst, nullptr);

    refreshUI();
    appendLog(initMsg);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    for (Factory* f : state.factories) delete f;
    return 0;
}
