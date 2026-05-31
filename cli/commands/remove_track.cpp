#include "remove_track.h"
#include "../utils/headless.h"
#include "../utils/track.h"

#include "project/projectmanager.h"
#include "timeline2/model/timelineitemmodel.hpp"

RemoveTrackCommand::RemoveTrackCommand(KdenliveApp& app) : m_app(app) {}

void RemoveTrackCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("remove-track", "Remove a track from an existing project");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("name", m_trackName, "Name of the track to remove")->required();

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli remove-track project.kdenlive "Music"
  kdenlive-cpp-cli remove-track project.kdenlive "VFX")");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int RemoveTrackCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString trackName = QString::fromStdString(m_trackName);

    if (!cli::headless::openProject(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        cli::headless::closeProject();
        return 1;
    }

    auto timeline = pCore->projectManager()->getTimeline();
    if (!timeline) {
        m_app.logError("Failed to load timeline");
        cli::headless::closeProject();
        return 1;
    }

    const int trackId = cli::track::findTrackIdByName(timeline, trackName);
    if (trackId == -1) {
        m_app.logError("Track not found: " + m_trackName);
        cli::headless::closeProject();
        return 1;
    }

    if (!timeline->requestTrackDeletion(trackId)) {
        m_app.logError("Failed to remove track");
        cli::headless::closeProject();
        return 1;
    }

    if (!cli::headless::saveProject(filePath)) {
        m_app.logError("Failed to save project");
        cli::headless::closeProject();
        return 1;
    }

    m_app.log("Removed track '" + m_trackName + "' from " + m_filePath);
    cli::headless::closeProject();
    return 0;
}
