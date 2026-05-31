/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Track manipulation operations adapted from Kdenlive source code
 * (KDE/kdenlive, v26.04.1):
 *   - src/timeline2/model/timelinemodel.cpp (requestTrackInsertion, requestTrackDeletion)
 */

#pragma once

#include <QString>
#include <QDomDocument>

class TrackManager
{
public:
    TrackManager();

    bool addTrack(const QString &filePath, const QString &trackName, bool isAudio);
    bool removeTrack(const QString &filePath, const QString &trackName);

private:
    bool loadDocument(const QString &filePath, QDomDocument &doc);
    bool saveDocument(const QString &filePath, const QDomDocument &doc);

    // Find the main tractor (the one with global_feed or the last tractor)
    QDomElement findMainTractor(QDomDocument &doc);
    
    // Find a track tractor by name
    QDomElement findTrackByName(QDomDocument &doc, const QString &trackName);
    
    // Generate unique ID
    QString generateUniqueId(QDomDocument &doc, const QString &prefix);
};
