#include "effect_list.h"
#include "../../utils/headless.h"
#include "../../utils/track.h"
#include "../../utils/table_printer.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "effects/effectstack/model/effectitemmodel.hpp"
#include "effects/effectsrepository.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

#include <sstream>

TrackEffectListCommand::TrackEffectListCommand(KdenliveApp& app) : m_app(app) {}

void TrackEffectListCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("list", "List effects on a track");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("track", m_trackName, "Track name")->required();
    cmd->add_flag("--json", m_json, "Output in JSON format");
    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli track effect list proj.kdenlive "Audio Brave Red Lion"
  kdenlive-cpp-cli track effect list proj.kdenlive "Audio Brave Red Lion" --json)");
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int TrackEffectListCommand::execute()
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

    int trackId = cli::track::findTrackIdByName(timeline, QString::fromStdString(m_trackName));
    if (trackId < 0) {
        m_app.logError("Track not found: \"" + m_trackName + "\"");
        return 1;
    }

    auto stack = timeline->getTrackEffectStackModel(trackId);
    if (!stack) {
        m_app.logError("Failed to get effect stack for track \"" + m_trackName + "\"");
        return 1;
    }

    struct EffectEntry {
        std::string id, name;
    };
    std::vector<EffectEntry> entries;
    int rc = stack->rowCount();
    for (int i = 0; i < rc; ++i) {
        auto item = stack->getEffectStackRow(i);
        if (!item) continue;
        auto effect = std::dynamic_pointer_cast<EffectItemModel>(item);
        if (!effect) continue;
        auto& filter = effect->filter();
        if (!filter.is_valid()) continue;
        if (filter.get_int("disable") == 1) continue;

        QString eid = effect->getAssetId();
        QString ename = EffectsRepository::get()->getName(eid);
        entries.push_back({eid.toStdString(), ename.toStdString()});
    }

    if (m_json) {
        std::ostringstream out;
        out << "[\n";
        bool first = true;
        for (auto& e : entries) {
            if (!first) out << ",\n";
            first = false;
            out << "  {\"id\": \"" << e.id << "\", \"name\": \"" << e.name << "\"}";
        }
        out << (first ? "" : "\n") << "]\n";
        m_app.log(out.str());
    } else {
        if (entries.empty()) {
            m_app.log("No effects on track \"" + m_trackName + "\"");
        } else {
            cli::table::TablePrinter tp;
            tp.setColumns({"ID", "Name"});
            for (auto& e : entries) {
                tp.addRow({e.id, e.name});
            }
            m_app.log(tp.render());
        }
    }

    return 0;
}
