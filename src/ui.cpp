#include <windows.h>
#include <commctrl.h>
#include <windowsx.h>
#include <shlwapi.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <thread>
#include <atomic>
#include <future>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <set>
#include <sstream>

#include "globals.h"
#include "ui.h"
#include "utils.h"
#include "calculators.h"
#include "theme.h"
#include "calc_windows.h"

static HWND g_hList = nullptr;
static HWND g_hSearch = nullptr;
// Column filter UI removed; search applies to all columns
static std::vector<std::string> g_entries;
static HFONT g_hFont = nullptr;
static HWND g_btnPunnett=nullptr, g_btnNutrient=nullptr, g_btnNPK=nullptr,
            g_btnYield=nullptr, g_btnTimeline=nullptr, g_btnLight=nullptr,
            g_btnGpsqft=nullptr, g_btnMeas=nullptr;
static HWND g_grpRight=nullptr, g_scrollBar=nullptr;
static int g_splitX = 770;
static bool g_dragSplit = false;
static int g_toolsScrollY = 0;

// Forward declarations for CSV-backed strain viewer
static void SB_LoadCSV();
static void SB_PopulateList(HWND hList, const std::string &term, int colIndex);
static std::vector<std::vector<std::string>> sb_rows; // rows of fields
static std::vector<std::string> sb_headers;            // header fields
static std::vector<bool> g_colVisible;                 // visibility per model column
static std::vector<int> g_visibleColMap;               // visible index -> model col index
static std::vector<size_t> g_lastVisIndices;           // last filtered/sorted visible row indices
static int g_sortCol = -1;
static bool g_sortAsc = true;
// Loading window state
static HWND g_hLoadWin = nullptr;
static HWND g_hLoadProg1 = nullptr; // processing
static HWND g_hLoadText1 = nullptr;
static HWND g_hLoadProg2 = nullptr; // rendering
static HWND g_hLoadText2 = nullptr;
static HWND g_hLoadStats = nullptr; // cpu/threads
static std::atomic<int> g_loadDepth{0}; // nesting depth so we show only one dialog
// Filters
static HWND g_hBreederCombo = nullptr; // no longer used (kept for compatibility)
static HWND g_hBreederComboEx = nullptr; // unused
static int g_breederMinVisible = 20;
// Removed inline traits filter; replaced by Advanced Search window
static int g_idxEffects = -1;
static int g_idxBreeder = -1;
static int g_idxFlavor = -1;
static int g_idxAilment = -1;
static std::set<std::string> g_uniqueBreeders;
static std::vector<std::string> g_traitFilters; // deprecated; not used
static std::string g_filterBreeder; // lowercased breeder name; empty means all
// Advanced search state
static std::string g_advTerm; // lowercased
static bool g_advUseSpecific=false; // true if limiting to specific categories
static bool g_advUseName=true, g_advUseBreeder=true, g_advUseEffects=true, g_advUseFlavor=true, g_advUseAilment=true;
// Editing & file state
static HWND g_hCellEdit = nullptr;
static int g_editRow = -1, g_editCol = -1;
static std::wstring g_currentCsvPathW; // empty if multi-file load or unknown
static bool g_dirty = false;

// Forward declarations
static void SetupListFromCurrentData();
static void BeginEditCell(HWND hWnd, int row, int col);
static void CommitCellEdit(HWND hWnd, bool commit);
static bool SaveCsvToPath(const std::wstring &path);
static bool LoadCsvFromPath(const std::wstring &path);
static bool LoadCsvFromResource();
static void UpdateBreederComboDropWidth();
static bool ShowOpenDialog(std::wstring &outPath);
static bool ShowSaveDialog(std::wstring &outPath, const wchar_t* title, const wchar_t* defExt=L"csv");
static bool PromptSaveIfDirty(HWND hWnd);
static HMENU BuildMenuBar(HWND hWnd);
static void AutoSizeMainWindowToFitControls(HWND hWnd);
static void OpenAdvancedSearchWindow(HWND owner);
static void OpenAboutWindow(HWND owner);
static void LoadUIPreferences();
static void SaveUIPreferences();
static bool ExportFilteredCsv(const std::wstring &path);
static bool QuickBackupWithRotation();
static std::wstring Utf8ToWide(const std::string &s) {
    if (s.empty()) return std::wstring();
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, NULL, 0);
    if (len <= 0) return std::wstring();
    std::wstring w; w.resize(len - 1);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], len);
    return w;
}
static std::string WideToUtf8(const std::wstring &w){
    if (w.empty()) return std::string();
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
    if (len <= 0) return std::string();
    std::string s; s.resize(len-1);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], len, NULL, NULL);
    return s;
}

// ANSI helpers for ListView text set/get
static void LV_SetSubItemTextA(HWND hList, int iItem, int iSubItem, const char* text) {
    LVITEMA lvi = {0};
    lvi.iSubItem = iSubItem;
    lvi.pszText = (LPSTR)text;
    SendMessageA(hList, LVM_SETITEMTEXTA, (WPARAM)iItem, (LPARAM)&lvi);
}
static void LV_GetItemTextA(HWND hList, int iItem, int iSubItem, char* buf, int cch) {
    LVITEMA lvi = {0};
    lvi.iSubItem = iSubItem;
    lvi.pszText = buf;
    lvi.cchTextMax = cch;
    SendMessageA(hList, LVM_GETITEMTEXTA, (WPARAM)iItem, (LPARAM)&lvi);
}

static void AutosizeColumns(HWND hList) {
    int colCount = Header_GetItemCount(ListView_GetHeader(hList));
    for (int i = 0; i < colCount; ++i) {
        ListView_SetColumnWidth(hList, i, LVSCW_AUTOSIZE);
        ListView_SetColumnWidth(hList, i, LVSCW_AUTOSIZE_USEHEADER);
    }
}

static std::string SanitizeHeader(const std::string &in) {
    std::string s = trim(in);
    std::string out; out.reserve(s.size());
    for (unsigned char c : s) {
        if (c >= 32) out.push_back((char)c);
    }
    return out;
}

static std::string NormalizeHeader(const std::string &in, int index) {
    std::string s = SanitizeHeader(in);
    if (s.empty()) return std::string("Col ") + std::to_string(index+1);
    // Replace underscores/hyphens with spaces
    for (char &c : s) if (c=='_' || c=='-') c = ' ';
    // Collapse whitespace
    std::string collapsed; collapsed.reserve(s.size());
    bool inSpace=false;
    for (char c : s) {
        if (c=='\t' || c=='\r' || c=='\n') c = ' ';
        if (c==' ') {
            if (!inSpace) { collapsed.push_back(' '); inSpace=true; }
        } else { collapsed.push_back(c); inSpace=false; }
    }
    collapsed = trim(collapsed);
    if (collapsed.empty()) return std::string("Col ") + std::to_string(index+1);
    // Split into tokens and apply acronym/title rules
    std::string out; out.reserve(collapsed.size());
    auto isAcr = [](const std::string &w){
        std::string t; t.reserve(w.size());
        for (char c : w) if (isalnum((unsigned char)c)) t.push_back((char)tolower((unsigned char)c));
        return (
            t=="id" || t=="url" || t=="ip" || t=="sku" || t=="cpu" || t=="gpu" ||
            t=="thc" || t=="cbd" || t=="ph" || t=="npk" || t=="ppm" || t=="gps" || t=="led"
        );
    };
    std::string token; token.reserve(collapsed.size());
    auto flushToken = [&](){
        if (token.empty()) return;
        if (!out.empty()) out.push_back(' ');
        if (isAcr(token)) {
            for (char &c : token) out.push_back((char)toupper((unsigned char)c));
        } else {
            bool first=true; for (char &c : token) {
                if (first) { out.push_back((char)toupper((unsigned char)c)); first=false; }
                else { out.push_back((char)tolower((unsigned char)c)); }
            }
        }
        token.clear();
    };
    for (char c : collapsed) {
        if (c==' ') { flushToken(); }
        else token.push_back(c);
    }
    flushToken();
    if (out.empty()) out = std::string("Col ") + std::to_string(index+1);
    return out;
}

static void PumpMessages(){ MSG msg; while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessage(&msg); } }

static void ShowLoadingWindow(const char* title){
    int prev = g_loadDepth.fetch_add(1);
    if (prev > 0) {
        if (g_hLoadWin && title) {
            // Update the main status text to reflect the new phase
            SetWindowTextA(g_hLoadText1, title);
        }
        PumpMessages();
        return;
    }
    INITCOMMONCONTROLSEX icex = { sizeof(INITCOMMONCONTROLSEX), ICC_PROGRESS_CLASS };
    InitCommonControlsEx(&icex);
    g_hLoadWin = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, "STATIC", title ? title : "Loading...",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 190, NULL, NULL, g_hInst, NULL);
    // Processing bar
    g_hLoadText1 = CreateWindowA("STATIC", title ? title : "Processing...", WS_CHILD | WS_VISIBLE,
        10, 10, 350, 18, g_hLoadWin, (HMENU)IDC_LOAD_STATUS, g_hInst, NULL);
    g_hLoadProg1 = CreateWindowA("msctls_progress32", "", WS_CHILD | WS_VISIBLE,
        10, 30, 350, 20, g_hLoadWin, (HMENU)IDC_LOAD_PROGRESS, g_hInst, NULL);
    SendMessage(g_hLoadProg1, PBM_SETRANGE, 0, MAKELPARAM(0,100));
    SendMessage(g_hLoadProg1, PBM_SETPOS, 1, 0);
    // Rendering bar
    g_hLoadText2 = CreateWindowA("STATIC", "Rendering...", WS_CHILD | WS_VISIBLE,
        10, 60, 350, 18, g_hLoadWin, (HMENU)(IDC_LOAD_STATUS+1), g_hInst, NULL);
    g_hLoadProg2 = CreateWindowA("msctls_progress32", "", WS_CHILD | WS_VISIBLE,
        10, 80, 350, 20, g_hLoadWin, (HMENU)(IDC_LOAD_PROGRESS+1), g_hInst, NULL);
    SendMessage(g_hLoadProg2, PBM_SETRANGE, 0, MAKELPARAM(0,100));
    SendMessage(g_hLoadProg2, PBM_SETPOS, 1, 0);
    // Stats line
    g_hLoadStats = CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE,
        10, 110, 350, 18, g_hLoadWin, (HMENU)(IDC_LOAD_STATUS+2), g_hInst, NULL);
    // Center on primary monitor
    RECT wr; GetWindowRect(g_hLoadWin, &wr);
    int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
    int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
    int x = (sx - ww)/2, y = (sy - wh)/2; if (x < 0) x = 0; if (y < 0) y = 0;
    SetWindowPos(g_hLoadWin, HWND_TOPMOST, x, y, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
    UpdateWindow(g_hLoadWin);
    PumpMessages();
}

static void UpdateLoadingProgress(int percent, const char* status){
    if (!g_hLoadWin) return;
    if (percent < 1) percent = 1; if (percent > 100) percent = 100;
    SendMessage(g_hLoadProg1, PBM_SETPOS, (WPARAM)percent, 0);
    if (status) SetWindowTextA(g_hLoadText1, status);
    PumpMessages();
}

static void UpdateRenderingProgress(int percent, const char* status){
    if (!g_hLoadWin) return;
    if (percent < 1) percent = 1; if (percent > 100) percent = 100;
    SendMessage(g_hLoadProg2, PBM_SETPOS, (WPARAM)percent, 0);
    if (status) SetWindowTextA(g_hLoadText2, status);
    PumpMessages();
}

static void CloseLoadingWindow(){
    int depth = g_loadDepth.fetch_sub(1) - 1;
    if (depth <= 0) {
        g_loadDepth.store(0);
        if (g_hLoadWin){ DestroyWindow(g_hLoadWin); }
        g_hLoadWin = g_hLoadProg1 = g_hLoadText1 = g_hLoadProg2 = g_hLoadText2 = g_hLoadStats = NULL;
        PumpMessages();
    }
}

static void SetLoadingStats(const std::wstring &w){ if (g_hLoadStats) SetWindowTextW(g_hLoadStats, w.c_str()); }

// CSV parsing that respects quotes and commas inside quoted fields
static std::vector<std::string> ParseCSVLine(const std::string &line) {
    std::vector<std::string> out;
    std::string cur;
    bool inq = false;
    for (size_t i=0;i<line.size();++i) {
        char c = line[i];
        if (inq) {
            if (c == '"') {
                if (i+1 < line.size() && line[i+1] == '"') { cur.push_back('"'); ++i; }
                else { inq = false; }
            } else {
                cur.push_back(c);
            }
        } else {
            if (c == '"') { inq = true; }
            else if (c == ',') { out.push_back(trim(cur)); cur.clear(); }
            else { cur.push_back(c); }
        }
    }
    out.push_back(trim(cur));
    return out;
}

