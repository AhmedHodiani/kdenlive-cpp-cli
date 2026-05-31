#include "mute.h"
#include "../../utils/headless.h"
#include "../../utils/track.h"

#include "timeline2/model/timelineitemmodel.hpp"

TrackMuteCommand::TrackMuteCommand(KdenliveApp& app) : m_app(app) {}

void TrackMuteCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("mute", "Mute or unmute a track");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("track", m_trackName, "Track name")->required();
    cmd->add_flag("--unmute", m_unmute, "Unmute the track instead of muting");
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli track mute proj.kdenlive "Audio Brave Red Lion"
  kdenlive-cpp-cli track mute proj.kdenlive "Audio Brave Red Lion" --unmute)");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int TrackMuteCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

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

    int trackId = cli::track::findTrackIdByName(timeline, QString::fromStdString(m_trackName));
    if (trackId < 0) {
        m_app.logError("Track not found: \"" + m_trackName + "\"");
        return 1;
    }

    if (!m_unmute && !timeline->isAudioTrack(trackId)) {
        m_app.logError("Mute only applies to audio tracks. Use track effect to hide video tracks.");
        return 1;
    }

    // hide field: 1=mute (audio), 2=hidden (video), 3=visible/unmuted
    timeline->setTrackProperty(trackId, QStringLiteral("hide"), m_unmute ? QStringLiteral("3") : QStringLiteral("1"));

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log(std::string(m_unmute ? "Unmuted" : "Muted") + " track \"" + m_trackName + "\"");
    return 0;
}
