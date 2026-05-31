#pragma once

#include "definitions.h"

#include <string>
#include <cstddef>

namespace cli {
namespace assets {

const char* clipTypeName(ClipType::ProducerType type);
const char* statusName(FileStatus::ClipStatus status);
std::string formatDuration(size_t frames, double fps);

} // namespace assets
} // namespace cli