static void LayoutControls(HWND hWnd){
    RECT rc; GetClientRect(hWnd,&rc);
    int minLeft=300, minRight=260; int w = rc.right-rc.left, h = rc.bottom-rc.top;
    if (g_splitX < minLeft) g_splitX = minLeft;
    if (g_splitX > w - minRight) g_splitX = w - minRight;
    int leftX = 10;
    MoveWindow(g_hList, leftX, 10, g_splitX-20, h-20, TRUE);
    int rightX = g_splitX + 5; int rightW = w - rightX - 10;
    if (rightW < 240) rightW = 240;
    if (g_grpRight) MoveWindow(g_grpRight, rightX, 5, rightW, h-10, TRUE);
    if (g_scrollBar) MoveWindow(g_scrollBar, rightX+rightW-18, 25, 16, h-40, TRUE);
    // Reposition tools children with scroll offset
    int y=25 - g_toolsScrollY;
    int x=rightX + 10; int bw= rightW - 36; // leave space for scrollbar
    if (bw < 160) bw = 160;
    // Search row only
    MoveWindow(g_hSearch, x, y, bw-60, 22, TRUE); MoveWindow(GetDlgItem(hWnd, IDC_BTN_SRCH), x + bw-55, y, 55, 22, TRUE); y+=30;
    MoveWindow(GetDlgItem(hWnd, IDC_BTN_SHOWALL), x, y, bw, 26, TRUE); y+=34;
    // Breeders button
    HWND hBtnBreeders = GetDlgItem(GetParent(g_hList), IDC_BTN_BREEDERS);
    if (hBtnBreeders) { MoveWindow(hBtnBreeders, x, y, bw, 26, TRUE); y+=34; }
    // Traits row removed; spacing collapsed
    MoveWindow(g_btnPunnett, x, y, bw, 28, TRUE); y+=32;
    MoveWindow(g_btnNutrient, x, y, bw, 28, TRUE); y+=32;
    MoveWindow(g_btnNPK, x, y, bw, 28, TRUE); y+=32;
    MoveWindow(g_btnYield, x, y, bw, 28, TRUE); y+=32;
    MoveWindow(g_btnTimeline, x, y, bw, 28, TRUE); y+=32;
    MoveWindow(g_btnLight, x, y, bw, 28, TRUE); y+=32;
    MoveWindow(g_btnGpsqft, x, y, bw, 28, TRUE); y+=32;
    MoveWindow(g_btnMeas, x, y, bw, 28, TRUE); y+=32;
    // Update scrollbar range
    int contentH = y - (25 - g_toolsScrollY);
    int visibleH = h - 40;
    int maxScroll = contentH > visibleH ? contentH - visibleH : 0;
    SCROLLINFO si = { sizeof(SCROLLINFO) }; si.fMask = SIF_PAGE | SIF_RANGE | SIF_POS; si.nMin = 0; si.nMax = contentH; si.nPage = visibleH; si.nPos = g_toolsScrollY; SetScrollInfo(g_scrollBar, SB_CTL, &si, TRUE);
}
static void AutoSizeMainWindowToFitControls(HWND hWnd){
    // Ensure the right pane content fits without cutting controls. Grow window height up to screen if needed.
    RECT rcClient; GetClientRect(hWnd, &rcClient);
    RECT lastRc; HWND last = GetDlgItem(hWnd, ID_TOOLS_WATER);
    if (!last) return;
    GetWindowRect(last, &lastRc);
    POINT pb = { lastRc.left, lastRc.bottom }; ScreenToClient(hWnd, &pb);
    int neededBottom = pb.y + 10; // padding
    int currentBottom = rcClient.bottom - 10;
    if (neededBottom > currentBottom){
        int grow = neededBottom - currentBottom;
        RECT wr; GetWindowRect(hWnd, &wr);
        int newH = (wr.bottom - wr.top) + grow;
        // Cap to screen work area height
        RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0);
        int maxH = wa.bottom - wa.top - 20;
        if (newH > maxH) newH = maxH;
        SetWindowPos(hWnd, NULL, 0, 0, (wr.right-wr.left), newH, SWP_NOMOVE | SWP_NOZORDER);
    }
}

// Load CSV into headers/rows and populate main ListView
static void LoadCSVFiles() {
    if (!LoadCsvFromResource()) {
        SB_LoadCSV();
    }
    g_currentCsvPathW.clear();
}

static void SetupListFromCurrentData(){
    while (ListView_DeleteColumn(g_hList, 0)) {}
    int colCount = (int)sb_headers.size(); if (colCount == 0) colCount = 1;
    g_idxEffects = -1; g_idxBreeder = -1;
    for (int i=0;i<(int)sb_headers.size();++i){
        std::string h = sb_headers[i];
        std::string l; l.reserve(h.size()); for(char c: h){ l.push_back((char)tolower((unsigned char)c)); }
        if (g_idxEffects<0 && (l.find("effect")!=std::string::npos || l.find("feel")!=std::string::npos || l.find("mood")!=std::string::npos)) g_idxEffects=i;
        if (g_idxBreeder<0 && (l.find("breeder")!=std::string::npos || l.find("seed")!=std::string::npos || l.find("company")!=std::string::npos)) g_idxBreeder=i;
        if (g_idxFlavor<0 && (l.find("flavor")!=std::string::npos || l.find("taste")!=std::string::npos || l.find("aroma")!=std::string::npos)) g_idxFlavor=i;
        if (g_idxAilment<0 && (l.find("ailment")!=std::string::npos || l.find("medical")!=std::string::npos || l.find("symptom")!=std::string::npos || l.find("condition")!=std::string::npos)) g_idxAilment=i;
    }
    // Initialize column visibility if needed (default all visible)
    if ((int)g_colVisible.size() != (int)sb_headers.size()) {
        g_colVisible.assign(sb_headers.size(), true);
    }
    // Build visible column map
    g_visibleColMap.clear(); g_visibleColMap.reserve(sb_headers.size());
    for (int i=0;i<(int)sb_headers.size(); ++i) if (i >=0 && i < (int)g_colVisible.size() && g_colVisible[i]) g_visibleColMap.push_back(i);
    if (g_visibleColMap.empty()) { // guarantee at least first column
        g_visibleColMap.push_back(0);
        g_colVisible[0] = true;
    }
    for (int vi=0; vi<(int)g_visibleColMap.size(); ++vi) {
        int i = g_visibleColMap[vi];
        LVCOLUMNW col = {0}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM; col.cx = (vi==0?200:120);
        std::string raw = (i<(int)sb_headers.size()? sb_headers[i] : std::string());
        std::string name = NormalizeHeader(raw, i);
        std::wstring wname = Utf8ToWide(name);
        col.pszText = (LPWSTR)wname.c_str(); col.iSubItem = vi; SendMessageW(g_hList, LVM_INSERTCOLUMNW, (WPARAM)vi, (LPARAM)&col);
    }
    // Build breeder set (used by Breeders window)
    g_uniqueBreeders.clear();
    if (g_idxBreeder>=0){
        for (const auto &row : sb_rows){
            if (g_idxBreeder < (int)row.size()){
                std::string b = trim(row[g_idxBreeder]);
                std::string low; low.reserve(b.size()); for(char c: b){ low.push_back((char)tolower((unsigned char)c)); }
                if (low=="null" || low.empty()) continue;
                g_uniqueBreeders.insert(b);
            }
        }
    }
    // Any existing filter is cleared on reload
    g_filterBreeder.clear();
    SB_PopulateList(g_hList, "", -1);
    AutosizeColumns(g_hList);
}

// CSV writer helpers
static std::string CsvEscape(const std::string &s){
    bool needQuote=false; for (unsigned char c: s){ if (c=='"' || c==',' || c=='\n' || c=='\r') { needQuote=true; break; } }
    if (!needQuote) return s;
    std::string out; out.reserve(s.size()+4); out.push_back('"');
    for (unsigned char c: s){ if (c=='"') { out.push_back('"'); out.push_back('"'); } else out.push_back((char)c);} out.push_back('"');
    return out;
}
static std::string JoinCsvLine(const std::vector<std::string> &fields){
    std::string line; for (size_t i=0;i<fields.size();++i){ if (i) line.push_back(','); line += CsvEscape(fields[i]); } return line;
}

static bool SaveCsvToPath(const std::wstring &path){
    std::string path8 = WideToUtf8(path);
    std::ofstream ofs(path8, std::ios::binary);
    if (!ofs.is_open()) return false;
    // UTF-8 BOM
    const char bom[3] = { (char)0xEF, (char)0xBB, (char)0xBF }; ofs.write(bom, 3);
    ofs << JoinCsvLine(sb_headers) << "\r\n";
    size_t cols = sb_headers.size();
    for (auto row : sb_rows){ if (row.size()<cols) row.resize(cols); ofs << JoinCsvLine(row) << "\r\n"; }
    ofs.flush(); return ofs.good();
}

static bool LoadCsvFromPath(const std::wstring &path){
    sb_rows.clear(); sb_headers.clear();
    // Determine file size for progress
    ULONGLONG total = 0, done = 0;
    HANDLE hf = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf != INVALID_HANDLE_VALUE){ LARGE_INTEGER sz; if (GetFileSizeEx(hf, &sz)) total = (ULONGLONG)sz.QuadPart; CloseHandle(hf); }
    if (total == 0) total = 1;
    ShowLoadingWindow("Loading CSV file...");
    std::string path8 = WideToUtf8(path);
    std::ifstream ifs(path8, std::ios::binary);
    if (!ifs.is_open()) { CloseLoadingWindow(); return false; }
    std::string line; bool first=true; bool bomChecked=false;
    while (std::getline(ifs, line)){
        if (!bomChecked){ bomChecked=true; if (line.size()>=3 && (unsigned char)line[0]==0xEF && (unsigned char)line[1]==0xBB && (unsigned char)line[2]==0xBF) line = line.substr(3); }
        std::vector<std::string> f = ParseCSVLine(line);
        if (!f.empty()){
            if (first){ sb_headers = f; first=false; }
            else sb_rows.push_back(f);
        }
        done += (ULONGLONG)line.size() + 1; int pct = (int)(done*100 / total); if (pct > 99) pct = 99;
        UpdateLoadingProgress(pct, "Loading CSV file...");
    }
    UpdateLoadingProgress(100, "Loading complete.");
    CloseLoadingWindow();
    return !sb_headers.empty();
}

static bool ShowOpenDialog(std::wstring &outPath){
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW ofn={0}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=NULL; ofn.hInstance=g_hInst;
    ofn.lpstrFilter=L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0"; ofn.lpstrFile=file; ofn.nMaxFile=MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST; ofn.lpstrDefExt=L"csv";
    if (GetOpenFileNameW(&ofn)){ outPath=file; return true; } return false;
}
static bool ShowSaveDialog(std::wstring &outPath, const wchar_t* title, const wchar_t* defExt){
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW ofn={0}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=NULL; ofn.hInstance=g_hInst;
    ofn.lpstrFilter=L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0"; ofn.lpstrFile=file; ofn.nMaxFile=MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST; ofn.lpstrDefExt=defExt; ofn.lpstrTitle=title;
    if (GetSaveFileNameW(&ofn)){ outPath=file; return true; } return false;
}
static void LoadUIPreferences(){
    // Column visibility: CSV of 0/1 values
    std::wstring s = SettingsReadString(L"UI", L"ColumnsVisible", L"");
    if (!s.empty()){
        std::vector<bool> vis; vis.reserve(sb_headers.size());
        int count=0; int val=0; const wchar_t* p = s.c_str();
        while (*p) {
            if (*p == L'0' || *p == L'1') { vis.push_back(*p == L'1'); ++count; }
            while (*p && *p != L',' && *p != L';') ++p; if (*p) ++p;
        }
        if ((int)vis.size() == (int)sb_headers.size()) g_colVisible = vis;
    }
    // Last breeder filter
    std::wstring wb = SettingsReadString(L"UI", L"LastBreeder", L"");
    if (!wb.empty()){
        std::string u8 = WideToUtf8(wb);
        std::string low; for(char c: u8) low.push_back((char)tolower((unsigned char)c));
        g_filterBreeder = low;
    }
    // Min visible items setting (kept as UI preference)
    int minVis = SettingsReadInt(L"UI", L"BreederMinVisible", g_breederMinVisible);
    if (minVis>=8 && minVis<=60) g_breederMinVisible = minVis;
}
static void SaveUIPreferences(){
    // Columns
    std::wstring s; s.reserve(g_colVisible.size()*2);
    for (size_t i=0;i<g_colVisible.size();++i){ if (i) s += L","; s += (g_colVisible[i]?L"1":L"0"); }
    SettingsWriteString(L"UI", L"ColumnsVisible", s);
    // Breeder
    SettingsWriteString(L"UI", L"LastBreeder", Utf8ToWide(g_filterBreeder));
    SettingsWriteInt(L"UI", L"BreederMinVisible", g_breederMinVisible);
}

