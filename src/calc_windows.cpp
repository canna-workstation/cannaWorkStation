#include <windows.h>
#include <string>
#include <sstream>

#include "globals.h"
#include "theme.h"
#include "utils.h"
#include "calculators.h"
#include "calc_windows.h"

static HFONT UIFont() { return GetUIFont(); }

struct Field { const char* label; int idEdit; const char* def; };

static void CreateForm(HWND hWnd, const char* title, const Field* fields, int nFields, int hasOutput=true) {
    HFONT f = UIFont();
    int y = 10;
    CreateWindowA("STATIC", title, WS_CHILD | WS_VISIBLE, 10, y, 560, 18, hWnd, (HMENU)0, g_hInst, NULL);
    y += 24;
    for (int i=0;i<nFields;++i) {
        CreateWindowA("STATIC", fields[i].label, WS_CHILD | WS_VISIBLE, 10, y+4, 220, 20, hWnd, (HMENU)0, g_hInst, NULL);
        HWND e = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", fields[i].def, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 240, y, 220, 22, hWnd, (HMENU)(INT_PTR)fields[i].idEdit, g_hInst, NULL);
        SendMessage(e, WM_SETFONT, (WPARAM)f, TRUE);
        y += 30;
    }
    HWND hBtn = CreateWindowA("BUTTON", "Compute", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 470, 10, 90, 28, hWnd, (HMENU)1, g_hInst, NULL);
    SendMessage(hBtn, WM_SETFONT, (WPARAM)f, TRUE);
    if (hasOutput) {
        HWND out = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
                                   10, y, 550, 260, hWnd, (HMENU)1000, g_hInst, NULL);
        SendMessage(out, WM_SETFONT, (WPARAM)f, TRUE);
    }
}

// Punnett
#define E_P1 2001
#define E_P2 2002
static HFONT g_hMono = NULL;
static LRESULT CALLBACK PunnettProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    switch(msg){
    case WM_CREATE:{
        Field f[]={{"Parent 1 genotype (e.g., Aa)",E_P1,"Aa"},{"Parent 2 genotype (e.g., Aa)",E_P2,"Aa"}};
        CreateForm(hWnd, "Punnett Square", f, 2);
        return 0;}
    case WM_COMMAND: if(LOWORD(wParam)==1){
        char p1[128]={0},p2[128]={0}; GetWindowTextA(GetDlgItem(hWnd,E_P1),p1,127); GetWindowTextA(GetDlgItem(hWnd,E_P2),p2,127);
        std::string out = GeneratePunnett(p1,p2);
        HWND hOut = GetDlgItem(hWnd,1000);
        if (!g_hMono){
            g_hMono = CreateFontA(16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,0,0,0,FIXED_PITCH|FF_MODERN,"Consolas");
            if (!g_hMono) g_hMono = (HFONT)GetStockObject(ANSI_FIXED_FONT);
        }
        SendMessage(hOut, WM_SETFONT, (WPARAM)g_hMono, TRUE);
        SetWindowTextA(hOut, out.c_str());
    } break;}
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
void OpenPunnettWindow(HWND owner){
    static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=PunnettProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_Punnett"; RegisterClassExA(&wc); r=true; }
    HWND w=CreateWindowA("CW_Punnett","Punnett Square",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,420,owner,NULL,g_hInst,NULL);
    ShowWindow(w,SW_SHOW); UpdateWindow(w);
}

// Nutrient
#define E_NPK 2101
#define E_AMT 2102
#define E_UNIT 2103
#define E_DENS 2104
static LRESULT CALLBACK NutrientProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    switch(msg){
    case WM_CREATE:{
        Field f[]={{"N-P-K label (e.g., 10-30-20)",E_NPK,"10-30-20"},{"Amount per liter",E_AMT,"1"},{"Unit ('g' or 'ml')",E_UNIT,"g"},{"Density (g/mL, if unit=ml)",E_DENS,"1.0"}};
        CreateForm(hWnd, "Nutrient Calculator", f, 4);
        return 0;}
    case WM_COMMAND: if(LOWORD(wParam)==1){
        char npk[128]={0},amt[64]={0},unit[32]={0},dens[64]={0};
        GetWindowTextA(GetDlgItem(hWnd,E_NPK),npk,127);
        GetWindowTextA(GetDlgItem(hWnd,E_AMT),amt,63);
        GetWindowTextA(GetDlgItem(hWnd,E_UNIT),unit,31);
        GetWindowTextA(GetDlgItem(hWnd,E_DENS),dens,63);
        std::string out = NutrientCalculator(npk,amt,unit,dens);
        SetWindowTextA(GetDlgItem(hWnd,1000), out.c_str());
    } break;}
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
void OpenNutrientWindow(HWND owner){
    static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=NutrientProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_Nutrient"; RegisterClassExA(&wc); r=true; }
    HWND w=CreateWindowA("CW_Nutrient","Nutrient Calculator",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,460,owner,NULL,g_hInst,NULL);
    ShowWindow(w,SW_SHOW); UpdateWindow(w);
}

