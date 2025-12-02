// File: cannaws.cpp
// Visual C++ / MinGW compatible Win32 GUI program
// Builds a simple Win32 interface that parses CSV files in db\ and offers several small calculators/tools.
// MinGW compile example: g++ -municode -mwindows -static -O2 -o cannaWorkStation.exe cannaws.cpp -lcomctl32
// Note: this is a compact single-file demo. Calculators are simplified/experimental. Use responsibly.

#include <windows.h>
#include <commctrl.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <map>
#include <cmath>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shlwapi.lib")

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

// Globals
HINSTANCE g_hInst;
HWND g_hList = nullptr;
HWND g_hSearch = nullptr;
std::vector<std::string> g_entries;

// Utility: trim
static inline std::string trim(const std::string &s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) ++a;
    while (b > a && isspace((unsigned char)s[b-1])) --b;
    return s.substr(a, b-a);
}

// Modal input dialog (simple)
std::string PromptInput(HWND parent, const char* title, const char* prompt, const char* defaultText = "") {
    // Create a small popup window with an Edit and OK/Cancel.
    const int W = 420, H = 140;
    HWND hDlg = CreateWindowExA(WS_EX_DLGMODALFRAME, "STATIC", title,
        WS_POPUP | WS_VISIBLE | WS_BORDER,
        CW_USEDEFAULT, CW_USEDEFAULT, W, H, parent, NULL, g_hInst, NULL);
    if (!hDlg) return "";

    HWND hPrompt = CreateWindowA("STATIC", prompt, WS_CHILD | WS_VISIBLE, 10, 10, W-20, 20, hDlg, NULL, g_hInst, NULL);
    HWND hEdit = CreateWindowA("EDIT", defaultText, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 10, 40, W-20, 22, hDlg, NULL, g_hInst, NULL);
    HWND hOK = CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, W-180, 80, 80, 28, hDlg, NULL, g_hInst, NULL);
    HWND hCancel = CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, W-90, 80, 80, 28, hDlg, NULL, g_hInst, NULL);

    ShowWindow(hDlg, SW_SHOW);
    SetFocus(hEdit);

    // Modal message loop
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
        // Handles clicks inside our dialog by checking control messages
        if (msg.message == WM_COMMAND) {
            if (LOWORD(msg.wParam) == 0) { /* ignore */ }
        }
    }
    return result;
}

// Read CSV files in db\ directory (simple parsing, no quoted-field handling)
void LoadCSVFiles() {
    g_entries.clear();
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA("db\\*.csv", &fd);
    if (hFind == INVALID_HANDLE_VALUE) {
        MessageBoxA(NULL, "No CSV files found in db\\ (expected db\\*.csv). Ensure database files exist.", "Load CSV", MB_OK | MB_ICONINFORMATION);
        return;
    }
    do {
        std::string path = std::string("db\\") + fd.cFileName;
        std::ifstream ifs(path);
        if (!ifs.is_open()) continue;
        std::string line;
        while (std::getline(ifs, line)) {
            // naive CSV split: join fields with " | "
            std::stringstream ss(line);
            std::string field;
            std::vector<std::string> fields;
            while (std::getline(ss, field, ',')) {
                fields.push_back(trim(field));
            }
            std::string joined;
            for (size_t i=0;i<fields.size();++i) {
                joined += fields[i];
                if (i+1<fields.size()) joined += " | ";
            }
            if (!joined.empty()) g_entries.push_back(joined);
        }
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);

    // update listbox
    SendMessageA(g_hList, LB_RESETCONTENT, 0, 0);
    for (auto &e : g_entries) {
        SendMessageA(g_hList, LB_ADDSTRING, 0, (LPARAM)e.c_str());
    }
}

// Show all entries (repopulate)
void ShowAllEntries() {
    SendMessageA(g_hList, LB_RESETCONTENT, 0, 0);
    for (auto &e : g_entries) {
        SendMessageA(g_hList, LB_ADDSTRING, 0, (LPARAM)e.c_str());
    }
}

// Search and display matching entries
void SearchEntries(const std::string &term) {
    std::string low = term;
    std::transform(low.begin(), low.end(), low.begin(), ::tolower);
    SendMessageA(g_hList, LB_RESETCONTENT, 0, 0);
    for (auto &e : g_entries) {
        std::string le = e;
        std::transform(le.begin(), le.end(), le.begin(), ::tolower);
        if (le.find(low) != std::string::npos) {
            SendMessageA(g_hList, LB_ADDSTRING, 0, (LPARAM)e.c_str());
        }
    }
}

