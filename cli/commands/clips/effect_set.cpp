#include "effect_set.h"
#include "utils.h"
#include "../../utils/headless.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsEffectSetCommand::ClipsEffectSetCommand(KdenliveApp& app) : m_app(app) {}

void ClipsEffectSetCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("set", "Set an effect parameter on a clip");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("effect_id", m_effectId, "Effect ID")->required();
    cmd->add_option("param", m_paramName, "Parameter name")->required();
    cmd->add_option("value", m_value, "Parameter value")->required();
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips effect set proj.kdenlive 3 volume level -6.0
  kdenlive-cpp-cli clips effect set proj.kdenlive 3 fadein start 0.5)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsEffectSetCommand::execute()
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

    stack->adjust(effectId, paramName, m_value);

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Set " + m_paramName + " = " + std::to_string(m_value) + " on effect " + m_effectId);
    return 0;
}
