#include <string>
#include <sstream>
#include <cmath>

#include "light.h"

std::string LightCalculator(const std::string &wattsStr, const std::string &areaStr) {
    double watts = atof(wattsStr.c_str());
    double area_sqft = atof(areaStr.c_str());
    if (watts<=0 || area_sqft<=0) return "Invalid input.";
    const double SQFT_TO_M2 = 0.09290304;
    const double DEFAULT_EFFICACY = 2.3; // umol/J (typical modern LED)
    const double FIELD_UTIL = 0.9;       // canopy utilization factor

    double area_m2 = area_sqft * SQFT_TO_M2;
    double wpsqft = watts / area_sqft;
    double ppf_umols = watts * DEFAULT_EFFICACY; // umol/s
    double ppfd = (area_m2 > 0) ? (ppf_umols * FIELD_UTIL) / area_m2 : 0.0; // umol/m2/s
    double dli_veg = ppfd * (18.0*3600.0) / 1e6; // mol/m2/day (18h)
    double dli_flow = ppfd * (12.0*3600.0) / 1e6; // mol/m2/day (12h)

    std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(1);
    ss << "Light Calculator\n";
    ss << "Watts: " << watts << ", Area: " << area_sqft << " sqft (" << area_m2 << " m^2)\n";
    ss << "Watts per sqft: " << wpsqft << " W/sqft\n";
    ss << "Est. PPFD: " << ppfd << " umol/m^2/s (assumes " << DEFAULT_EFFICACY << " umol/J, " << (int)(FIELD_UTIL*100) << "% util)\n";
    ss << "DLI (veg/18h): " << dli_veg << " mol/m^2/day | DLI (flower/12h): " << dli_flow << " mol/m^2/day\n";
    ss << "Targets: veg PPFD 300-600 (DLI ~15-30), flower PPFD 600-900 (DLI ~26-39) depending on genetics, CO2, and environment.";
    return ss.str();
}
