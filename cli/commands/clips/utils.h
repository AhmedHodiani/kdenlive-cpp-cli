#pragma once

#include "bin/projectitemmodel.h"

#include <QString>
#include <memory>

namespace cli {
namespace clips {

extern const char* CLIP_ID_LIFECYCLE;

QString findBinId(const std::shared_ptr<ProjectItemModel>& model, const QString& assetName);

} // namespace clips
} // namespace cli
