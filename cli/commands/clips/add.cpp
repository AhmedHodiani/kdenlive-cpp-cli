#include "add.h"
#include "utils.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"
#include "../../utils/track.h"

#include "bin/projectitemmodel.h"
#include "bin/projectclip.h"
#include "core.h"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsAddCommand::ClipsAddCommand(KdenliveApp& app) : m_app(app) {}

void ClipsAddCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("add", "Place an asset on the timeline");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("asset", m_assetName, "Name of the bin asset")->required();
    cmd->add_option("track", m_trackName, "Track name")->required();

    auto* group = cmd->add_option_group("Placement", "Where to place the clip (choose one)");
    group->add_option("position", m_position, "Timeline position (HH:MM:SS.mmm)");
    group->add_option("--after", m_afterClipId, "Place after this clip ID ends");
    group->add_option("--before", m_beforeClipId, "Place so this clip ends where the target begins");
    group->add_option("--align", m_alignClipId, "Place at the same timeline position as this clip");
    group->require_option(1);

    cmd->add_flag("--audio-only", m_audioOnly, "Insert only the audio stream");
    cmd->add_flag("--video-only", m_videoOnly, "Insert only the video stream");
    cmd->add_option("--in", m_inPoint, "Source in-point (HH:MM:SS.mmm)");
    cmd->add_option("--out", m_outPoint, "Source out-point (HH:MM:SS.mmm)");
    cmd->add_option("--name", m_name, "Custom name for this clip instance");
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Video Brave Red Lion" 00:00:00.000
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Audio Calm Blue Eagle" --after 3
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Video Brave Red Lion" --before 12
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Video Wise Gold Fox" --align 5
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Audio Brave Red Lion" 00:00:05.000 --in 00:00:02.000 --out 00:00:08.000)") + cli::clips::CLIP_ID_LIFECYCLE);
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

    double projectFps = pCore->getCurrentFps();
    bool explicitPos  = (m_afterClipId < 0 && m_beforeClipId < 0 && m_alignClipId < 0);

    int position = 0;
    if (explicitPos) {
        position = cli::timecode::parseTimecode(m_position, projectFps);
        if (position < 0) {
            m_app.logError("Invalid timecode for position: " + m_position + " (expected HH:MM:SS.mmm)");
            return 1;
        }
    }

    cli::headless::ProjectSession session;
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

    double sourceFps = projectFps;
    auto binClip = model->getClipByBinID(binId);
    if (binClip) {
        double origFps = binClip->getOriginalFps();
        if (origFps > 0) sourceFps = origFps;
    }

    QString binClipId = binId;
    if (m_audioOnly)  binClipId.prepend(QLatin1Char('A'));
    if (m_videoOnly)  binClipId.prepend(QLatin1Char('V'));

    int newDuration = 0;

    if (!m_inPoint.empty() || !m_outPoint.empty()) {
        int inFrames = 0;
        int outFrames = -1;

        if (!m_inPoint.empty()) {
            inFrames = cli::timecode::parseTimecode(m_inPoint, sourceFps);
            if (inFrames < 0) {
                m_app.logError("Invalid timecode for --in: " + m_inPoint + " (expected HH:MM:SS.mmm)");
                return 1;
            }
        }

        if (!m_outPoint.empty()) {
            outFrames = cli::timecode::parseTimecode(m_outPoint, sourceFps);
            if (outFrames < 0) {
                m_app.logError("Invalid timecode for --out: " + m_outPoint + " (expected HH:MM:SS.mmm)");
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

        newDuration = outFrames - inFrames;
        binClipId = binClipId + QLatin1Char('/') + QString::number(inFrames) + QLatin1Char('/') + QString::number(outFrames);
    } else if (binClip) {
        size_t dur = binClip->frameDuration();
        newDuration = dur > 0 ? static_cast<int>(dur - 1) : 0;
    }

    if (!explicitPos) {
        if (m_afterClipId >= 0) {
            if (!timeline->isClip(m_afterClipId)) {
                m_app.logError("--after clip not found: " + std::to_string(m_afterClipId));
                return 1;
            }
            position = timeline->getClipEnd(m_afterClipId);
        } else if (m_beforeClipId >= 0) {
            if (!timeline->isClip(m_beforeClipId)) {
                m_app.logError("--before clip not found: " + std::to_string(m_beforeClipId));
                return 1;
            }
            position = timeline->getClipPosition(m_beforeClipId) - newDuration;
            if (position < 0) position = 0;
        } else if (m_alignClipId >= 0) {
            if (!timeline->isClip(m_alignClipId)) {
                m_app.logError("--align clip not found: " + std::to_string(m_alignClipId));
                return 1;
            }
            position = timeline->getClipPosition(m_alignClipId);
        }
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

    int actualId = clipId;
    int byPos = timeline->getClipByPosition(trackId, position);
    int byStart = timeline->getClipByStartPosition(trackId, position);
    if (byPos >= 0) actualId = byPos;
    else if (byStart >= 0) actualId = byStart;
    else {
        for (int cid : timeline->getItemsInRange(trackId, 0, -1, false)) {
            if (timeline->getItemPosition(cid) == position) {
                actualId = cid;
                break;
            }
        }
    }

    if (!m_name.empty()) {
        timeline->setClipName(actualId, QString::fromStdString(m_name));
        if (!session.save()) {
            m_app.logError("Failed to save project after setting name");
            return 1;
        }
    }

    const std::string posStr = cli::timecode::framesToTimecode(position, projectFps);
    m_app.log("Added clip " + std::to_string(actualId) + " at " + posStr);
    if (!m_name.empty()) {
        m_app.log("  Name: " + m_name);
    }
    m_app.logDebug("Bin ID: " + binId.toStdString() + "  Track ID: " + std::to_string(trackId));
    return 0;
}