static bool ExportFilteredCsv(const std::wstring &path){
    // Write visible columns of current view and current order
    std::ofstream ofs(WideToUtf8(path), std::ios::binary);
    if (!ofs.is_open()) return false;
    const char bom[3] = { (char)0xEF, (char)0xBB, (char)0xBF }; ofs.write(bom, 3);
    // Header: visible column names
    std::vector<std::string> headers;
    headers.reserve(g_visibleColMap.size());
    for (int vi=0; vi<(int)g_visibleColMap.size(); ++vi){
        int mc = g_visibleColMap[vi];
        std::string name = (mc >=0 && mc < (int)sb_headers.size()? sb_headers[mc] : std::string());
        headers.push_back(name);
    }
    ofs << JoinCsvLine(headers) << "\r\n";
    for (size_t k=0; k<g_lastVisIndices.size(); ++k){
        size_t ri = g_lastVisIndices[k];
        if (ri >= sb_rows.size()) continue;
        const auto &row = sb_rows[ri];
        std::vector<std::string> fields; fields.reserve(g_visibleColMap.size());
        for (int vi=0; vi<(int)g_visibleColMap.size(); ++vi){
            int mc = g_visibleColMap[vi];
            std::string v = (mc >= 0 && mc < (int)row.size()? row[mc] : std::string());
            fields.push_back(v);
        }
        ofs << JoinCsvLine(fields) << "\r\n";
    }
    ofs.flush();
    return ofs.good();
}

static bool QuickBackupWithRotation(){
    // Determine backups directory
    const char* dir = "db\\backups";
    CreateDirectoryA("db", NULL);
    CreateDirectoryA(dir, NULL);
    // Build timestamped filename
    SYSTEMTIME st; GetLocalTime(&st);
    char name[128]; wsprintfA(name, "backup_%04d%02d%02d_%02d%02d%02d.csv", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    std::string path = std::string(dir) + "\\" + name;
    if (!SaveCsvToPath(Utf8ToWide(path))) return false;
    // Rotation: keep N backups
    int keep = SettingsReadInt(L"Backup", L"MaxBackups", 10);
    if (keep < 1) keep = 1; if (keep > 1000) keep = 1000;
    // Collect backups
    std::vector<std::string> files;
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA("db\\backups\\backup_*.csv", &fd);
    if (h != INVALID_HANDLE_VALUE){ do { files.push_back(fd.cFileName); } while (FindNextFileA(h, &fd)); FindClose(h); }
    if ((int)files.size() > keep){
        std::sort(files.begin(), files.end()); // lexicographic order matches timestamp order
        int toDelete = (int)files.size() - keep;
        for (int i=0;i<toDelete;++i){ std::string p = std::string(dir) + "\\" + files[i]; DeleteFileA(p.c_str()); }
    }
    return true;
}
static bool PromptSaveIfDirty(HWND hWnd){
    if (!g_dirty) return true;
    int res = MessageBoxW(hWnd, L"Save changes to CSV?", L"Unsaved Changes", MB_YESNOCANCEL | MB_ICONQUESTION);
    if (res == IDYES){
        if (g_currentCsvPathW.empty()){
            std::wstring path; if (!ShowSaveDialog(path, L"Save CSV")) return false; if (!SaveCsvToPath(path)) { MessageBoxW(hWnd, L"Failed to save.", L"Error", MB_OK|MB_ICONERROR); return false; } g_currentCsvPathW=path; g_dirty=false; return true;
        } else {
            if (!SaveCsvToPath(g_currentCsvPathW)) { MessageBoxW(hWnd, L"Failed to save.", L"Error", MB_OK|MB_ICONERROR); return false; } g_dirty=false; return true;
        }
    } else if (res == IDNO) return true; else return false;
}
static HMENU BuildMenuBar(HWND){
    HMENU hMenu = CreateMenu(); HMENU mFile = CreatePopupMenu(); HMENU mEdit = CreatePopupMenu(); HMENU mTools = CreatePopupMenu(); HMENU mFilters = CreatePopupMenu(); HMENU mView = CreatePopupMenu();
    AppendMenuW(mFile, MF_STRING, ID_FILE_OPEN, L"Open CSV…");
    AppendMenuW(mFile, MF_STRING, ID_FILE_RELOAD, L"Reload CSV");
    AppendMenuW(mFile, MF_STRING, ID_FILE_SAVE, L"Save");
    AppendMenuW(mFile, MF_STRING, ID_FILE_SAVEAS, L"Save As…");
    AppendMenuW(mFile, MF_STRING, ID_FILE_BACKUP, L"Backup CSV…");
    AppendMenuW(mFile, MF_STRING, ID_FILE_QUICKBACK, L"Quick Backup (timestamp)");
    AppendMenuW(mFile, MF_STRING, ID_FILE_EXPORTFLT, L"Export Filtered View…");
    AppendMenuW(mFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(mFile, MF_STRING, ID_FILE_EXIT, L"Exit");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)mFile, L"File");

    AppendMenuW(mEdit, MF_STRING, ID_EDIT_EDITCELL, L"Edit Cell…");
    AppendMenuW(mEdit, MF_STRING, ID_EDIT_EDITROW, L"Edit Row…");
    AppendMenuW(mEdit, MF_STRING, ID_EDIT_CLEARFILTERS, L"Clear Filters");
    AppendMenuW(mEdit, MF_STRING, ID_EDIT_ADDROW, L"Add New Strain…");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)mEdit, L"Edit");

    AppendMenuW(mTools, MF_STRING, ID_TOOLS_PUNNETT, L"Punnett Square");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_NUTRIENT, L"Nutrient Levels");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_MACRO, L"NPK Ratio");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_YIELD, L"Yield & Height (EXP)");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_TIMELINE, L"Growth Timelines");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_LIGHT, L"Light Calculator");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_GPSQFT, L"Grams / sqft");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_MEASURE, L"Measurement Conv");
    AppendMenuW(mTools, MF_STRING, ID_TOOLS_WATER, L"Water Calculator");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)mTools, L"Tools");

    AppendMenuW(mFilters, MF_STRING, IDC_BTN_SRCH, L"Search…");
    AppendMenuW(mFilters, MF_STRING, IDC_BTN_SHOWALL, L"Show All");
    AppendMenuW(mFilters, MF_STRING, ID_FILTERS_ADVSEARCH, L"Advanced Search…");
    AppendMenuW(mFilters, MF_STRING, IDC_BTN_BREEDERS, L"Breeders…");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)mFilters, L"Filters");
    AppendMenuW(mView, MF_STRING, ID_VIEW_COLUMNS, L"Columns…");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)mView, L"View");
    HMENU mHelp = CreatePopupMenu();
    AppendMenuW(mHelp, MF_STRING, ID_HELP_DOCS, L"Documentation…");
    AppendMenuW(mHelp, MF_STRING, ID_HELP_ABOUT, L"About…");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)mHelp, L"Help");
    return hMenu;
}

static void ShowAllEntries() {
    // Reset search box
    if (g_hSearch) SetWindowTextA(g_hSearch, "");
    // Reset all filters and sorting
    g_traitFilters.clear();
    g_filterBreeder.clear();
    g_advTerm.clear();
    g_advUseSpecific = false;
    g_advUseName = g_advUseBreeder = g_advUseEffects = g_advUseFlavor = g_advUseAilment = true;
    g_sortCol = -1;
    g_sortAsc = true;
    SaveUIPreferences();
    // Repopulate main list
    SB_PopulateList(g_hList, "", -1);
    AutosizeColumns(g_hList);
    // If the standalone Strain Browser window is open, reset it too
    HWND hSB = FindWindowA("CannawsStrainBrowser", NULL);
    if (hSB) {
        HWND hEdit = GetDlgItem(hSB, IDC_SB_SEARCH);
        HWND hList = GetDlgItem(hSB, IDC_SB_LIST);
        if (hEdit) SetWindowTextA(hEdit, "");
        if (hList) { SB_PopulateList(hList, "", -1); }
    }
}

static void SearchEntries(const std::string &term) {
    SB_PopulateList(g_hList, term, -1);
    AutosizeColumns(g_hList);
}

// ---------------------- Text Output Window ----------------------
static LRESULT CALLBACK TextWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hEdit = nullptr, hClose = nullptr;
    switch (msg) {
    case WM_CREATE: {
        HFONT f = GetUIFont();
        hEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
            10, 10, 560, 300, hWnd, (HMENU)1, g_hInst, NULL);
        SendMessage(hEdit, WM_SETFONT, (WPARAM)f, TRUE);
        hClose = CreateWindowA("BUTTON", "Close", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            480, 320, 90, 28, hWnd, (HMENU)2, g_hInst, NULL);
        SendMessage(hClose, WM_SETFONT, (WPARAM)f, TRUE);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == 2) DestroyWindow(hWnd);
        break;
    case WM_SIZE: {
        RECT rc; GetClientRect(hWnd, &rc);
        int w = rc.right - rc.left, h = rc.bottom - rc.top;
        MoveWindow(hEdit, 10, 10, w-20, h-60, TRUE);
        MoveWindow(hClose, w-100, h-40, 90, 28, TRUE);
        break;
    }
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

void ShowTextWindow(HWND owner, const char* title, const std::string &content) {
    static bool clsReg = false;
    if (!clsReg) {
        WNDCLASSEXA wc = {0}; wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = TextWndProc; wc.hInstance = g_hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE+1);
        wc.lpszClassName = "CannawsTextWin";
        wc.hIcon = CreateSolidIcon(RGB(0,160,0), 32);
        wc.hIconSm = CreateSolidIcon(RGB(0,160,0), 16);
        RegisterClassExA(&wc); clsReg = true;
    }
    HWND w = CreateWindowA("CannawsTextWin", title,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 640, 420, owner, NULL, g_hInst, NULL);
    ShowWindow(w, SW_SHOW); UpdateWindow(w);
    HWND hEdit = GetDlgItem(w, 1);
    if (hEdit) SendMessageA(hEdit, WM_SETTEXT, 0, (LPARAM)content.c_str());
}

