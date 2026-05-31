#include "clips.h"
#include "../utils/headless.h"

#include "bin/projectitemmodel.h"
#include "bin/projectclip.h"
#include "core.h"
#include "definitions.h"
#include "doc/kdenlivedoc.h"
#include "project/projectmanager.h"
#include "timeline2/model/timelineitemmodel.hpp"
#include "timeline2/model/trackmodel.hpp"
#include "utils/timecode.h"

#include <QFileInfo>
#include <QMap>
#include <sstream>
#include <iomanip>

static const char* CLIP_ID_LIFECYCLE = R"(
ID Lifecycle:
  - Clip IDs are stable integers that persist through save/reload.
  - When a clip is removed, its ID is recycled by Kdenlive.
  - AV clips (video+audio) are auto-split and linked as a group.
  - Deleting one deletes both. Moving one moves both.)";

ClipsCommand::ClipsCommand(KdenliveApp& app) : m_app(app) {}

void ClipsCommand::registerCommand(CLI::App& app)
{
    auto* clips = app.add_subcommand("clips", "Manage timeline clips");
    clips->require_subcommand(1);

    auto* addCmd = clips->add_subcommand("add", "Place an asset on the timeline");
    addCmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    addCmd->add_option("asset", m_assetName, "Name of the bin asset")->required();
    addCmd->add_option("track", m_trackName, "Track name")->required();
    addCmd->add_option("position", m_position, "Timeline position (HH:MM:SS:FF)")->required();
    addCmd->add_flag("--audio-only", m_audioOnly, "Insert only the audio stream");
    addCmd->add_flag("--video-only", m_videoOnly, "Insert only the video stream");
    addCmd->add_option("--in", m_inPoint, "Source in-point (HH:MM:SS:FF)");
    addCmd->add_option("--out", m_outPoint, "Source out-point (HH:MM:SS:FF)");
    addCmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Video Brave Red Lion" 00:00:00:00
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Audio Calm Blue Eagle" 00:00:00:00 --audio-only
  kdenlive-cpp-cli clips add proj.kdenlive "Scene 1" "Video Brave Red Lion" 00:00:05:00 --in 00:00:02:00 --out 00:00:08:00)") + CLIP_ID_LIFECYCLE);
    addCmd->callback([this]() { m_app.setExitCode(doAdd()); });

    auto* removeCmd = clips->add_subcommand("remove", "Remove a clip from the timeline by ID");
    removeCmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    removeCmd->add_option("id", m_clipId, "Clip ID")->required();
    removeCmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips remove proj.kdenlive 3)") + CLIP_ID_LIFECYCLE);
    removeCmd->callback([this]() { m_app.setExitCode(doRemove()); });

    auto* listCmd = clips->add_subcommand("list", "List all clips on the timeline");
    listCmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    listCmd->add_option("--track", m_trackName, "Filter by track name");
    listCmd->add_flag("--json", m_json, "Output in JSON format");
    listCmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips list proj.kdenlive
  kdenlive-cpp-cli clips list proj.kdenlive --track "Video Brave Red Lion"
  kdenlive-cpp-cli clips list proj.kdenlive --json)") + CLIP_ID_LIFECYCLE);
    listCmd->callback([this]() { m_app.setExitCode(doList()); });
}

int ClipsCommand::execute()
{
    return 0;
}

static int parseTimecode(const Timecode &tc, const std::string &tcStr, KdenliveApp &app, const char *label)
{
    const QString qs = QString::fromStdString(tcStr);
    if (qs.length() < 11 || qs[2] != ':' || qs[5] != ':' || qs[8] != ':') {
        app.logError(std::string("Invalid timecode for ") + label + ": " + tcStr + " (expected HH:MM:SS:FF)");
        return -1;
    }
    for (int i = 0; i < 11; ++i) {
        if (i == 2 || i == 5 || i == 8) continue;
        if (!qs[i].isDigit()) {
            app.logError(std::string("Invalid timecode for ") + label + ": " + tcStr + " (expected HH:MM:SS:FF)");
            return -1;
        }
    }
    int frames = tc.getFrameCount(qs);
    return frames;
}

static int findClipTrackId(const std::shared_ptr<TimelineItemModel> &timeline,
                           const QString &trackName)
{
    const auto allTracks = timeline->getAllTracksIds();
    for (int tid : allTracks) {
        const QString name = timeline->getTrackProperty(tid, QStringLiteral("kdenlive:track_name")).toString();
        if (name == trackName) return tid;
    }
    return -1;
}

