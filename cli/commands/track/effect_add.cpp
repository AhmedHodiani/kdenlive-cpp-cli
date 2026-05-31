#include "effect_add.h"
#include "../../utils/headless.h"
#include "../../utils/track.h"

#include "effects/effectsrepository.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

TrackEffectAddCommand::TrackEffectAddCommand(KdenliveApp& app) : m_app(app) {}

void TrackEffectAddCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("add", "Add an effect to a track");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("track", m_trackName, "Track name")->required();
    cmd->add_option("effect_id", m_effectId, "Effect ID (use list-effects to see options)")->required();
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli track effect add proj.kdenlive "Audio Brave Red Lion" volume)");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int TrackEffectAddCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath  = QString::fromStdString(m_filePath);
    const QString trackName = QString::fromStdString(m_trackName);
    const QString effectId  = QString::fromStdString(m_effectId);

    if (!EffectsRepository::get()->exists(effectId)) {
        m_app.logError("Effect not found: \"" + m_effectId + "\". Use list-effects to see available effects.");
        return 1;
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

    int trackId = cli::track::findTrackIdByName(timeline, trackName);
    if (trackId < 0) {
        m_app.logError("Track not found: \"" + m_trackName + "\"");
        return 1;
    }

    if (!timeline->addTrackEffect(trackId, effectId)) {
        m_app.logError("Failed to add effect \"" + m_effectId + "\" to track \"" + m_trackName + "\"");
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    std::string name = EffectsRepository::get()->getName(effectId).toStdString();
    m_app.log("Added effect " + name + " to track \"" + m_trackName + "\"");
    return 0;
}
