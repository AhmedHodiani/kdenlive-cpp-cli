#include "extract_image.h"
#include "../../utils/headless.h"
#include "../../utils/timecode_utils.h"

#include "bin/projectclip.h"
#include "bin/projectitemmodel.h"
#include "core.h"
#include "doc/kthumb.h"
#include "timeline2/model/timelineitemmodel.hpp"

#include <mlt++/MltProfile.h>
#include <mlt++/MltProducer.h>

ClipsExtractImageCommand::ClipsExtractImageCommand(KdenliveApp& app) : m_app(app) {}

void ClipsExtractImageCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("extract-image", "Extract a still frame from a clip as PNG");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    auto* posOpt = cmd->add_option("--position", m_position, "Timeline position (HH:MM:SS.mmm)");
    auto* lastFlag = cmd->add_flag("--last", m_last, "Extract the last frame of the clip");
    posOpt->excludes(lastFlag);
    lastFlag->excludes(posOpt);
    cmd->add_option("--output", m_output, "Output image path (e.g. /path/frame.png)")->required();

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli clips extract-image proj.kdenlive 3 --position 00:00:05.500 --output /tmp/frame.png
  kdenlive-cpp-cli clips extract-image proj.kdenlive 3 --last --output /tmp/last_frame.png)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsExtractImageCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);
    const QString outputPath = QString::fromStdString(m_output);

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    const double fps = pCore->getCurrentFps();
    int targetFrame = -1;

    if (!m_position.empty()) {
        targetFrame = cli::timecode::parseTimecode(m_position, fps);
        if (targetFrame < 0) {
            m_app.logError("Invalid timecode for position: " + m_position + " (expected HH:MM:SS.mmm)");
            return 1;
        }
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

    const int clipStart = timeline->getItemPosition(m_clipId);
    const int clipDur   = timeline->getItemPlaytime(m_clipId);
    const int clipEnd   = clipStart + clipDur;
    const int clipIn    = timeline->getClipIn(m_clipId);

    if (m_last) {
        targetFrame = clipEnd - 1;
    }

    if (targetFrame < clipStart || targetFrame >= clipEnd) {
        const std::string posStr = cli::timecode::framesToTimecode(targetFrame, fps);
        const std::string clStart = cli::timecode::framesToTimecode(clipStart, fps);
        const std::string clEnd = cli::timecode::framesToTimecode(clipEnd, fps);
        m_app.logError("Position " + posStr + " is outside clip "
                       + std::to_string(m_clipId) + " (" + clStart + " to " + clEnd + ")");
        return 1;
    }

    const QString binId = timeline->getClipBinId(m_clipId);
    auto clip = pCore->projectItemModel()->getClipByBinID(binId);
    if (!clip) {
        m_app.logError("Bin clip not found for clip " + std::to_string(m_clipId));
        return 1;
    }

    const QString sourceUrl = clip->url();
    if (sourceUrl.isEmpty()) {
        m_app.logError("No source file for clip " + std::to_string(m_clipId));
        return 1;
    }

    const int sourceFrame = clipIn + (targetFrame - clipStart);

    Mlt::Profile& profile = pCore->getProjectProfile();
    Mlt::Producer freshProducer(profile, nullptr, sourceUrl.toUtf8().constData());
    if (!freshProducer.is_valid()) {
        m_app.logError("Failed to open source file: " + sourceUrl.toStdString());
        return 1;
    }

    const int width = profile.width();
    const int height = profile.height();

    QImage img = KThumb::getFrame(freshProducer, sourceFrame, width, height);
    if (img.isNull()) {
        m_app.logError("Failed to extract frame from clip " + std::to_string(m_clipId));
        return 1;
    }

    if (!img.save(outputPath)) {
        m_app.logError("Failed to save image: " + m_output);
        return 1;
    }

    const std::string posStr = cli::timecode::framesToTimecode(targetFrame, fps);
    m_app.log("Extracted frame at " + posStr + " from clip " + std::to_string(m_clipId)
              + " to " + m_output);
    return 0;
}