// ---------------------- About Window ----------------------
static LRESULT CALLBACK AboutWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hIconCtl = nullptr, hText = nullptr, hOk = nullptr;
    switch (msg) {
    case WM_CREATE: {
        HFONT f = GetUIFont();
        // Icon control
        hIconCtl = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_ICON,
            16, 16, 64, 64, hWnd, (HMENU)10, g_hInst, NULL);
        // Load icon from resources and set it
        HICON hIco = (HICON)LoadImageW(g_hInst, L"IDI_APP", IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR);
        if (!hIco) hIco = CreateSolidIcon(RGB(0,160,0), 48);
        if (hIco) SendMessageW(hIconCtl, STM_SETICON, (WPARAM)hIco, 0);

        // Text block
        hText = CreateWindowW(L"STATIC",
            L"Cannabis Work Station\r\nStrain browser and Cannabis calculator\r\n\r\nReleased on overgrow.com and icmag.com.\r\nAll data and tools are provided as-is.\r\n\r\n\u00A9 2025",
            WS_CHILD | WS_VISIBLE,
            96, 16, 380, 100, hWnd, (HMENU)11, g_hInst, NULL);
        SendMessage(hText, WM_SETFONT, (WPARAM)f, TRUE);

        // OK button
        hOk = CreateWindowW(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            380, 120, 80, 28, hWnd, (HMENU)IDOK, g_hInst, NULL);
        SendMessage(hOk, WM_SETFONT, (WPARAM)f, TRUE);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            DestroyWindow(hWnd);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE || wParam == VK_RETURN) {
            DestroyWindow(hWnd);
            return 0;
        }
        break;
    case WM_SIZE: {
        RECT rc; GetClientRect(hWnd, &rc);
        int w = rc.right - rc.left, h = rc.bottom - rc.top;
        // Keep icon at left, text fills, OK at bottom-right
        MoveWindow(hIconCtl, 16, 16, 64, 64, TRUE);
        MoveWindow(hText, 96, 16, w - 112, h - 68, TRUE);
        MoveWindow(hOk, w - 96, h - 44, 80, 28, TRUE);
        break;
    }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static void OpenAboutWindow(HWND owner) {
    static bool clsReg = false;
    if (!clsReg) {
        WNDCLASSEXW wc = {0}; wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = AboutWndProc; wc.hInstance = g_hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE+1);
        wc.lpszClassName = L"CannawsAboutWin";
        // Set class icons from resources
        wc.hIcon = (HICON)LoadImageW(g_hInst, L"IDI_APP", IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
        wc.hIconSm = (HICON)LoadImageW(g_hInst, L"IDI_APP", IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
        if (!wc.hIcon) wc.hIcon = CreateSolidIcon(RGB(0,160,0), 32);
        if (!wc.hIconSm) wc.hIconSm = CreateSolidIcon(RGB(0,160,0), 16);
        RegisterClassExW(&wc); clsReg = true;
    }
    HWND w = CreateWindowW(L"CannawsAboutWin", L"About Cannabis Work Station",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 500, 200, owner, NULL, g_hInst, NULL);
    ShowWindow(w, SW_SHOW); UpdateWindow(w);
}

// ---------------------- Strain Browser Window ----------------------
static ULONGLONG SB_TotalCSVBytes(){
    ULONGLONG total=0;
    WIN32_FIND_DATAA fd; HANDLE hFind = FindFirstFileA("db\\*.csv", &fd);
    if (hFind == INVALID_HANDLE_VALUE) return 0;
    do { ULARGE_INTEGER sz; sz.HighPart = fd.nFileSizeHigh; sz.LowPart = fd.nFileSizeLow; total += sz.QuadPart; } while (FindNextFileA(hFind, &fd));
    FindClose(hFind); return total;
}

static void SB_LoadCSV() {
    sb_rows.clear(); sb_headers.clear();
    WIN32_FIND_DATAA fd; HANDLE hFind = FindFirstFileA("db\\*.csv", &fd);
    if (hFind == INVALID_HANDLE_VALUE) return;
    ULONGLONG total = SB_TotalCSVBytes(); if (total == 0) total = 1;
    ShowLoadingWindow("Loading CSV files...");
    ULONGLONG done = 0;
    do {
        std::string path = std::string("db\\") + fd.cFileName;
        std::ifstream ifs(path, std::ios::binary);
        if (!ifs.is_open()) continue;
        // Size of current file
        ULARGE_INTEGER fsz; fsz.HighPart = fd.nFileSizeHigh; fsz.LowPart = fd.nFileSizeLow; ULONGLONG ftotal = fsz.QuadPart;
        std::string status = std::string("Loading: ") + fd.cFileName;
        UpdateLoadingProgress((int)(done*100 / total), status.c_str());
        std::string line;
        bool first = sb_rows.empty();
        while (std::getline(ifs, line)) {
            if (first && sb_headers.empty() && line.size()>=3 &&
                (unsigned char)line[0]==0xEF && (unsigned char)line[1]==0xBB && (unsigned char)line[2]==0xBF) {
                line = line.substr(3);
            }
            std::vector<std::string> fields = ParseCSVLine(line);
            if (fields.empty()) continue;
            if (first && sb_headers.empty()) { sb_headers = fields; first = false; continue; }
            sb_rows.push_back(fields);
            // progress based on bytes of this line (approx)
            done += (ULONGLONG)line.size() + 1;
            int pct = (int)(done*100 / total); if (pct > 99) pct = 99;
            UpdateLoadingProgress(pct, status.c_str());
        }
        // Advance to end of file ifstream may not have counted final newline
        done += (ftotal > 0 ? (ftotal - (done % (ftotal==0?1:ftotal))) : 0);
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
    UpdateLoadingProgress(100, "Loading complete.");
    CloseLoadingWindow();
}
// Load CSV from embedded RCDATA if available
static bool LoadCsvFromResource(){
    HRSRC hrs = FindResourceW(NULL, L"DBCSV", RT_RCDATA);
    if (!hrs) return false;
    HGLOBAL hgl = LoadResource(NULL, hrs); if (!hgl) return false;
    DWORD sz = SizeofResource(NULL, hrs); const char* data = (const char*)LockResource(hgl); if (!data || sz==0) return false;
    sb_rows.clear(); sb_headers.clear();
    ShowLoadingWindow("Loading embedded CSV...");
    // Parse by lines
    size_t total = sz; size_t done = 0; bool first=true; bool bomChecked=false;
    size_t start=0; for (size_t i=0;i<=total;++i){ bool eol = (i==total) || (data[i]=='\n'); if (!eol) continue; size_t len = (i>start && data[i-1]=='\r') ? (i-start-1) : (i-start);
        std::string line(data+start, data+start+len); start = i+1; done = i;
        if (!bomChecked){ bomChecked=true; if (line.size()>=3 && (unsigned char)line[0]==0xEF && (unsigned char)line[1]==0xBB && (unsigned char)line[2]==0xBF) line = line.substr(3); }
        auto f = ParseCSVLine(line);
        if (!f.empty()){
            if (first){ sb_headers=f; first=false; }
            else sb_rows.push_back(f);
        }
        int pct = (int)((done*100) / (total?total:1)); if (pct>99) pct=99; UpdateLoadingProgress(pct, "Loading embedded CSV...");
    }
    UpdateLoadingProgress(100, "Loading complete."); CloseLoadingWindow();
    return !sb_headers.empty();
}
static bool tryParseDouble(const std::string &s, double &v){ char *end=nullptr; v=strtod(s.c_str(), &end); if (end==s.c_str()) return false; while(*end){ if(!isspace((unsigned char)*end)) return false; ++end; } return true; }
static void SB_PopulateList(HWND hList, const std::string &term, int colIndex) {
    ListView_DeleteAllItems(hList);
    std::string low = term; std::transform(low.begin(), low.end(), low.begin(), ::tolower);
    std::vector<size_t> vis; vis.reserve(sb_rows.size());
    const size_t total = sb_rows.size();
    const bool heavy = total > 3000; // threshold for progress UI
    if (heavy) {
        const char* title = (!low.empty()? "Searching..." : ((!g_filterBreeder.empty())? "Filtering..." : (g_sortCol>=0? "Sorting..." : "Processing...")));
        ShowLoadingWindow(title);
        UpdateLoadingProgress(1, title);
        UpdateRenderingProgress(1, "Rendering...");
        // CPU stats and planned threads
        SYSTEM_INFO si; GetSystemInfo(&si);
        int logical = (int)si.dwNumberOfProcessors; if (logical <= 0) logical = 1;
        int threads = (int)std::thread::hardware_concurrency(); if (threads <= 0) threads = logical; if (threads > logical) threads = logical; if (threads > 8) threads = 8; if (threads < 2) threads = 2;
        wchar_t wbuf[128]; wsprintfW(wbuf, L"CPU: %d logical; Threads: %d", logical, threads);
        SetLoadingStats(wbuf);
        // Parallel scan for matches
        std::atomic<size_t> processed{0};
        size_t tcount = (size_t)threads; if (tcount > total) tcount = total > 0 ? 1 : 0;
        std::vector<std::thread> workers; workers.reserve(tcount);
        std::vector<std::vector<size_t>> buckets(tcount);
        auto workerFn = [&](size_t t){
            size_t start = (total * t) / tcount; size_t end = (total * (t+1)) / tcount;
            auto &out = buckets[t]; out.reserve((end>start)? ((end-start)/2) : 0);
            for (size_t i=start; i<end; ++i){
                const auto &row = sb_rows[i];
                bool match = term.empty();
                if (!match) {
                    if (colIndex < 0) {
                        std::string concat;
                        for (auto &f : row) { concat += f; concat += '\t'; }
                        std::transform(concat.begin(), concat.end(), concat.begin(), ::tolower);
                        match = (concat.find(low) != std::string::npos);
                    } else if (colIndex < (int)row.size()) {
                        std::string cell = row[colIndex];
                        std::transform(cell.begin(), cell.end(), cell.begin(), ::tolower);
                        match = (cell.find(low) != std::string::npos);
                    }
                }
                if (match && !g_advTerm.empty()){
                    bool ok=false;
                    auto contains=[&](int idx){ if (idx>=0 && idx < (int)row.size()){ std::string v=row[idx]; std::transform(v.begin(),v.end(),v.begin(),::tolower); return v.find(g_advTerm)!=std::string::npos; } return false; };
                    if (!g_advUseSpecific){
                        std::string concat; for (auto &f: row){ concat+=f; concat+='\t'; }
                        std::transform(concat.begin(), concat.end(), concat.begin(), ::tolower);
                        ok = (concat.find(g_advTerm) != std::string::npos);
                    } else {
                        if (g_advUseName) ok = ok || contains(0);
                        if (g_advUseBreeder) ok = ok || contains(g_idxBreeder);
                        if (g_advUseEffects) ok = ok || contains(g_idxEffects);
                        if (g_advUseFlavor) ok = ok || contains(g_idxFlavor);
                        if (g_advUseAilment) ok = ok || contains(g_idxAilment);
                    }
                    if (!ok) match = false;
                }
                if (match && !g_filterBreeder.empty() && g_idxBreeder>=0 && g_idxBreeder<(int)row.size()){
                    std::string b = row[g_idxBreeder]; std::transform(b.begin(), b.end(), b.begin(), ::tolower);
                    if (b.find(g_filterBreeder) == std::string::npos) match = false;
                }
                if (match) out.push_back(i);
                size_t p = ++processed;
                if ((p & 0x3FF) == 0) {
                    int pct = (int)((p * 100) / (total?total:1)); if (pct < 1) pct=1; if (pct>100) pct=100;
                    UpdateLoadingProgress(pct, title);
                }
            }
        };
        if (tcount <= 1){ workerFn(0); }
        else {
            for (size_t t=0; t<tcount; ++t) workers.emplace_back(workerFn, t);
            // Update loop while workers run
            while (processed < total){ int pct = (int)((processed.load() * 100) / (total?total:1)); if (pct < 1) pct=1; if (pct>100) pct=100; UpdateLoadingProgress(pct, title); PumpMessages(); Sleep(10); }
            for (auto &th : workers) th.join();
        }
        // Merge buckets in order to preserve original order
        for (size_t t=0; t<tcount; ++t){ auto &b = buckets[t]; vis.insert(vis.end(), b.begin(), b.end()); }
        UpdateLoadingProgress(100, "Processing...");
    } else {
        // Non-heavy single-thread path
        for (size_t i=0;i<sb_rows.size();++i) {
            const auto &row = sb_rows[i];
            bool match = term.empty();
            if (!match) {
                if (colIndex < 0) {
                    std::string concat; for (auto &f : row) { concat += f; concat += '\t'; }
                    std::transform(concat.begin(), concat.end(), concat.begin(), ::tolower);
                    match = (concat.find(low) != std::string::npos);
                } else if (colIndex < (int)row.size()) {
                    std::string cell = row[colIndex]; std::transform(cell.begin(), cell.end(), cell.begin(), ::tolower);
                    match = (cell.find(low) != std::string::npos);
                }
            }
            if (match && !g_advTerm.empty()){
                bool ok=false;
                auto contains=[&](int idx){ if (idx>=0 && idx < (int)row.size()){ std::string v=row[idx]; std::transform(v.begin(),v.end(),v.begin(),::tolower); return v.find(g_advTerm)!=std::string::npos; } return false; };
                if (!g_advUseSpecific){ std::string concat; for (auto &f: row){ concat+=f; concat+='\t'; } std::transform(concat.begin(), concat.end(), concat.begin(), ::tolower); ok = (concat.find(g_advTerm) != std::string::npos); }
                else { if (g_advUseName) ok = ok || contains(0); if (g_advUseBreeder) ok = ok || contains(g_idxBreeder); if (g_advUseEffects) ok = ok || contains(g_idxEffects); if (g_advUseFlavor) ok = ok || contains(g_idxFlavor); if (g_advUseAilment) ok = ok || contains(g_idxAilment); }
                if (!ok) match = false;
            }
            if (match && !g_filterBreeder.empty() && g_idxBreeder>=0 && g_idxBreeder<(int)row.size()){
                std::string b = row[g_idxBreeder]; std::transform(b.begin(), b.end(), b.begin(), ::tolower);
                if (b.find(g_filterBreeder) == std::string::npos) match = false;
            }
            if (match) vis.push_back(i);
        }
    }
    if (heavy) { UpdateLoadingProgress(100, "Sorting..."); }
    if (g_sortCol >= 0) {
        std::stable_sort(vis.begin(), vis.end(), [&](size_t a, size_t b){
            const std::string sa = (g_sortCol < (int)sb_rows[a].size()? sb_rows[a][g_sortCol] : std::string());
            const std::string sb = (g_sortCol < (int)sb_rows[b].size()? sb_rows[b][g_sortCol] : std::string());
            double da, db; bool na = tryParseDouble(sa, da), nb = tryParseDouble(sb, db);
            int cmp;
            if (na && nb) {
                if (da < db) cmp = -1; else if (da > db) cmp = 1; else cmp = 0;
            } else {
                std::string la=sa, lb=sb; std::transform(la.begin(), la.end(), la.begin(), ::tolower); std::transform(lb.begin(), lb.end(), lb.begin(), ::tolower);
                cmp = la.compare(lb);
            }
            return g_sortAsc ? (cmp < 0) : (cmp > 0);
        });
    }
    if (heavy) { UpdateRenderingProgress(1, "Rendering..."); }
    for (size_t idxVis=0; idxVis<vis.size(); ++idxVis) {
        const auto &row = sb_rows[vis[idxVis]];
        // Use visible column map to populate
        int firstModelCol = g_visibleColMap.empty() ? 0 : g_visibleColMap[0];
        std::wstring w0;
        if (firstModelCol >= 0 && firstModelCol < (int)row.size()) w0 = Utf8ToWide(row[firstModelCol]);
        LVITEMW item = {0}; item.mask = LVIF_TEXT; item.iItem = (int)ListView_GetItemCount(hList);
        item.pszText = (LPWSTR)(w0.empty()?L"":w0.c_str());
        int idx = (int)SendMessageW(hList, LVM_INSERTITEMW, 0, (LPARAM)&item);
        for (int vi=1; vi<(int)g_visibleColMap.size(); ++vi) {
            int mc = g_visibleColMap[vi];
            LVITEMW sub = {0}; sub.iSubItem = vi;
            std::wstring ws;
            if (mc >= 0 && mc < (int)row.size()) ws = Utf8ToWide(row[mc]);
            sub.pszText = (LPWSTR)(ws.empty()?L"":ws.c_str());
            SendMessageW(hList, LVM_SETITEMTEXTW, (WPARAM)idx, (LPARAM)&sub);
        }
        if (heavy && (idxVis % 512 == 0 || idxVis+1 == vis.size())){
            int pct = (int)(((idxVis+1) * 100) / (vis.size()?vis.size():1)); if (pct < 1) pct = 1; if (pct > 100) pct = 100;
            UpdateRenderingProgress(pct, "Rendering...");
        }
    }
    if (heavy) { UpdateLoadingProgress(100, "Done."); UpdateRenderingProgress(100, "Done."); CloseLoadingWindow(); }
    g_lastVisIndices = vis;
}

static LRESULT CALLBACK StrainBrowserProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hList=nullptr, hSearch=nullptr, hBtnSearch=nullptr, hBtnLoad=nullptr, hGrpList=nullptr, hGrpSearch=nullptr;
    switch (msg) {
    case WM_CREATE: {
        HFONT f = GetUIFont();
        hGrpSearch = CreateWindowA("BUTTON", "Find Strains", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            10, 10, 660, 70, hWnd, (HMENU)0, g_hInst, NULL);
        SendMessage(hGrpSearch, WM_SETFONT, (WPARAM)f, TRUE);
        hGrpList = CreateWindowA("BUTTON", "Results", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            10, 90, 660, 300, hWnd, (HMENU)0, g_hInst, NULL);
        SendMessage(hGrpList, WM_SETFONT, (WPARAM)f, TRUE);
        hSearch = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            20, 35, 420, 24, hWnd, (HMENU)IDC_SB_SEARCH, g_hInst, NULL);
        SendMessage(hSearch, WM_SETFONT, (WPARAM)f, TRUE);
        hBtnSearch = CreateWindowA("BUTTON", "Search", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            450, 35, 100, 24, hWnd, (HMENU)IDC_SB_BTN_SRCH, g_hInst, NULL);
        SendMessage(hBtnSearch, WM_SETFONT, (WPARAM)f, TRUE);
        hBtnLoad = CreateWindowA("BUTTON", "Reload CSV", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            555, 35, 100, 24, hWnd, (HMENU)IDC_SB_BTN_LOAD, g_hInst, NULL);
        SendMessage(hBtnLoad, WM_SETFONT, (WPARAM)f, TRUE);
        INITCOMMONCONTROLSEX icex = { sizeof(INITCOMMONCONTROLSEX), ICC_LISTVIEW_CLASSES | ICC_USEREX_CLASSES }; InitCommonControlsEx(&icex);
        hList = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
            20, 110, 640, 240, hWnd, (HMENU)IDC_SB_LIST, g_hInst, NULL);
        SendMessage(hList, WM_SETFONT, (WPARAM)f, TRUE);
        {
            HWND hh = ListView_GetHeader(hList);
            if (hh) SendMessage(hh, WM_SETFONT, (WPARAM)f, TRUE);
        }
        SendMessage(hList, CCM_SETUNICODEFORMAT, TRUE, 0);
        ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        SB_LoadCSV();
        // Init columns
        int colCount = (int)sb_headers.size(); if (colCount == 0) colCount = 1;
        for (int i=0;i<colCount;++i) {
            LVCOLUMNW col = {0}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM; col.cx = (i==0?200:120);
            std::string raw = (i<(int)sb_headers.size()? sb_headers[i] : std::string());
            std::string name = NormalizeHeader(raw, i);
            std::wstring wname = Utf8ToWide(name);
            col.pszText = (LPWSTR)wname.c_str(); col.iSubItem = i; SendMessageW(hList, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&col);
        }
        SB_PopulateList(hList, "", -1);
        AutosizeColumns(hList);
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDC_SB_BTN_SRCH) {
            char buf[512]={0}; SendMessageA(GetDlgItem(hWnd, IDC_SB_SEARCH), WM_GETTEXT, 512, (LPARAM)buf);
            SB_PopulateList(GetDlgItem(hWnd, IDC_SB_LIST), buf, -1);
        } else if (id == IDC_SB_BTN_LOAD) {
            SB_LoadCSV();
            // Rebuild columns
            HWND hListCtl = GetDlgItem(hWnd, IDC_SB_LIST);
            while (ListView_DeleteColumn(hListCtl, 0)) {}
            int colCount = (int)sb_headers.size(); if (colCount == 0) colCount = 1;
            for (int i=0;i<colCount;++i) {
                LVCOLUMNW col = {0}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM; col.cx = (i==0?200:120);
                std::string raw = (i<(int)sb_headers.size()? sb_headers[i] : std::string());
                std::string name = NormalizeHeader(raw, i);
                std::wstring wname = Utf8ToWide(name);
                col.pszText = (LPWSTR)wname.c_str(); col.iSubItem = i; SendMessageW(hListCtl, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&col);
            }
            SB_PopulateList(hListCtl, "", -1);
            AutosizeColumns(hListCtl);
        } else if (HIWORD(wParam) == NM_DBLCLK && LOWORD(wParam) == IDC_SB_LIST) {
            // Not used here; handle via WM_NOTIFY
        }
        break;
    }
    case WM_NOTIFY: {
        LPNMHDR nh = (LPNMHDR)lParam;
        if (nh->idFrom == IDC_SB_LIST && nh->code == NM_DBLCLK) {
            int sel = ListView_GetNextItem(nh->hwndFrom, -1, LVNI_SELECTED);
            if (sel >= 0) {
                // Build a detail string
                std::stringstream ss; ss << "Entry details\n\n";
                for (int c=0;c<(int)sb_headers.size();++c) {
                    char buf[1024]={0}; LV_GetItemTextA(nh->hwndFrom, sel, c, buf, 1023);
                    ss << (c<(int)sb_headers.size()? sb_headers[c] : std::string("Col ")+std::to_string(c+1)) << ": " << buf << "\n";
                }
                ShowTextWindow(hWnd, "Strain Entry", ss.str());
            }
        } else if (nh->idFrom == IDC_SB_LIST && nh->code == LVN_COLUMNCLICK) {
            LPNMLISTVIEW pnm = (LPNMLISTVIEW)lParam;
            int col = pnm->iSubItem;
            if (g_sortCol == col) g_sortAsc = !g_sortAsc; else { g_sortCol = col; g_sortAsc = true; }
            SB_PopulateList(GetDlgItem(hWnd, IDC_SB_LIST), "", -1);
            AutosizeColumns(GetDlgItem(hWnd, IDC_SB_LIST));
        }
        break;
    }
    case WM_CLOSE: DestroyWindow(hWnd); break;
    case WM_DESTROY: return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

