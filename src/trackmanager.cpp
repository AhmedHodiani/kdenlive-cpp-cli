/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Adapted from Kdenlive source code (KDE/kdenlive, v26.04.1):
 *   - src/timeline2/model/timelinemodel.cpp (track insertion/deletion patterns)
 *   - src/doc/kdenlivedoc.cpp (XML structure)
 */

#include "trackmanager.h"

#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDomNodeList>
#include <QDomElement>
#include <QRegularExpression>
#include <QSet>
#include <functional>
#include <iostream>

// Constants imported from Kdenlive source
static const int DEFAULT_LENGTH = 15000;
static const int DEFAULT_TRACK_HEIGHT = 80;
static const int INTERNAL_ADDED_ID = 237;

TrackManager::TrackManager()
{
}

bool TrackManager::loadDocument(const QString &filePath, QDomDocument &doc)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        std::cerr << "Cannot open file: " << filePath.toStdString() << std::endl;
        return false;
    }

    auto parseResult = doc.setContent(&file);
    if (!parseResult) {
        std::cerr << "XML parse error at line " << parseResult.errorLine << ", col " << parseResult.errorColumn
                  << ": " << parseResult.errorMessage.toStdString() << std::endl;
        file.close();
        return false;
    }
    file.close();
    return true;
}

bool TrackManager::saveDocument(const QString &filePath, const QDomDocument &doc)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        std::cerr << "Cannot write file: " << filePath.toStdString() << std::endl;
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << doc.toString();
    file.close();
    return true;
}

QDomElement TrackManager::findMainTractor(QDomDocument &doc)
{
    QDomNodeList tractors = doc.elementsByTagName(QStringLiteral("tractor"));
    for (int i = 0; i < tractors.count(); ++i) {
        QDomElement tractor = tractors.at(i).toElement();
        if (tractor.hasAttribute(QStringLiteral("global_feed"))) {
            return tractor;
        }
    }
    // Fallback: return the last tractor
    if (tractors.count() > 0) {
        return tractors.at(tractors.count() - 1).toElement();
    }
    return QDomElement();
}

QDomElement TrackManager::findTrackByName(QDomDocument &doc, const QString &trackName)
{
    QDomNodeList tractors = doc.elementsByTagName(QStringLiteral("tractor"));
    for (int i = 0; i < tractors.count(); ++i) {
        QDomElement tractor = tractors.at(i).toElement();
        QDomNodeList props = tractor.elementsByTagName(QStringLiteral("property"));
        for (int j = 0; j < props.count(); ++j) {
            QDomElement prop = props.at(j).toElement();
            if (prop.attribute(QStringLiteral("name")) == QStringLiteral("kdenlive:track_name")) {
                if (prop.firstChild().nodeValue() == trackName) {
                    return tractor;
                }
            }
        }
    }
    return QDomElement();
}

QString TrackManager::generateUniqueId(QDomDocument &doc, const QString &prefix)
{
    // Collect all id attributes into a set for fast lookup
    QSet<QString> usedIds;
    QDomNodeList allElements = doc.elementsByTagName(QStringLiteral("*"));
    for (int i = 0; i < allElements.count(); ++i) {
        QDomElement elem = allElements.at(i).toElement();
        QString id = elem.attribute(QStringLiteral("id"));
        if (!id.isEmpty()) {
            usedIds.insert(id);
        }
    }

    // Find highest existing number for this prefix
    int maxId = -1;
    QRegularExpression re(prefix + QStringLiteral("(\\d+)"));
    for (const QString &id : usedIds) {
        QRegularExpressionMatch match = re.match(id);
        if (match.hasMatch()) {
            int num = match.captured(1).toInt();
            if (num > maxId) {
                maxId = num;
            }
        }
    }

    // Return next available ID
    return prefix + QString::number(maxId + 1);
}

