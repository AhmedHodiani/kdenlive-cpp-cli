#include "move.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"
#include "../../utils/track.h"

#include "timeline2/model/timelineitemmodel.hpp"
#include "utils/timecode.h"

ClipsMoveCommand::ClipsMoveCommand(KdenliveApp& app) : m_app(app) {}

void ClipsMoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("move", "Move a clip to a different track or position");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("to_track", m_trackName, "Target track name")->required();
    cmd->add_option("to_position", m_position, "Target timeline position (HH:MM:SS:FF)")->required();
    cmd->add_flag("--no-mirror", m_noMirror, "Move only the clip, not its AV group");

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli clips move proj.kdenlive 3 "Video Brave Red Lion" 00:00:10:00
  kdenlive-cpp-cli clips move proj.kdenlive 3 "Audio Calm Blue Eagle" 00:00:10:00 --no-mirror)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsMoveCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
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

    if (!timeline->requestClipMove(m_clipId, targetTrackId, position, !m_noMirror, true, true)) {
        m_app.logError("Failed to move clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    const QString posStr = tc.getDisplayTimecodeFromFrames(position, false);
    QString oldPosStr = tc.getDisplayTimecodeFromFrames(oldPos, false);
    m_app.log("Moved clip " + std::to_string(m_clipId) + " to " + trackName.toStdString() +
              " at " + posStr.toStdString());
    m_app.logDebug("Old track: " + std::to_string(oldTrackId) + "  Old position: " + oldPosStr.toStdString());
    return 0;
}
