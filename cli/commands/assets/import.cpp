#include "import.h"
#include "../../utils/headless.h"

#include "bin/clipcreator.hpp"
#include "bin/projectitemmodel.h"
#include "bin/projectclip.h"
#include "xml/xml.hpp"

#include <QEventLoop>
#include <QFileInfo>
#include <QDir>
#include <QDomDocument>
#include <QDomElement>
#include <QTimer>

AssetsImportCommand::AssetsImportCommand(KdenliveApp& app) : m_app(app) {}

void AssetsImportCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("import", "Import a media file into the project bin");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("asset_path", m_importPath, "Path to the media file to import")->required();
    cmd->add_option("asset_name", m_importName, "Display name for the asset in the bin")->required();
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli assets import project.kdenlive scene01.mp4 "Scene 1"
  kdenlive-cpp-cli assets import project.kdenlive audio.mp3 "Background Music")");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int AssetsImportCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString assetPath = QString::fromStdString(m_importPath);
    const QString assetName = QString::fromStdString(m_importName);

    QFileInfo fileInfo(assetPath);
    if (!fileInfo.exists()) {
        m_app.logError("File not found: " + m_importPath);
        return 1;
    }

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto model = session.itemModel();
    const QString canonicalPath = fileInfo.canonicalFilePath();

    const auto allIds = model->getAllClipIds();
    bool nameExists = false;
    bool pathExists = false;
    for (const auto& id : allIds) {
        auto clip = model->getClipByBinID(id);
        if (!clip) continue;
        if (clip->clipName() == assetName) {
            nameExists = true;
        }
        if (QFileInfo(clip->url()).canonicalFilePath() == canonicalPath) {
            pathExists = true;
        }
    }
    if (pathExists) {
        m_app.logError("This file is already in the project bin: " + m_importPath);
        return 1;
    }
    if (nameExists) {
        m_app.logError("An asset named \"" + m_importName + "\" already exists in the project bin");
        return 1;
    }

    QDomDocument xml = ClipCreator::getXmlFromUrl(assetPath);
    if (xml.isNull()) {
        m_app.logError("Cannot import this file type: " + m_importPath);
        return 1;
    }

    Xml::setXmlProperty(xml.documentElement(), QStringLiteral("kdenlive:clipname"), assetName);

    QString binId;
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    QEventLoop waitLoop;
    bool loadDone = false;

    auto readyCallback = [&](const QString &clipId) {
        auto clip = model->getClipByBinID(clipId);
        if (clip) {
            clip->setProperties({{QStringLiteral("kdenlive:clipname"), assetName}});
        }
        loadDone = true;
        waitLoop.quit();
    };

    QObject::connect(&timeoutTimer, &QTimer::timeout, &waitLoop, &QEventLoop::quit);
    timeoutTimer.start(30000);

    if (!model->requestAddBinClip(binId, xml.documentElement(), QStringLiteral("-1"),
                                   QStringLiteral("Add clip"), readyCallback)) {
        m_app.logError("Failed to add clip to project bin");
        return 1;
    }

    if (!loadDone) {
        waitLoop.exec();
    }

    if (!loadDone) {
        m_app.logError("Timed out waiting for clip to load");
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    m_app.log("Imported \"" + assetName.toStdString() + "\" from " + assetPath.toStdString());
    m_app.logDebug("Bin ID: " + binId.toStdString());
    return 0;
}
