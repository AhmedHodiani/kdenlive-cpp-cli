#include "volume.h"
#include "utils.h"
#include "../../utils/headless.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsVolumeCommand::ClipsVolumeCommand(KdenliveApp& app) : m_app(app) {}

void ClipsVolumeCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("volume", "Set clip audio volume in dB");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("dB", m_db, "Volume level in dB (e.g. -6.0)")->required();
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips volume proj.kdenlive 3 -6.0
  kdenlive-cpp-cli clips volume proj.kdenlive 3 3.0)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsVolumeCommand::execute()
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

    if (!timeline->isClip(m_clipId)) {
        m_app.logError("Clip not found: " + std::to_string(m_clipId));
        return 1;
    }

    auto stack = timeline->getClipEffectStackModel(m_clipId);
    if (!stack) {
        m_app.logError("Failed to get effect stack for clip " + std::to_string(m_clipId));
        return 1;
    }

    // Ensure volume effect exists (it's automatically added as a built-in on audio clips)
    if (!stack->hasFilter(QStringLiteral("volume"))) {
        m_app.logError("No volume effect on clip " + std::to_string(m_clipId) + " (not an audio clip?)");
        return 1;
    }

    stack->adjust(QStringLiteral("volume"), QStringLiteral("level"), m_db);

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Set clip " + std::to_string(m_clipId) + " volume to " + std::to_string(m_db) + " dB");
    return 0;
}
