#pragma once

#include <string>

namespace cli {
namespace timecode {

int parseTimecode(const std::string& tcStr, double fps);

int parseSignedTimecode(const std::string& tcStr, double fps);

std::string framesToTimecode(int frames, double fps);

} // namespace timecode
} // namespace cli