bool TrackManager::addTrack(const QString &filePath, const QString &trackName, bool isAudio)
{
    QDomDocument doc;
    if (!loadDocument(filePath, doc)) {
        return false;
    }

    QDomElement mlt = doc.documentElement();
    if (mlt.isNull()) {
        std::cerr << "Invalid .kdenlive file: missing root <mlt> element\n";
        return false;
    }

    QDomElement mainTractor = findMainTractor(doc);
    if (mainTractor.isNull()) {
        std::cerr << "Invalid .kdenlive file: missing main tractor\n";
        return false;
    }

    // Count current tracks in main tractor (excluding producer0 background)
    int trackCount = 0;
    QDomNodeList mainChildren = mainTractor.childNodes();
    for (int i = 0; i < mainChildren.count(); ++i) {
        QDomNode node = mainChildren.at(i);
        if (node.nodeName() == QStringLiteral("track")) {
            trackCount++;
        }
    }
    trackCount -= 1; // Subtract background track (producer0)
    if (trackCount < 0) trackCount = 0;

    // Collect all existing IDs from the entire document
    QSet<QString> allIds;
    {
        // Recursively collect all IDs
        std::function<void(QDomNode)> collectIds = [&](QDomNode node) {
            while (!node.isNull()) {
                QDomElement elem = node.toElement();
                if (!elem.isNull()) {
                    QString id = elem.attribute(QStringLiteral("id"));
                    if (!id.isEmpty()) {
                        allIds.insert(id);
                    }
                }
                collectIds(node.firstChild());
                node = node.nextSibling();
            }
        };
        collectIds(mlt);
    }

    auto findMaxId = [&](const QString &prefix) -> int {
        int maxId = -1;
        QRegularExpression re(prefix + QStringLiteral("(\\d+)"));
        for (const QString &id : allIds) {
            QRegularExpressionMatch match = re.match(id);
            if (match.hasMatch()) {
                int num = match.captured(1).toInt();
                if (num > maxId) {
                    maxId = num;
                }
            }
        }
        return maxId;
    };

    int nextPlaylistNum = findMaxId(QStringLiteral("playlist")) + 1;
    int nextTractorNum = findMaxId(QStringLiteral("tractor")) + 1;
    int nextTransitionNum = findMaxId(QStringLiteral("transition")) + 1;

    auto createProp = [&](const QString &name, const QString &value) {
        QDomElement prop = doc.createElement(QStringLiteral("property"));
        prop.setAttribute(QStringLiteral("name"), name);
        prop.appendChild(doc.createTextNode(value));
        return prop;
    };

    auto insertSubPlaylist = [&](const QString &id) {
        QDomElement subPlaylist = doc.createElement(QStringLiteral("playlist"));
        subPlaylist.setAttribute(QStringLiteral("id"), id);
        mlt.insertBefore(subPlaylist, mainTractor);
    };

    // Create two sub-playlists for the new track
    QString playlistId0 = QStringLiteral("playlist") + QString::number(nextPlaylistNum++);
    insertSubPlaylist(playlistId0);
    QString playlistId1 = QStringLiteral("playlist") + QString::number(nextPlaylistNum++);
    insertSubPlaylist(playlistId1);

    // Create track tractor
    QString tractorId = QStringLiteral("tractor") + QString::number(nextTractorNum++);
    QDomElement trackTractor = doc.createElement(QStringLiteral("tractor"));
    trackTractor.setAttribute(QStringLiteral("id"), tractorId);
    trackTractor.setAttribute(QStringLiteral("in"), QStringLiteral("0"));
    trackTractor.appendChild(createProp(QStringLiteral("kdenlive:track_name"), trackName));
    trackTractor.appendChild(createProp(QStringLiteral("kdenlive:timeline_active"), QStringLiteral("1")));
    trackTractor.appendChild(createProp(QStringLiteral("kdenlive:trackheight"), QString::number(DEFAULT_TRACK_HEIGHT)));
    if (isAudio) {
        trackTractor.appendChild(createProp(QStringLiteral("kdenlive:audio_track"), QStringLiteral("1")));
    }

    QDomElement subTrack0 = doc.createElement(QStringLiteral("track"));
    subTrack0.setAttribute(QStringLiteral("producer"), playlistId0);
    QDomElement subTrack1 = doc.createElement(QStringLiteral("track"));
    subTrack1.setAttribute(QStringLiteral("producer"), playlistId1);
    trackTractor.appendChild(subTrack0);
    trackTractor.appendChild(subTrack1);

    // Insert track tractor before main tractor in <mlt>
    mlt.insertBefore(trackTractor, mainTractor);

    // Insert track reference into main tractor BEFORE the first <transition>
    QDomElement mainTrack = doc.createElement(QStringLiteral("track"));
    mainTrack.setAttribute(QStringLiteral("producer"), tractorId);
    QDomElement firstTransition = mainTractor.firstChildElement(QStringLiteral("transition"));
    if (!firstTransition.isNull()) {
        mainTractor.insertBefore(mainTrack, firstTransition);
    } else {
        mainTractor.appendChild(mainTrack);
    }

    // Add transition at the end of main tractor
    QString transitionId = QStringLiteral("transition") + QString::number(nextTransitionNum++);
    QDomElement transition = doc.createElement(QStringLiteral("transition"));
    transition.setAttribute(QStringLiteral("id"), transitionId);
    int bTrack = trackCount + 1;
    transition.appendChild(createProp(QStringLiteral("a_track"), QStringLiteral("0")));
    transition.appendChild(createProp(QStringLiteral("b_track"), QString::number(bTrack)));
    transition.appendChild(createProp(QStringLiteral("always_active"), QStringLiteral("1")));
    transition.appendChild(createProp(QStringLiteral("internal_added"), QString::number(INTERNAL_ADDED_ID)));

    if (isAudio) {
        transition.appendChild(createProp(QStringLiteral("mlt_service"), QStringLiteral("mix")));
        transition.appendChild(createProp(QStringLiteral("sum"), QStringLiteral("1")));
        transition.appendChild(createProp(QStringLiteral("accepts_blanks"), QStringLiteral("1")));
    } else {
        transition.appendChild(createProp(QStringLiteral("mlt_service"), QStringLiteral("qtblend")));
    }

    mainTractor.appendChild(transition);

    return saveDocument(filePath, doc);
}

