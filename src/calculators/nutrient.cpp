#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>

#include "../utils.h"
#include "nutrient.h"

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
    double total_ppm = N_ppm + P_ppm + K_ppm;

    double percent_wv = (gramsPerL / 1000.0) * 100.0;

    std::stringstream ss;
    ss << "Nutrient Levels (Cannabis Fertilizer)\n";
    ss << "Label: N-P-K " << Npct << "-" << P2O5pct << "-" << K2Opct << " (P2O5, K2O basis)\n";
    ss << "Amount: " << amount << " " << u << "/L -> " << gramsPerL << " g/L\n\n";
    ss << "Elemental ppm (mg/L):\n";
    ss << "  N: " << (int)(N_ppm+0.5) << " ppm\n";
    ss << "  P: " << (int)(P_ppm+0.5) << " ppm (from P2O5)\n";
    ss << "  K: " << (int)(K_ppm+0.5) << " ppm (from K2O)\n";
    ss << "  Total (N+P+K): " << (int)(total_ppm+0.5) << " ppm\n\n";
    // Basic guidance ranges (approximate; vary by cultivar and environment)
    ss << "Guidance (approx):\n";
    ss << "  Veg: N 100-200, P 30-60, K 100-200 ppm\n";
    ss << "  Flower: N 60-120, P 50-90, K 150-300 ppm\n\n";
    ss << "Solution concentration: " << gramsPerL << " g/L  |  ~" << percent_wv << " % w/v\n";
    ss << "\nNotes: For liquids, enter mL and density (g/mL). P from P2O5 factor 0.4364, K from K2O factor 0.8301.";
    return ss.str();
}
