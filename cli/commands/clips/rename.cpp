#include "rename.h"
#include "../../utils/headless.h"

#include "timeline2/model/timelineitemmodel.hpp"

ClipsRenameCommand::ClipsRenameCommand(KdenliveApp& app) : m_app(app) {}

void ClipsRenameCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("rename", "Rename a clip on the timeline");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("name", m_newName, "New name for the clip")->required();

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli clips rename proj.kdenlive 3 "Intro whisper"
  kdenlive-cpp-cli clips rename proj.kdenlive 7 "Outro hymn")");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsRenameCommand::execute()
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

    QString newName = QString::fromStdString(m_newName);
    timeline->setClipName(m_clipId, newName);

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Renamed clip " + std::to_string(m_clipId) + " to \"" + m_newName + "\"");
    return 0;
}