bool TrackManager::removeTrack(const QString &filePath, const QString &trackName)
{
    QDomDocument doc;
    if (!loadDocument(filePath, doc)) {
        return false;
    }

    QDomElement mlt = doc.documentElement();
    if (mlt.isNull()) {
        std::cerr << "Invalid .kdenlive file: missing root <mlt> element\n";
        return false;
    }

    QDomElement mainTractor = findMainTractor(doc);
    if (mainTractor.isNull()) {
        std::cerr << "Invalid .kdenlive file: missing main tractor\n";
        return false;
    }

    // Find the track tractor to remove
    QDomElement trackTractor = findTrackByName(doc, trackName);
    if (trackTractor.isNull()) {
        std::cerr << "Track not found: " << trackName.toStdString() << std::endl;
        return false;
    }

    QString tractorId = trackTractor.attribute(QStringLiteral("id"));

    // Find sub-playlist IDs
    QStringList playlistIds;
    QDomNodeList subTracks = trackTractor.elementsByTagName(QStringLiteral("track"));
    for (int i = 0; i < subTracks.count(); ++i) {
        QString producerId = subTracks.at(i).toElement().attribute(QStringLiteral("producer"));
        if (!producerId.isEmpty() && !producerId.startsWith(QStringLiteral("producer"))) {
            playlistIds.append(producerId);
        }
    }

    // Find the track's position in main tractor
    QDomNodeList mainTracks = mainTractor.childNodes();
    int trackPosition = -1;
    int mainTrackIndex = 0;
    for (int i = 0; i < mainTracks.count(); ++i) {
        QDomNode node = mainTracks.at(i);
        if (node.nodeName() == QStringLiteral("track")) {
            if (node.toElement().attribute(QStringLiteral("producer")) == tractorId) {
                trackPosition = mainTrackIndex;
                mainTractor.removeChild(node);
                break;
            }
            mainTrackIndex++;
        }
    }

    if (trackPosition == -1) {
        std::cerr << "Track not found in main tractor\n";
        return false;
    }

    // Remove the track tractor from <mlt>
    mlt.removeChild(trackTractor);

    // Remove sub-playlists
    QDomNodeList allPlaylists = mlt.elementsByTagName(QStringLiteral("playlist"));
    for (int i = allPlaylists.count() - 1; i >= 0; --i) {
        QDomElement playlist = allPlaylists.at(i).toElement();
        if (playlistIds.contains(playlist.attribute(QStringLiteral("id")))) {
            mlt.removeChild(playlist);
        }
    }

    // Find and remove the corresponding transition, update b_track for others
    QDomNodeList transitions = mainTractor.elementsByTagName(QStringLiteral("transition"));
    QDomElement transitionToRemove;
    for (int i = 0; i < transitions.count(); ++i) {
        QDomElement transition = transitions.at(i).toElement();
        QDomNodeList props = transition.elementsByTagName(QStringLiteral("property"));
        int bTrack = -1;
        for (int j = 0; j < props.count(); ++j) {
            QDomElement prop = props.at(j).toElement();
            if (prop.attribute(QStringLiteral("name")) == QStringLiteral("b_track")) {
                bTrack = prop.firstChild().nodeValue().toInt();
                break;
            }
        }

        if (bTrack == trackPosition) {
            transitionToRemove = transition;
        } else if (bTrack > trackPosition) {
            // Update b_track for transitions after the removed track
            for (int j = 0; j < props.count(); ++j) {
                QDomElement prop = props.at(j).toElement();
                if (prop.attribute(QStringLiteral("name")) == QStringLiteral("b_track")) {
                    prop.firstChild().setNodeValue(QString::number(bTrack - 1));
                    break;
                }
            }
        }
    }

    if (!transitionToRemove.isNull()) {
        mainTractor.removeChild(transitionToRemove);
    }

    return saveDocument(filePath, doc);
}