void OpenStrainBrowser(HWND owner) {
    static bool clsReg=false;
    if (!clsReg) {
        WNDCLASSEXA wc = {0}; wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = StrainBrowserProc; wc.hInstance = g_hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE+1);
        wc.lpszClassName = "CannawsStrainBrowser";
        wc.hIcon = CreateSolidIcon(RGB(0,120,215), 32);
        wc.hIconSm = CreateSolidIcon(RGB(0,120,215), 16);
        RegisterClassExA(&wc); clsReg=true;
    }
    HWND w = CreateWindowA("CannawsStrainBrowser", "Strain Browser",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 700, 430, owner, NULL, g_hInst, NULL);
    ShowWindow(w, SW_SHOW); UpdateWindow(w);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_hFont = GetUIFont();
        // Main strain list as ListView report
        INITCOMMONCONTROLSEX icex = { sizeof(INITCOMMONCONTROLSEX), ICC_LISTVIEW_CLASSES }; InitCommonControlsEx(&icex);
        g_hList = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | WS_VSCROLL,
            10, 10, 740, 390, hWnd, (HMENU)IDC_LIST, g_hInst, NULL);
        SendMessage(g_hList, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        {
            HWND hHdr = ListView_GetHeader(g_hList);
            if (hHdr) SendMessage(hHdr, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        }
        SendMessage(g_hList, CCM_SETUNICODEFORMAT, TRUE, 0);
        ListView_SetExtendedListViewStyle(g_hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        g_grpRight = CreateWindowA("BUTTON", "Tools", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            770, 5, 240, 500, hWnd, (HMENU)0, g_hInst, NULL);
        SendMessage(g_grpRight, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        g_scrollBar = CreateWindowA("SCROLLBAR", "", WS_CHILD | WS_VISIBLE | SBS_VERT,
            990, 25, 16, 400, hWnd, NULL, g_hInst, NULL);
        g_hSearch = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            780, 25, 160, 22, hWnd, (HMENU)IDC_EDIT_SRCH, g_hInst, NULL);
        SendMessage(g_hSearch, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        CreateWindowA("BUTTON", "Search", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            950, 25, 50, 22, hWnd, (HMENU)IDC_BTN_SRCH, g_hInst, NULL);
        SendMessage(GetDlgItem(hWnd, IDC_BTN_SRCH), WM_SETFONT, (WPARAM)g_hFont, TRUE);
        CreateWindowA("BUTTON", "Show All", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 57, 220, 26, hWnd, (HMENU)IDC_BTN_SHOWALL, g_hInst, NULL);
        SendMessage(GetDlgItem(hWnd, IDC_BTN_SHOWALL), WM_SETFONT, (WPARAM)g_hFont, TRUE);
        // Breeders window launcher button (replaces previous combobox)
        CreateWindowA("BUTTON", "Breeders…", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 89, 220, 26, hWnd, (HMENU)IDC_BTN_BREEDERS, g_hInst, NULL);
        SendMessage(GetDlgItem(hWnd, IDC_BTN_BREEDERS), WM_SETFONT, (WPARAM)g_hFont, TRUE);
        // Advanced search now available via Filters menu; remove inline traits controls

        g_btnPunnett = CreateWindowA("BUTTON", "Punnett Square", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 155, 220, 28, hWnd, (HMENU)IDC_BTN_PUNNET, g_hInst, NULL);
        g_btnNutrient = CreateWindowA("BUTTON", "Nutrient Levels", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 191, 220, 28, hWnd, (HMENU)IDC_BTN_NUTRI, g_hInst, NULL);
        g_btnNPK = CreateWindowA("BUTTON", "NPK Ratio", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 227, 220, 28, hWnd, (HMENU)IDC_BTN_MACRO, g_hInst, NULL);
        g_btnYield = CreateWindowA("BUTTON", "Yield & Height (EXP)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 263, 220, 28, hWnd, (HMENU)IDC_BTN_YIELD, g_hInst, NULL);
        g_btnTimeline = CreateWindowA("BUTTON", "Growth Timelines", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 299, 220, 28, hWnd, (HMENU)IDC_BTN_GTIMEL, g_hInst, NULL);
        g_btnLight = CreateWindowA("BUTTON", "Light Calculator", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 335, 220, 28, hWnd, (HMENU)IDC_BTN_LIGHT, g_hInst, NULL);
        g_btnGpsqft = CreateWindowA("BUTTON", "Grams / sqft", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 371, 220, 28, hWnd, (HMENU)IDC_BTN_GPSQFT, g_hInst, NULL);
        g_btnMeas = CreateWindowA("BUTTON", "Measurement Conv", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 407, 220, 28, hWnd, (HMENU)IDC_BTN_MEAS, g_hInst, NULL);
        CreateWindowA("BUTTON", "Water Calculator", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 443, 220, 28, hWnd, (HMENU)ID_TOOLS_WATER, g_hInst, NULL);
        HWND btns[] = { g_btnPunnett, g_btnNutrient, g_btnNPK, g_btnYield, g_btnTimeline, g_btnLight, g_btnGpsqft, g_btnMeas };
        for (int i=0;i<8;++i) {
            if (!btns[i]) continue;
            SendMessage(btns[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
        }
        // Menu bar
        HMENU hMenu = BuildMenuBar(hWnd); SetMenu(hWnd, hMenu); DrawMenuBar(hWnd);
        // Initial CSV load into main list (single loading dialog during startup)
        ShowLoadingWindow("Initializing…");
        LoadCSVFiles();
        // Apply saved UI preferences (column visibility, breeder filter)
        LoadUIPreferences();
        SetupListFromCurrentData();
        CloseLoadingWindow();
        LayoutControls(hWnd);
        AutoSizeMainWindowToFitControls(hWnd);
        break;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDC_BTN_SHOWALL) {
            ShowAllEntries();
        } else if (id == IDC_BTN_SRCH) {
            char buf[512] = {0};
            SendMessageA(g_hSearch, WM_GETTEXT, (WPARAM)512, (LPARAM)buf);
            SearchEntries(buf);
        } else if (id == ID_FILTERS_ADVSEARCH) {
            OpenAdvancedSearchWindow(hWnd);
        } else if (id == IDC_BTN_BREEDERS) {
            OpenBreedersWindow(hWnd);
        } else if (id == ID_FILE_OPEN) {
            if (!PromptSaveIfDirty(hWnd)) break;
            std::wstring path; if (ShowOpenDialog(path)) { if (LoadCsvFromPath(path)) { g_currentCsvPathW=path; g_dirty=false; SetupListFromCurrentData(); } else MessageBoxW(hWnd, L"Failed to open CSV.", L"Error", MB_OK|MB_ICONERROR); }
        } else if (id == ID_FILE_SAVE) {
            if (g_currentCsvPathW.empty()) {
                std::wstring path; if (ShowSaveDialog(path, L"Save CSV")) { if (!SaveCsvToPath(path)) MessageBoxW(hWnd, L"Failed to save.", L"Error", MB_OK|MB_ICONERROR); else { g_currentCsvPathW=path; g_dirty=false; } }
            } else {
                if (!SaveCsvToPath(g_currentCsvPathW)) MessageBoxW(hWnd, L"Failed to save.", L"Error", MB_OK|MB_ICONERROR); else g_dirty=false;
            }
        } else if (id == ID_FILE_SAVEAS) {
            std::wstring path; if (ShowSaveDialog(path, L"Save CSV As")) { if (!SaveCsvToPath(path)) MessageBoxW(hWnd, L"Failed to save.", L"Error", MB_OK|MB_ICONERROR); else { g_currentCsvPathW=path; g_dirty=false; } }
        } else if (id == ID_FILE_BACKUP) {
            std::wstring path; if (ShowSaveDialog(path, L"Backup CSV")) { if (!SaveCsvToPath(path)) MessageBoxW(hWnd, L"Failed to write backup.", L"Error", MB_OK|MB_ICONERROR); }
        } else if (id == ID_FILE_RELOAD) {
            if (!PromptSaveIfDirty(hWnd)) break;
            if (!g_currentCsvPathW.empty()) {
                if (LoadCsvFromPath(g_currentCsvPathW)) { g_dirty=false; SetupListFromCurrentData(); } else MessageBoxW(hWnd, L"Failed to reload CSV.", L"Error", MB_OK|MB_ICONERROR);
            } else {
                ShowLoadingWindow("Reloading…");
                LoadCSVFiles();
                SetupListFromCurrentData();
                CloseLoadingWindow();
            }
        } else if (id == ID_FILE_EXPORTFLT) {
            std::wstring path; if (ShowSaveDialog(path, L"Export Filtered View")){
                if (!ExportFilteredCsv(path)) MessageBoxW(hWnd, L"Failed to export.", L"Error", MB_OK|MB_ICONERROR);
            }
        } else if (id == ID_FILE_QUICKBACK) {
            if (!QuickBackupWithRotation()) MessageBoxW(hWnd, L"Failed to create backup.", L"Error", MB_OK|MB_ICONERROR);
        } else if (id == ID_FILE_EXIT) {
            if (PromptSaveIfDirty(hWnd)) PostMessage(hWnd, WM_CLOSE, 0, 0);
        } else if (id == ID_EDIT_EDITCELL) {
            int sel = ListView_GetNextItem(g_hList, -1, LVNI_SELECTED);
            if (sel >= 0) BeginEditCell(hWnd, sel, 0);
        } else if (id == ID_EDIT_EDITROW) {
            // Simple behavior: start editing first column; future: open row dialog
            int sel = ListView_GetNextItem(g_hList, -1, LVNI_SELECTED);
            if (sel >= 0) BeginEditCell(hWnd, sel, 0);
        } else if (id == ID_EDIT_CLEARFILTERS) {
            ShowAllEntries();
        } else if (id == ID_EDIT_ADDROW) {
            OpenAddRowWindow(hWnd);
        } else if (id == ID_TOOLS_PUNNETT) {
            OpenPunnettWindow(hWnd);
        } else if (id == ID_TOOLS_NUTRIENT) {
            OpenNutrientWindow(hWnd);
        } else if (id == ID_TOOLS_MACRO) {
            OpenNPKWindow(hWnd);
        } else if (id == ID_TOOLS_YIELD) {
            OpenYieldHeightWindow(hWnd);
        } else if (id == ID_TOOLS_TIMELINE) {
            OpenTimelinesWindow(hWnd);
        } else if (id == ID_TOOLS_LIGHT) {
            OpenLightWindow(hWnd);
        } else if (id == ID_TOOLS_GPSQFT) {
            OpenGramsPerSqFtWindow(hWnd);
        } else if (id == ID_TOOLS_MEASURE) {
            OpenMeasurementWindow(hWnd);
        } else if (id == ID_TOOLS_WATER) {
            OpenWaterCalcWindow(hWnd);
        } else if (id == ID_VIEW_COLUMNS) {
            OpenColumnsWindow(hWnd);
        } else if (id == ID_HELP_DOCS) {
            OpenEmbeddedHtmlDocs();
        } else if (id == ID_HELP_ABOUT) {
            OpenAboutWindow(hWnd);
        } else if (id == IDC_BTN_PUNNET) {
            OpenPunnettWindow(hWnd);
        } else if (id == IDC_BTN_NUTRI) {
            OpenNutrientWindow(hWnd);
        } else if (id == IDC_BTN_MACRO) {
            OpenNPKWindow(hWnd);
        } else if (id == IDC_BTN_YIELD) {
            OpenYieldHeightWindow(hWnd);
        } else if (id == IDC_BTN_GTIMEL) {
            OpenTimelinesWindow(hWnd);
        } else if (id == IDC_BTN_LIGHT) {
            OpenLightWindow(hWnd);
        } else if (id == IDC_BTN_GPSQFT) {
            OpenGramsPerSqFtWindow(hWnd);
        } else if (id == IDC_BTN_MEAS) {
            OpenMeasurementWindow(hWnd);
        } else if (LOWORD(wParam) == IDC_CELL_EDIT && HIWORD(wParam) == EN_KILLFOCUS) {
            CommitCellEdit(hWnd, true);
        }
        break;
    }
    case WM_NOTIFY: {
        LPNMHDR nh = (LPNMHDR)lParam;
        if (nh->idFrom == IDC_LIST && nh->code == NM_DBLCLK) {
            LPNMITEMACTIVATE ia = (LPNMITEMACTIVATE)lParam;
            if (ia->iItem >= 0) {
                int col = ia->iSubItem >= 0 ? ia->iSubItem : 0;
                BeginEditCell(hWnd, ia->iItem, col);
            }
        } else if (nh->idFrom == IDC_LIST && nh->code == LVN_COLUMNCLICK) {
            LPNMLISTVIEW pnm = (LPNMLISTVIEW)lParam;
            int visCol = pnm->iSubItem;
            if (visCol < 0 || visCol >= (int)g_visibleColMap.size()) visCol = 0;
            int modelCol = g_visibleColMap[visCol];
            if (g_sortCol == modelCol) g_sortAsc = !g_sortAsc; else { g_sortCol = modelCol; g_sortAsc = true; }
            char buf[512] = {0}; SendMessageA(g_hSearch, WM_GETTEXT, (WPARAM)512, (LPARAM)buf);
            SB_PopulateList(g_hList, buf, -1);
            AutosizeColumns(g_hList);
        }
        break;
    }
    case WM_SIZE: {
        LayoutControls(hWnd);
        break;
    }
    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        if (x >= g_splitX-3 && x <= g_splitX+3) {
            SetCapture(hWnd); g_dragSplit = true;
        }
        break;
    }
    case WM_LBUTTONUP: if (g_dragSplit){ ReleaseCapture(); g_dragSplit=false; } break;
    case WM_MOUSEMOVE: if (g_dragSplit){ g_splitX = GET_X_LPARAM(lParam); LayoutControls(hWnd);} break;
    case WM_SETCURSOR: {
        POINT p; GetCursorPos(&p); ScreenToClient(hWnd,&p);
        if (p.x >= g_splitX-3 && p.x <= g_splitX+3) { SetCursor(LoadCursor(NULL, IDC_SIZEWE)); return TRUE; }
        break;
    }
    case WM_VSCROLL: {
        if ((HWND)lParam == g_scrollBar) {
            SCROLLINFO si = { sizeof(SCROLLINFO) }; si.fMask = SIF_ALL; GetScrollInfo(g_scrollBar, SB_CTL, &si);
            int pos = si.nPos;
            switch (LOWORD(wParam)){
                case SB_LINEUP: pos -= 20; break;
                case SB_LINEDOWN: pos += 20; break;
                case SB_PAGEUP: pos -= (int)si.nPage; break;
                case SB_PAGEDOWN: pos += (int)si.nPage; break;
                case SB_THUMBTRACK: pos = si.nTrackPos; break;
            }
            if (pos < si.nMin) pos = si.nMin;
            if (pos > si.nMax - (int)si.nPage) pos = si.nMax - (int)si.nPage;
            g_toolsScrollY = pos; si.nPos = pos; SetScrollInfo(g_scrollBar, SB_CTL, &si, TRUE);
            LayoutControls(hWnd);
            return 0;
        }
        break;
    }
    case WM_DESTROY:
        SaveUIPreferences();
        {
            RECT rc; if (GetWindowRect(hWnd, &rc)){
                SettingsWriteInt(L"MainWindow", L"X", rc.left);
                SettingsWriteInt(L"MainWindow", L"Y", rc.top);
                SettingsWriteInt(L"MainWindow", L"W", rc.right-rc.left);
                SettingsWriteInt(L"MainWindow", L"H", rc.bottom-rc.top);
            }
        }
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    return 0;
}

// Compute and set an appropriate dropped width so long breeder names are fully visible
static void UpdateBreederComboDropWidth(){
    if (!g_hBreederCombo) return;
    int count = (int)SendMessageW(g_hBreederCombo, CB_GETCOUNT, 0, 0);
    if (count <= 0) return;
    HDC hdc = GetDC(g_hBreederCombo);
    HFONT old = (HFONT)SelectObject(hdc, g_hFont);
    int maxW = 0;
    for (int i=0;i<count;++i){
        LRESULT len = SendMessageW(g_hBreederCombo, CB_GETLBTEXTLEN, i, 0);
        if (len == CB_ERR) continue;
        // Reserve space for terminating null when retrieving text
        std::wstring w; w.resize((size_t)len + 1);
        LRESULT got = SendMessageW(g_hBreederCombo, CB_GETLBTEXT, i, (LPARAM)&w[0]);
        if (got == CB_ERR) continue;
        if ((size_t)got < w.size()) w.resize((size_t)got);
        SIZE sz={0,0};
        if (!w.empty()) GetTextExtentPoint32W(hdc, w.c_str(), (int)w.size(), &sz);
        if (sz.cx > maxW) maxW = sz.cx;
    }
    SelectObject(hdc, old); ReleaseDC(g_hBreederCombo, hdc);
    RECT rc; GetWindowRect(g_hBreederCombo, &rc);
    int controlW = rc.right - rc.left;
    int scrollW = GetSystemMetrics(SM_CXVSCROLL);
    int margin = 32;
    int dropW = maxW + scrollW + margin;
    if (dropW < controlW) dropW = controlW;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    if (dropW > screenW - 40) dropW = screenW - 40;
    SendMessageW(g_hBreederCombo, CB_SETDROPPEDWIDTH, dropW, 0);
}

// In-place cell editing implementation
static void BeginEditCell(HWND hWnd, int row, int col){
    if (!g_hList) return; if (g_hCellEdit) { CommitCellEdit(hWnd, true); }
    RECT rc; rc.left = LVIR_BOUNDS; rc.top = col; SendMessageW(g_hList, LVM_GETSUBITEMRECT, (WPARAM)row, (LPARAM)&rc);
    MapWindowPoints(g_hList, hWnd, (LPPOINT)&rc, 2);
    wchar_t wbuf[1024]=L"";
    // Get current text from model (sb_rows)
    std::string cur; if (row >=0 && row < (int)sb_rows.size() && col >=0 && col < (int)sb_rows[row].size()) cur = sb_rows[row][col];
    std::wstring wcur = Utf8ToWide(cur);
    g_hCellEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", wcur.c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        rc.left, rc.top, rc.right-rc.left, rc.bottom-rc.top, hWnd, (HMENU)IDC_CELL_EDIT, g_hInst, NULL);
    SendMessage(g_hCellEdit, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    g_editRow = row; g_editCol = col;
    SetFocus(g_hCellEdit);
    SendMessageW(g_hCellEdit, EM_SETSEL, 0, -1);
}
static void CommitCellEdit(HWND hWnd, bool commit){
    if (!g_hCellEdit) return;
    if (commit && g_editRow>=0 && g_editRow < (int)sb_rows.size() && g_editCol>=0){
        wchar_t wtext[2048]={0}; GetWindowTextW(g_hCellEdit, wtext, 2047);
        int len = WideCharToMultiByte(CP_UTF8, 0, wtext, -1, NULL, 0, NULL, NULL);
        std::string u8; if (len>1){ u8.resize(len-1); WideCharToMultiByte(CP_UTF8, 0, wtext, -1, &u8[0], len, NULL, NULL); }
        if (g_editCol >= (int)sb_rows[g_editRow].size()) sb_rows[g_editRow].resize(g_editCol+1);
        sb_rows[g_editRow][g_editCol] = u8;
        LVITEMW sub = {0}; sub.iSubItem = g_editCol; std::wstring w = Utf8ToWide(u8); sub.pszText = (LPWSTR)(w.empty()?L"":w.c_str());
        SendMessageW(g_hList, LVM_SETITEMTEXTW, (WPARAM)g_editRow, (LPARAM)&sub);
        g_dirty = true;
    }
    DestroyWindow(g_hCellEdit); g_hCellEdit=nullptr; g_editRow=-1; g_editCol=-1;
}

// ---------------------- Breeders Picker Window ----------------------
static void BreedersPopulate(HWND hList, const std::wstring &filter){
    SendMessageW(hList, LB_RESETCONTENT, 0, 0);
    SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)L"All Breeders");
    std::wstring f = filter; for (auto &ch : f){ ch = (wchar_t)towlower(ch); }
    for (const auto &b : g_uniqueBreeders) {
        std::wstring wb = Utf8ToWide(b);
        if (!f.empty()){
            std::wstring lw = wb; for (auto &ch : lw){ ch = (wchar_t)towlower(ch); }
            if (lw.find(f) == std::wstring::npos) continue;
        }
        SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)wb.c_str());
    }
}