// Punnett square generator (simple for two-allele genes)
std::string GeneratePunnett(const std::string &p1, const std::string &p2) {
    // normalize: remove spaces
    std::string a, b;
    for (char c : p1) if (!isspace((unsigned char)c)) a.push_back(c);
    for (char c : p2) if (!isspace((unsigned char)c)) b.push_back(c);
    if (a.empty() || b.empty()) return "Invalid parents.";
    // Support multi-allele pairs e.g., "Aa" vs "Aa" -> take each char as allele
    std::vector<std::string> gam1, gam2;
    // split equally into two alleles if length==2, otherwise single allele per char
    if (a.size()==2) { gam1.push_back(std::string(1,a[0])); gam1.push_back(std::string(1,a[1])); }
    else for (char c : a) gam1.push_back(std::string(1,c));
    if (b.size()==2) { gam2.push_back(std::string(1,b[0])); gam2.push_back(std::string(1,b[1])); }
    else for (char c : b) gam2.push_back(std::string(1,c));
    std::vector<std::string> outcomes;
    for (auto &g1 : gam1) for (auto &g2 : gam2) {
        std::string comb = g1 + g2;
        // normalize genotype: uppercase first (dominant) then lowercase
        if (comb.size()==2) {
            char x = comb[0], y = comb[1];
            if (toupper(x) == toupper(y)) {
                // same gene
                if (isupper(x) || isupper(y)) {
                    // at least one dominant: order uppercase first
                    char up = toupper(x);
                    char lo = tolower(x==y?y:(isupper(x)?y:x));
                    comb = std::string(1, up) + std::string(1, lo);
                }
            } else {
                // keep order uppercase then lowercase
                char up = isupper(x) ? x : (isupper(y)? y : x);
                char lo = (up==x) ? y : x;
                // normalize cases: uppercase letter uppercase, the other lowercase
                char U = toupper(up);
                char L = tolower(lo);
                comb = std::string(1, U) + std::string(1, L);
            }
        }
        outcomes.push_back(comb);
    }
    // count frequencies
    std::map<std::string, int> freq;
    for (auto &o : outcomes) freq[o]++;
    std::stringstream ss;
    ss << "Punnett square results:\nParents: " << a << " x " << b << "\n\n";
    // Display square:
    ss << "Gametes:\n";
    ss << "Parent1:";
    for (auto &g : gam1) ss << " " << g;
    ss << "\nParent2:";
    for (auto &g : gam2) ss << " " << g;
    ss << "\n\nOutcomes:\n";
    for (auto &kv : freq) {
        double pct = 100.0 * kv.second / (double)outcomes.size();
        ss << kv.first << " : " << kv.second << " (" << (int)(pct+0.5) << "%)\n";
    }
    return ss.str();
}

// Nutrient calculator (cannabis fertilizer levels):
// Input: N-P-K label (as N% - P2O5% - K2O%), amount per liter, unit (g or ml), optional density for ml
// Output: ppm (mg/L) of elemental N, P, K and g/L plus w/v percent
static inline bool parseNPK(const std::string &npk, double &n, double &p2o5, double &k2o) {
    n = p2o5 = k2o = 0.0;
    std::string s = npk;
    std::replace(s.begin(), s.end(), '/', '-');
    std::replace(s.begin(), s.end(), ':', '-');
    for (auto &ch : s) if (ch == '%') ch = ' ';
    std::stringstream ss(s);
    std::string a,b,c;
    if (!std::getline(ss, a, '-')) return false;
    if (!std::getline(ss, b, '-')) return false;
    if (!std::getline(ss, c, '-')) return false;
    n = atof(trim(a).c_str());
    p2o5 = atof(trim(b).c_str());
    k2o = atof(trim(c).c_str());
    return (n>=0 && p2o5>=0 && k2o>=0);
}

