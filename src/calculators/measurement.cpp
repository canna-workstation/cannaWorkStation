#include <string>
#include <sstream>
#include <map>
#include <initializer_list>
#include <cctype>

#include "measurement.h"

struct UnitInfo { std::string cat; double toBase; bool isTemp=false; };

std::string MeasurementCalculator(double value, const std::string &fromU, const std::string &toU) {
    std::map<std::string, UnitInfo> U;
    auto add = [&](std::initializer_list<const char*> names, const UnitInfo &ui){ for (auto n : names) U[std::string(n)] = ui; };
    // Mass
    add({"g","gram","grams"}, {"mass", 1.0});
    add({"kg","kilogram","kilograms"}, {"mass", 1000.0});
    add({"mg","milligram","milligrams"}, {"mass", 0.001});
    add({"lb","pound","pounds"}, {"mass", 453.59237});
    add({"oz","ounce","ounces"}, {"mass", 28.349523125});
    // Volume
    add({"l","liter","liters"}, {"volume", 1.0});
    add({"ml","milliliter","milliliters"}, {"volume", 0.001});
    add({"tsp","teaspoon","teaspoons"}, {"volume", 0.00492892159375});
    add({"tbsp","tablespoon","tablespoons"}, {"volume", 0.01478676478125});
    add({"floz","fl_oz","fluidounce","fluidounces"}, {"volume", 0.0295735295625});
    add({"cup","cups"}, {"volume", 0.2365882365});
    add({"pt","pint","pints"}, {"volume", 0.473176473});
    add({"qt","quart","quarts"}, {"volume", 0.946352946});
    add({"gal","gallon","gallons"}, {"volume", 3.785411784});
    // Length
    add({"m","meter","meters"}, {"length", 1.0});
    add({"cm","centimeter","centimeters"}, {"length", 0.01});
    add({"mm","millimeter","millimeters"}, {"length", 0.001});
    add({"km","kilometer","kilometers"}, {"length", 1000.0});
    add({"in","inch","inches"}, {"length", 0.0254});
    add({"ft","foot","feet"}, {"length", 0.3048});
    add({"yd","yard","yards"}, {"length", 0.9144});
    // Area
    add({"m2","sqm","squaremeter","squaremeters"}, {"area", 1.0});
    add({"ft2","sqft","squarefoot","squarefeet"}, {"area", 0.09290304});
    add({"acre","acres"}, {"area", 4046.8564224});
    add({"hectare","hectares","ha"}, {"area", 10000.0});
    // Temp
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
        else vK = value;
        double out;
        if (to == "c") out = vK - 273.15;
        else if (to == "f") out = (vK - 273.15) * 9.0/5.0 + 32.0;
        else out = vK;
        std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(4);
        ss << value << " " << fromU << " = " << out << " " << toU;
        return ss.str();
    }
    if (U[from].cat != U[to].cat) return "Incompatible unit categories.";
    double baseVal = value * U[from].toBase;
    double out = baseVal / U[to].toBase;
    std::stringstream ss; ss.setf(std::ios::fixed); ss.precision(6);
    ss << value << " " << fromU << " = " << out << " " << toU;
    return ss.str();
}
