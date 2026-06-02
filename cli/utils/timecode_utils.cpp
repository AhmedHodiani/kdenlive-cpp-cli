#include "timecode_utils.h"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <vector>
#include <algorithm>

namespace cli {
namespace timecode {

int parseTimecode(const std::string& tcStr, double fps)
{
    if (tcStr.length() < 12) return -1;
    if (tcStr[2] != ':' || tcStr[5] != ':' || tcStr[8] != '.') return -1;

    for (size_t i = 0; i < 12; ++i) {
        if (i == 2 || i == 5 || i == 8) continue;
        if (tcStr[i] < '0' || tcStr[i] > '9') return -1;
    }

    int hh = std::atoi(tcStr.substr(0, 2).c_str());
    int mm = std::atoi(tcStr.substr(3, 2).c_str());
    int ss = std::atoi(tcStr.substr(6, 2).c_str());
    int ms = std::atoi(tcStr.substr(9, 3).c_str());

    double totalSeconds = hh * 3600.0 + mm * 60.0 + ss + ms / 1000.0;
    return static_cast<int>(std::llround(totalSeconds * fps));
}

int parseSignedTimecode(const std::string& tcStr, double fps)
{
    if (tcStr.empty()) return 0;
    if (tcStr[0] == '-') {
        int val = parseTimecode(tcStr.substr(1), fps);
        return (val < 0) ? val : -val;
    }
    if (tcStr[0] == '+') {
        return parseTimecode(tcStr.substr(1), fps);
    }
    return parseTimecode(tcStr, fps);
}

std::string framesToTimecode(int frames, double fps)
{
    if (frames < 0) frames = 0;

    double totalSeconds = frames / fps;
    long long totalMs = std::llround(totalSeconds * 1000.0);

    int hh = static_cast<int>(totalMs / 3600000);
    int mm = static_cast<int>((totalMs % 3600000) / 60000);
    int ss = static_cast<int>((totalMs % 60000) / 1000);
    int ms = static_cast<int>(totalMs % 1000);

    std::ostringstream out;
    out << std::setw(2) << std::setfill('0') << hh << ':'
        << std::setw(2) << std::setfill('0') << mm << ':'
        << std::setw(2) << std::setfill('0') << ss << '.'
        << std::setw(3) << std::setfill('0') << ms;
    return out.str();
}

} // namespace timecode
} // namespace cli
