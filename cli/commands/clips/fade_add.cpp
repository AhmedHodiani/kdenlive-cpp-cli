#include "fade_add.h"
#include "utils.h"
#include "../../utils/headless.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "effects/effectsrepository.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsFadeAddCommand::ClipsFadeAddCommand(KdenliveApp& app) : m_app(app) {}

void ClipsFadeAddCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("fade-add", "Add a fade effect to a clip");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    auto* inOpt  = cmd->add_flag("--in", m_fadeIn, "Fade in (from start)");
    auto* outOpt = cmd->add_flag("--out", m_fadeOut, "Fade out (from end)");
    inOpt->excludes(outOpt);
    outOpt->excludes(inOpt);
    cmd->add_option("--duration", m_duration, "Fade duration in frames")->default_val(0);
    cmd->add_flag("--audio", m_audioFade, "Apply audio fade (default)");
    cmd->add_flag("--video", m_videoFade, "Apply video fade");
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips fade-add proj.kdenlive 3 --in --duration 25
  kdenlive-cpp-cli clips fade-add proj.kdenlive 3 --out --duration 50 --video)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsFadeAddCommand::execute()
{
    if (!m_app.init()) return 1;

    if (!m_fadeIn && !m_fadeOut) {
        m_app.logError("Must specify --in or --out");
        return 1;
    }

    const QString filePath = QString::fromStdString(m_filePath);

    // Select the right effect ID
    QString effectId;
    if (m_audioFade && !m_videoFade) {
        effectId = m_fadeIn ? QStringLiteral("fadein") : QStringLiteral("fadeout");
    } else {
        effectId = m_fadeIn ? QStringLiteral("fade_from_black") : QStringLiteral("fade_to_black");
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

    // Add the fade effect
    QVariantList affected = timeline->addClipEffect(m_clipId, effectId, true);
    if (affected.isEmpty()) {
        m_app.logError("Failed to add fade to clip " + std::to_string(m_clipId));
        return 1;
    }

    // Set the fade duration via the effect's "out" (fade-in) or "in" (fade-out) parameter
    if (m_duration > 0) {
        auto stack = timeline->getClipEffectStackModel(m_clipId);
        if (stack && stack->hasFilter(effectId)) {
            if (m_fadeIn) {
                stack->adjust(effectId, QStringLiteral("out"), m_duration);
            } else {
                stack->adjust(effectId, QStringLiteral("in"), m_duration);
            }
        }
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Added fade-" + std::string(m_fadeIn ? "in" : "out") + " to clip " + std::to_string(m_clipId));
    return 0;
}
