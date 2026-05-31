#include "remove.h"
#include "../../utils/headless.h"

#include "bin/projectitemmodel.h"
#include "bin/projectclip.h"

AssetsRemoveCommand::AssetsRemoveCommand(KdenliveApp& app) : m_app(app) {}

void AssetsRemoveCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("remove", "Remove an asset from the project bin by name");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("asset_name", m_removeName, "Display name of the asset to remove")->required();
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli assets remove project.kdenlive "Scene 1")");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int AssetsRemoveCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString assetName = QString::fromStdString(m_removeName);

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto model = session.itemModel();
    const auto allIds = model->getAllClipIds();

    QString targetId;
    for (const auto& id : allIds) {
        auto clip = model->getClipByBinID(id);
        if (clip && clip->clipName() == assetName) {
            targetId = id;
            break;
        }
    }

    if (targetId.isEmpty()) {
        m_app.logError("Asset not found in bin: \"" + m_removeName + "\"");
        return 1;
    }

    if (!model->requestBinClipDeletionById(targetId)) {
        m_app.logError("Failed to remove asset \"" + m_removeName + "\"");
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Removed asset \"" + assetName.toStdString() + "\"");
    return 0;
}