std::string NutrientCalculator(const std::string &npkLabel, const std::string &amtPerLStr, const std::string &unitStr, const std::string &densityStr) {
    double Npct=0, P2O5pct=0, K2Opct=0;
    if (!parseNPK(npkLabel, Npct, P2O5pct, K2Opct)) return "Invalid N-P-K label.";
    double amount = atof(amtPerLStr.c_str());
    if (amount <= 0) return "Invalid amount per liter.";
    std::string u = unitStr; std::transform(u.begin(), u.end(), u.begin(), ::tolower);
    double gramsPerL = 0.0;
    if (u == "g" || u == "gram" || u == "grams") {
        gramsPerL = amount;
    } else if (u == "ml" || u == "milliliter" || u == "milliliters") {
        double density = densityStr.empty() ? 1.0 : atof(densityStr.c_str()); // g/mL
        if (density <= 0) density = 1.0;
        gramsPerL = amount * density;
    } else {
        return "Unit must be 'g' or 'ml'.";
    }

    // Convert label P2O5 and K2O to elemental P and K
    const double P_from_P2O5 = 0.4364;
    const double K_from_K2O  = 0.8301;
    double Ppct = P2O5pct * P_from_P2O5;
    double Kpct = K2Opct * K_from_K2O;

    // ppm = mg/L = g/L * 1000 * mass_fraction
    double N_ppm = gramsPerL * 1000.0 * (Npct/100.0);
    double P_ppm = gramsPerL * 1000.0 * (Ppct/100.0);
    double K_ppm = gramsPerL * 1000.0 * (Kpct/100.0);

    double percent_wv = (gramsPerL / 1000.0) * 100.0; // % w/v

    std::stringstream ss;
    ss << "Nutrient Levels (Cannabis Fertilizer)\n";
    ss << "Label: N-P-K " << Npct << "-" << P2O5pct << "-" << K2Opct << " (P2O5, K2O basis)\n";
    ss << "Amount: " << amount << " " << u << "/L -> " << gramsPerL << " g/L\n\n";
    ss << "Elemental ppm (mg/L):\n";
    ss << "  N: " << (int)(N_ppm+0.5) << " ppm\n";
    ss << "  P: " << (int)(P_ppm+0.5) << " ppm (from P2O5)\n";
    ss << "  K: " << (int)(K_ppm+0.5) << " ppm (from K2O)\n\n";
    ss << "Solution concentration: " << gramsPerL << " g/L  |  ~" << percent_wv << " % w/v\n";
    ss << "\nNotes: For liquids, enter mL and density (g/mL). P from P2O5 factor 0.4364, K from K2O factor 0.8301.";
    return ss.str();
}

// NPK ratio calculator: takes N, P2O5, K2O or plain N,P,K numbers; normalizes to simplest ratio
static long long gcd_ll(long long a, long long b) {
    if (a<0) a=-a; if (b<0) b=-b;
    while (b!=0) { long long t=a%b; a=b; b=t; }
    return a==0?1:a;
}

std::string MacroCalculator(const std::string &nstr, const std::string &pstr, const std::string &kstr) {
    double n = atof(nstr.c_str());
    double p = atof(pstr.c_str());
    double k = atof(kstr.c_str());
    if (n<0 || p<0 || k<0) return "Invalid input.";
    double sum = n + p + k;
    double percN = sum>0 ? (n/sum)*100.0 : 0;
    double percP = sum>0 ? (p/sum)*100.0 : 0;
    double percK = sum>0 ? (k/sum)*100.0 : 0;

    // normalize to integers (scale to avoid decimals)
    double scale = 100.0; // two decimals precision
    long long Ni = (long long)std::llround(n*scale);
    long long Pi = (long long)std::llround(p*scale);
    long long Ki = (long long)std::llround(k*scale);
    long long g = gcd_ll(gcd_ll(Ni, Pi), Ki);
    if (g==0) g = 1;
    Ni /= g; Pi /= g; Ki /= g;

    std::stringstream ss;
    ss << "NPK Ratio\n";
    ss << "Inputs (as-provided): N " << n << ", P " << p << ", K " << k << "\n";
    ss << "Normalized ratio: " << Ni << ":" << Pi << ":" << Ki << "\n";
    ss << "Percent of total: N " << (int)(percN+0.5) << "%, P " << (int)(percP+0.5) << "%, K " << (int)(percK+0.5) << "%";
    return ss.str();
}

// Measurement converter: supports mass, volume, length, area, temperature
struct UnitInfo { std::string cat; double toBase; bool isTemp=false; };

