#include "add.h"
#include "utils.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"
#include "../../utils/track.h"

#include "bin/projectitemmodel.h"
#include "bin/projectclip.h"
#include "core.h"
#include "timeline2/model/timelineitemmodel.hpp"
#include "utils/timecode.h"

ClipsAddCommand::ClipsAddCommand(KdenliveApp& app) : m_app(app) {}

void ClipsAddCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("add", "Place an asset on the timeline");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("asset", m_assetName, "Name of the bin asset")->required();
    cmd->add_option("track", m_trackName, "Track name")->required();
    cmd->add_option("position", m_position, "Timeline position (HH:MM:SS:FF)")->required();
    cmd->add_flag("--audio-only", m_audioOnly, "Insert only the audio stream");
    cmd->add_flag("--video-only", m_videoOnly, "Insert only the video stream");
    cmd->add_option("--in", m_inPoint, "Source in-point (HH:MM:SS:FF)");
    cmd->add_option("--out", m_outPoint, "Source out-point (HH:MM:SS:FF)");
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Video Brave Red Lion" 00:00:00:00
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Audio Calm Blue Eagle" 00:00:00:00 --audio-only
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Video Brave Red Lion" 00:00:05:00 --in 00:00:02:00 --out 00:00:08:00)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsAddCommand::execute()
{
    if (!m_app.init()) return 1;

    if (m_audioOnly && m_videoOnly) {
        m_app.logError("Cannot use both --audio-only and --video-only");
        return 1;
    }

    const QString filePath  = QString::fromStdString(m_filePath);
    const QString assetName = QString::fromStdString(m_assetName);
    const QString trackName = QString::fromStdString(m_trackName);

    cli::headless::ProjectSession session;

    const Timecode tc = session.timecode();
    int position = cli::timecode::parseTimecode(tc, m_position);
    if (position < 0) {
        m_app.logError("Invalid timecode for position: " + m_position + " (expected HH:MM:SS:FF)");
        return 1;
    }

    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto timeline = session.timeline();
    if (!timeline) {
        m_app.logError("Failed to load timeline");
        return 1;
    }

    const int trackId = cli::track::findTrackIdByName(timeline, trackName);
    if (trackId < 0) {
        m_app.logError("Track not found: \"" + m_trackName + "\"");
        return 1;
    }

    auto model = session.itemModel();
    const QString binId = cli::clips::findBinId(model, assetName);
    if (binId.isEmpty()) {
        m_app.logError("Asset not found in bin: \"" + m_assetName + "\"");
        return 1;
    }

    QString binClipId = binId;
    if (m_audioOnly)  binClipId.prepend(QLatin1Char('A'));
    if (m_videoOnly)  binClipId.prepend(QLatin1Char('V'));

    if (!m_inPoint.empty() || !m_outPoint.empty()) {
        int inFrames = 0;
        int outFrames = -1;

        if (!m_inPoint.empty()) {
            inFrames = cli::timecode::parseTimecode(tc, m_inPoint);
            if (inFrames < 0) {
                m_app.logError("Invalid timecode for --in: " + m_inPoint + " (expected HH:MM:SS:FF)");
                return 1;
            }
        }

        if (!m_outPoint.empty()) {
            outFrames = cli::timecode::parseTimecode(tc, m_outPoint);
            if (outFrames < 0) {
                m_app.logError("Invalid timecode for --out: " + m_outPoint + " (expected HH:MM:SS:FF)");
                return 1;
            }
        } else {
            auto clip = model->getClipByBinID(binId);
            if (clip) {
                size_t dur = clip->frameDuration();
                outFrames = dur > 0 ? static_cast<int>(dur - 1) : 0;
            } else {
                m_app.logError("Bin clip not available (id=" + binId.toStdString() + ")");
                return 1;
            }
        }

        binClipId = binClipId + QLatin1Char('/') + QString::number(inFrames) + QLatin1Char('/') + QString::number(outFrames);
    }

    int clipId = -1;
    if (!timeline->requestClipInsertion(binClipId, trackId, position, clipId, true, true, false)) {
        m_app.logError("Failed to insert clip on timeline");
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    // Use getClipByPosition — the Kdenlive-native way to find a clip's
    // canonical runtime ID by its track+position. requestClipInsertion's
    // output parameter is a transient ID that may be reassigned after save.
    int actualId = clipId;
    // Try both Kdenlive-native lookup methods (which one works depends on state)
    int byPos = timeline->getClipByPosition(trackId, position);
    int byStart = timeline->getClipByStartPosition(trackId, position);
    if (byPos >= 0) actualId = byPos;
    else if (byStart >= 0) actualId = byStart;
    else {
        // Fallback: scan all items on this track
        for (int cid : timeline->getItemsInRange(trackId, 0, -1, false)) {
            if (timeline->getItemPosition(cid) == position) {
                actualId = cid;
                break;
            }
        }
    }

    const QString posStr = tc.getDisplayTimecodeFromFrames(position, false);
    m_app.log("Added clip " + std::to_string(actualId) + " at " + posStr.toStdString());
    m_app.logDebug("Bin ID: " + binId.toStdString() + "  Track ID: " + std::to_string(trackId));
    return 0;
}
