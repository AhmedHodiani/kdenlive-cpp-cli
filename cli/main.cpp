/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Uses Kdenlive's public API only:
 *   - KdenliveDoc constructor (kdenlivedoc.h:97)
 *   - KdenliveDoc::Open (kdenlivedoc.h:100)
 *   - KdenliveDoc::getAndClearProjectXml (kdenlivedoc.h:112)
 *   - ProjectManager::testSetDocument (projectmanager.h:156)
 *   - ProjectManager::testSetActiveTimeline (projectmanager.h:155)
 *   - ProjectManager::testSaveFileAs (projectmanager.h:114)
 *   - ProjectManager::getTimeline (projectmanager.h:117)
 *   - TimelineModel::requestTrackInsertion (timelinemodel.hpp:695)
 *   - TimelineModel::requestTrackDeletion (timelinemodel.hpp:705)
 *   - TimelineModel::getTracksCount (timelinemodel.hpp:199)
 *   - TimelineModel::getTrackIndexFromPosition (timelinemodel.hpp:203)
 *   - TimelineModel::getTracksIds (timelinemodel.hpp:209)
 *   - TimelineModel::tractor (timelinemodel.hpp:187)
 */

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QTemporaryFile>
#include <QUndoGroup>
#include <iostream>

#include "bin/projectitemmodel.h"
#include "core.h"
#include "doc/docundostack.hpp"
#include "doc/kdenlivedoc.h"
#include "mltconnection.h"
#include "project/projectmanager.h"
#include "timeline2/model/timelineitemmodel.hpp"

#include <mlt++/MltFactory.h>
#include <mlt++/MltRepository.h>

static void printUsage(const QString &appName)
{
    std::cout << "Usage: " << appName.toStdString() << " <command> [options]\n\n"
              << "Commands:\n"
              << "  create <name>           Create a new .kdenlive project\n"
              << "    --video-tracks <N>    Number of video tracks (default: 1)\n"
              << "    --audio-tracks <N>    Number of audio tracks (default: 1)\n"
              << "    --output <path>       Output directory (default: current dir)\n"
              << "\n"
              << "  add-track <file> <name> Add a track to an existing project\n"
              << "    --type <audio|video>  Track type (required)\n"
              << "\n"
              << "  remove-track <file> <name> Remove a track from an existing project\n"
              << std::endl;
}

// Find track ID by name using MLT tractor (public API: TimelineModel::tractor())
static int findTrackIdByName(const std::shared_ptr<TimelineItemModel> &timeline, const QString &trackName)
{
    Mlt::Tractor *tractor = timeline->tractor();
    if (!tractor) return -1;

    int count = tractor->count();
    for (int i = 0; i < count; ++i) {
        std::unique_ptr<Mlt::Service> service(tractor->track(i));
        if (!service) continue;
        const char *name = service->get("kdenlive:track_name");
        if (name && trackName == QString::fromUtf8(name)) {
            return timeline->getTrackIndexFromPosition(i - 1);
        }
    }
    return -1;
}

