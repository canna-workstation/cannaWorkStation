#pragma once
#include <windows.h>
#include <string>

// Control IDs
#define IDC_LIST     101
#define IDC_BTN_LOAD 102
#define IDC_EDIT_SRCH 103
#define IDC_BTN_SRCH 104
#define IDC_BTN_SHOWALL 105
#define IDC_BTN_PUNNET 106
#define IDC_BTN_NUTRI 107
#define IDC_BTN_MACRO 108
#define IDC_BTN_YIELD 109
#define IDC_BTN_GTIMEL 110
#define IDC_BTN_LIGHT 111
#define IDC_BTN_GPSQFT 112
#define IDC_BTN_MEAS 113
#define IDC_BTN_STRAIN 114
// Main header box above strain list
#define IDC_HDRBOX 116
// Column filter controls
#define IDC_COMBO_COL 117
#define IDC_LBL_COL 118
// New filters for breeder/traits
#define IDC_COMBO_BREEDER 121
#define IDC_EDIT_TRAITS 122
#define IDC_BTN_TRAIT 123
// Breeders picker
#define IDC_BTN_BREEDERS 124
#define IDC_LB_BREEDERS 125
// Advanced Search
#define ID_FILTERS_ADVSEARCH 126

// Strain Browser control IDs
#define IDC_SB_LIST 201
#define IDC_SB_SEARCH 202
#define IDC_SB_BTN_SRCH 203
#define IDC_SB_BTN_LOAD 204
#define IDC_SB_STATUS 205
// Loading window controls
#define IDC_LOAD_PROGRESS 301
#define IDC_LOAD_STATUS 302

// Menu command IDs
#define ID_FILE_OPEN       40001
#define ID_FILE_SAVE       40002
#define ID_FILE_SAVEAS     40003
#define ID_FILE_BACKUP     40004
#define ID_FILE_EXPORTFLT  40005
#define ID_FILE_EXIT       40006
#define ID_FILE_RELOAD     40007
#define ID_FILE_QUICKBACK  40008

#define ID_EDIT_EDITCELL   41001
#define ID_EDIT_EDITROW    41002
#define ID_EDIT_CLEARFILTERS 41003
#define ID_EDIT_ADDROW      41004

#define ID_TOOLS_PUNNETT   42001
#define ID_TOOLS_NUTRIENT  42002
#define ID_TOOLS_MACRO     42003
#define ID_TOOLS_YIELD     42004
#define ID_TOOLS_TIMELINE  42005
#define ID_TOOLS_LIGHT     42006
#define ID_TOOLS_GPSQFT    42007
#define ID_TOOLS_MEASURE   42008
#define ID_TOOLS_WATER     42009

// View menu
#define ID_VIEW_COLUMNS    43010

// Help menu
#define ID_HELP_ABOUT      44001
#define ID_HELP_DOCS       44002

// Inline cell edit control ID
#define IDC_CELL_EDIT      50001

void OpenStrainBrowser(HWND owner);
void ShowTextWindow(HWND owner, const char* title, const std::string &content);
void OpenBreedersWindow(HWND owner);

// Calculator windows (UI forms)
void OpenPunnettWindow(HWND owner);
void OpenNutrientWindow(HWND owner);
void OpenNPKWindow(HWND owner);
void OpenYieldHeightWindow(HWND owner);
void OpenTimelinesWindow(HWND owner);
void OpenLightWindow(HWND owner);
void OpenGramsPerSqFtWindow(HWND owner);
void OpenMeasurementWindow(HWND owner);
void OpenWaterCalcWindow(HWND owner);
void OpenColumnsWindow(HWND owner);
void OpenAddRowWindow(HWND owner);

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
