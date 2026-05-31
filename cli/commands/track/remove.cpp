#include "remove.h"
#include "../../utils/headless.h"
#include "../../utils/track.h"

#include "timeline2/model/timelineitemmodel.hpp"

TrackRemoveCommand::TrackRemoveCommand(KdenliveApp& app) : m_app(app) {}

void TrackRemoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("remove", "Remove a track from an existing project");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("name", m_trackName, "Name of the track to remove")->required();

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli track remove project.kdenlive "Music"
  kdenlive-cpp-cli track remove project.kdenlive "VFX")");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int TrackRemoveCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString trackName = QString::fromStdString(m_trackName);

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
    if (trackId == -1) {
        m_app.logError("Track not found: " + m_trackName);
        return 1;
    }

    if (!timeline->requestTrackDeletion(trackId)) {
        m_app.logError("Failed to remove track");
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Removed track '" + m_trackName + "' from " + m_filePath);
    return 0;
}