// ---------------------- Columns Visibility Window ----------------------
// Custom message for spacebar toggle from listbox subclass
#ifndef WM_APP
#define WM_APP 0x8000
#endif
#define WM_COL_TOGGLE (WM_APP + 101)

static LRESULT CALLBACK ColumnsListBoxProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam){
    WNDPROC prev = (WNDPROC)GetPropW(hwnd, L"PrevProc");
    HWND parent = (HWND)GetPropW(hwnd, L"ParentWnd");
    if (msg == WM_KEYDOWN && wParam == VK_SPACE){
        LRESULT sel = SendMessageW(hwnd, LB_GETCURSEL, 0, 0);
        if (sel != LB_ERR && parent){ PostMessageW(parent, WM_COL_TOGGLE, (WPARAM)sel, 0); return 0; }
    }
    if (msg == WM_LBUTTONDOWN){
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        LRESULT r = SendMessageW(hwnd, LB_ITEMFROMPOINT, 0, MAKELPARAM(x,y));
        int idx = LOWORD(r); BOOL outside = HIWORD(r);
        if (!outside && idx != LB_ERR){
            SendMessageW(hwnd, LB_SETCURSEL, idx, 0);
            if (parent){ PostMessageW(parent, WM_COL_TOGGLE, (WPARAM)idx, 0); return 0; }
        }
    }
    return prev ? CallWindowProcW(prev, hwnd, msg, wParam, lParam) : DefWindowProcW(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK ColumnsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    static HWND hLB = nullptr, hLbl = nullptr;
    static std::vector<bool> lbChecks;
    switch(msg){
    case WM_CREATE:{
        HFONT f = GetUIFont();
        CreateWindowA("BUTTON","Columns",WS_CHILD|WS_VISIBLE|BS_GROUPBOX,10,10,360,320,hWnd,(HMENU)0,g_hInst,NULL);
        hLbl = CreateWindowA("STATIC","Click to toggle columns:",WS_CHILD|WS_VISIBLE,20,30,360,18,hWnd,(HMENU)0,g_hInst,NULL);
        hLB = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD|WS_VISIBLE|WS_VSCROLL|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|LBS_NOINTEGRALHEIGHT,
                              20, 52, 320, 260, hWnd, (HMENU)1000, g_hInst, NULL);
        SendMessageW(hLB, WM_SETFONT, (WPARAM)f, TRUE);
        // Populate
        lbChecks.assign(sb_headers.size(), true);
        if ((int)g_colVisible.size() == (int)sb_headers.size()){
            for (size_t i=0;i<g_colVisible.size();++i) lbChecks[i] = g_colVisible[i];
        }
        for (int i=0;i<(int)sb_headers.size(); ++i){
            std::wstring w = Utf8ToWide(NormalizeHeader(sb_headers[i], i));
            SendMessageW(hLB, LB_ADDSTRING, 0, (LPARAM)w.c_str());
        }
        // Subclass listbox for spacebar toggling
        SetPropW(hLB, L"ParentWnd", hWnd);
        SetPropW(hLB, L"PrevProc", (HANDLE)SetWindowLongPtrW(hLB, GWLP_WNDPROC, (LONG_PTR)ColumnsListBoxProc));

        HWND ok = CreateWindowA("BUTTON","OK",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,200, 320, 80, 28, hWnd, (HMENU)1, g_hInst, NULL);
        HWND cancel = CreateWindowA("BUTTON","Cancel",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,290, 320, 80, 28, hWnd, (HMENU)2, g_hInst, NULL);
        SendMessage(ok, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(cancel, WM_SETFONT, (WPARAM)f, TRUE);
        // Initial layout
        RECT rc; GetClientRect(hWnd, &rc);
        int w = rc.right-rc.left, h = rc.bottom-rc.top;
        MoveWindow(GetDlgItem(hWnd, 0), 10, 10, w-20, h-60, TRUE);
        MoveWindow(hLB, 20, 52, w-40, h-100, TRUE);
        MoveWindow(ok, w-190, h-40, 80, 28, TRUE);
        MoveWindow(cancel, w-100, h-40, 80, 28, TRUE);
        return 0; }
    case WM_MEASUREITEM:{
        LPMEASUREITEMSTRUCT mi = (LPMEASUREITEMSTRUCT)lParam;
        if (mi->CtlID == 1000){ mi->itemHeight = 22; return TRUE; }
        break; }
    case WM_DRAWITEM:{
        LPDRAWITEMSTRUCT di = (LPDRAWITEMSTRUCT)lParam;
        if (di->CtlID == 1000){
            HDC hdc = di->hDC; RECT r = di->rcItem;
            bool sel = (di->itemState & ODS_SELECTED) != 0;
            HBRUSH bg = GetSysColorBrush(sel ? COLOR_HIGHLIGHT : COLOR_BTNFACE);
            FillRect(hdc, &r, bg);
            // Checkbox rect
            RECT cb = r; cb.right = cb.left + 20; cb.top += 2; cb.bottom -= 2; cb.left += 2;
            UINT state = DFCS_BUTTONCHECK | (lbChecks[di->itemID] ? DFCS_CHECKED : 0);
            DrawFrameControl(hdc, &cb, DFC_BUTTON, state);
            // Text rect
            RECT tx = r; tx.left = cb.right + 6;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, GetSysColor(sel ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
            wchar_t buf[256]=L""; SendMessageW((HWND)di->hwndItem, LB_GETTEXT, di->itemID, (LPARAM)buf);
            DrawTextW(hdc, buf, -1, &tx, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
            // Focus rect
            if (di->itemState & ODS_FOCUS){ DrawFocusRect(hdc, &r); }
            return TRUE;
        }
        break; }
    case WM_COMMAND:{
        if (LOWORD(wParam)==1){
            // OK: apply
            if ((int)g_colVisible.size() != (int)sb_headers.size()) g_colVisible.assign(sb_headers.size(), true);
            for (int i=0;i<(int)sb_headers.size() && i<(int)lbChecks.size(); ++i){ g_colVisible[i] = lbChecks[i]; }
            SetupListFromCurrentData();
            SB_PopulateList(g_hList, "", -1); AutosizeColumns(g_hList);
            SaveUIPreferences();
            DestroyWindow(hWnd);
            return 0;
        } else if (LOWORD(wParam)==2){
            DestroyWindow(hWnd); return 0;
        } else if (LOWORD(wParam)==1000 && HIWORD(wParam)==LBN_DBLCLK){
            int sel = (int)SendMessageW(hLB, LB_GETCURSEL, 0, 0);
            if (sel != LB_ERR && sel < (int)lbChecks.size()) { lbChecks[sel] = !lbChecks[sel]; InvalidateRect(hLB, NULL, TRUE); }
            return 0;
        }
        break;
    }
    case WM_SIZE:{
        RECT rc; GetClientRect(hWnd, &rc);
        int w = rc.right-rc.left, h = rc.bottom-rc.top;
        MoveWindow(GetDlgItem(hWnd, 0), 10, 10, w-20, h-60, TRUE);
        MoveWindow(hLbl, 20, 30, w-40, 18, TRUE);
        MoveWindow(hLB, 20, 52, w-40, h-100, TRUE);
        HWND ok = GetDlgItem(hWnd, 1), cancel = GetDlgItem(hWnd, 2);
        MoveWindow(ok, w-190, h-40, 80, 28, TRUE);
        MoveWindow(cancel, w-100, h-40, 80, 28, TRUE);
        return 0;
    }
    case WM_COL_TOGGLE:{
        int idx = (int)wParam; if (idx >= 0 && idx < (int)lbChecks.size()) { lbChecks[idx] = !lbChecks[idx]; InvalidateRect(hLB, NULL, TRUE); }
        return 0;
    }
    }
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
void OpenColumnsWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=ColumnsWndProc; wc.hInstance=g_hInst; wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.lpszClassName="CannawsColumns"; wc.style = CS_DBLCLKS; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CannawsColumns","Columns",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_THICKFRAME,CW_USEDEFAULT,CW_USEDEFAULT,520,560,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 

// ---------------------- Add New Row Window ----------------------
struct AddRowState { std::vector<HWND> labels; std::vector<HWND> edits; int scrollY=0; };
static void AddRowLayout(HWND hWnd, AddRowState* st){
    RECT rc; GetClientRect(hWnd,&rc);
    int w = rc.right-rc.left; int y = 10 - st->scrollY;
    for (int i=0;i<(int)sb_headers.size(); ++i){
        if (i < (int)st->labels.size() && st->labels[i]) MoveWindow(st->labels[i], 10, y+4, w-20, 18, TRUE);
        if (i < (int)st->edits.size() && st->edits[i]) MoveWindow(st->edits[i], 10, y+22, w-20, 24, TRUE);
        y += 52;
    }
    HWND ok = GetDlgItem(hWnd, 1), cancel = GetDlgItem(hWnd, 2);
    MoveWindow(ok, w-190, std::max(60,y+10), 80, 28, TRUE);
    MoveWindow(cancel, w-100, std::max(60,y+10), 80, 28, TRUE);
}
static LRESULT CALLBACK AddRowWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    AddRowState* st = (AddRowState*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
    switch(msg){
    case WM_CREATE:{
        st = new AddRowState(); SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)st);
        HFONT f = GetUIFont();
        CreateWindowA("BUTTON","Add New Strain",WS_CHILD|WS_VISIBLE|BS_GROUPBOX,10,10,560,360,hWnd,(HMENU)0,g_hInst,NULL);
        int y=24;
        for (int i=0;i<(int)sb_headers.size(); ++i){
            std::wstring wn = Utf8ToWide(NormalizeHeader(sb_headers[i], i));
            HWND lbl = CreateWindowW(L"STATIC", wn.c_str(), WS_CHILD|WS_VISIBLE, 10, y, 540, 18, hWnd, (HMENU)(INT_PTR)(100+i), g_hInst, NULL);
            HWND ed = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL, 10, y+18, 540, 24, hWnd, (HMENU)(INT_PTR)(200+i), g_hInst, NULL);
            SendMessage(lbl, WM_SETFONT, (WPARAM)f, TRUE);
            SendMessage(ed, WM_SETFONT, (WPARAM)f, TRUE);
            st->labels.push_back(lbl); st->edits.push_back(ed);
            y += 52;
        }
        HWND ok = CreateWindowA("BUTTON","Add",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,380, y+10, 80, 28, hWnd, (HMENU)1, g_hInst, NULL);
        HWND cancel = CreateWindowA("BUTTON","Cancel",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,470, y+10, 80, 28, hWnd, (HMENU)2, g_hInst, NULL);
        SendMessage(ok, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(cancel, WM_SETFONT, (WPARAM)f, TRUE);
        AddRowLayout(hWnd, st);
        return 0; }
    case WM_VSCROLL:{
        if (!st) break;
        int code = LOWORD(wParam);
        if (code == SB_LINEUP) st->scrollY = std::max(0, st->scrollY - 20);
        if (code == SB_LINEDOWN) st->scrollY += 20;
        AddRowLayout(hWnd, st);
        return 0; }
    case WM_SIZE:{ if (st) AddRowLayout(hWnd, st); break; }
    case WM_COMMAND:{
        if (LOWORD(wParam)==1){
            std::vector<std::string> row; row.resize(sb_headers.size());
            for (int i=0;i<(int)sb_headers.size(); ++i){
                char buf[1024]={0}; GetWindowTextA(GetDlgItem(hWnd, 200+i), buf, 1023);
                row[i] = trim(std::string(buf));
            }
            // Basic validation: require Strain/Name if present
            int idxName=-1; for (int i=0;i<(int)sb_headers.size(); ++i){ std::string h=sb_headers[i]; for(char &c:h) c=(char)tolower((unsigned char)c); if (h.find("strain")!=std::string::npos || h.find("name")!=std::string::npos){ idxName=i; break; } }
            if (idxName>=0){ if (row[idxName].empty()){ MessageBoxW(hWnd, L"Please enter a strain/name.", L"Validation", MB_OK|MB_ICONEXCLAMATION); break; } }
            // Numeric sanity checks for typical numeric columns if provided
            auto isNumHeader=[&](const std::string &h){ std::string l=h; for(char &c: (std::string&)l) c=(char)tolower((unsigned char)c); return l.find("thc")!=std::string::npos || l.find("cbd")!=std::string::npos || l.find("days")!=std::string::npos || l.find("flower")!=std::string::npos || l.find("height")!=std::string::npos || l.find("yield")!=std::string::npos || l.find("ppm")!=std::string::npos || l.find("ec")!=std::string::npos; };
            for (int i=0;i<(int)sb_headers.size(); ++i){ if (!row[i].empty() && isNumHeader(sb_headers[i])){ double dv=0.0; if (!tryParseDouble(row[i], dv)){ std::wstring msg=L"Non-numeric value in "; msg+=Utf8ToWide(sb_headers[i]); msg+=L"."; MessageBoxW(hWnd, msg.c_str(), L"Validation", MB_OK|MB_ICONEXCLAMATION); return 0; } } }
            sb_rows.push_back(row);
            g_dirty = true;
            // Refresh view (respect filters and sort)
            char term[512]={0}; SendMessageA(g_hSearch, WM_GETTEXT, 512, (LPARAM)term);
            SB_PopulateList(g_hList, term, -1); AutosizeColumns(g_hList);
            // Try to ensure last visible
            int last = ListView_GetItemCount(g_hList)-1; if (last>=0) ListView_EnsureVisible(g_hList, last, FALSE);
            DestroyWindow(hWnd);
        } else if (LOWORD(wParam)==2){ DestroyWindow(hWnd); }
        break; }
    case WM_DESTROY:{ delete st; SetWindowLongPtr(hWnd, GWLP_USERDATA, 0); break; }
    }
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
void OpenAddRowWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=AddRowWndProc; wc.hInstance=g_hInst; wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.lpszClassName="CannawsAddRow"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CannawsAddRow","Add New Strain",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_VSCROLL,CW_USEDEFAULT,CW_USEDEFAULT,600,520,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 
// ---------------------- Advanced Search Window ----------------------
static LRESULT CALLBACK AdvSearchWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    static HWND hTerm=nullptr, cAll=nullptr, cName=nullptr, cBreeder=nullptr, cEffects=nullptr, cFlavor=nullptr, cAilment=nullptr;
    switch(msg){
    case WM_CREATE:{
        HFONT f = GetUIFont();
        CreateWindowA("BUTTON","Advanced Search",WS_CHILD|WS_VISIBLE|BS_GROUPBOX,10,10,380,210,hWnd,(HMENU)0,g_hInst,NULL);
        CreateWindowA("STATIC","Search term",WS_CHILD|WS_VISIBLE,20,34,100,18,hWnd,(HMENU)0,g_hInst,NULL);
        hTerm = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,120,30,260,24,hWnd,(HMENU)10,g_hInst,NULL);
        SendMessage(hTerm, WM_SETFONT, (WPARAM)f, TRUE);
        cAll = CreateWindowA("BUTTON","All fields",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,20,66,160,20,hWnd,(HMENU)11,g_hInst,NULL);
        cName = CreateWindowA("BUTTON","Name",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,200,66,180,20,hWnd,(HMENU)12,g_hInst,NULL);
        cBreeder = CreateWindowA("BUTTON","Breeder",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,20,92,160,20,hWnd,(HMENU)13,g_hInst,NULL);
        cEffects = CreateWindowA("BUTTON","Effects",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,200,92,180,20,hWnd,(HMENU)14,g_hInst,NULL);
        cFlavor = CreateWindowA("BUTTON","Flavors/Tastes",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,20,118,160,20,hWnd,(HMENU)15,g_hInst,NULL);
        cAilment = CreateWindowA("BUTTON","Ailments/Medical",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,200,118,180,20,hWnd,(HMENU)16,g_hInst,NULL);
        HWND bApply = CreateWindowA("BUTTON","Apply",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,210,160,80,28,hWnd,(HMENU)1,g_hInst,NULL);
        HWND bClear = CreateWindowA("BUTTON","Clear",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,300,160,80,28,hWnd,(HMENU)2,g_hInst,NULL);
        SendMessage(cAll, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(cName, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(cBreeder, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(cEffects, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(cFlavor, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(cAilment, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(bApply, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessage(bClear, WM_SETFONT, (WPARAM)f, TRUE);
        // Initialize from current state
        SendMessageA(hTerm, WM_SETTEXT, 0, (LPARAM)g_advTerm.c_str());
        SendMessage(cAll, BM_SETCHECK, (!g_advUseSpecific?BST_CHECKED:BST_UNCHECKED), 0);
        SendMessage(cName, BM_SETCHECK, (g_advUseName?BST_CHECKED:BST_UNCHECKED), 0);
        SendMessage(cBreeder, BM_SETCHECK, (g_advUseBreeder?BST_CHECKED:BST_UNCHECKED), 0);
        SendMessage(cEffects, BM_SETCHECK, (g_advUseEffects?BST_CHECKED:BST_UNCHECKED), 0);
        SendMessage(cFlavor, BM_SETCHECK, (g_advUseFlavor?BST_CHECKED:BST_UNCHECKED), 0);
        SendMessage(cAilment, BM_SETCHECK, (g_advUseAilment?BST_CHECKED:BST_UNCHECKED), 0);
        return 0; }
    case WM_COMMAND:
        if (LOWORD(wParam)==1){
            char buf[512]={0}; GetWindowTextA(hTerm, buf, 511);
            std::string s = trim(std::string(buf));
            std::string low; for(char c: s) low.push_back((char)tolower((unsigned char)c));
            g_advTerm = low;
            BOOL all = (BOOL)SendMessage(cAll, BM_GETCHECK, 0, 0);
            g_advUseSpecific = !all;
            g_advUseName = (BOOL)SendMessage(cName, BM_GETCHECK, 0, 0);
            g_advUseBreeder = (BOOL)SendMessage(cBreeder, BM_GETCHECK, 0, 0);
            g_advUseEffects = (BOOL)SendMessage(cEffects, BM_GETCHECK, 0, 0);
            g_advUseFlavor = (BOOL)SendMessage(cFlavor, BM_GETCHECK, 0, 0);
            g_advUseAilment = (BOOL)SendMessage(cAilment, BM_GETCHECK, 0, 0);
            SB_PopulateList(g_hList, "", -1); AutosizeColumns(g_hList);
            DestroyWindow(hWnd);
            return 0;
        } else if (LOWORD(wParam)==2){
            g_advTerm.clear(); g_advUseSpecific=false; g_advUseName=g_advUseBreeder=g_advUseEffects=g_advUseFlavor=g_advUseAilment=true;
            SB_PopulateList(g_hList, "", -1); AutosizeColumns(g_hList);
            DestroyWindow(hWnd);
            return 0;
        }
        break;
    }
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
static void OpenAdvancedSearchWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=AdvSearchWndProc; wc.hInstance=g_hInst; wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.lpszClassName="CannawsAdvSearch"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CannawsAdvSearch","Advanced Search",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,420,270,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 
static LRESULT CALLBACK BreedersWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hList = nullptr, hClose = nullptr, hSearch = nullptr;
    switch (msg) {
    case WM_CREATE: {
        HFONT f = GetUIFont();
        CreateWindowA("BUTTON", "Breeders", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            10, 10, 360, 320, hWnd, (HMENU)0, g_hInst, NULL);
        CreateWindowA("STATIC", "Search", WS_CHILD | WS_VISIBLE, 20, 30, 60, 18, hWnd, (HMENU)0, g_hInst, NULL);
        hSearch = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            80, 26, 200, 22, hWnd, (HMENU)1, g_hInst, NULL);
        SendMessage(hSearch, WM_SETFONT, (WPARAM)f, TRUE);
        hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
            20, 60, 340, 240, hWnd, (HMENU)IDC_LB_BREEDERS, g_hInst, NULL);
        SendMessage(hList, WM_SETFONT, (WPARAM)f, TRUE);
        hClose = CreateWindowA("BUTTON", "Close", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            270, 290, 90, 26, hWnd, (HMENU)2, g_hInst, NULL);
        SendMessage(hClose, WM_SETFONT, (WPARAM)f, TRUE);
        // Populate breeders (All + unique), no filter initially
        BreedersPopulate(hList, L"");
        return 0;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == 1 && HIWORD(wParam) == EN_CHANGE) {
            char buf[256]={0}; GetWindowTextA((HWND)lParam, buf, 255);
            std::wstring wf = Utf8ToWide(std::string(buf));
            BreedersPopulate(GetDlgItem(hWnd, IDC_LB_BREEDERS), wf);
        } else if (LOWORD(wParam) == IDC_LB_BREEDERS && HIWORD(wParam) == LBN_SELCHANGE) {
            int sel = (int)SendMessageW((HWND)lParam, LB_GETCURSEL, 0, 0);
            if (sel == LB_ERR) break;
            if (sel == 0) {
                g_filterBreeder.clear();
            } else {
                wchar_t wbuf[512] = {0};
                SendMessageW((HWND)lParam, LB_GETTEXT, sel, (LPARAM)wbuf);
                std::wstring wb(wbuf);
                std::string u8 = WideToUtf8(wb);
                std::string low; for(char c: u8) low.push_back((char)tolower((unsigned char)c));
                g_filterBreeder = low;
            }
            if (g_idxBreeder >= 0) { g_sortCol = g_idxBreeder; g_sortAsc = true; }
            SB_PopulateList(g_hList, "", -1);
            AutosizeColumns(g_hList);
            SaveUIPreferences();
        } else if (LOWORD(wParam) == 2) {
            DestroyWindow(hWnd);
        }
        break;
    }
    case WM_SIZE: {
        RECT rc; GetClientRect(hWnd, &rc);
        int w = rc.right - rc.left, h = rc.bottom - rc.top;
        MoveWindow(hSearch, 80, 26, w-120, 22, TRUE);
        MoveWindow(hList, 20, 60, w-40, h-100, TRUE);
        MoveWindow(hClose, w-100, h-35, 90, 26, TRUE);
        break;
    }
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

void OpenBreedersWindow(HWND owner) {
    static bool clsReg = false;
    if (!clsReg) {
        WNDCLASSEXA wc = {0}; wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = BreedersWndProc; wc.hInstance = g_hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE+1);
        wc.lpszClassName = "CannawsBreeders";
        wc.hIcon = CreateSolidIcon(RGB(0,160,0), 32);
        wc.hIconSm = CreateSolidIcon(RGB(0,160,0), 16);
        RegisterClassExA(&wc); clsReg = true;
    }
    HWND w = CreateWindowA("CannawsBreeders", "Breeders",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 360, owner, NULL, g_hInst, NULL);
    ShowWindow(w, SW_SHOW); UpdateWindow(w);
}