static QString findBinId(const std::shared_ptr<ProjectItemModel> &model,
                         const QString &assetName)
{
    const auto allIds = model->getAllClipIds();
    for (const auto &id : allIds) {
        auto clip = model->getClipByBinID(id);
        if (clip && clip->clipName() == assetName) return id;
    }
    return {};
}

int ClipsCommand::doAdd()
{
    if (!m_app.init()) return 1;

    if (m_audioOnly && m_videoOnly) {
        m_app.logError("Cannot use both --audio-only and --video-only");
        return 1;
    }

    const QString filePath  = QString::fromStdString(m_filePath);
    const QString assetName = QString::fromStdString(m_assetName);
    const QString trackName = QString::fromStdString(m_trackName);

    const Timecode tc = pCore->timecode();
    int position = parseTimecode(tc, m_position, m_app, "position");
    if (position < 0) return 1;

    if (!cli::headless::openProject(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto timeline = pCore->projectManager()->getTimeline();
    if (!timeline) {
        m_app.logError("Failed to load timeline");
        cli::headless::closeProject();
        return 1;
    }

    const int trackId = findClipTrackId(timeline, trackName);
    if (trackId < 0) {
        m_app.logError("Track not found: \"" + m_trackName + "\"");
        cli::headless::closeProject();
        return 1;
    }

    auto model = pCore->projectItemModel();
    const QString binId = findBinId(model, assetName);
    if (binId.isEmpty()) {
        m_app.logError("Asset not found in bin: \"" + m_assetName + "\"");
        cli::headless::closeProject();
        return 1;
    }

    QString binClipId = binId;
    if (m_audioOnly)  binClipId.prepend(QLatin1Char('A'));
    if (m_videoOnly)  binClipId.prepend(QLatin1Char('V'));

    if (!m_inPoint.empty() || !m_outPoint.empty()) {
        QString inStr  = m_inPoint.empty()  ? QStringLiteral("0") : QString::fromStdString(m_inPoint);
        QString outStr = m_outPoint.empty() ? QStringLiteral("-1") : QString::fromStdString(m_outPoint);

        int inFrames  = parseTimecode(tc, inStr.toStdString(), m_app, "--in");
        if (inFrames < 0) { cli::headless::closeProject(); return 1; }

        int outFrames = parseTimecode(tc, outStr.toStdString(), m_app, "--out");
        if (outFrames < 0) { cli::headless::closeProject(); return 1; }

        if (m_outPoint.empty()) {
            outFrames = model->getClipByBinID(binId)->frameDuration();
        }

        binClipId = binClipId + QLatin1Char('/') + QString::number(inFrames) + QLatin1Char('/') + QString::number(outFrames);
    }

    int clipId = -1;
    if (!timeline->requestClipInsertion(binClipId, trackId, position, clipId, true, true, true)) {
        m_app.logError("Failed to insert clip on timeline");
        cli::headless::closeProject();
        return 1;
    }

    if (!cli::headless::saveProject(filePath)) {
        m_app.logError("Failed to save project");
        cli::headless::closeProject();
        return 1;
    }

    const QString posStr = tc.getDisplayTimecodeFromFrames(position, false);
    m_app.log("Added clip " + std::to_string(clipId) + " at " + posStr.toStdString());
    m_app.logDebug("Bin ID: " + binId.toStdString() + "  Track ID: " + std::to_string(trackId));
    cli::headless::closeProject();
    return 0;
}

int ClipsCommand::doRemove()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

    if (!cli::headless::openProject(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto timeline = pCore->projectManager()->getTimeline();
    if (!timeline) {
        m_app.logError("Failed to load timeline");
        cli::headless::closeProject();
        return 1;
    }

    if (!timeline->isClip(m_clipId)) {
        m_app.logError("Clip not found: " + std::to_string(m_clipId));
        cli::headless::closeProject();
        return 1;
    }

    if (!timeline->requestItemDeletion(m_clipId, true)) {
        m_app.logError("Failed to remove clip " + std::to_string(m_clipId));
        cli::headless::closeProject();
        return 1;
    }

    if (!cli::headless::saveProject(filePath)) {
        m_app.logError("Failed to save project");
        cli::headless::closeProject();
        return 1;
    }

    m_app.log("Removed clip " + std::to_string(m_clipId));
    cli::headless::closeProject();
    return 0;
}

int ClipsCommand::doList()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

    if (!cli::headless::openProject(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto timeline = pCore->projectManager()->getTimeline();
    if (!timeline) {
        m_app.logError("Failed to load timeline");
        cli::headless::closeProject();
        return 1;
    }

    const Timecode tc = pCore->timecode();
    auto doc = pCore->currentDoc();

    int filterTrackId = -1;
    if (!m_trackName.empty()) {
        filterTrackId = findClipTrackId(timeline, QString::fromStdString(m_trackName));
        if (filterTrackId < 0) {
            m_app.logError("Track not found: \"" + m_trackName + "\"");
            cli::headless::closeProject();
            return 1;
        }
    }

    const int trackCount = timeline->getTracksCount();

    struct Row {
        int id;           // -1 for gap rows
        std::string asset, position, duration, clipIn, clipOut;
        int trackId;
        int sortPos;
    };
    std::vector<Row> allRows;

    int seq = 0;
    for (int pos = 0; pos < trackCount; ++pos) {
        int tid = timeline->getTrackIndexFromPosition(pos);
        if (filterTrackId >= 0 && tid != filterTrackId) continue;

        auto clips = timeline->getItemsInRange(tid, 0, -1, false);
        std::vector<ItemInfo> sorted;
        for (int cid : clips) {
            sorted.push_back(timeline->getItemInfo(cid));
        }
        std::sort(sorted.begin(), sorted.end(),
                  [](auto &a, auto &b) { return a.position < b.position; });

        int cursor = 0;
        for (auto &info : sorted) {
            if (info.position > cursor) {
                Row gap;
                gap.id       = -1;
                gap.asset    = "(no clips)";
                gap.position = tc.getDisplayTimecodeFromFrames(cursor, false).toStdString();
                gap.duration = tc.getDisplayTimecodeFromFrames(info.position - cursor, false).toStdString();
                gap.trackId  = tid;
                gap.sortPos  = seq;
                gap.clipIn   = "-";
                gap.clipOut  = "-";
                allRows.push_back(gap);
            }
            Row r;
            r.id       = timeline->getItemInfo(info.itemId).itemId; // same as info.itemId
            QString asset = timeline->getClipName(info.itemId);
            r.asset    = asset.isEmpty() ? "(no clips)" : asset.toStdString();
            r.position = tc.getDisplayTimecodeFromFrames(info.position, false).toStdString();
            r.duration = tc.getDisplayTimecodeFromFrames(info.playTime, false).toStdString();
            int inFrame = timeline->getClipIn(info.itemId);
            r.clipIn   = tc.getDisplayTimecodeFromFrames(inFrame, false).toStdString();
            r.clipOut  = tc.getDisplayTimecodeFromFrames(inFrame + info.playTime, false).toStdString();
            r.trackId  = tid;
            r.sortPos  = seq;
            allRows.push_back(r);
            cursor = info.position + info.playTime;
        }
        ++seq;
    }

    if (allRows.empty() && filterTrackId < 0) {
        std::ostringstream out;
        out << "Resolution: " << doc->width() << "x" << doc->height()
            << "  FPS: " << static_cast<int>(pCore->getCurrentFps())
            << "/1  Tracks: " << trackCount << "\n\n";
        for (int pos = 0; pos < trackCount; ++pos) {
            int tid = timeline->getTrackIndexFromPosition(pos);
            QString tname = timeline->getTrackProperty(tid, QStringLiteral("kdenlive:track_name")).toString();
            if (tname.isEmpty()) tname = QStringLiteral("Track %1").arg(tid);
            bool isAudio = timeline->isAudioTrack(tid);
            out << (isAudio ? "Audio — " : "Video — ") << tname.toStdString() << "\n"
                << "  (no clips in track)\n\n";
        }
        m_app.log(out.str());
        cli::headless::closeProject();
        return 0;
    }

    if (m_json) {
        std::ostringstream out;
        out << "[\n";
        int shownSeq = -1;
        for (int pos = 0; pos < trackCount; ++pos) {
            int tid = timeline->getTrackIndexFromPosition(pos);
            if (filterTrackId >= 0 && tid != filterTrackId) continue;
            if (shownSeq >= 0) out << ",\n";
            shownSeq = pos;

            QString tname = timeline->getTrackProperty(tid, QStringLiteral("kdenlive:track_name")).toString();
            bool isAudio = timeline->isAudioTrack(tid);
            out << "  {\n"
                << "    \"type\": \"" << (isAudio ? "audio" : "video") << "\",\n"
                << "    \"name\": \"" << tname.toStdString() << "\",\n"
                << "    \"clips\": [\n";

            bool firstClip = true;
            for (auto &r : allRows) {
                if (r.trackId != tid) continue;
                if (r.id < 0) continue;
                if (!firstClip) out << ",\n";
                firstClip = false;
                out << "      {\"id\": " << r.id
                    << ", \"asset\": \"" << r.asset
                    << "\", \"position\": \"" << r.position
                    << "\", \"duration\": \"" << r.duration
                    << "\", \"in\": \"" << r.clipIn
                    << "\", \"out\": \"" << r.clipOut << "\"}";
            }
            out << "\n    ]\n  }";
        }
        out << "\n]\n";
        m_app.log(out.str());
    } else {
        double fps = pCore->getCurrentFps();
        m_app.log("Resolution: " + std::to_string(doc->width()) + "x" + std::to_string(doc->height()) +
                  "  FPS: " + std::to_string(static_cast<int>(fps)) + "/1  Tracks: " + std::to_string(trackCount) + "\n");

        size_t maxId = 2, maxAsset = 10, maxPos = 8, maxDur = 8, maxIn = 4, maxOut = 4;
        for (auto &r : allRows) {
            std::string idStr = r.id < 0 ? " -" : std::to_string(r.id);
            maxId    = std::max(maxId,    idStr.length());
            maxAsset = std::max(maxAsset, r.asset.length());
            maxPos   = std::max(maxPos,   r.position.length());
            maxDur   = std::max(maxDur,   r.duration.length());
            maxIn    = std::max(maxIn,    r.clipIn.length());
            maxOut   = std::max(maxOut,   r.clipOut.length());
        }

        auto printTrackHeader = [&](int tid, bool isAudio) {
            QString tname = timeline->getTrackProperty(tid, QStringLiteral("kdenlive:track_name")).toString();
            if (tname.isEmpty()) tname = QStringLiteral("Track %1").arg(tid);
            m_app.log((isAudio ? "Audio — " : "Video — ") + tname.toStdString());
            std::ostringstream hdr;
            hdr << std::left
                << std::setw(static_cast<int>(maxId + 2)) << " #"
                << std::setw(static_cast<int>(maxAsset + 2)) << "Asset Name"
                << std::setw(static_cast<int>(maxPos + 2)) << "Position"
                << std::setw(static_cast<int>(maxDur + 2)) << "Duration"
                << std::setw(static_cast<int>(maxIn + 2)) << "In"
                << "Out";
            m_app.log(hdr.str());
        };

        int shownSeq = -1;
        for (int pos = 0; pos < trackCount; ++pos) {
            int tid = timeline->getTrackIndexFromPosition(pos);
            if (filterTrackId >= 0 && tid != filterTrackId) continue;

            bool hasRows = false;
            for (auto &r : allRows) {
                if (r.trackId == tid) { hasRows = true; break; }
            }

            if (!hasRows) {
                if (shownSeq >= 0) m_app.log("");
                shownSeq = pos;
                QString tname = timeline->getTrackProperty(tid, QStringLiteral("kdenlive:track_name")).toString();
                if (tname.isEmpty()) tname = QStringLiteral("Track %1").arg(tid);
                bool isAudio = timeline->isAudioTrack(tid);
                m_app.log((isAudio ? "Audio — " : "Video — ") + tname.toStdString());
                m_app.log("  (no clips in track)");
                continue;
            }

            for (auto &r : allRows) {
                if (r.trackId != tid) continue;
                if (shownSeq < pos) {
                    if (shownSeq >= 0) m_app.log("");
                    shownSeq = pos;
                    printTrackHeader(tid, timeline->isAudioTrack(tid));
                }
                std::ostringstream line;
                line << std::left
                     << std::setw(static_cast<int>(maxId + 2))
                     << (r.id < 0 ? " -" : std::to_string(r.id))
                     << std::setw(static_cast<int>(maxAsset + 2)) << r.asset
                     << std::setw(static_cast<int>(maxPos + 2))   << r.position
                     << std::setw(static_cast<int>(maxDur + 2))   << r.duration
                     << std::setw(static_cast<int>(maxIn + 2))    << r.clipIn
                     << r.clipOut;
                m_app.log(line.str());
            }
        }
        m_app.log("");
    }

    cli::headless::closeProject();
    return 0;
}
