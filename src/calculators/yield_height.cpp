#include <string>
#include <sstream>
#include <cmath>

#include "yield_height.h"

std::string YieldHeightEstimator(const std::string &areaStr, const std::string &wattsStr, const std::string &strainFactorStr) {
    double sqft = atof(areaStr.c_str());
    double watts = atof(wattsStr.c_str());
    double sf = atof(strainFactorStr.c_str());
    if (sqft<=0 || watts<=0) return "Invalid input.";
    if (sf<=0) sf = 1.0;
    const double SQFT_TO_M2 = 0.09290304;
    const double DEFAULT_EFFICACY = 2.3; // umol/J
    const double UTIL = 0.9;
    double area_m2 = sqft * SQFT_TO_M2;
    double wpsqft = watts / sqft;
    double ppf = watts * DEFAULT_EFFICACY; // umol/s
    double ppfd = (area_m2>0) ? (ppf * UTIL) / area_m2 : 0.0; // umol/m2/s
    // Heuristic yield model: baseline 550 g/m2 at PPFD 600 in flower, scale ~PPFD^0.9
    double gm2 = 550.0 * std::pow(std::max(300.0, std::min(1000.0, ppfd)) / 600.0, 0.9);
    double yield_g = area_m2 * gm2 * sf;
    // Height heuristic: base 60 cm, influenced by W/sqft mildly and strain factor
    double height_cm = 60.0 + std::max(-20.0, std::min(60.0, (wpsqft - 30.0) * 0.8)) * (0.7 + 0.3*sf);
    std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(0);
    ss << "Yield & Height Estimator (EXPERIMENTAL)\n";
    ss << "Area: " << sqft << " sqft (" << area_m2 << " m^2), Watts: " << watts << ", Strain factor: " << sf << "\n";
    ss << "Watts per sqft: " << wpsqft << " W/sqft  |  Est. PPFD: " << (int)ppfd << " umol/m^2/s\n";
    ss << "Estimated yield: ~" << (long long)std::llround(yield_g) << " g total (" << (long long)std::llround(gm2) << " g/m^2)\n";
    ss << "Estimated average height: ~" << (long long)std::llround(height_cm) << " cm\n";
    ss << "\nNotes: Assumes ~" << DEFAULT_EFFICACY << " umol/J LED and ~" << (int)(UTIL*100) << "% canopy utilization. Real results vary with genetics, CO2, and environment.";
    return ss.str();
}
