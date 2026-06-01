#include "align.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"

#include "core.h"
#include "timeline2/model/timelineitemmodel.hpp"

ClipsAlignCommand::ClipsAlignCommand(KdenliveApp& app) : m_app(app) {}

void ClipsAlignCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("align", "Align multiple clips' in or out points");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();

    auto* group = cmd->add_option_group("Align", "What to align (choose one)");
    group->add_option("--in", m_alignIn, "Comma-separated clip IDs to align in-points");
    group->add_option("--out", m_alignOut, "Comma-separated clip IDs to align out-points");
    group->require_option(1);

    cmd->add_option("timecode", m_targetTimecode, "Target timeline timecode (HH:MM:SS.mmm)")->required();

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli clips align proj.kdenlive --in 5,14 00:00:30.364
  kdenlive-cpp-cli clips align proj.kdenlive --out 2,9,14 00:00:55.000)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

static std::vector<int> parseIdList(const std::string& list)
{
    std::vector<int> ids;
    std::string current;
    for (char c : list) {
        if (c == ',') {
            if (!current.empty()) {
                ids.push_back(std::stoi(current));
                current.clear();
            }
        } else if (!std::isspace(static_cast<unsigned char>(c))) {
            current += c;
        }
    }
    if (!current.empty()) {
        ids.push_back(std::stoi(current));
    }
    return ids;
}

int ClipsAlignCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

    bool isIn  = !m_alignIn.empty();
    bool isOut = !m_alignOut.empty();

    auto ids = parseIdList(isIn ? m_alignIn : m_alignOut);

    if (ids.empty()) {
        m_app.logError("No clip IDs provided");
        return 1;
    }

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

    double fps = pCore->getCurrentFps();
    int targetFrame = cli::timecode::parseTimecode(m_targetTimecode, fps);
    if (targetFrame < 0) {
        m_app.logError("Invalid timecode: " + m_targetTimecode + " (expected HH:MM:SS.mmm)");
        return 1;
    }

    int errors = 0;

    for (int clipId : ids) {
        if (!timeline->isClip(clipId)) {
            m_app.logError("Clip not found: " + std::to_string(clipId));
            errors++;
            continue;
        }

        if (isIn) {
            int track = timeline->getClipTrackId(clipId);
            if (!timeline->requestClipMove(clipId, track, targetFrame, true, true, true)) {
                m_app.logError("Failed to align in-point of clip " + std::to_string(clipId));
                errors++;
            }
        } else {
            int position = timeline->getClipPosition(clipId);
            int newPlaytime = targetFrame - position;
            if (newPlaytime <= 0) {
                m_app.logError("Clip " + std::to_string(clipId) + " starts at/after target out-point, skipping");
                errors++;
                continue;
            }
            int result = timeline->requestItemResize(clipId, newPlaytime, true, true, -1, false);
            if (result < 0) {
                m_app.logError("Failed to align out-point of clip " + std::to_string(clipId));
                errors++;
            }
        }
    }

    if (!session.save()) {
        m_app.logError("Failed to save project");
        return 1;
    }

    if (errors > 0) {
        m_app.logError("Alignment completed with " + std::to_string(errors) + " error(s)");
        return 1;
    }

    std::string what = isIn ? "in-points" : "out-points";
    m_app.log("Aligned " + std::to_string(ids.size()) + " clip " + what + " to " + m_targetTimecode);
    return 0;
}
