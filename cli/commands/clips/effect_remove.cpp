#include "effect_remove.h"
#include "utils.h"
#include "../../utils/headless.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "effects/effectstack/model/effectitemmodel.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsEffectRemoveCommand::ClipsEffectRemoveCommand(KdenliveApp& app) : m_app(app) {}

void ClipsEffectRemoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("remove", "Remove an effect from a clip");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("effect_id", m_effectId, "Effect ID")->required();
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips effect remove proj.kdenlive 3 fadein
  kdenlive-cpp-cli clips effect remove proj.kdenlive 3 volume)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsEffectRemoveCommand::execute()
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

    if (!timeline->isClip(m_clipId)) {
        m_app.logError("Clip not found: " + std::to_string(m_clipId));
        return 1;
    }

    auto stack = timeline->getClipEffectStackModel(m_clipId);
    if (!stack) {
        m_app.logError("Failed to get effect stack for clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!stack->hasFilter(effectId)) {
        m_app.logError("Effect \"" + m_effectId + "\" not found on clip " + std::to_string(m_clipId));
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

    m_app.log("Removed effect \"" + m_effectId + "\" from clip " + std::to_string(m_clipId));
    return 0;
}