std::string MeasurementCalculator(double value, const std::string &fromU, const std::string &toU) {
    std::map<std::string, UnitInfo> U;
    auto add = [&](std::initializer_list<const char*> names, const UnitInfo &ui){ for (auto n : names) U[std::string(n)] = ui; };
    // Mass (base: gram)
    add({"g","gram","grams"}, {"mass", 1.0});
    add({"kg","kilogram","kilograms"}, {"mass", 1000.0});
    add({"mg","milligram","milligrams"}, {"mass", 0.001});
    add({"lb","pound","pounds"}, {"mass", 453.59237});
    add({"oz","ounce","ounces"}, {"mass", 28.349523125});
    // Volume (base: liter)
    add({"l","liter","liters"}, {"volume", 1.0});
    add({"ml","milliliter","milliliters"}, {"volume", 0.001});
    add({"tsp","teaspoon","teaspoons"}, {"volume", 0.00492892159375});
    add({"tbsp","tablespoon","tablespoons"}, {"volume", 0.01478676478125});
    add({"floz","fl_oz","fluidounce","fluidounces"}, {"volume", 0.0295735295625});
    add({"cup","cups"}, {"volume", 0.2365882365});
    add({"pt","pint","pints"}, {"volume", 0.473176473});
    add({"qt","quart","quarts"}, {"volume", 0.946352946});
    add({"gal","gallon","gallons"}, {"volume", 3.785411784});
    // Length (base: meter)
    add({"m","meter","meters"}, {"length", 1.0});
    add({"cm","centimeter","centimeters"}, {"length", 0.01});
    add({"mm","millimeter","millimeters"}, {"length", 0.001});
    add({"km","kilometer","kilometers"}, {"length", 1000.0});
    add({"in","inch","inches"}, {"length", 0.0254});
    add({"ft","foot","feet"}, {"length", 0.3048});
    add({"yd","yard","yards"}, {"length", 0.9144});
    // Area (base: square meter)
    add({"m2","sqm","squaremeter","squaremeters"}, {"area", 1.0});
    add({"ft2","sqft","squarefoot","squarefeet"}, {"area", 0.09290304});
    add({"acre","acres"}, {"area", 4046.8564224});
    add({"hectare","hectares","ha"}, {"area", 10000.0});
    // Temperature (special)
    U["c"] = {"temp", 0.0, true};
    U["f"] = {"temp", 0.0, true};
    U["k"] = {"temp", 0.0, true};

    auto norm = [](std::string s){ std::string r; for(char c: s){ if(!isspace((unsigned char)c)) r.push_back((char)tolower((unsigned char)c)); } return r; };
    std::string from = norm(fromU);
    std::string to = norm(toU);
    if (!U.count(from) || !U.count(to)) return "Unsupported unit.";
    if (U[from].cat == "temp" || U[to].cat == "temp") {
        if (!(U[from].cat == "temp" && U[to].cat == "temp")) return "Temperature conversions must be between temperature units.";
        double vK;
        // to Kelvin
        if (from == "c") vK = value + 273.15;
        else if (from == "f") vK = (value - 32.0) * 5.0/9.0 + 273.15;
        else vK = value; // K
        double out;
        if (to == "c") out = vK - 273.15;
        else if (to == "f") out = (vK - 273.15) * 9.0/5.0 + 32.0;
        else out = vK;
        std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(4);
        ss << value << " " << fromU << " = " << out << " " << toU;
        return ss.str();
    }
    if (U[from].cat != U[to].cat) return "Incompatible unit categories.";
    std::string cat = U[from].cat;
    double baseVal = 0.0;
    if (cat == "mass") {
        baseVal = value * U[from].toBase; // grams
        double out = baseVal / U[to].toBase;
        std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(6);
        ss << value << " " << fromU << " = " << out << " " << toU;
        return ss.str();
    } else if (cat == "volume") {
        baseVal = value * U[from].toBase; // liters
        double out = baseVal / U[to].toBase;
        std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(6);
        ss << value << " " << fromU << " = " << out << " " << toU;
        return ss.str();
    } else if (cat == "length") {
        baseVal = value * U[from].toBase; // meters
        double out = baseVal / U[to].toBase;
        std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(6);
        ss << value << " " << fromU << " = " << out << " " << toU;
        return ss.str();
    } else if (cat == "area") {
        baseVal = value * U[from].toBase; // m2
        double out = baseVal / U[to].toBase;
        std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(6);
        ss << value << " " << fromU << " = " << out << " " << toU;
        return ss.str();
    }
    return "Unsupported conversion.";
}

