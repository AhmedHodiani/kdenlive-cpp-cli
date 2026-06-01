#include "trim.h"
#include "utils.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"

#include "bin/projectclip.h"
#include "bin/projectitemmodel.h"
#include "core.h"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsTrimCommand::ClipsTrimCommand(KdenliveApp& app) : m_app(app) {}

void ClipsTrimCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("trim", "Trim a clip's in or out point");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();

    auto* group = cmd->add_option_group("Operation", "What to change (choose one)");
    group->add_option("--in", m_inPoint, "New source in-point (HH:MM:SS.mmm)");
    group->add_option("--out", m_outPoint, "New source out-point (HH:MM:SS.mmm)");
    group->add_option("--match-duration", m_matchId, "Match duration of this clip ID");
    group->add_option("--extend-to", m_extendTo, "Extend/trim out-point to this timeline timecode (HH:MM:SS.mmm)");
    group->add_option("--snap-out-to", m_snapOutId, "Trim/extend out-point to align with this clip's start");
    group->require_option(1);

    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips trim proj.kdenlive 3 --in 00:00:02.000
  kdenlive-cpp-cli clips trim proj.kdenlive 3 --out 00:00:10.000
  kdenlive-cpp-cli clips trim proj.kdenlive 9 --match-duration 14
  kdenlive-cpp-cli clips trim proj.kdenlive 9 --extend-to 00:00:30.000
  kdenlive-cpp-cli clips trim proj.kdenlive 5 --snap-out-to 3)") + cli::clips::CLIP_ID_LIFECYCLE);

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsTrimCommand::execute()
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

    if (!timeline->isClip(m_clipId)) {
        m_app.logError("Clip not found: " + std::to_string(m_clipId));
        return 1;
    }

    double projectFps = pCore->getCurrentFps();

    bool isMatchDuration = (m_matchId >= 0);
    bool isExtendTo      = !m_extendTo.empty();
    bool isSnapOutTo     = (m_snapOutId >= 0);
    bool isRelative      = isMatchDuration || isExtendTo || isSnapOutTo;

    int newPlaytime;
    bool right;

    if (isRelative) {
        int myPosition = timeline->getClipPosition(m_clipId);

        if (isMatchDuration) {
            if (!timeline->isClip(m_matchId)) {
                m_app.logError("--match-duration clip not found: " + std::to_string(m_matchId));
                return 1;
            }
            newPlaytime = timeline->getClipPlaytime(m_matchId);
            if (newPlaytime <= 0) {
                m_app.logError("--match-duration target clip has zero duration");
                return 1;
            }
        } else if (isExtendTo) {
            int targetEnd = cli::timecode::parseTimecode(m_extendTo, projectFps);
            if (targetEnd < 0) {
                m_app.logError("Invalid timecode for --extend-to: " + m_extendTo + " (expected HH:MM:SS.mmm)");
                return 1;
            }
            newPlaytime = targetEnd - myPosition;
            if (newPlaytime <= 0) {
                m_app.logError("--extend-to must be after clip's start position (" +
                               cli::timecode::framesToTimecode(myPosition, projectFps) + ")");
                return 1;
            }
        } else { // isSnapOutTo
            if (!timeline->isClip(m_snapOutId)) {
                m_app.logError("--snap-out-to clip not found: " + std::to_string(m_snapOutId));
                return 1;
            }
            int targetStart = timeline->getClipPosition(m_snapOutId);
            newPlaytime = targetStart - myPosition;
            if (newPlaytime <= 0) {
                m_app.logError("--snap-out-to target must be after this clip's start");
                return 1;
            }
        }
        right = true;
    } else {
        double sourceFps = projectFps;
        const QString binId = timeline->getClipBinId(m_clipId);
        auto model = session.itemModel();
        auto binClip = model->getClipByBinID(binId);
        if (binClip) {
            double origFps = binClip->getOriginalFps();
            if (origFps > 0) sourceFps = origFps;
        }

        int newInFrames  = -1;
        int newOutFrames = -1;

        if (!m_inPoint.empty()) {
            newInFrames = cli::timecode::parseTimecode(m_inPoint, sourceFps);
            if (newInFrames < 0) {
                m_app.logError("Invalid timecode for --in: " + m_inPoint + " (expected HH:MM:SS.mmm)");
                return 1;
            }
        }
        if (!m_outPoint.empty()) {
            newOutFrames = cli::timecode::parseTimecode(m_outPoint, sourceFps);
            if (newOutFrames < 0) {
                m_app.logError("Invalid timecode for --out: " + m_outPoint + " (expected HH:MM:SS.mmm)");
                return 1;
            }
        }

        int curIn   = timeline->getClipIn(m_clipId);
        int curPlay = timeline->getClipPlaytime(m_clipId);
        int curOut  = curIn + curPlay;

        if (!m_inPoint.empty()) {
            if (newInFrames >= curOut) {
                m_app.logError("--in must be before current out-point (" +
                               cli::timecode::framesToTimecode(curOut, projectFps) + ")");
                return 1;
            }
            newPlaytime = curOut - newInFrames;
            right = false;
        } else {
            if (newOutFrames <= curIn) {
                m_app.logError("--out must be after current in-point (" +
                               cli::timecode::framesToTimecode(curIn, projectFps) + ")");
                return 1;
            }
            newPlaytime = newOutFrames - curIn;
            right = true;
        }
    }

    int result = timeline->requestItemResize(m_clipId, newPlaytime, right, true, -1, false);
    if (result < 0) {
        m_app.logError("Failed to trim clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    if (isMatchDuration)
        m_app.log("Matched clip " + std::to_string(m_clipId) + " duration to clip " + std::to_string(m_matchId));
    else if (isExtendTo)
        m_app.log("Extended clip " + std::to_string(m_clipId) + " out to " + m_extendTo);
    else if (isSnapOutTo)
        m_app.log("Snapped clip " + std::to_string(m_clipId) + " out-point to clip " + std::to_string(m_snapOutId));
    else {
        QString label = !m_inPoint.empty() ? "in" : "out";
        QString point = !m_inPoint.empty()
            ? QString::fromStdString(m_inPoint)
            : QString::fromStdString(m_outPoint);
        m_app.log("Trimmed clip " + std::to_string(m_clipId) +
                  " --" + label.toStdString() + " " + point.toStdString());
    }
    return 0;
}
