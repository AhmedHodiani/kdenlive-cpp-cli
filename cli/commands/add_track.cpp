#include "add_track.h"
#include "../utils/headless.h"
#include "../utils/track.h"

#include "project/projectmanager.h"
#include "timeline2/model/timelineitemmodel.hpp"

AddTrackCommand::AddTrackCommand(KdenliveApp& app) : m_app(app) {}

void AddTrackCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("add-track", "Add a new track to an existing project");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("name", m_trackName, "Name for the new track")->required();
    cmd->add_option("--type", m_trackType, "Track type: audio or video")->required();

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli add-track project.kdenlive "Music" --type audio
  kdenlive-cpp-cli add-track project.kdenlive "VFX" --type video)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int AddTrackCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString trackName = QString::fromStdString(m_trackName);

    if (m_trackType != "audio" && m_trackType != "video") {
        m_app.logError("Invalid track type: " + m_trackType + ". Must be 'audio' or 'video'.");
        return 1;
    }
    const bool isAudio = (m_trackType == "audio");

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

    int trackId = -1;
    if (!timeline->requestTrackInsertion(-1, trackId, trackName, isAudio)) {
        m_app.logError("Failed to add track");
        cli::headless::closeProject();
        return 1;
    }

    if (!cli::headless::saveProject(filePath)) {
        m_app.logError("Failed to save project");
        cli::headless::closeProject();
        return 1;
    }

    m_app.log("Added track '" + m_trackName + "' to " + m_filePath);
    cli::headless::closeProject();
    return 0;
}
