#include "effect_remove.h"
#include "../../utils/headless.h"
#include "../../utils/track.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "effects/effectstack/model/effectitemmodel.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

TrackEffectRemoveCommand::TrackEffectRemoveCommand(KdenliveApp& app) : m_app(app) {}

void TrackEffectRemoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("remove", "Remove an effect from a track");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("track", m_trackName, "Track name")->required();
    cmd->add_option("effect_id", m_effectId, "Effect ID")->required();
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli track effect remove proj.kdenlive "Audio Brave Red Lion" volume)");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int TrackEffectRemoveCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString effectId = QString::fromStdString(m_effectId);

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

    auto assetModel = stack->getAssetModelById(effectId);
    auto effectItem = std::dynamic_pointer_cast<EffectItemModel>(assetModel);
    if (!effectItem) {
        m_app.logError("Failed to find effect \"" + m_effectId + "\"");
        return 1;
    }

    stack->removeEffect(effectItem);

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Removed effect \"" + m_effectId + "\" from track \"" + m_trackName + "\"");
    return 0;
}