// NPK
#define E_N 2201
#define E_P 2202
#define E_K 2203
static LRESULT CALLBACK NPKProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    switch(msg){
    case WM_CREATE:{ Field f[]={{"Nitrogen (N)",E_N,"10"},{"Phosphorus (P or P2O5)",E_P,"5"},{"Potassium (K or K2O)",E_K,"7"}}; CreateForm(hWnd,"NPK Ratio Calculator",f,3); return 0; }
    case WM_COMMAND: if(LOWORD(wParam)==1){ char n[32]={0},p[32]={0},k[32]={0}; GetWindowTextA(GetDlgItem(hWnd,E_N),n,31); GetWindowTextA(GetDlgItem(hWnd,E_P),p,31); GetWindowTextA(GetDlgItem(hWnd,E_K),k,31); std::string out=MacroCalculator(n,p,k); SetWindowTextA(GetDlgItem(hWnd,1000), out.c_str()); } break; }
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
void OpenNPKWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=NPKProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_NPK"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CW_NPK","NPK Ratio",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,420,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 

// Yield & Height
#define E_AREA 2301
#define E_WATTS 2302
#define E_SF 2303
static LRESULT CALLBACK YHProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){ switch(msg){ case WM_CREATE:{ Field f[]={{"Area (sqft)",E_AREA,"4"},{"Total grow watts",E_WATTS,"600"},{"Strain factor (1.0 default)",E_SF,"1.0"}}; CreateForm(hWnd,"Yield & Height (Experimental)",f,3); return 0;} case WM_COMMAND: if(LOWORD(wParam)==1){ char a[32]={0},w[32]={0},s[32]={0}; GetWindowTextA(GetDlgItem(hWnd,E_AREA),a,31); GetWindowTextA(GetDlgItem(hWnd,E_WATTS),w,31); GetWindowTextA(GetDlgItem(hWnd,E_SF),s,31); auto out=YieldHeightEstimator(a,w,s); SetWindowTextA(GetDlgItem(hWnd,1000), out.c_str()); } break;} return DefWindowProcA(hWnd,msg,wParam,lParam);} 
void OpenYieldHeightWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=YHProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_YieldHeight"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CW_YieldHeight","Yield & Height (Experimental)",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,420,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 

// Timelines (no input)
static LRESULT CALLBACK TimelinesProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){ switch(msg){ case WM_CREATE:{ HFONT f=UIFont(); HWND out=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|WS_VSCROLL,10,10,560,360,hWnd,(HMENU)1000,g_hInst,NULL); SendMessage(out,WM_SETFONT,(WPARAM)f,TRUE); std::string t=GrowthTimelines(); SetWindowTextA(out,t.c_str()); return 0;} } return DefWindowProcA(hWnd,msg,wParam,lParam);} 
void OpenTimelinesWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=TimelinesProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_Timelines"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CW_Timelines","Growth Timelines",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,420,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 

// Light
#define E_L_WATTS 2401
#define E_L_AREA 2402
static LRESULT CALLBACK LightProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){ switch(msg){ case WM_CREATE:{ Field f[]={{"Total wattage",E_L_WATTS,"600"},{"Area (sqft)",E_L_AREA,"4"}}; CreateForm(hWnd,"Light Calculator",f,2); return 0;} case WM_COMMAND: if(LOWORD(wParam)==1){ char wv[32]={0},av[32]={0}; GetWindowTextA(GetDlgItem(hWnd,E_L_WATTS),wv,31); GetWindowTextA(GetDlgItem(hWnd,E_L_AREA),av,31); auto out=LightCalculator(wv,av); SetWindowTextA(GetDlgItem(hWnd,1000), out.c_str()); } break;} return DefWindowProcA(hWnd,msg,wParam,lParam);} 
void OpenLightWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=LightProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_Light"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CW_Light","Light Calculator",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,420,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 

