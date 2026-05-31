/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Adapted from Kdenlive source code (KDE/kdenlive, v26.04.1):
 *   - src/doc/kdenlivedoc.cpp (createEmptyDocument)
 *   - src/definitions.h (TrackInfo struct, TrackType enum)
 */

#pragma once

#include <QString>
#include <QDomDocument>
#include <QList>

enum TrackType {
    AudioTrack = 0,
    VideoTrack = 1
};

struct TrackInfo
{
    TrackType type;
    QString trackName;
    bool isMute;
    bool isBlind;
    bool isLocked;
    int duration;

    TrackInfo()
        : type(VideoTrack)
        , isMute(false)
        , isBlind(false)
        , isLocked(false)
        , duration(0)
    {
    }
};

class ProjectCreator
{
public:
    ProjectCreator();
    ~ProjectCreator();

    bool createProject(const QString &outputPath, const QString &projectName,
                       const QString &profileName, int videoTracks, int audioTracks);

    QStringList availableProfiles() const;

private:
    QDomDocument createEmptyDocument(const QList<TrackInfo> &tracks,
                                      const QString &profilePath,
                                      bool disableProfile = true);

    void addKdenliveProperties(QDomDocument &doc, const QString &projectName);
};
