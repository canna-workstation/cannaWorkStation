#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <string>
#include <cctype>
#include <sstream>
#include <vector>

#include "globals.h"
#include "utils.h"

// Utility: trim
std::string trim(const std::string &s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) ++a;
    while (b > a && isspace((unsigned char)s[b-1])) --b;
    return s.substr(a, b-a);
}

// Modal input dialog (simple)
std::string PromptInput(HWND parent, const char* title, const char* prompt, const char* defaultText) {
    const int W = 420, H = 140;
    HWND hDlg = CreateWindowExA(WS_EX_DLGMODALFRAME, "STATIC", title,
        WS_POPUP | WS_VISIBLE | WS_BORDER,
        CW_USEDEFAULT, CW_USEDEFAULT, W, H, parent, NULL, g_hInst, NULL);
    if (!hDlg) return "";

    HWND hPrompt = CreateWindowA("STATIC", prompt, WS_CHILD | WS_VISIBLE, 10, 10, W-20, 20, hDlg, NULL, g_hInst, NULL);
    (void)hPrompt;
    HWND hEdit = CreateWindowA("EDIT", defaultText, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 10, 40, W-20, 22, hDlg, NULL, g_hInst, NULL);
    HWND hOK = CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, W-180, 80, 80, 28, hDlg, NULL, g_hInst, NULL);
    HWND hCancel = CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, W-90, 80, 80, 28, hDlg, NULL, g_hInst, NULL);

    ShowWindow(hDlg, SW_SHOW);
    SetFocus(hEdit);

    bool done = false;
    std::string result;
    MSG msg;
    while (!done && GetMessage(&msg, NULL, 0, 0)) {
        if ((msg.message == WM_LBUTTONUP || msg.message == WM_COMMAND) && msg.hwnd == hOK) {
            char buf[1024] = {0};
            SendMessageA(hEdit, WM_GETTEXT, (WPARAM)1024, (LPARAM)buf);
            result = buf;
            done = true;
            DestroyWindow(hDlg);
            break;
        }
        if ((msg.message == WM_LBUTTONUP || msg.message == WM_COMMAND) && msg.hwnd == hCancel) {
            result.clear();
            done = true;
            DestroyWindow(hDlg);
            break;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (msg.message == WM_COMMAND) {
            if (LOWORD(msg.wParam) == 0) { /* ignore */ }
        }
    }
    return result;
}

// ---------------- Settings (INI) helpers ----------------
static void EnsureDirExistsW(const std::wstring &path){
    if (path.empty()) return;
    // CreateDirectory only creates the last segment; loop to create parents
    wchar_t buf[MAX_PATH]; lstrcpynW(buf, path.c_str(), MAX_PATH);
    for (wchar_t *p = buf; *p; ++p){
        if (*p == L'/' || *p == L'\\'){
            wchar_t old = *p; *p = 0; CreateDirectoryW(buf, NULL); *p = old;
        }
    }
    CreateDirectoryW(buf, NULL);
}

std::wstring GetSettingsFilePath(){
    wchar_t appData[MAX_PATH] = L"";
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, SHGFP_TYPE_CURRENT, appData)) && appData[0]){
        std::wstring dir = std::wstring(appData) + L"\\CannaWS";
        EnsureDirExistsW(dir);
        return dir + L"\\settings.ini";
    }
    // Fallback to local file
    return L"settings.ini";
}

void SettingsWriteString(const wchar_t* section, const wchar_t* key, const std::wstring &value){
    std::wstring ini = GetSettingsFilePath();
    WritePrivateProfileStringW(section, key, value.c_str(), ini.c_str());
}
std::wstring SettingsReadString(const wchar_t* section, const wchar_t* key, const wchar_t* defValue){
    std::wstring ini = GetSettingsFilePath();
    wchar_t buf[1024] = L"";
    GetPrivateProfileStringW(section, key, defValue, buf, 1024, ini.c_str());
    return std::wstring(buf);
}
void SettingsWriteInt(const wchar_t* section, const wchar_t* key, int value){
    wchar_t num[64]; wsprintfW(num, L"%d", value);
    SettingsWriteString(section, key, num);
}
int SettingsReadInt(const wchar_t* section, const wchar_t* key, int defValue){
    std::wstring s = SettingsReadString(section, key, L"");
    if (s.empty()) return defValue;
    return _wtoi(s.c_str());
}

// ---------------- Docs opener ----------------
static bool WriteBytesToFile(const std::wstring &path, const void* data, size_t size){
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0; BOOL ok = WriteFile(f, data, (DWORD)size, &wrote, NULL); CloseHandle(f);
    return ok && wrote == size;
}

bool OpenEmbeddedHtmlDocs(){
    // Try embedded resource first
    HRSRC hrs = FindResourceW(NULL, L"DOCSHTML", RT_RCDATA);
    if (hrs){
        HGLOBAL hgl = LoadResource(NULL, hrs);
        if (hgl){
            DWORD sz = SizeofResource(NULL, hrs);
            void* p = LockResource(hgl);
            if (p && sz > 0){
                wchar_t tempDir[MAX_PATH];
                if (GetTempPathW(MAX_PATH, tempDir) == 0) lstrcpyW(tempDir, L".");
                std::wstring out = std::wstring(tempDir) + L"cannaws_docs.html";
                if (WriteBytesToFile(out, p, (size_t)sz)){
                    ShellExecuteW(NULL, L"open", out.c_str(), NULL, NULL, SW_SHOWNORMAL);
                    return true;
                }
            }
        }
    }
    // Fallback: open local docs\index.html if present
    const wchar_t* local1 = L"docs\\index.html";
    if (PathFileExistsW(local1)){
        ShellExecuteW(NULL, L"open", local1, NULL, NULL, SW_SHOWNORMAL);
        return true;
    }
    const wchar_t* local2 = L"docs/index.html";
    if (PathFileExistsW(local2)){
        ShellExecuteW(NULL, L"open", local2, NULL, NULL, SW_SHOWNORMAL);
        return true;
    }
    MessageBoxW(NULL, L"Documentation not found.", L"Help", MB_OK | MB_ICONINFORMATION);
    return false;
}
