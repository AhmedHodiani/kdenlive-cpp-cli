#include "timecode_utils.h"
#include "utils/timecode.h"

#include <QString>

namespace cli {
namespace timecode {

int parseTimecode(const Timecode& tc, const std::string& tcStr)
{
    const QString qs = QString::fromStdString(tcStr);
    if (qs.length() < 11 || qs[2] != ':' || qs[5] != ':' || qs[8] != ':') return -1;
    for (int i = 0; i < 11; ++i) {
        if (i == 2 || i == 5 || i == 8) continue;
        if (!qs[i].isDigit()) return -1;
    }
    return tc.getFrameCount(qs);
}

} // namespace timecode
} // namespace cli
