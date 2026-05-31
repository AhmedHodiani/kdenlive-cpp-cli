#include "effect_list.h"
#include "utils.h"
#include "../../utils/headless.h"
#include "../../utils/table_printer.h"

#include "effects/effectstack/model/effectstackmodel.hpp"
#include "effects/effectstack/model/effectitemmodel.hpp"
#include "effects/effectsrepository.hpp"
#include "timeline2/model/timelineitemmodel.hpp"

#include <sstream>

ClipsEffectListCommand::ClipsEffectListCommand(KdenliveApp& app) : m_app(app) {}

void ClipsEffectListCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("list", "List effects on a clip");
    cmd->add_option("file", m_filePath, "Path to .kdenlive project file")->required();
    cmd->add_option("id", m_clipId, "Clip ID")->required();
    cmd->add_flag("--json", m_json, "Output in JSON format");
    cmd->footer(std::string(R"(
Examples:
  kdenlive-cpp-cli clips effect list proj.kdenlive 3
  kdenlive-cpp-cli clips effect list proj.kdenlive 3 --json)") + cli::clips::CLIP_ID_LIFECYCLE);
    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ClipsEffectListCommand::execute()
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

    auto stack = timeline->getClipEffectStackModel(m_clipId);
    if (!stack) {
        m_app.logError("Failed to get effect stack for clip " + std::to_string(m_clipId));
        return 1;
    }

    // Collect enabled effect items
    struct EffectEntry {
        std::string id, name;
    };
    std::vector<EffectEntry> entries;
    int rowCount = stack->rowCount();
    for (int i = 0; i < rowCount; ++i) {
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
            m_app.log("No effects on clip " + std::to_string(m_clipId));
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