// Grams per sqft
#define E_G_TOTAL 2501
#define E_G_AREA 2502
static LRESULT CALLBACK GpsfProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){ switch(msg){ case WM_CREATE:{ Field f[]={{"Total final yield (grams)",E_G_TOTAL,"400"},{"Area (sqft)",E_G_AREA,"4"}}; CreateForm(hWnd,"Grams per Sq Ft",f,2); return 0;} case WM_COMMAND: if(LOWORD(wParam)==1){ char tv[32]={0},av[32]={0}; GetWindowTextA(GetDlgItem(hWnd,E_G_TOTAL),tv,31); GetWindowTextA(GetDlgItem(hWnd,E_G_AREA),av,31); auto out=GramsPerSqFtCalc(tv,av); SetWindowTextA(GetDlgItem(hWnd,1000), out.c_str()); } break;} return DefWindowProcA(hWnd,msg,wParam,lParam);} 
void OpenGramsPerSqFtWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=GpsfProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_Gpsf"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CW_Gpsf","Grams per Sq Ft",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,420,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 

// Measurement
// Controls
#define E_M_VAL 2601
#define E_M_FROM 2602
#define E_M_TO 2603
static std::string WideToUtf8Local(const std::wstring &w){ if (w.empty()) return std::string(); int len=WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,NULL,0,NULL,NULL); std::string s; if (len>1){ s.resize(len-1); WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,&s[0],len,NULL,NULL);} return s; }
static void AddUnitW(HWND combo, const wchar_t* s){ SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)s); }
static void PopulateUnits(HWND cFrom, HWND cTo){
    const wchar_t* units[] = {
        L"g",L"kg",L"mg",L"lb",L"oz",
        L"l",L"ml",L"tsp",L"tbsp",L"floz",L"cup",L"pt",L"qt",L"gal",
        L"m",L"cm",L"mm",L"km",L"in",L"ft",L"yd",
        L"m2",L"ft2",L"acre",L"hectare",
        L"c",L"f",L"k"
    };
    int mlIndex=-1, tspIndex=-1;
    for (int i=0;i<(int)(sizeof(units)/sizeof(units[0]));++i){
        AddUnitW(cFrom, units[i]); AddUnitW(cTo, units[i]);
        if (!lstrcmpiW(units[i], L"ml")) mlIndex = i;
        if (!lstrcmpiW(units[i], L"tsp")) tspIndex = i;
    }
    if (mlIndex<0) mlIndex=0; if (tspIndex<0) tspIndex=0;
    SendMessageW(cFrom, CB_SETCURSEL, mlIndex, 0);
    SendMessageW(cTo, CB_SETCURSEL, tspIndex, 0);
}
static LRESULT CALLBACK MeasProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    switch(msg){
    case WM_CREATE:{
        HFONT f = UIFont();
        CreateWindowA("STATIC","Measurement Converter",WS_CHILD|WS_VISIBLE,10,10,560,18,hWnd,(HMENU)0,g_hInst,NULL);
        CreateWindowA("STATIC","Value",WS_CHILD|WS_VISIBLE,10,38,100,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND eVal = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","5",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,120,34,120,24,hWnd,(HMENU)E_M_VAL,g_hInst,NULL);
        SendMessage(eVal, WM_SETFONT, (WPARAM)f, TRUE);
        CreateWindowA("STATIC","From unit",WS_CHILD|WS_VISIBLE,260,38,90,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND cboFrom = CreateWindowW(L"COMBOBOX", L"", WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL, 350,34,100,300, hWnd, (HMENU)E_M_FROM, g_hInst, NULL);
        SendMessage(cboFrom, WM_SETFONT, (WPARAM)f, TRUE);
        CreateWindowA("STATIC","To unit",WS_CHILD|WS_VISIBLE,10,70,90,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND cboTo = CreateWindowW(L"COMBOBOX", L"", WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL, 120,66,120,300, hWnd, (HMENU)E_M_TO, g_hInst, NULL);
        SendMessage(cboTo, WM_SETFONT, (WPARAM)f, TRUE);
        PopulateUnits(cboFrom, cboTo);
        HWND hBtn = CreateWindowA("BUTTON","Compute",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,470,10,90,28,hWnd,(HMENU)1,g_hInst,NULL); SendMessage(hBtn,WM_SETFONT,(WPARAM)f,TRUE);
        HWND out = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|WS_VSCROLL,10,100,550,270,hWnd,(HMENU)1000,g_hInst,NULL); SendMessage(out,WM_SETFONT,(WPARAM)f,TRUE);
        return 0; }
    case WM_COMMAND:
        if (LOWORD(wParam)==1){
            char v[64]={0}; GetWindowTextA(GetDlgItem(hWnd,E_M_VAL), v, 63);
            int iFrom = (int)SendMessageW(GetDlgItem(hWnd,E_M_FROM), CB_GETCURSEL, 0, 0);
            int iTo   = (int)SendMessageW(GetDlgItem(hWnd,E_M_TO), CB_GETCURSEL, 0, 0);
            wchar_t fuW[32]={0}, tuW[32]={0};
            SendMessageW(GetDlgItem(hWnd,E_M_FROM), CB_GETLBTEXT, iFrom, (LPARAM)fuW);
            SendMessageW(GetDlgItem(hWnd,E_M_TO), CB_GETLBTEXT, iTo, (LPARAM)tuW);
            std::string fu = WideToUtf8Local(fuW);
            std::string tu = WideToUtf8Local(tuW);
            double dv = atof(v);
            auto out = MeasurementCalculator(dv, fu.c_str(), tu.c_str());
            SetWindowTextA(GetDlgItem(hWnd,1000), out.c_str());
        }
        break;
    }
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
void OpenMeasurementWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=MeasProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_Measure"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CW_Measure","Measurement Converter",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,420,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 

// Water Calculator (ppm / EC / pH helpers)
#define E_W_VOL    2701
#define E_W_CUR    2702
#define E_W_TGT    2703
#define E_W_STR    2704
#define E_W_PHCUR  2705
#define E_W_PHTGT  2706
#define E_W_EC_CUR 2707
#define E_W_EC_TGT 2708
#define E_W_EC_SCALE 2709
#define E_W_DILUTE 2710
#define E_W_VOLU   2711
#define E_W_STRUNIT 2712
static LRESULT CALLBACK WaterProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    switch(msg){
    case WM_CREATE:{
        HFONT f = UIFont();
        CreateWindowA("STATIC","Water Calculator (Organic)",WS_CHILD|WS_VISIBLE,10,10,560,18,hWnd,(HMENU)0,g_hInst,NULL);
        // PPM/EC section
        CreateWindowA("STATIC","Water volume",WS_CHILD|WS_VISIBLE,10,38,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND eVol = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","10",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,200,34,120,24,hWnd,(HMENU)E_W_VOL,g_hInst,NULL);
        SendMessage(eVol, WM_SETFONT, (WPARAM)f, TRUE);
        HWND uVol = CreateWindowW(L"COMBOBOX", L"", WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL, 330,34,80,200, hWnd, (HMENU)E_W_VOLU, g_hInst, NULL);
        SendMessage(uVol, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessageW(uVol, CB_ADDSTRING, 0, (LPARAM)L"L");
        SendMessageW(uVol, CB_ADDSTRING, 0, (LPARAM)L"gal");
        SendMessageW(uVol, CB_SETCURSEL, 0, 0);
        CreateWindowA("STATIC","Current ppm",WS_CHILD|WS_VISIBLE,10,70,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND eCur = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","150",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,200,66,120,24,hWnd,(HMENU)E_W_CUR,g_hInst,NULL);
        SendMessage(eCur, WM_SETFONT, (WPARAM)f, TRUE);
        CreateWindowA("STATIC","Target ppm",WS_CHILD|WS_VISIBLE,10,102,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND eTgt = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","600",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,200,98,120,24,hWnd,(HMENU)E_W_TGT,g_hInst,NULL);
        SendMessage(eTgt, WM_SETFONT, (WPARAM)f, TRUE);
        CreateWindowA("STATIC","Concentrate strength",WS_CHILD|WS_VISIBLE,10,134,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND eStr = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","500",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,200,130,120,24,hWnd,(HMENU)E_W_STR,g_hInst,NULL);
        SendMessage(eStr, WM_SETFONT, (WPARAM)f, TRUE);
        HWND uStr = CreateWindowW(L"COMBOBOX", L"", WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL, 330,130,80,200, hWnd, (HMENU)E_W_STRUNIT, g_hInst, NULL);
        SendMessage(uStr, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessageW(uStr, CB_ADDSTRING, 0, (LPARAM)L"mg/mL");
        SendMessageW(uStr, CB_ADDSTRING, 0, (LPARAM)L"g/L");
        SendMessageW(uStr, CB_SETCURSEL, 0, 0);
        // EC optional inputs and scale
        CreateWindowA("STATIC","Or EC (mS/cm)",WS_CHILD|WS_VISIBLE,10,166,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND eEcC = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,200,162,120,24,hWnd,(HMENU)E_W_EC_CUR,g_hInst,NULL);
        SendMessage(eEcC, WM_SETFONT, (WPARAM)f, TRUE);
        CreateWindowA("STATIC","EC target",WS_CHILD|WS_VISIBLE,10,198,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND eEcT = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,200,194,120,24,hWnd,(HMENU)E_W_EC_TGT,g_hInst,NULL);
        SendMessage(eEcT, WM_SETFONT, (WPARAM)f, TRUE);
        CreateWindowA("STATIC","EC→ppm scale",WS_CHILD|WS_VISIBLE,330,166,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND uEc = CreateWindowW(L"COMBOBOX", L"", WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL, 430,162,100,200, hWnd, (HMENU)E_W_EC_SCALE, g_hInst, NULL);
        SendMessage(uEc, WM_SETFONT, (WPARAM)f, TRUE);
        SendMessageW(uEc, CB_ADDSTRING, 0, (LPARAM)L"500");
        SendMessageW(uEc, CB_ADDSTRING, 0, (LPARAM)L"700");
        SendMessageW(uEc, CB_SETCURSEL, 0, 0);
        // pH section
        CreateWindowA("STATIC","Current pH",WS_CHILD|WS_VISIBLE,350,38,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND ePhCur = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","7.2",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,440,34,100,24,hWnd,(HMENU)E_W_PHCUR,g_hInst,NULL);
        SendMessage(ePhCur, WM_SETFONT, (WPARAM)f, TRUE);
        CreateWindowA("STATIC","Target pH",WS_CHILD|WS_VISIBLE,350,70,180,18,hWnd,(HMENU)0,g_hInst,NULL);
        HWND ePhTgt = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","6.3",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,440,66,100,24,hWnd,(HMENU)E_W_PHTGT,g_hInst,NULL);
        SendMessage(ePhTgt, WM_SETFONT, (WPARAM)f, TRUE);
        // Dilution mode
        HWND chkDil = CreateWindowA("BUTTON","Dilution mode (water only)",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,330,98,210,24,hWnd,(HMENU)E_W_DILUTE,g_hInst,NULL);
        SendMessage(chkDil, WM_SETFONT, (WPARAM)f, TRUE);
        // Compute + Output
        HWND hBtn = CreateWindowA("BUTTON","Compute",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,450,130,90,28,hWnd,(HMENU)1,g_hInst,NULL); SendMessage(hBtn,WM_SETFONT,(WPARAM)f,TRUE);
        HWND out = CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|WS_VSCROLL,10,230,560,160,hWnd,(HMENU)1000,g_hInst,NULL); SendMessage(out,WM_SETFONT,(WPARAM)f,TRUE);
        return 0; }
    case WM_COMMAND:
        if (LOWORD(wParam)==1){
            char vVol[64]={0}, vCur[64]={0}, vTgt[64]={0}, vStr[64]={0}, vPhC[64]={0}, vPhT[64]={0};
            char vEcC[64]={0}, vEcT[64]={0};
            GetWindowTextA(GetDlgItem(hWnd,E_W_VOL), vVol, 63);
            GetWindowTextA(GetDlgItem(hWnd,E_W_CUR), vCur, 63);
            GetWindowTextA(GetDlgItem(hWnd,E_W_TGT), vTgt, 63);
            GetWindowTextA(GetDlgItem(hWnd,E_W_STR), vStr, 63);
            GetWindowTextA(GetDlgItem(hWnd,E_W_PHCUR), vPhC, 63);
            GetWindowTextA(GetDlgItem(hWnd,E_W_PHTGT), vPhT, 63);
            GetWindowTextA(GetDlgItem(hWnd,E_W_EC_CUR), vEcC, 63);
            GetWindowTextA(GetDlgItem(hWnd,E_W_EC_TGT), vEcT, 63);
            double volL = atof(vVol);
            double curP = atof(vCur);
            double tgtP = atof(vTgt);
            double strMgPerMl = atof(vStr);
            double phC = atof(vPhC);
            double phT = atof(vPhT);
            // Units conversions
            int uVolSel = (int)SendMessageW(GetDlgItem(hWnd,E_W_VOLU), CB_GETCURSEL, 0, 0); // 0=L, 1=gal
            if (uVolSel == 1) volL *= 3.785411784; // gal->L
            int uStrSel = (int)SendMessageW(GetDlgItem(hWnd,E_W_STRUNIT), CB_GETCURSEL, 0, 0); // 0=mg/mL, 1=g/L
            if (uStrSel == 1) { // g/L -> mg/mL
                strMgPerMl = (strMgPerMl * 1000.0) / 1000.0;
            }
            // If EC provided, convert to ppm using selected scale
            int ecScaleSel = (int)SendMessageW(GetDlgItem(hWnd,E_W_EC_SCALE), CB_GETCURSEL, 0, 0);
            double scale = (ecScaleSel == 1 ? 700.0 : 500.0);
            if (vEcC[0]) curP = atof(vEcC) * scale; if (vEcT[0]) tgtP = atof(vEcT) * scale;
            if (volL < 0) volL = 0; if (curP < 0) curP = 0; if (tgtP < 0) tgtP = 0; if (strMgPerMl <= 0) strMgPerMl = 1;
            double deltaPpm = tgtP - curP; if (deltaPpm < 0) deltaPpm = 0;
            // ppm ~ mg/L; mass mg = ppm * L
            double needMg = deltaPpm * volL;
            double needMl = needMg / strMgPerMl;
            double needG = needMg / 1000.0;
            // EC conversions (approx common scales)
            double ec500_cur = curP / 500.0, ec700_cur = curP / 700.0;
            double ec500_tgt = tgtP / 500.0, ec700_tgt = tgtP / 700.0;
            std::ostringstream oss;
            oss.setf(std::ios::fixed); oss.precision(3);
            oss << "— Mixing Guidance —\r\n";
            oss << "Volume: " << volL << " L\r\n";
            oss.precision(0);
            oss << "Current: " << curP << " ppm  (EC500="; oss.precision(2); oss<< ec500_cur << ", EC700=" << ec700_cur << ")\r\n";
            oss.precision(0);
            oss << "Target:  " << tgtP << " ppm  (EC500="; oss.precision(2); oss<< ec500_tgt << ", EC700=" << ec700_tgt << ")\r\n";
            oss.precision(0);
            oss << "Delta:   " << deltaPpm << " ppm\r\n";
            BOOL dil = (BOOL)SendMessage(GetDlgItem(hWnd,E_W_DILUTE), BM_GETCHECK, 0, 0);
            if (dil && tgtP > 0 && curP > 0 && tgtP < curP){
                double addWaterL = (curP * volL / tgtP) - volL;
                if (addWaterL < 0) addWaterL = 0;
                oss.precision(2);
                oss << "Dilution: add ~" << addWaterL << " L of water to reach target.\r\n\r\n";
            } else {
                oss.precision(1);
                oss << "Add:     ~" << needMl << " mL of concentrate ("; oss.precision(0); oss<< strMgPerMl; oss << " mg/mL)\r\n";
                oss.precision(2);
                oss << "          ~" << needG << " g total solids (approx)\r\n\r\n";
            }
            oss.setf(std::ios::fixed); oss.precision(2);
            oss << "— pH Notes —\r\n";
            oss << "Current pH: " << phC << ", Target pH: " << phT << "; Delta: " << (phT - phC) << "\r\n";
            oss << "Organic media are buffered; add acids/bases slowly, mix thoroughly, then re-test.\r\n";
            oss << "Acid examples: citric acid, phosphoric (pH down). Base: potassium bicarbonate (pH up).\r\n";
            oss << "Always adjust after nutrients; temperature affects readings.\r\n";
            SetWindowTextA(GetDlgItem(hWnd,1000), oss.str().c_str());
        }
        break;
    }
    return DefWindowProcA(hWnd,msg,wParam,lParam);
}
void OpenWaterCalcWindow(HWND owner){ static bool r=false; if(!r){ WNDCLASSEXA wc={0}; wc.cbSize=sizeof(wc); wc.lpfnWndProc=WaterProc; wc.hInstance=g_hInst; wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.lpszClassName="CW_Water"; RegisterClassExA(&wc); r=true; } HWND w=CreateWindowA("CW_Water","Water Calculator",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,600,440,owner,NULL,g_hInst,NULL); ShowWindow(w,SW_SHOW); UpdateWindow(w);} 
