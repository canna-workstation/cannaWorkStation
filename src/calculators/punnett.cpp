#include <string>
#include <vector>
#include <sstream>
#include <map>
#include <cctype>

#include "../utils.h"
#include "punnett.h"

static std::string stripSpaces(const std::string &s){ std::string r; for(char c: s){ if(!isspace((unsigned char)c)) r.push_back(c);} return r; }

static std::vector<std::pair<char,char>> parseGenotype(const std::string &g) {
    std::vector<std::pair<char,char>> loci;
    if (g.size() % 2 != 0) return loci; // invalid
    for (size_t i=0;i<g.size(); i+=2) {
        char a = g[i];
        char b = g[i+1];
        // Normalize representation per locus: uppercase then lowercase when same gene
        if (toupper(a)==toupper(b)) {
            char up = (char)toupper(a);
            char lo = (char)tolower(b);
            loci.push_back({up, lo});
        } else {
            // keep order a,b but later we will sort pairs when forming zygotes
            loci.push_back({a,b});
        }
    }
    return loci;
}

static void genGametesRec(const std::vector<std::pair<char,char>> &loci, size_t idx, std::string &cur, std::vector<std::string> &out) {
    if (idx == loci.size()) { out.push_back(cur); return; }
    cur.push_back(loci[idx].first);  genGametesRec(loci, idx+1, cur, out); cur.pop_back();
    cur.push_back(loci[idx].second); genGametesRec(loci, idx+1, cur, out); cur.pop_back();
}

static std::vector<std::string> gametesFrom(const std::string &parent) {
    std::vector<std::string> out;
    auto loci = parseGenotype(parent);
    if (loci.empty()) return out;
    std::string cur; cur.reserve(loci.size());
    genGametesRec(loci, 0, cur, out);
    return out;
}

static std::string combineZygote(const std::string &g1, const std::string &g2) {
    // Combine gametes locus-wise and sort each locus as UpperLower
    size_t n = std::min(g1.size(), g2.size());
    std::string out; out.reserve(n*2);
    for (size_t i=0;i<n; ++i) {
        char a = g1[i], b = g2[i];
        // same gene assumed per position, sort by case: uppercase then lowercase
        if (toupper(a) == toupper(b)) {
            char up = (char)toupper(a);
            char lo = (char)tolower(b);
            out.push_back(up); out.push_back(lo);
        } else {
            // If mismatched gene symbols, keep input order but put uppercase first if present
            char up = isupper(a) ? a : (isupper(b) ? b : a);
            char lo = (up==a)? b : a;
            out.push_back((char)toupper(up));
            out.push_back((char)tolower(lo));
        }
    }
    return out;
}

std::string GeneratePunnett(const std::string &p1, const std::string &p2) {
    std::string a = stripSpaces(p1);
    std::string b = stripSpaces(p2);
    if (a.empty() || b.empty()) return "Invalid parents.";
    if (a.size()%2!=0 || b.size()%2!=0) return "Genotypes must be provided in allele pairs per locus (e.g., AaBb).";

    auto gam1 = gametesFrom(a);
    auto gam2 = gametesFrom(b);
    if (gam1.empty() || gam2.empty()) return "Invalid genotype format.";

    std::vector<std::string> outcomes;
    outcomes.reserve(gam1.size()*gam2.size());
    for (auto &g1 : gam1) for (auto &g2 : gam2) outcomes.push_back(combineZygote(g1,g2));

    std::map<std::string, int> freq; for (auto &o : outcomes) freq[o]++;
    std::stringstream ss;
    ss << "Punnett results (multi-locus)\nParents: " << a << " x " << b << "\n\n";
    ss << "Gametes (" << gam1.size() << " x " << gam2.size() << "):\n";
    ss << "Parent1:"; for (auto &g : gam1) ss << " " << g; ss << "\n";
    ss << "Parent2:"; for (auto &g : gam2) ss << " " << g; ss << "\n\n";
    ss << "Genotype frequencies:\n";
    for (auto &kv : freq) {
        double pct = 100.0 * kv.second / (double)outcomes.size();
        ss << kv.first << " : " << kv.second << " (" << (int)(pct+0.5) << "%)\n";
    }
    // Render grid if not too large (cap at 8x8 to keep UI readable)
    if (gam1.size() <= 8 && gam2.size() <= 8) {
        std::vector<std::vector<std::string>> grid(gam1.size(), std::vector<std::string>(gam2.size()));
        size_t maxCell = 0, maxRowLbl = 0, maxColLbl = 0, k=0;
        for (auto &g : gam1) if (g.size() > maxRowLbl) maxRowLbl = g.size();
        for (auto &g : gam2) if (g.size() > maxColLbl) maxColLbl = g.size();
        for (size_t i=0;i<gam1.size();++i){ for (size_t j=0;j<gam2.size();++j){
            grid[i][j] = combineZygote(gam1[i], gam2[j]);
            if (grid[i][j].size() > maxCell) maxCell = grid[i][j].size();
        }}
        size_t cellW = std::max<size_t>(3, std::max(maxCell, maxColLbl)) + 2;
        size_t rowW = std::max<size_t>(3, maxRowLbl) + 2;
        auto rep = [](char c, size_t n){ return std::string(n, c); };
        auto padCenter = [](const std::string &s, size_t w){ if (s.size()>=w) return s.substr(0,w); size_t left=(w - s.size())/2; size_t right=w - s.size() - left; return std::string(left,' ') + s + std::string(right,' '); };
        ss << "\nASCII Grid:\n";
        ss << "+" << rep('-', rowW) << "+"; for (size_t j=0;j<gam2.size();++j) ss << rep('-', cellW) << "+"; ss << "\n";
        ss << "|" << padCenter("", rowW) << "|"; for (size_t j=0;j<gam2.size();++j) ss << padCenter(gam2[j], cellW) << "|"; ss << "\n";
        ss << "+" << rep('-', rowW) << "+"; for (size_t j=0;j<gam2.size();++j) ss << rep('-', cellW) << "+"; ss << "\n";
        for (size_t i=0;i<gam1.size();++i){
            ss << "|" << padCenter(gam1[i], rowW) << "|";
            for (size_t j=0;j<gam2.size();++j) ss << padCenter(grid[i][j], cellW) << "|";
            ss << "\n";
            ss << "+" << rep('-', rowW) << "+"; for (size_t j=0;j<gam2.size();++j) ss << rep('-', cellW) << "+"; ss << "\n";
        }
    } else {
        ss << "\n(Grid omitted: too many gametes to display)\n";
    }
    return ss.str();
}
