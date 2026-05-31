#include "effect_add.h"
#include "utils.h"
#include "../../utils/headless.h"

#include "effects/effectsrepository.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsEffectAddCommand::ClipsEffectAddCommand(KdenliveApp& app) : m_app(app) {}

void ClipsEffectAddCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("add", "Add an effect to a clip");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("effect_id", m_effectId, "Effect ID (use list-effects to see options)")->required();
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips effect add proj.kdenlive 3 fadein
  kdenlive-cpp-cli clips effect add proj.kdenlive 3 volume)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsEffectAddCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath  = QString::fromStdString(m_filePath);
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

    if (!timeline->isClip(m_clipId)) {
        m_app.logError("Clip not found: " + std::to_string(m_clipId));
        return 1;
    }

    QVariantList affected = timeline->addClipEffect(m_clipId, effectId, true);
    if (affected.isEmpty()) {
        m_app.logError("Failed to add effect \"" + m_effectId + "\" to clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    std::string name = EffectsRepository::get()->getName(effectId).toStdString();
    m_app.log("Added effect " + name + " to clip " + std::to_string(m_clipId));
    return 0;
}
