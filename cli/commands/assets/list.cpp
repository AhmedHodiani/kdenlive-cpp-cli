#include "list.h"
#include "utils.h"
#include "../../utils/headless.h"
#include "../../utils/table_printer.h"

#include "bin/projectitemmodel.h"
#include "bin/projectclip.h"
#include "core.h"

#include <sstream>
#include <iomanip>

AssetsListCommand::AssetsListCommand(KdenliveApp& app) : m_app(app) {}

void AssetsListCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("list", "List all assets in the project bin");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_flag("--json", m_json, "Output in JSON format");
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli assets list project.kdenlive
  kdenlive-cpp-cli assets list project.kdenlive --json)");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int AssetsListCommand::execute()
{
    if (!m_app.init()) return 1;

    const QString filePath = QString::fromStdString(m_filePath);

    cli::headless::ProjectSession session;
    if (!session.open(filePath)) {
        m_app.logError("Failed to open project: " + m_filePath);
        return 1;
    }

    auto model = session.itemModel();
    const auto allIds = model->getAllClipIds();

    if (allIds.empty()) {
        m_app.log("No assets in project bin");
        return 0;
    }

    const double fps = pCore->getCurrentFps();

    if (m_json) {
        std::ostringstream out;
        out << "[\n";

        bool first = true;
        for (const auto& id : allIds) {
            auto clip = model->getClipByBinID(id);
            if (!clip) continue;

            if (!first) out << ",\n";
            first = false;

            const QSize size = clip->frameSize();

            out << "  {"
                << "\"name\": \"" << clip->clipName().toStdString() << "\", "
                << "\"path\": \"" << clip->url().toStdString() << "\", "
                << "\"duration\": \"" << cli::assets::formatDuration(clip->frameDuration(), fps) << "\", "
                << "\"width\": " << size.width() << ", "
                << "\"height\": " << size.height() << ", "
                << "\"fps\": " << clip->getOriginalFps() << ", "
                << "\"type\": \"" << cli::assets::clipTypeName(clip->clipType()) << "\", "
                << "\"status\": \"" << cli::assets::statusName(clip->clipStatus()) << "\""
                << "}";
        }

        out << (first ? "" : "\n") << "]\n";
        m_app.log(out.str());
    } else {
        cli::table::TablePrinter tp;
        tp.setColumns({"Name", "Duration", "Resolution", "FPS", "Type", "Status", "Path"});

        for (const auto& id : allIds) {
            auto clip = model->getClipByBinID(id);
            if (!clip) continue;

            std::string resStr = "-";
            const QSize size = clip->frameSize();
            if (size.width() > 0 && size.height() > 0) {
                resStr = std::to_string(size.width()) + "x" + std::to_string(size.height());
            }

            tp.addRow({
                clip->clipName().toStdString(),
                cli::assets::formatDuration(clip->frameDuration(), fps),
                resStr,
                std::to_string(static_cast<int>(clip->getOriginalFps())),
                cli::assets::clipTypeName(clip->clipType()),
                cli::assets::statusName(clip->clipStatus()),
                clip->url().toStdString()
            });
        }

        m_app.log(tp.render());
    }

    return 0;
}
