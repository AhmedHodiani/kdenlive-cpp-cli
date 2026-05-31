#include "assets.h"
#include "../utils/headless.h"
#include "../utils/table_printer.h"

#include "bin/clipcreator.hpp"
#include "bin/projectitemmodel.h"
#include "bin/projectclip.h"
#include "core.h"
#include "definitions.h"
#include "xml/xml.hpp"

#include <QEventLoop>
#include <QFileInfo>
#include <QDir>
#include <QDomDocument>
#include <QDomElement>
#include <QTimer>
#include <sstream>
#include <iomanip>

AssetsCommand::AssetsCommand(KdenliveApp& app) : m_app(app) {}

void AssetsCommand::registerCommand(CLI::App& app)
{
    auto* assets = app.add_subcommand("assets", "Manage project bin assets");
    assets->require_subcommand(1);

    auto* importCmd = assets->add_subcommand("import", "Import a media file into the project bin");
    importCmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    importCmd->add_option("asset_path", m_importPath, "Path to the media file to import")->required();
    importCmd->add_option("asset_name", m_importName, "Display name for the asset in the bin")->required();
    importCmd->footer(R"(
Examples:
  kdenlive-cpp-cli assets import project.kdenlive scene01.mp4 "Scene 1"
  kdenlive-cpp-cli assets import project.kdenlive audio.mp3 "Background Music")");
    importCmd->callback([this]() { m_app.setExitCode(doImport()); });

    auto* removeCmd = assets->add_subcommand("remove", "Remove an asset from the project bin by name");
    removeCmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    removeCmd->add_option("asset_name", m_removeName, "Display name of the asset to remove")->required();
    removeCmd->footer(R"(
Examples:
  kdenlive-cpp-cli assets remove project.kdenlive "Scene 1")");
    removeCmd->callback([this]() { m_app.setExitCode(doRemove()); });

    auto* listCmd = assets->add_subcommand("list", "List all assets in the project bin");
    listCmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    listCmd->add_flag("--json", m_json, "Output in JSON format");
    listCmd->footer(R"(
Examples:
  kdenlive-cpp-cli assets list project.kdenlive
  kdenlive-cpp-cli assets list project.kdenlive --json)");
    listCmd->callback([this]() { m_app.setExitCode(doList()); });
}

int AssetsCommand::execute()
{
    // Never called directly — subcommands have their own callbacks
    return 0;
}

static const char* clipTypeName(ClipType::ProducerType type)
{
    switch (type) {
    case ClipType::Audio: return "audio";
    case ClipType::Video: return "video";
    case ClipType::AV:    return "audio/video";
    case ClipType::Image: return "image";
    default:              return "other";
    }
}

static const char* statusName(FileStatus::ClipStatus status)
{
    switch (status) {
    case FileStatus::StatusReady:      return "ready";
    case FileStatus::StatusProxy:      return "proxy";
    case FileStatus::StatusMissing:    return "missing";
    case FileStatus::StatusWaiting:    return "loading";
    case FileStatus::StatusDeleting:   return "deleting";
    case FileStatus::StatusProxyOnly:  return "proxy-only";
    default:                            return "unknown";
    }
}

static std::string formatDuration(size_t frames, double fps)
{
    if (fps <= 0) return "0:00";
    int totalSeconds = static_cast<int>(frames / fps);
    int mins = totalSeconds / 60;
    int secs = totalSeconds % 60;
    int ff = static_cast<int>(frames) % static_cast<int>(fps);
    std::ostringstream out;
    if (mins >= 60) {
        int hours = mins / 60;
        mins = mins % 60;
        out << hours << ':'
            << std::setw(2) << std::setfill('0') << mins << ':'
            << std::setw(2) << std::setfill('0') << secs;
    } else {
        out << mins << ':'
            << std::setw(2) << std::setfill('0') << secs;
    }
    if (ff > 0) {
        out << '.' << std::setw(2) << std::setfill('0') << ff;
    }
    return out.str();
}

int AssetsCommand::doImport()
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

int AssetsCommand::doRemove()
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

int AssetsCommand::doList()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto model = session.itemModel();
    const auto allIds = model->getAllClipIds();

    if (allIds.empty()) {
        m_app.log("No assets in project bin");
        return 0;
    }

    const double fps = pCore->getCurrentFps();

    if (m_json) {
        std::ostringstream out;
        out << "[\n";

        bool first = true;
        for (const auto& id : allIds) {
            auto clip = model->getClipByBinID(id);
            if (!clip) continue;

            if (!first) out << ",\n";
            first = false;

            const QSize size = clip->frameSize();

            out << "  {"
                << "\"name\": \"" << clip->clipName().toStdString() << "\", "
                << "\"path\": \"" << clip->url().toStdString() << "\", "
                << "\"duration\": \"" << formatDuration(clip->frameDuration(), fps) << "\", "
                << "\"width\": " << size.width() << ", "
                << "\"height\": " << size.height() << ", "
                << "\"fps\": " << clip->getOriginalFps() << ", "
                << "\"type\": \"" << clipTypeName(clip->clipType()) << "\", "
                << "\"status\": \"" << statusName(clip->clipStatus()) << "\""
                << "}";
        }

        out << (first ? "" : "\n") << "]\n";
        m_app.log(out.str());
    } else {
        cli::table::TablePrinter tp;
        tp.setColumns({"Name", "Duration", "Resolution", "FPS", "Type", "Status", "Path"});

        for (const auto& id : allIds) {
            auto clip = model->getClipByBinID(id);
            if (!clip) continue;

            std::string resStr = "-";
            const QSize size = clip->frameSize();
            if (size.width() > 0 && size.height() > 0) {
                resStr = std::to_string(size.width()) + "x" + std::to_string(size.height());
            }

            tp.addRow({
                clip->clipName().toStdString(),
                formatDuration(clip->frameDuration(), fps),
                resStr,
                std::to_string(static_cast<int>(clip->getOriginalFps())),
                clipTypeName(clip->clipType()),
                statusName(clip->clipStatus()),
                clip->url().toStdString()
            });
        }

        m_app.log(tp.render());
    }

    return 0;
}