// Simple experimental yield & height estimator
std::string YieldHeightEstimator(const std::string &areaStr, const std::string &wattsStr, const std::string &strainFactorStr) {
    double area = atof(areaStr.c_str());
    double watts = atof(wattsStr.c_str());
    double sf = atof(strainFactorStr.c_str());
    if (area<=0 || watts<=0) return "Invalid input.";
    if (sf<=0) sf = 1.0;
    // crude estimate:
    double wpsqft = watts / area;
    double base_g_per_sqft = 30.0; // baseline grams per sq ft under typical conditions (experimental)
    double yield = area * base_g_per_sqft * (wpsqft/100.0) * sf;
    double height_cm = 30.0 + (area * sf) * 5.0; // totally heuristic
    std::stringstream ss;
    ss << "Yield & Height Estimator (EXPERIMENTAL)\n";
    ss << "Area: " << area << " sqft, Watts: " << watts << ", Strain factor: " << sf << "\n";
    ss << "Watts per sqft: " << (int)(wpsqft+0.5) << " W/sqft\n";
    ss << "Estimated yield: ~" << (int)(yield+0.5) << " g total\n";
    ss << "Estimated average height: ~" << (int)(height_cm+0.5) << " cm\n";
    ss << "\nNote: This is experimental/heuristic. Real results vary.";
    return ss.str();
}

// Growth timelines
std::string GrowthTimelines() {
    std::stringstream ss;
    ss << "Presets / Timelines\n\n";
    ss << "3-month Indica style:\n - 1 month veg\n - 2 months flower\n\n";
    ss << "4-month schedule (example):\n - Month 1: veg\n - Months 2-4: flower\n\n";
    ss << "4-week style (vegetative 1 month guidance):\n - Week 1-4: veg (approx)\n - Then move to 8-12 week flower depending on strain\n\n";
    ss << "(These are general guides. Adjust per strain and grow conditions.)";
    return ss.str();
}

// Light calculator
std::string LightCalculator(const std::string &wattsStr, const std::string &areaStr) {
    double watts = atof(wattsStr.c_str());
    double area = atof(areaStr.c_str());
    if (watts<=0 || area<=0) return "Invalid input.";
    double wpsqft = watts / area;
    double ppfd_est = watts * 2.0; // rough proxy: PAR ~ 2 umol/s per watt (very approximate)
    std::stringstream ss;
    ss << "Light Calculator\n";
    ss << "Watts: " << watts << ", Area: " << area << " sqft\n";
    ss << "Watts per sqft: " << (int)(wpsqft+0.5) << " W/sqft\n";
    ss << "Rough PAR proxy: " << (int)(ppfd_est+0.5) << " umol/s total (very approximate proxy)\n";
    ss << "Recommended: target 30-50 W/sqft for HID-like setups, or PPFD 400-800 umol/m2/s depending on stage.\n";
    return ss.str();
}

