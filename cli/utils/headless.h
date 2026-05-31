#pragma once

#include <QUrl>
#include <QString>
#include <memory>

class TimelineItemModel;

namespace cli {
namespace headless {

bool openProject(const QString& filePath);
bool saveProject(const QString& filePath);
void closeProject();

} // namespace headless
} // namespace cli
