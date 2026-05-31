#include "utils.h"

#include <iomanip>
#include <sstream>

namespace cli {
namespace assets {

const char* clipTypeName(ClipType::ProducerType type)
{
    switch (type) {
    case ClipType::Audio: return "audio";
    case ClipType::Video: return "video";
    case ClipType::AV:    return "audio/video";
    case ClipType::Image: return "image";
    default:              return "other";
    }
}

const char* statusName(FileStatus::ClipStatus status)
{
    switch (status) {
    case FileStatus::StatusReady:      return "ready";
    case FileStatus::StatusProxy:      return "proxy";
    case FileStatus::StatusMissing:    return "missing";
    case FileStatus::StatusWaiting:    return "loading";
    case FileStatus::StatusDeleting:   return "deleting";
    case FileStatus::StatusProxyOnly:  return "proxy-only";
    default:                            return "unknown";
    }
}

std::string formatDuration(size_t frames, double fps)
{
    if (fps <= 0) return "0:00";
    int totalSeconds = static_cast<int>(frames / fps);
    int mins = totalSeconds / 60;
    int secs = totalSeconds % 60;
    int ff = static_cast<int>(frames) % static_cast<int>(fps);
    std::ostringstream out;
    if (mins >= 60) {
        int hours = mins / 60;
        mins = mins % 60;
        out << hours << ':'
            << std::setw(2) << std::setfill('0') << mins << ':'
            << std::setw(2) << std::setfill('0') << secs;
    } else {
        out << mins << ':'
            << std::setw(2) << std::setfill('0') << secs;
    }
    if (ff > 0) {
        out << '.' << std::setw(2) << std::setfill('0') << ff;
    }
    return out.str();
}

} // namespace assets
} // namespace cli
