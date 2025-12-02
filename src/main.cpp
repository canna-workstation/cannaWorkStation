#include <windows.h>
#include <commctrl.h>
#include <shlwapi.h>
#include <vector>

#include "globals.h"
#include "ui.h"
#include "theme.h"
#include "ui.h"
#include "utils.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shlwapi.lib")

HINSTANCE g_hInst = nullptr;

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    g_hInst = hInstance;

    INITCOMMONCONTROLSEX ic = {};
    ic.dwSize = sizeof(ic);
    ic.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&ic);

    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE+1);
    wc.lpszClassName = "CannaWorkStationWindowClass";
    // Load application icon from resources (IDI_APP), fallback to generated icon
    HICON hIconBig = (HICON)LoadImageW(hInstance, L"IDI_APP", IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm  = (HICON)LoadImageW(hInstance, L"IDI_APP", IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    wc.hIcon   = hIconBig ? hIconBig : CreateSolidIcon(RGB(0,160,0), 32);
    wc.hIconSm = hIconSm  ? hIconSm  : CreateSolidIcon(RGB(0,160,0), 16);
    RegisterClassExA(&wc);

    HWND hWnd = CreateWindowA(wc.lpszClassName, "Cannabis Work Station",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1060, 520,
        NULL, NULL, hInstance, NULL);

    if (!hWnd) return -1;
    // Restore window placement if available
    int x = SettingsReadInt(L"MainWindow", L"X", -1);
    int y = SettingsReadInt(L"MainWindow", L"Y", -1);
    int w = SettingsReadInt(L"MainWindow", L"W", -1);
    int h = SettingsReadInt(L"MainWindow", L"H", -1);
    if (x >= 0 && y >=0 && w > 200 && h > 200) {
        MoveWindow(hWnd, x, y, w, h, FALSE);
    }
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // Accelerators
    ACCEL acc[] = {
        { FVIRTKEY|FCONTROL, 'O', ID_FILE_OPEN },
        { FVIRTKEY|FCONTROL, 'S', ID_FILE_SAVE },
        { FVIRTKEY|FCONTROL, 'R', ID_FILE_RELOAD },
        { FVIRTKEY|FCONTROL, 'E', ID_FILE_EXPORTFLT },
        { FVIRTKEY|FCONTROL, 'B', IDC_BTN_BREEDERS },
        { FVIRTKEY|FCONTROL, 'W', ID_TOOLS_WATER },
        { FVIRTKEY|FCONTROL, 'N', ID_EDIT_ADDROW },
        { FVIRTKEY|FCONTROL, 'L', ID_VIEW_COLUMNS },
        { FVIRTKEY, VK_F1,    ID_HELP_ABOUT },
        { FVIRTKEY|FCONTROL|FSHIFT, 'B', ID_FILE_QUICKBACK }
    };
    HACCEL hAccel = CreateAcceleratorTable(acc, (int)(sizeof(acc)/sizeof(acc[0])));

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        if (!TranslateAcceleratorA(hWnd, hAccel, &msg)){
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return (int)msg.wParam;
}
