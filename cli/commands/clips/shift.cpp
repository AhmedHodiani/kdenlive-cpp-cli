#include "shift.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"

#include <algorithm>
#include <vector>

#include "core.h"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsShiftCommand::ClipsShiftCommand(KdenliveApp& app) : m_app(app) {}

void ClipsShiftCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("shift", "Shift a clip and all subsequent clips on the same track");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_option("--by", m_by, "Offset to shift by (HH:MM:SS.mmm, negative for left)")->required();
    cmd->add_flag("--no-mirror", m_noMirror, "Don't shift mirrored AV clips on other tracks");

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli clips shift proj.kdenlive 7 --by 00:00:10.000
  kdenlive-cpp-cli clips shift proj.kdenlive 7 --by -00:00:05.000
  kdenlive-cpp-cli clips shift proj.kdenlive 7 --by 00:00:03.000 --no-mirror)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsShiftCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    double fps = pCore->getCurrentFps();
    int delta = cli::timecode::parseSignedTimecode(m_by, fps);
    if (delta == 0 && m_by != "00:00:00.000" && !m_by.empty() && m_by[0] != '+') {
        m_app.logError("Invalid timecode for --by: " + m_by + " (expected HH:MM:SS.mmm)");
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

    int trackId = timeline->getClipTrackId(m_clipId);
    int anchorPos = timeline->getItemPosition(m_clipId);

    auto itemSet = timeline->getItemsInRange(trackId, 0, -1, false);
    if (itemSet.empty()) {
        m_app.logError("No items on track");
        return 1;
    }

    std::vector<int> items(itemSet.begin(), itemSet.end());
    std::sort(items.begin(), items.end(), [&](int a, int b) {
        return timeline->getItemPosition(a) < timeline->getItemPosition(b);
    });

    if (delta > 0) {
        std::reverse(items.begin(), items.end());
    }

    int moved = 0;
    for (int cid : items) {
        int pos = timeline->getItemPosition(cid);
        if (pos < anchorPos) continue;

        int newPos = pos + delta;
        if (newPos < 0) newPos = 0;

        if (!timeline->requestClipMove(cid, trackId, newPos, !m_noMirror, true, true)) {
            m_app.logError("Failed to shift clip " + std::to_string(cid));
            return 1;
        }
        moved++;
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    std::string dir = delta >= 0 ? "right" : "left";
    m_app.log("Shifted " + std::to_string(moved) + " clip(s) " + dir +
              " by " + m_by + " on track " + std::to_string(trackId));
    return 0;
}
