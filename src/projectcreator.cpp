/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Adapted from Kdenlive source code (KDE/kdenlive, v26.04.1):
 *   - src/doc/kdenlivedoc.cpp (KdenliveDoc::createEmptyDocument)
 *   - src/timeline2/model/timelinemodel.cpp (transition setup)
 *
 * This implementation directly uses the MLT Framework C++ API (mlt++)
 * to generate the project XML, exactly as Kdenlive does internally.
 */

#include "projectcreator.h"

#include <mlt++/Mlt.h>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QUuid>
#include <iostream>

// Constants imported from Kdenlive source
static const int DEFAULT_LENGTH = 15000;
static const int DEFAULT_TRACK_HEIGHT = 80;
static const int INTERNAL_ADDED_ID = 237;

ProjectCreator::ProjectCreator()
{
    Mlt::Factory::init(nullptr);
}

ProjectCreator::~ProjectCreator()
{
}

QStringList ProjectCreator::availableProfiles() const
{
    QStringList result;
    QDir mltDir(QStringLiteral("/usr/share/mlt-7/profiles"));
    if (mltDir.exists()) {
        QStringList files = mltDir.entryList(QDir::Files);
        for (const QString &file : files) {
            result.append(file);
        }
    }
    QDir kdenliveDir(QStringLiteral("/usr/share/kdenlive/profiles"));
    if (kdenliveDir.exists()) {
        QStringList files = kdenliveDir.entryList(QDir::Files);
        for (const QString &file : files) {
            if (!result.contains(file)) {
                result.append(file);
            }
        }
    }
    result.sort();
    return result;
}

QDomDocument ProjectCreator::createEmptyDocument(const QList<TrackInfo> &tracks,
                                                  const QString &profilePath,
                                                  bool disableProfile)
{
    // Creating new document - following KdenliveDoc::createEmptyDocument exactly
    QDomDocument doc;

    Mlt::Profile docProfile(profilePath.toUtf8().constData());
    Mlt::Consumer xmlConsumer(docProfile, "xml:kdenlive_playlist");
    if (disableProfile) {
        xmlConsumer.set("no_profile", 1);
    }
    xmlConsumer.set("terminate_on_pause", 1);
    xmlConsumer.set("store", "kdenlive");

    Mlt::Tractor tractor(docProfile);
    Mlt::Producer bk(docProfile, "color:black");
    bk.set("mlt_image_format", "rgba");
    tractor.insert_track(bk, 0);

    for (int i = 0; i < tracks.count(); ++i) {
        Mlt::Tractor track(docProfile);
        track.set("kdenlive:track_name", tracks.at(i).trackName.toUtf8().constData());
        track.set("kdenlive:timeline_active", 1);
        track.set("kdenlive:trackheight", DEFAULT_TRACK_HEIGHT);
        if (tracks.at(i).type == AudioTrack) {
            track.set("kdenlive:audio_track", 1);
        }
        if (tracks.at(i).isLocked) {
            track.set("kdenlive:locked_track", 1);
        }
        if (tracks.at(i).isMute) {
            if (tracks.at(i).isBlind) {
                track.set("hide", 3);
            } else {
                track.set("hide", 2);
            }
        } else if (tracks.at(i).isBlind) {
            track.set("hide", 1);
        }

        Mlt::Playlist playlist1(docProfile);
        Mlt::Playlist playlist2(docProfile);
        track.insert_track(playlist1, 0);
        track.insert_track(playlist2, 1);
        tractor.insert_track(track, i + 1);
    }

    // Setup transitions - following KdenliveDoc::createEmptyDocument
    Mlt::Field *field = tractor.field();

    for (int i = 0; i <= tracks.count(); i++) {
        if (i > 0 && tracks.at(i - 1).type == AudioTrack) {
            Mlt::Transition tr(docProfile, "mix");
            tr.set("a_track", 0);
            tr.set("b_track", i);
            tr.set("always_active", 1);
            tr.set("sum", 1);
            tr.set("accepts_blanks", 1);
            tr.set("internal_added", INTERNAL_ADDED_ID);
            field->plant_transition(tr, 0, i);
        }
        if (i > 0 && tracks.at(i - 1).type == VideoTrack) {
            // Default compositing transition: qtblend
            // (from TransitionsRepository::getCompositingTransition, default without GPU)
            Mlt::Transition tr(docProfile, "qtblend");
            tr.set("a_track", 0);
            tr.set("b_track", i);
            tr.set("always_active", 1);
            tr.set("internal_added", INTERNAL_ADDED_ID);
            field->plant_transition(tr, 0, i);
        }
    }

    Mlt::Producer prod(tractor.get_producer());
    xmlConsumer.connect(prod);
    xmlConsumer.run();

    QString playlist = QString::fromUtf8(xmlConsumer.get("kdenlive_playlist"));
    doc.setContent(playlist);
    return doc;
}

