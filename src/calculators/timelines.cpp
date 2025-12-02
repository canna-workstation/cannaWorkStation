#include <string>
#include <sstream>

#include "timelines.h"

std::string GrowthTimelines() {
    std::stringstream ss;
    ss << "Presets / Timelines\n\n";
    ss << "3-month Indica style:\n - 1 month veg\n - 2 months flower\n\n";
    ss << "4-month schedule (example):\n - Month 1: veg\n - Months 2-4: flower\n\n";
    ss << "4-week style (vegetative 1 month guidance):\n - Week 1-4: veg (approx)\n - Then move to 8-12 week flower depending on strain\n\n";
    ss << "(These are general guides. Adjust per strain and grow conditions.)";
    return ss.str();
}
