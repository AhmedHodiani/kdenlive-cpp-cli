#include "track.h"
#include "timeline2/model/timelineitemmodel.hpp"

#include <mlt++/Mlt.h>

namespace cli {
namespace track {

int findTrackIdByName(const std::shared_ptr<TimelineItemModel>& timeline, const QString& trackName)
{
    Mlt::Tractor* tractor = timeline->tractor();
    if (!tractor) return -1;

    int count = tractor->count();
    for (int i = 0; i < count; ++i) {
        std::unique_ptr<Mlt::Service> service(tractor->track(i));
        if (!service) continue;
        const char* name = service->get("kdenlive:track_name");
        if (name && trackName == QString::fromUtf8(name)) {
            return timeline->getTrackIndexFromPosition(i - 1);
        }
    }
    return -1;
}

std::vector<CliTrackInfo> getTrackInfo(const std::shared_ptr<TimelineItemModel>& timeline)
{
    std::vector<CliTrackInfo> tracks;
    Mlt::Tractor* tractor = timeline->tractor();
    if (!tractor) return tracks;

    int count = tractor->count();
    for (int i = 0; i < count; ++i) {
        std::unique_ptr<Mlt::Service> service(tractor->track(i));
        if (!service) continue;

        CliTrackInfo info;
        info.position = i;
        const char* name = service->get("kdenlive:track_name");
        info.name = name ? QString::fromUtf8(name) : QStringLiteral("Track %1").arg(i);
        const char* type = service->get("mlt_type");
        info.isAudio = (type && strcmp(type, "mlt_producer") == 0 &&
                        service->get_int("kdenlive:audio_track") == 1);
        info.id = timeline->getTrackIndexFromPosition(i - 1);
        tracks.push_back(info);
    }
    return tracks;
}

} // namespace track
} // namespace cli
