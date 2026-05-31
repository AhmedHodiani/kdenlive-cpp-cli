#include "create.h"
#include "../utils/headless.h"

#include "core.h"
#include "doc/kdenlivedoc.h"
#include "doc/docundostack.hpp"
#include "project/projectmanager.h"
#include "profiles/profilerepository.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

#include <QDir>
#include <QTemporaryFile>
#include <QDomDocument>

static QStringList s_animals = {QStringLiteral("Lion"),  QStringLiteral("Eagle"), QStringLiteral("Wolf"),  QStringLiteral("Fox"),
                                     QStringLiteral("Bear"),  QStringLiteral("Owl"),   QStringLiteral("Hawk"),  QStringLiteral("Lynx"),
                                     QStringLiteral("Tiger"), QStringLiteral("Deer"),  QStringLiteral("Shark"), QStringLiteral("Dolphin"),
                                     QStringLiteral("Raven"), QStringLiteral("Falcon"), QStringLiteral("Cobra"), QStringLiteral("Panda"),
                                     QStringLiteral("Otter"), QStringLiteral("Viper"), QStringLiteral("Badger"), QStringLiteral("Crane")};
static QStringList s_colors  = {QStringLiteral("Red"),  QStringLiteral("Blue"),   QStringLiteral("Green"), QStringLiteral("Gold"),
                                     QStringLiteral("Silver"), QStringLiteral("White"), QStringLiteral("Black"), QStringLiteral("Amber"),
                                     QStringLiteral("Cyan"), QStringLiteral("Jade")};
static QStringList s_traits  = {QStringLiteral("Brave"), QStringLiteral("Calm"),  QStringLiteral("Wild"),  QStringLiteral("Wise"),
                                     QStringLiteral("Swift"), QStringLiteral("Bold"),  QStringLiteral("Sharp"), QStringLiteral("Dark"),
                                     QStringLiteral("Bright"), QStringLiteral("Keen"),  QStringLiteral("Noble"), QStringLiteral("Silent"),
                                     QStringLiteral("Fierce"), QStringLiteral("Clever"), QStringLiteral("Proud")};

static QString makeTrackName(const QString &type, int index)
{
    if (index < 0) return type;
    const int animalIdx = index % s_animals.size();
    const int colorIdx  = index % s_colors.size();
    const int traitIdx  = index % s_traits.size();
    return QStringLiteral("%1 %2 %3 %4").arg(type, s_traits[traitIdx], s_colors[colorIdx], s_animals[animalIdx]);
}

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
    cmd->add_option("--profile", m_profile, "Profile path or description (use list-profiles to see options)");

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli create myproject
  kdenlive-cpp-cli create myproject --video-tracks 3 --audio-tracks 2
  kdenlive-cpp-cli create myproject --profile dv_pal
  kdenlive-cpp-cli create myproject --profile "HD 1080p 25 fps"
  kdenlive-cpp-cli create myproject --output ~/projects/)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int CreateCommand::execute()
{
    if (!m_app.init()) return 1;

    m_app.logDebug("Creating project: " + m_name);

    if (!m_profile.empty()) {
        const auto profiles = ProfileRepository::get()->getAllProfiles();
        QString resolvedPath;
        const QString input = QString::fromStdString(m_profile);

        for (const auto& p : profiles) {
            if (p.second == input) {
                resolvedPath = p.second;
                break;
            }
        }

        if (resolvedPath.isEmpty()) {
            for (const auto& p : profiles) {
                if (p.first.contains(input, Qt::CaseInsensitive)) {
                    resolvedPath = p.second;
                    break;
                }
            }
        }

        if (resolvedPath.isEmpty()) {
            m_app.logError("Profile not found: " + m_profile + "\n"
                           "Use 'list-profiles' to see available profiles.");
            return 1;
        }

        pCore->setCurrentProfile(resolvedPath);
        m_app.logDebug("Using profile: " + resolvedPath.toStdString());
    }

    auto undoStack = std::make_shared<DocUndoStack>(nullptr);
    KdenliveDoc document(undoStack, {0, 0});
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

    auto timeline = pCore->projectManager()->getTimeline();
    if (timeline) {
        int nameIdx = 0;
        for (int i = 0; i < m_videoTracks; ++i) {
            int trackId = -1;
            timeline->requestTrackInsertion(-1, trackId,
                                            makeTrackName(QStringLiteral("Video"), nameIdx++), false);
        }
        for (int i = 0; i < m_audioTracks; ++i) {
            int trackId = -1;
            timeline->requestTrackInsertion(-1, trackId,
                                            makeTrackName(QStringLiteral("Audio"), nameIdx++), true);
        }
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
