#include <string>
#include <sstream>
#include <cmath>

#include "macro.h"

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
