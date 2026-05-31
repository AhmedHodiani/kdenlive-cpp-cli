/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Adapted from Kdenlive source code (KDE/kdenlive, v26.04.1):
 *   - src/doc/kdenlivedoc.cpp (createEmptyDocument)
 *   - src/definitions.h (TrackInfo, TrackType)
 *   - src/timeline2/model/timelinemodel.cpp (track insertion/deletion patterns)
 */

#include <QCoreApplication>
#include <QCommandLineParser>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <iostream>

#include "projectcreator.h"
#include "trackmanager.h"

void printUsage(const QString &appName)
{
    std::cout << "Usage: " << appName.toStdString() << " <command> [options]\n\n"
              << "Commands:\n"
              << "  create <name>           Create a new .kdenlive project\n"
              << "    --profile <name>      MLT profile (default: atsc_1080p_25)\n"
              << "    --video-tracks <N>    Number of video tracks (default: 1)\n"
              << "    --audio-tracks <N>    Number of audio tracks (default: 1)\n"
              << "    --output <path>       Output directory (default: current dir)\n"
              << "\n"
              << "  add-track <file> <name> Add a track to an existing project\n"
              << "    --type <audio|video>  Track type (required)\n"
              << "\n"
              << "  remove-track <file> <name> Remove a track from an existing project\n"
              << "\n"
              << "  list-profiles           List available MLT profiles\n"
              << std::endl;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("kdenlive-cpp-cli"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    QStringList args = app.arguments();
    if (args.size() < 2) {
        printUsage(args.at(0));
        return 1;
    }

    QString command = args.at(1);

    if (command == QStringLiteral("create")) {
        if (args.size() < 3) {
            std::cerr << "Error: create requires a project name\n";
            return 1;
        }

        QString projectName = args.at(2);
        QString profileName = QStringLiteral("atsc_1080p_25");
        int videoTracks = 1;
        int audioTracks = 1;
        QString outputDir = QDir::currentPath();

        for (int i = 3; i < args.size(); ++i) {
            if (args.at(i) == QStringLiteral("--profile") && i + 1 < args.size()) {
                profileName = args.at(++i);
            } else if (args.at(i) == QStringLiteral("--video-tracks") && i + 1 < args.size()) {
                videoTracks = args.at(++i).toInt();
            } else if (args.at(i) == QStringLiteral("--audio-tracks") && i + 1 < args.size()) {
                audioTracks = args.at(++i).toInt();
            } else if (args.at(i) == QStringLiteral("--output") && i + 1 < args.size()) {
                outputDir = args.at(++i);
            }
        }

        ProjectCreator creator;
        QString outputPath = QDir(outputDir).absoluteFilePath(projectName + QStringLiteral(".kdenlive"));
        
        if (creator.createProject(outputPath, projectName, profileName, videoTracks, audioTracks)) {
            std::cout << "Created project: " << outputPath.toStdString() << std::endl;
            return 0;
        } else {
            std::cerr << "Failed to create project\n";
            return 1;
        }
    }
    else if (command == QStringLiteral("add-track")) {
        if (args.size() < 4) {
            std::cerr << "Error: add-track requires <file> and <track-name>\n";
            return 1;
        }

        QString filePath = args.at(2);
        QString trackName = args.at(3);
        QString trackType;

        for (int i = 4; i < args.size(); ++i) {
            if (args.at(i) == QStringLiteral("--type") && i + 1 < args.size()) {
                trackType = args.at(++i);
            }
        }

        if (trackType.isEmpty()) {
            std::cerr << "Error: --type <audio|video> is required\n";
            return 1;
        }

        TrackManager manager;
        bool isAudio = (trackType == QStringLiteral("audio"));
        
        if (manager.addTrack(filePath, trackName, isAudio)) {
            std::cout << "Added track '" << trackName.toStdString() << "' to " << filePath.toStdString() << std::endl;
            return 0;
        } else {
            std::cerr << "Failed to add track\n";
            return 1;
        }
    }
    else if (command == QStringLiteral("remove-track")) {
        if (args.size() < 4) {
            std::cerr << "Error: remove-track requires <file> and <track-name>\n";
            return 1;
        }

        QString filePath = args.at(2);
        QString trackName = args.at(3);

        TrackManager manager;
        if (manager.removeTrack(filePath, trackName)) {
            std::cout << "Removed track '" << trackName.toStdString() << "' from " << filePath.toStdString() << std::endl;
            return 0;
        } else {
            std::cerr << "Failed to remove track\n";
            return 1;
        }
    }
    else if (command == QStringLiteral("list-profiles")) {
        ProjectCreator creator;
        QStringList profiles = creator.availableProfiles();
        std::cout << "Available profiles:\n";
        for (const QString &profile : profiles) {
            std::cout << "  " << profile.toStdString() << std::endl;
        }
        return 0;
    }
    else {
        std::cerr << "Unknown command: " << command.toStdString() << "\n";
        printUsage(args.at(0));
        return 1;
    }
}
