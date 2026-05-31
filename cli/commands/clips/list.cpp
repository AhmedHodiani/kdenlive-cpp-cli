#include "list.h"
#include "utils.h"
#include "../../utils/headless.h"
#include "../../utils/track.h"

#include "core.h"
#include "doc/kdenlivedoc.h"
#include "effects/effectstack/model/effectstackmodel.hpp"
#include "effects/effectstack/model/effectitemmodel.hpp"
#include "effects/effectsrepository.hpp"
#include "timeline2/model/timelineitemmodel.hpp"
#include "timeline2/model/trackmodel.hpp"
#include "utils/timecode.h"

#include <sstream>
#include <iomanip>

ClipsListCommand::ClipsListCommand(KdenliveApp& app) : m_app(app) {}

void ClipsListCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("list", "List all clips on the timeline");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("--track", m_trackName, "Filter by track name");
    cmd->add_flag("--json", m_json, "Output in JSON format");
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips list proj.kdenlive
  kdenlive-cpp-cli clips list proj.kdenlive --track "Video Brave Red Lion"
  kdenlive-cpp-cli clips list proj.kdenlive --json)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsListCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto timeline = session.timeline();
    if (!timeline) {
        m_app.logError("Failed to load timeline");
        return 1;
    }

    const Timecode tc = session.timecode();
    auto doc = session.currentDoc();

    int filterTrackId = -1;
    if (!m_trackName.empty()) {
        filterTrackId = cli::track::findTrackIdByName(timeline, QString::fromStdString(m_trackName));
        if (filterTrackId < 0) {
            m_app.logError("Track not found: \"" + m_trackName + "\"");
            return 1;
        }
    }

    const int trackCount = timeline->getTracksCount();

    struct Row {
        int id;           // -1 for gap rows
        std::string asset, position, duration, clipIn, clipOut, metadata;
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
                gap.metadata = "-";
                allRows.push_back(gap);
            }
            Row r;
            r.id       = timeline->getItemInfo(info.itemId).itemId;
            QString asset = timeline->getClipName(info.itemId);
            r.asset    = asset.isEmpty() ? "(no clips)" : asset.toStdString();
            r.position = tc.getDisplayTimecodeFromFrames(info.position, false).toStdString();
            r.duration = tc.getDisplayTimecodeFromFrames(info.playTime, false).toStdString();
            int inFrame = timeline->getClipIn(info.itemId);
            r.clipIn   = tc.getDisplayTimecodeFromFrames(inFrame, false).toStdString();
            r.clipOut  = tc.getDisplayTimecodeFromFrames(inFrame + info.playTime, false).toStdString();
            r.trackId  = tid;
            r.sortPos  = seq;

            // Build metadata: volume, fades, other effects
            std::vector<std::string> metaParts;
            auto stack = timeline->getClipEffectStackModel(info.itemId);
            if (stack) {
                if (stack->hasFilter(QStringLiteral("volume"))) {
                    double level = stack->getFilterParam(QStringLiteral("volume"), QStringLiteral("level"));
                    if (level != 0.0) {
                        std::ostringstream vs;
                        vs << "vol:" << level << "dB";
                        metaParts.push_back(vs.str());
                    }
                }
                if (stack->hasFilter(QStringLiteral("fadein"))) metaParts.push_back("fadein");
                if (stack->hasFilter(QStringLiteral("fadeout"))) metaParts.push_back("fadeout");

                for (int i = 0; i < stack->rowCount(); ++i) {
                    auto item = stack->getEffectStackRow(i);
                    auto effect = std::dynamic_pointer_cast<EffectItemModel>(item);
                    if (!effect) continue;
                    auto& filter = effect->filter();
                    if (!filter.is_valid()) continue;
                    if (filter.get_int("disable") == 1) continue;
                    QString eid = effect->getAssetId();
                    if (eid == QLatin1String("volume") || eid == QLatin1String("fadein") || eid == QLatin1String("fadeout"))
                        continue;
                    metaParts.push_back(eid.toStdString());
                }
            }
            r.metadata = metaParts.empty() ? "-" : [&]() {
                std::ostringstream ms;
                for (size_t i = 0; i < metaParts.size(); ++i) {
                    if (i > 0) ms << ", ";
                    ms << metaParts[i];
                }
                return ms.str();
            }();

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
                    << "\", \"out\": \"" << r.clipOut
                    << "\", \"metadata\": \"" << r.metadata << "\"}";
            }
            out << "\n    ]\n  }";
        }
        out << "\n]\n";
        m_app.log(out.str());
    } else {
        double fps = pCore->getCurrentFps();
        m_app.log("Resolution: " + std::to_string(doc->width()) + "x" + std::to_string(doc->height()) +
                  "  FPS: " + std::to_string(static_cast<int>(fps)) + "/1  Tracks: " + std::to_string(trackCount) + "\n");

        size_t maxId = 2, maxAsset = 10, maxPos = 8, maxDur = 8, maxIn = 4, maxOut = 4, maxMeta = 8;
        for (auto &r : allRows) {
            std::string idStr = r.id < 0 ? " -" : std::to_string(r.id);
            maxId    = std::max(maxId,    idStr.length());
            maxAsset = std::max(maxAsset, r.asset.length());
            maxPos   = std::max(maxPos,   r.position.length());
            maxDur   = std::max(maxDur,   r.duration.length());
            maxIn    = std::max(maxIn,    r.clipIn.length());
            maxOut   = std::max(maxOut,   r.clipOut.length());
            maxMeta  = std::max(maxMeta,  r.metadata.length());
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
                << std::setw(static_cast<int>(maxOut + 2)) << "Out"
                << "Metadata";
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
                     << std::setw(static_cast<int>(maxOut + 2))   << r.clipOut
                     << r.metadata;
                m_app.log(line.str());
            }
        }
        m_app.log("");
    }

    return 0;
}
