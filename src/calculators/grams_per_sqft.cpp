#include <string>
#include <sstream>

#include "grams_per_sqft.h"

std::string GramsPerSqFtCalc(const std::string &totalYieldStr, const std::string &areaStr) {
    double y = atof(totalYieldStr.c_str());
    double sqft = atof(areaStr.c_str());
    if (y<=0 || sqft<=0) return "Invalid input.";
    const double SQFT_TO_M2 = 0.09290304;
    double gpsf = y / sqft;
    double m2 = sqft * SQFT_TO_M2;
    double gpm2 = (m2>0) ? (y / m2) : 0.0;
    std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(1);
    ss << "Grams per Area\n";
    ss << "Total yield: " << y << " g, Area: " << sqft << " sqft (" << m2 << " m^2)\n";
    ss << "=> " << gpsf << " g/sqft  |  " << gpm2 << " g/m^2\n";
    return ss.str();
}
