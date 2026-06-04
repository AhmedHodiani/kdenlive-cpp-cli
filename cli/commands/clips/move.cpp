#include "move.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"
#include "../../utils/track.h"

#include "timeline2/model/timelineitemmodel.hpp"
#include "core.h"

ClipsMoveCommand::ClipsMoveCommand(KdenliveApp& app) : m_app(app) {}

void ClipsMoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("move", "Move a clip to a different track or position");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("to_track", m_trackName, "Target track name")->required();

    auto* group = cmd->add_option_group("Destination", "Where to move the clip (choose one)");
    group->add_option("to_position", m_position, "Target timeline position (HH:MM:SS.mmm)");
    group->add_option("--snap-to", m_snapToId, "Place so this clip starts where the target clip ends");
    group->add_option("--snap-before", m_snapBeforeId, "Place so this clip ends where the target clip starts");
    group->require_option(1);

    cmd->add_option("--gap", m_gap, "Gap in seconds when using --snap-to (default: 0)");
    cmd->add_flag("--no-mirror", m_noMirror, "Move only the clip, not its AV group");

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli clips move proj.kdenlive 3 "Video Brave Red Lion" 00:00:10.000
  kdenlive-cpp-cli clips move proj.kdenlive 10 --snap-to 9
  kdenlive-cpp-cli clips move proj.kdenlive 10 --snap-to 9 --gap 0.5
  kdenlive-cpp-cli clips move proj.kdenlive 10 --snap-before 12
  kdenlive-cpp-cli clips move proj.kdenlive 3 "Audio Calm Blue Eagle" 00:00:10.000 --no-mirror)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsMoveCommand::execute()
{
    if (!m_app.init()) return 1;

    if (m_gap != 0.0 && m_snapToId < 0) {
        m_app.logError("--gap is only valid with --snap-to");
        return 1;
    }

    const QString filePath = QString::fromStdString(m_filePath);
    const QString trackName = QString::fromStdString(m_trackName);

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    double fps = pCore->getCurrentFps();
    bool explicitPos = (m_snapToId < 0 && m_snapBeforeId < 0);

    int position = 0;
    if (explicitPos) {
        position = cli::timecode::parseTimecode(m_position, fps);
        if (position < 0) {
            m_app.logError("Invalid timecode for position: " + m_position + " (expected HH:MM:SS.mmm)");
            return 1;
        }
    }

    auto timeline = session.timeline();
    if (!timeline) {
        m_app.logError("Failed to load timeline");
        return 1;
    }

    if (!timeline->isClip(m_clipId)) {
        m_app.logError("Clip not found: " + std::to_string(m_clipId));
        return 1;
    }

    int oldTrackId = timeline->getClipTrackId(m_clipId);
    int oldPos = timeline->getItemPosition(m_clipId);

    const int targetTrackId = cli::track::findTrackIdByName(timeline, trackName);
    if (targetTrackId < 0) {
        m_app.logError("Track not found: \"" + m_trackName + "\"");
        return 1;
    }

    if (!explicitPos) {
        int gapFrames = static_cast<int>(m_gap * fps + 0.5);

        if (m_snapToId >= 0) {
            if (!timeline->isClip(m_snapToId)) {
                m_app.logError("--snap-to clip not found: " + std::to_string(m_snapToId));
                return 1;
            }
            position = timeline->getClipEnd(m_snapToId) + gapFrames;
        } else if (m_snapBeforeId >= 0) {
            if (!timeline->isClip(m_snapBeforeId)) {
                m_app.logError("--snap-before clip not found: " + std::to_string(m_snapBeforeId));
                return 1;
            }
            int myDuration = timeline->getClipPlaytime(m_clipId);
            position = timeline->getClipPosition(m_snapBeforeId) - myDuration;
            if (position < 0) position = 0;
        }
    }

    if (!timeline->requestClipMove(m_clipId, targetTrackId, position, !m_noMirror, true, true)) {
        m_app.logError("Failed to move clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    const std::string posStr = cli::timecode::framesToTimecode(position, fps);
    std::string oldPosStr = cli::timecode::framesToTimecode(oldPos, fps);
    m_app.log("Moved clip " + std::to_string(m_clipId) + " to " + trackName.toStdString() +
              " at " + posStr);
    m_app.logDebug("Old track: " + std::to_string(oldTrackId) + "  Old position: " + oldPosStr);
    return 0;
}
