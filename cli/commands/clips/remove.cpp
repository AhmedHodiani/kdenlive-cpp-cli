#include "remove.h"
#include "utils.h"
#include "../../utils/headless.h"

#include "timeline2/model/timelineitemmodel.hpp"

ClipsRemoveCommand::ClipsRemoveCommand(KdenliveApp& app) : m_app(app) {}

void ClipsRemoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("remove", "Remove a clip from the timeline by ID");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips remove proj.kdenlive 3)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsRemoveCommand::execute()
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

    if (!timeline->requestItemDeletion(m_clipId, true)) {
        m_app.logError("Failed to remove clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Removed clip " + std::to_string(m_clipId));
    return 0;
}
