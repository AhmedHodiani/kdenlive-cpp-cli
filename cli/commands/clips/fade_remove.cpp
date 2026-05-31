#include "fade_remove.h"
#include "utils.h"
#include "../../utils/headless.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsFadeRemoveCommand::ClipsFadeRemoveCommand(KdenliveApp& app) : m_app(app) {}

void ClipsFadeRemoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("fade-remove", "Remove a fade effect from a clip");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    auto* inOpt  = cmd->add_flag("--in", m_fadeIn, "Remove fade in");
    auto* outOpt = cmd->add_flag("--out", m_fadeOut, "Remove fade out");
    inOpt->excludes(outOpt);
    outOpt->excludes(inOpt);
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips fade-remove proj.kdenlive 3 --in
  kdenlive-cpp-cli clips fade-remove proj.kdenlive 3 --out)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsFadeRemoveCommand::execute()
{
    if (!m_app.init()) return 1;

    if (!m_fadeIn && !m_fadeOut) {
        m_app.logError("Must specify --in or --out");
        return 1;
    }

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

    if (!timeline->removeFade(m_clipId, m_fadeIn)) {
        m_app.logError("Failed to remove fade from clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Removed fade-" + std::string(m_fadeIn ? "in" : "out") + " from clip " + std::to_string(m_clipId));
    return 0;
}