void ProjectCreator::addKdenliveProperties(QDomDocument &doc, const QString &projectName)
{
    QDomElement mlt = doc.documentElement();
    if (mlt.isNull()) {
        return;
    }

    // Find or create main_bin playlist
    QDomNodeList playlists = doc.elementsByTagName(QStringLiteral("playlist"));
    QDomElement mainBin;
    for (int i = 0; i < playlists.count(); ++i) {
        QDomElement elem = playlists.at(i).toElement();
        if (elem.attribute(QStringLiteral("id")) == QStringLiteral("main_bin")) {
            mainBin = elem;
            break;
        }
    }

    if (mainBin.isNull()) {
        mainBin = doc.createElement(QStringLiteral("playlist"));
        mainBin.setAttribute(QStringLiteral("id"), QStringLiteral("main_bin"));
        QDomElement firstProducer = mlt.firstChildElement(QStringLiteral("producer"));
        if (!firstProducer.isNull()) {
            mlt.insertBefore(mainBin, firstProducer);
        } else {
            mlt.appendChild(mainBin);
        }
    }

    // Set project title on main_bin
    mainBin.setAttribute(QStringLiteral("title"), projectName);

    // Add kdenlive document properties
    auto addProperty = [&](const QString &name, const QString &value) {
        QDomElement prop = doc.createElement(QStringLiteral("property"));
        prop.setAttribute(QStringLiteral("name"), name);
        prop.appendChild(doc.createTextNode(value));
        mainBin.appendChild(prop);
    };

    // Document version (from DocumentValidator::validate, current version)
    addProperty(QStringLiteral("kdenlive:docproperties.version"), QStringLiteral("1.1"));

    // Project UUID
    QUuid uuid = QUuid::createUuid();
    addProperty(QStringLiteral("kdenlive:docproperties.uuid"), uuid.toString());

    // Other default properties imported from KdenliveDoc::initializeProperties
    addProperty(QStringLiteral("kdenlive:docproperties.seekOffset"), QStringLiteral("0"));
    addProperty(QStringLiteral("kdenlive:docproperties.audioChannels"), QStringLiteral("2"));

    // Set producer kdenlive:playlistid
    QDomNodeList producers = doc.elementsByTagName(QStringLiteral("producer"));
    for (int i = 0; i < producers.count(); ++i) {
        QDomElement prod = producers.at(i).toElement();
        if (prod.attribute(QStringLiteral("id")) == QStringLiteral("producer0")) {
            bool hasPlaylistId = false;
            QDomNodeList props = prod.elementsByTagName(QStringLiteral("property"));
            for (int j = 0; j < props.count(); ++j) {
                if (props.at(j).toElement().attribute(QStringLiteral("name")) == QStringLiteral("kdenlive:playlistid")) {
                    hasPlaylistId = true;
                    break;
                }
            }
            if (!hasPlaylistId) {
                QDomElement plProp = doc.createElement(QStringLiteral("property"));
                plProp.setAttribute(QStringLiteral("name"), QStringLiteral("kdenlive:playlistid"));
                plProp.appendChild(doc.createTextNode(QStringLiteral("main_bin")));
                prod.appendChild(plProp);
            }
            break;
        }
    }
}

bool ProjectCreator::createProject(const QString &outputPath, const QString &projectName,
                                   const QString &profileName, int videoTracks, int audioTracks)
{
    // Resolve profile path - following ProfileRepository::refresh pattern
    QString profilePath;
    QStringList possiblePaths = {
        QStringLiteral("/usr/share/mlt-7/profiles/") + profileName,
        QStringLiteral("/usr/share/kdenlive/profiles/") + profileName,
    };
    for (const QString &path : possiblePaths) {
        if (QFile::exists(path)) {
            profilePath = path;
            break;
        }
    }
    if (profilePath.isEmpty()) {
        std::cerr << "Profile not found: " << profileName.toStdString() << std::endl;
        return false;
    }

    // Build track list - following KdenliveDoc::createEmptyDocument(int, int)
    QList<TrackInfo> tracks;
    tracks.reserve(audioTracks + videoTracks);

    // Audio tracks first (Kdenlive places audio tracks before video tracks internally)
    for (int i = 0; i < audioTracks; ++i) {
        TrackInfo audioTrack;
        audioTrack.type = AudioTrack;
        audioTrack.isMute = false;
        audioTrack.isBlind = true;  // Audio tracks are blind (no video)
        audioTrack.isLocked = false;
        audioTrack.trackName = QStringLiteral("Audio %1").arg(audioTracks - i);
        audioTrack.duration = 0;
        tracks.append(audioTrack);
    }

    // Video tracks
    for (int i = 0; i < videoTracks; ++i) {
        TrackInfo videoTrack;
        videoTrack.type = VideoTrack;
        videoTrack.isMute = false;
        videoTrack.isBlind = false;
        videoTrack.isLocked = false;
        videoTrack.trackName = QStringLiteral("Video %1").arg(i + 1);
        videoTrack.duration = 0;
        tracks.append(videoTrack);
    }

    QDomDocument doc = createEmptyDocument(tracks, profilePath);
    if (doc.isNull()) {
        std::cerr << "Failed to generate project XML\n";
        return false;
    }

    addKdenliveProperties(doc, projectName);

    // Write output file
    QDir outputDir = QFileInfo(outputPath).dir();
    if (!outputDir.exists()) {
        outputDir.mkpath(QStringLiteral("."));
    }

    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        std::cerr << "Cannot open file for writing: " << outputPath.toStdString() << std::endl;
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << doc.toString();
    file.close();

    return true;
}