int main(int argc, char *argv[])
{
    QHashSeed::setDeterministicGlobalSeed();
    qputenv("MLT_REPOSITORY_DENY", "libmltqt:libmltglaxnimate");

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("kdenlive-cpp-cli"));
    app.setApplicationVersion(QStringLiteral("0.2.0"));

    QStringList args = app.arguments();
    if (args.size() < 2) {
        printUsage(args.at(0));
        return 1;
    }

    // Initialize MLT and Core — same as TestMain.cpp
    std::unique_ptr<Mlt::Repository> repo(Mlt::Factory::init(nullptr));
    if (!Core::build(LinuxPackageType::Unknown, true)) {
        std::cerr << "Failed to initialize Kdenlive Core\n";
        return 1;
    }
    MltConnection::construct(QString());
    pCore->projectItemModel()->buildPlaylist(QUuid());

    QString command = args.at(1);
    int exitCode = 0;

    if (command == QStringLiteral("create")) {
        if (args.size() < 3) {
            std::cerr << "Error: create requires a project name\n";
            exitCode = 1;
        } else {
            QString projectName = args.at(2);
            int videoTracks = 1;
            int audioTracks = 1;
            QString outputDir = QDir::currentPath();

            for (int i = 3; i < args.size(); ++i) {
                if (args.at(i) == QStringLiteral("--video-tracks") && i + 1 < args.size()) {
                    videoTracks = args.at(++i).toInt();
                } else if (args.at(i) == QStringLiteral("--audio-tracks") && i + 1 < args.size()) {
                    audioTracks = args.at(++i).toInt();
                } else if (args.at(i) == QStringLiteral("--output") && i + 1 < args.size()) {
                    outputDir = args.at(++i);
                }
            }

            // Create document and get raw MLT XML
            auto undoStack = std::make_shared<DocUndoStack>(nullptr);
            KdenliveDoc document(undoStack, {videoTracks, audioTracks});
            QByteArray xml = document.getAndClearProjectXml();

            // Write to temp file, then load headlessly to get proper save with doc properties
            QTemporaryFile tempFile;
            tempFile.setFileTemplate(QDir::temp().absoluteFilePath(QStringLiteral("kdenlive-cli-XXXXXX.kdenlive")));
            tempFile.setAutoRemove(false);
            if (!tempFile.open() || tempFile.write(xml) < 0) {
                std::cerr << "Failed to write temp file\n";
                exitCode = 1;
            } else {
                QString tempPath = tempFile.fileName();
                tempFile.close();

                // Load headlessly — sets up ProjectManager, timeline, doc properties
                pCore->initHeadless(QUrl::fromLocalFile(tempPath));
                app.processEvents();

                // Now save properly using Kdenlive's own save logic
                QDir().mkpath(outputDir);
                QString outputPath = QDir(outputDir).absoluteFilePath(projectName + QStringLiteral(".kdenlive"));

                if (pCore->projectManager()->testSaveFileAs(outputPath)) {
                    std::cout << "Created project: " << outputPath.toStdString() << std::endl;
                } else {
                    std::cerr << "Failed to save project\n";
                    exitCode = 1;
                }

                pCore->projectManager()->closeCurrentDocument(false, false);
                app.processEvents();
                QFile::remove(tempPath);
            }
        }
    }
    else if (command == QStringLiteral("add-track")) {
        if (args.size() < 4) {
            std::cerr << "Error: add-track requires <file> and <track-name>\n";
            exitCode = 1;
        } else {
            QString filePath = args.at(2);
            QString trackName = args.at(3);
            bool isAudio = false;

            for (int i = 4; i < args.size(); ++i) {
                if (args.at(i) == QStringLiteral("--type") && i + 1 < args.size()) {
                    isAudio = (args.at(++i) == QStringLiteral("audio"));
                }
            }

            // Open project headlessly
            pCore->initHeadless(QUrl::fromLocalFile(filePath));
            app.processEvents();

            auto timeline = pCore->projectManager()->getTimeline();
            if (!timeline) {
                std::cerr << "Failed to load timeline\n";
                exitCode = 1;
            } else {
                int trackId = -1;
                if (!timeline->requestTrackInsertion(-1, trackId, trackName, isAudio)) {
                    std::cerr << "Failed to add track\n";
                    exitCode = 1;
                } else if (!pCore->projectManager()->testSaveFileAs(filePath)) {
                    std::cerr << "Failed to save project\n";
                    exitCode = 1;
                } else {
                    std::cout << "Added track '" << trackName.toStdString() << "' to " << filePath.toStdString() << std::endl;
                }
            }

            pCore->projectManager()->closeCurrentDocument(false, false);
            app.processEvents();
        }
    }
    else if (command == QStringLiteral("remove-track")) {
        if (args.size() < 4) {
            std::cerr << "Error: remove-track requires <file> and <track-name>\n";
            exitCode = 1;
        } else {
            QString filePath = args.at(2);
            QString trackName = args.at(3);

            pCore->initHeadless(QUrl::fromLocalFile(filePath));
            app.processEvents();

            auto timeline = pCore->projectManager()->getTimeline();
            if (!timeline) {
                std::cerr << "Failed to load timeline\n";
                exitCode = 1;
            } else {
                int trackId = findTrackIdByName(timeline, trackName);
                if (trackId == -1) {
                    std::cerr << "Track not found: " << trackName.toStdString() << std::endl;
                    exitCode = 1;
                } else if (!timeline->requestTrackDeletion(trackId)) {
                    std::cerr << "Failed to remove track\n";
                    exitCode = 1;
                } else if (!pCore->projectManager()->testSaveFileAs(filePath)) {
                    std::cerr << "Failed to save project\n";
                    exitCode = 1;
                } else {
                    std::cout << "Removed track '" << trackName.toStdString() << "' from " << filePath.toStdString() << std::endl;
                }
            }

            pCore->projectManager()->closeCurrentDocument(false, false);
            app.processEvents();
        }
    }
    else {
        std::cerr << "Unknown command: " << command.toStdString() << "\n";
        printUsage(args.at(0));
        exitCode = 1;
    }

    pCore->projectItemModel()->clean();
    pCore->cleanup();
    return exitCode;
}