// Grams per square foot calculator
std::string GramsPerSqFtCalc(const std::string &totalYieldStr, const std::string &areaStr) {
    double y = atof(totalYieldStr.c_str());
    double a = atof(areaStr.c_str());
    if (y<=0 || a<=0) return "Invalid input.";
    double gpsf = y / a;
    std::stringstream ss;
    ss << "Grams per square foot calculator\n";
    ss << "Total yield: " << y << " g, Area: " << a << " sqft\n";
    ss << "=> " << (int)(gpsf+0.5) << " g/sqft\n";
    return ss.str();
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        // Create controls
        g_hList = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", NULL,
            WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL | ES_AUTOVSCROLL,
            10, 10, 760, 360, hWnd, (HMENU)IDC_LIST, g_hInst, NULL);
        CreateWindowA("BUTTON", "Load CSV (db\\*.csv)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 10, 220, 28, hWnd, (HMENU)IDC_BTN_LOAD, g_hInst, NULL);
        g_hSearch = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            780, 50, 160, 22, hWnd, (HMENU)IDC_EDIT_SRCH, g_hInst, NULL);
        CreateWindowA("BUTTON", "Search", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            950, 50, 50, 22, hWnd, (HMENU)IDC_BTN_SRCH, g_hInst, NULL);
        CreateWindowA("BUTTON", "Show All", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 82, 220, 26, hWnd, (HMENU)IDC_BTN_SHOWALL, g_hInst, NULL);

        // Calculators buttons
        CreateWindowA("BUTTON", "Punnett Square", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 120, 220, 28, hWnd, (HMENU)IDC_BTN_PUNNET, g_hInst, NULL);
        CreateWindowA("BUTTON", "Nutrient Calculator", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 156, 220, 28, hWnd, (HMENU)IDC_BTN_NUTRI, g_hInst, NULL);
        CreateWindowA("BUTTON", "NPK Ratio Calculator", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 192, 220, 28, hWnd, (HMENU)IDC_BTN_MACRO, g_hInst, NULL);
        CreateWindowA("BUTTON", "Yield & Height (Experimental)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 228, 220, 28, hWnd, (HMENU)IDC_BTN_YIELD, g_hInst, NULL);
        CreateWindowA("BUTTON", "Growth Timelines", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 264, 220, 28, hWnd, (HMENU)IDC_BTN_GTIMEL, g_hInst, NULL);
        CreateWindowA("BUTTON", "Light Calculator", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 300, 220, 28, hWnd, (HMENU)IDC_BTN_LIGHT, g_hInst, NULL);
        CreateWindowA("BUTTON", "Grams per Sq Ft", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 336, 220, 28, hWnd, (HMENU)IDC_BTN_GPSQFT, g_hInst, NULL);
        CreateWindowA("BUTTON", "Measurement Converter", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            780, 372, 220, 28, hWnd, (HMENU)IDC_BTN_MEAS, g_hInst, NULL);

        // initial load attempt (non-fatal)
        //LoadCSVFiles();
        break;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDC_BTN_LOAD) {
            LoadCSVFiles();
        } else if (id == IDC_BTN_SHOWALL) {
            ShowAllEntries();
        } else if (id == IDC_BTN_SRCH) {
            char buf[512] = {0};
            SendMessageA(g_hSearch, WM_GETTEXT, (WPARAM)512, (LPARAM)buf);
            SearchEntries(buf);
        } else if (id == IDC_BTN_PUNNET) {
            std::string p1 = PromptInput(hWnd, "Punnett Square", "Parent 1 genotype (e.g. Aa):", "Aa");
            if (p1.empty()) break;
            std::string p2 = PromptInput(hWnd, "Punnett Square", "Parent 2 genotype (e.g. Aa):", "Aa");
            if (p2.empty()) break;
            std::string out = GeneratePunnett(p1, p2);
            MessageBoxA(hWnd, out.c_str(), "Punnett Square", MB_OK | MB_ICONINFORMATION);
        } else if (id == IDC_BTN_NUTRI) {
            std::string npk = PromptInput(hWnd, "Nutrient Calculator", "N-P-K label (e.g., 10-30-20):", "10-30-20");
            if (npk.empty()) break;
            std::string amount = PromptInput(hWnd, "Nutrient Calculator", "Amount per liter (number):", "1");
            if (amount.empty()) break;
            std::string unit = PromptInput(hWnd, "Nutrient Calculator", "Unit ('g' for grams, 'ml' for milliliters):", "g");
            if (unit.empty()) break;
            std::string density;
            if (unit == "ml" || unit == "ML" || unit == "Milliliters" || unit == "milliliters") {
                density = PromptInput(hWnd, "Nutrient Calculator", "Density (g/mL) [default 1.0]:", "1.0");
            }
            std::string out = NutrientCalculator(npk, amount, unit, density);
            MessageBoxA(hWnd, out.c_str(), "Nutrient Calculator", MB_OK | MB_ICONINFORMATION);
        } else if (id == IDC_BTN_MACRO) {
            std::string n = PromptInput(hWnd, "NPK Ratio", "Nitrogen (N):", "10");
            if (n.empty()) break;
            std::string p = PromptInput(hWnd, "NPK Ratio", "Phosphorus (P or P2O5):", "5");
            if (p.empty()) break;
            std::string k = PromptInput(hWnd, "NPK Ratio", "Potassium (K or K2O):", "7");
            if (k.empty()) break;
            std::string out = MacroCalculator(n, p, k);
            MessageBoxA(hWnd, out.c_str(), "NPK Ratio Calculator", MB_OK | MB_ICONINFORMATION);
        } else if (id == IDC_BTN_YIELD) {
            std::string area = PromptInput(hWnd, "Yield & Height (Experimental)", "Area (sqft):", "4");
            if (area.empty()) break;
            std::string watts = PromptInput(hWnd, "Yield & Height (Experimental)", "Total grow watts:", "600");
            if (watts.empty()) break;
            std::string sf = PromptInput(hWnd, "Yield & Height (Experimental)", "Strain factor (1.0 default):", "1.0");
            if (sf.empty()) break;
            std::string out = YieldHeightEstimator(area, watts, sf);
            MessageBoxA(hWnd, out.c_str(), "Yield & Height (Experimental)", MB_OK | MB_ICONINFORMATION);
        } else if (id == IDC_BTN_GTIMEL) {
            std::string out = GrowthTimelines();
            MessageBoxA(hWnd, out.c_str(), "Growth Timelines", MB_OK | MB_ICONINFORMATION);
        } else if (id == IDC_BTN_LIGHT) {
            std::string watts = PromptInput(hWnd, "Light Calculator", "Total wattage:", "600");
            if (watts.empty()) break;
            std::string area = PromptInput(hWnd, "Light Calculator", "Area (sqft):", "4");
            if (area.empty()) break;
            std::string out = LightCalculator(watts, area);
            MessageBoxA(hWnd, out.c_str(), "Light Calculator", MB_OK | MB_ICONINFORMATION);
        } else if (id == IDC_BTN_GPSQFT) {
            std::string total = PromptInput(hWnd, "Grams per Sq Ft", "Total final yield (grams):", "400");
            if (total.empty()) break;
            std::string area = PromptInput(hWnd, "Grams per Sq Ft", "Area (sqft):", "4");
            if (area.empty()) break;
            std::string out = GramsPerSqFtCalc(total, area);
            MessageBoxA(hWnd, out.c_str(), "Grams per Sq Ft", MB_OK | MB_ICONINFORMATION);
        } else if (id == IDC_BTN_MEAS) {
            std::string val = PromptInput(hWnd, "Measurement Converter", "Value:", "5");
            if (val.empty()) break;
            std::string fromU = PromptInput(hWnd, "Measurement Converter", "From unit (e.g., g, oz, ml, tsp, ft, m):", "ml");
            if (fromU.empty()) break;
            std::string toU = PromptInput(hWnd, "Measurement Converter", "To unit (e.g., oz, g, tsp, ml, m, ft):", "tsp");
            if (toU.empty()) break;
            double v = atof(val.c_str());
            std::string out = MeasurementCalculator(v, fromU, toU);
            MessageBoxA(hWnd, out.c_str(), "Measurement Converter", MB_OK | MB_ICONINFORMATION);
        } else if (HIWORD(wParam) == LBN_DBLCLK && LOWORD(wParam) == IDC_LIST) {
            int sel = (int)SendMessageA(g_hList, LB_GETCURSEL, 0, 0);
            if (sel != LB_ERR) {
                char buf[1024] = {0};
                SendMessageA(g_hList, LB_GETTEXT, sel, (LPARAM)buf);
                MessageBoxA(hWnd, buf, "Strain Entry", MB_OK | MB_ICONINFORMATION);
            }
        }
        break;
    }
    case WM_SIZE: {
        // simple resize handling
        RECT rc;
        GetClientRect(hWnd, &rc);
        int width = rc.right - rc.left;
        int height = rc.bottom - rc.top;
        MoveWindow(g_hList, 10, 10, std::max(300, width-420), std::max(200, height-80), TRUE);
        // leave controls static on right
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    g_hInst = hInstance;
    INITCOMMONCONTROLSEX ic;
    ic.dwSize = sizeof(ic);
    ic.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&ic);

    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName = "CannaWorkStationWindowClass";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassExA(&wc);

    HWND hWnd = CreateWindowA(wc.lpszClassName, "cannaWorkStation - Simple CSV DB Viewer & Tools (Win32)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, 1024, 420,
        NULL, NULL, hInstance, NULL);

    if (!hWnd) return -1;
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // Main message loop
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}