#pragma once

#include <QString>
#include <memory>
#include <vector>

class TimelineItemModel;

struct CliTrackInfo {
    int id;
    int position;
    QString name;
    bool isAudio;
};

namespace cli {
namespace track {

int findTrackIdByName(const std::shared_ptr<TimelineItemModel>& timeline, const QString& trackName);
std::vector<CliTrackInfo> getTrackInfo(const std::shared_ptr<TimelineItemModel>& timeline);

} // namespace track
} // namespace cli
