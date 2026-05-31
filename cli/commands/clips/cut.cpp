#include "cut.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"

#include "timeline2/model/timelineitemmodel.hpp"
#include "timeline2/model/timelinefunctions.hpp"
#include "utils/timecode.h"

ClipsCutCommand::ClipsCutCommand(KdenliveApp& app) : m_app(app) {}

void ClipsCutCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("cut", "Split a clip at a position");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("position", m_position, "Cut position on timeline (HH:MM:SS:FF)")->required();

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli clips cut proj.kdenlive 3 00:00:05:00)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsCutCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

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

    int clipPos = timeline->getItemPosition(m_clipId);
    int clipLen = timeline->getItemPlaytime(m_clipId);
    int clipEnd = clipPos + clipLen;

    if (position <= clipPos || position >= clipEnd) {
        const QString posStr = tc.getDisplayTimecodeFromFrames(position, false);
        const QString cpStr  = tc.getDisplayTimecodeFromFrames(clipPos, false);
        const QString ceStr  = tc.getDisplayTimecodeFromFrames(clipEnd, false);
        m_app.logError("Cut position " + posStr.toStdString() + " is outside clip "
                       + std::to_string(m_clipId) + " (" + cpStr.toStdString() + " to " + ceStr.toStdString() + ")");
        return 1;
    }

    if (!TimelineFunctions::requestClipCut(timeline, m_clipId, position)) {
        m_app.logError("Failed to cut clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    const QString posStr = tc.getDisplayTimecodeFromFrames(position, false);
    m_app.log("Cut clip " + std::to_string(m_clipId) + " at " + posStr.toStdString());
    return 0;
}
