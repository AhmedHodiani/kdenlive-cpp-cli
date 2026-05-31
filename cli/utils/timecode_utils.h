#pragma once

#include <string>

class Timecode;

namespace cli {
namespace timecode {

// Returns frame count or -1 if the string is not a valid HH:MM:SS:FF timecode.
int parseTimecode(const Timecode& tc, const std::string& tcStr);

} // namespace timecode
} // namespace cli
