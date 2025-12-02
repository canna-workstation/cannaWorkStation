#include <windows.h>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <map>
#include <cmath>
#include <cctype>

#include "utils.h"
#include "calculators.h"

// Punnett square generator (simple for two-allele genes)
std::string GeneratePunnett(const std::string &p1, const std::string &p2) {
    std::string a, b;
    for (char c : p1) if (!isspace((unsigned char)c)) a.push_back(c);
    for (char c : p2) if (!isspace((unsigned char)c)) b.push_back(c);
    if (a.empty() || b.empty()) return "Invalid parents.";
    std::vector<std::string> gam1, gam2;
    if (a.size()==2) { gam1.push_back(std::string(1,a[0])); gam1.push_back(std::string(1,a[1])); }
    else for (char c : a) gam1.push_back(std::string(1,c));
    if (b.size()==2) { gam2.push_back(std::string(1,b[0])); gam2.push_back(std::string(1,b[1])); }
    else for (char c : b) gam2.push_back(std::string(1,c));
    std::vector<std::string> outcomes;
    for (auto &g1 : gam1) for (auto &g2 : gam2) {
        std::string comb = g1 + g2;
        if (comb.size()==2) {
            char x = comb[0], y = comb[1];
            if (toupper(x) == toupper(y)) {
                if (isupper(x) || isupper(y)) {
                    char up = toupper(x);
                    char lo = tolower(x==y?y:(isupper(x)?y:x));
                    comb = std::string(1, up) + std::string(1, lo);
                }
            } else {
                char up = isupper(x) ? x : (isupper(y)? y : x);
                char lo = (up==x) ? y : x;
                char U = toupper(up);
                char L = tolower(lo);
                comb = std::string(1, U) + std::string(1, L);
            }
        }
        outcomes.push_back(comb);
    }
    std::map<std::string, int> freq;
    for (auto &o : outcomes) freq[o]++;
    std::stringstream ss;
    ss << "Punnett square results:\nParents: " << a << " x " << b << "\n\n";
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

// Nutrient calculator (cannabis fertilizer levels)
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
        double density = densityStr.empty() ? 1.0 : atof(densityStr.c_str());
        if (density <= 0) density = 1.0;
        gramsPerL = amount * density;
    } else {
        return "Unit must be 'g' or 'ml'.";
    }

    const double P_from_P2O5 = 0.4364;
    const double K_from_K2O  = 0.8301;
    double Ppct = P2O5pct * P_from_P2O5;
    double Kpct = K2Opct * K_from_K2O;

    double N_ppm = gramsPerL * 1000.0 * (Npct/100.0);
    double P_ppm = gramsPerL * 1000.0 * (Ppct/100.0);
    double K_ppm = gramsPerL * 1000.0 * (Kpct/100.0);

    double percent_wv = (gramsPerL / 1000.0) * 100.0;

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

// NPK ratio calculator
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

    double scale = 100.0;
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

// Simple experimental yield & height estimator
std::string YieldHeightEstimator(const std::string &areaStr, const std::string &wattsStr, const std::string &strainFactorStr) {
    double area = atof(areaStr.c_str());
    double watts = atof(wattsStr.c_str());
    double sf = atof(strainFactorStr.c_str());
    if (area<=0 || watts<=0) return "Invalid input.";
    if (sf<=0) sf = 1.0;
    double wpsqft = watts / area;
    double base_g_per_sqft = 30.0;
    double yield = area * base_g_per_sqft * (wpsqft/100.0) * sf;
    double height_cm = 30.0 + (area * sf) * 5.0;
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
    double ppfd_est = watts * 2.0;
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

// Measurement converter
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
    // Temperature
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
    double out = 0.0;
    if (cat == "mass" || cat == "volume" || cat == "length" || cat == "area") {
        baseVal = value * U[from].toBase;
        out = baseVal / U[to].toBase;
        std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(6);
        ss << value << " " << fromU << " = " << out << " " << toU;
        return ss.str();
    }
    return "Unsupported conversion.";
}
