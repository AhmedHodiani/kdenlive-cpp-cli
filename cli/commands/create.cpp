#include "create.h"
#include "../utils/headless.h"

#include "doc/kdenlivedoc.h"
#include "doc/docundostack.hpp"
#include "project/projectmanager.h"

#include <QDir>
#include <QTemporaryFile>
#include <QDomDocument>

static QByteArray addKdenliveDocVersion(const QByteArray& xml)
{
    QDomDocument doc;
    if (!doc.setContent(xml)) {
        return xml;
    }
    QDomElement mlt = doc.documentElement();
    if (!mlt.isNull()) {
        QDomElement kd = doc.createElement(QStringLiteral("kdenlivedoc"));
        kd.setAttribute(QStringLiteral("version"), QStringLiteral("1.1"));
        mlt.insertBefore(kd, mlt.firstChild());
    }
    return doc.toString().toUtf8();
}

CreateCommand::CreateCommand(KdenliveApp& app) : m_app(app) {}

void CreateCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("create", "Create a new .kdenlive project file");
    cmd->add_option("name", m_name, "Project name (without extension)")->required();
    cmd->add_option("--video-tracks", m_videoTracks, "Number of video tracks")->default_val(1);
    cmd->add_option("--audio-tracks", m_audioTracks, "Number of audio tracks")->default_val(1);
    cmd->add_option("--output", m_outputDir, "Output directory")->default_val(QDir::currentPath().toStdString());

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli create myproject
  kdenlive-cpp-cli create myproject --video-tracks 3 --audio-tracks 2
  kdenlive-cpp-cli create myproject --output ~/projects/)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int CreateCommand::execute()
{
    if (!m_app.init()) return 1;

    m_app.logDebug("Creating project: " + m_name);

    auto undoStack = std::make_shared<DocUndoStack>(nullptr);
    KdenliveDoc document(undoStack, {m_audioTracks, m_videoTracks});
    QByteArray xml = addKdenliveDocVersion(document.getAndClearProjectXml());

    QTemporaryFile tempFile;
    tempFile.setFileTemplate(QDir::temp().absoluteFilePath(QStringLiteral("kdenlive-cli-XXXXXX.kdenlive")));
    tempFile.setAutoRemove(false);
    if (!tempFile.open() || tempFile.write(xml) < 0) {
        m_app.logError("Failed to write temporary file");
        return 1;
    }
    QString tempPath = tempFile.fileName();
    tempFile.close();

    if (!cli::headless::openProject(tempPath)) {
        m_app.logError("Failed to load project template");
        QFile::remove(tempPath);
        return 1;
    }

    QDir().mkpath(QString::fromStdString(m_outputDir));
    const QString outputPath = QDir(QString::fromStdString(m_outputDir))
        .absoluteFilePath(QString::fromStdString(m_name) + QStringLiteral(".kdenlive"));

    if (!cli::headless::saveProject(outputPath)) {
        m_app.logError("Failed to save project");
        cli::headless::closeProject();
        QFile::remove(tempPath);
        return 1;
    }

    m_app.log("Created project: " + outputPath.toStdString());
    cli::headless::closeProject();
    QFile::remove(tempPath);
    return 0;
}
