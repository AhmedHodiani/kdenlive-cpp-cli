#include "effect_set.h"
#include "../../utils/headless.h"
#include "../../utils/track.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

TrackEffectSetCommand::TrackEffectSetCommand(KdenliveApp& app) : m_app(app) {}

void TrackEffectSetCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("set", "Set an effect parameter on a track");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("track", m_trackName, "Track name")->required();
    cmd->add_option("effect_id", m_effectId, "Effect ID")->required();
    cmd->add_option("param", m_paramName, "Parameter name")->required();
    cmd->add_option("value", m_value, "Parameter value")->required();
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli track effect set proj.kdenlive "Audio Brave Red Lion" volume level -6.0)");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int TrackEffectSetCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString effectId = QString::fromStdString(m_effectId);
    const QString paramName = QString::fromStdString(m_paramName);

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

    auto stack = timeline->getTrackEffectStackModel(trackId);
    if (!stack) {
        m_app.logError("Failed to get effect stack for track \"" + m_trackName + "\"");
        return 1;
    }

    if (!stack->hasFilter(effectId)) {
        m_app.logError("Effect \"" + m_effectId + "\" not found on track \"" + m_trackName + "\"");
        return 1;
    }

    stack->adjust(effectId, paramName, m_value);

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Set " + m_paramName + " = " + std::to_string(m_value) + " on effect " + m_effectId);
    return 0;
}
