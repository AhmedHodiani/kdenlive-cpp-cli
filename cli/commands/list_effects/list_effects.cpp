#include "list_effects.h"
#include "../../utils/table_printer.h"

#include "effects/effectsrepository.hpp"

#include <QString>
#include <sstream>

ListEffectsCommand::ListEffectsCommand(KdenliveApp& app) : m_app(app) {}

void ListEffectsCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("list-effects", "List all available effects");
    cmd->add_option("--search", m_search, "Filter effects by substring");
    cmd->add_flag("--json", m_json, "Output in JSON format");
    cmd->add_flag("--audio-only", m_audioOnly, "Show only audio effects");

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli list-effects
  kdenlive-cpp-cli list-effects --search "fade"
  kdenlive-cpp-cli list-effects --audio-only
  kdenlive-cpp-cli list-effects --json)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ListEffectsCommand::execute()
{
    if (!m_app.init()) return 1;

    auto& repo = EffectsRepository::get();
    const auto names = repo->getNames();
    const QString searchTerm = QString::fromStdString(m_search);

    if (m_json) {
        std::ostringstream out;
        out << "[\n";
        bool first = true;
        for (const auto& p : names) {
            if (!searchTerm.isEmpty()) {
                if (!p.first.contains(searchTerm, Qt::CaseInsensitive) &&
                    !p.second.contains(searchTerm, Qt::CaseInsensitive)) {
                    continue;
                }
            }
            if (m_audioOnly && !repo->isAudioEffect(p.first)) continue;

            if (!first) out << ",\n";
            first = false;

            const QString desc = repo->getDescription(p.first);
            out << "  {"
                << "\"id\": \"" << p.first.toStdString() << "\", "
                << "\"name\": \"" << p.second.toStdString() << "\", "
                << "\"audio\": " << (repo->isAudioEffect(p.first) ? "true" : "false");
            if (!desc.isEmpty()) {
                out << ", \"description\": \"" << desc.toStdString() << "\"";
            }
            out << "}";
        }
        out << (first ? "" : "\n") << "]\n";
        m_app.log(out.str());
        return 0;
    }

    int count = 0;
    cli::table::TablePrinter tp;
    tp.setColumns({"ID", "Name", "Audio", "Description"});

    for (const auto& p : names) {
        if (!searchTerm.isEmpty()) {
            if (!p.first.contains(searchTerm, Qt::CaseInsensitive) &&
                !p.second.contains(searchTerm, Qt::CaseInsensitive)) {
                continue;
            }
        }
        if (m_audioOnly && !repo->isAudioEffect(p.first)) continue;

        const QString desc = repo->getDescription(p.first);
        tp.addRow({
            p.first.toStdString(),
            p.second.toStdString(),
            repo->isAudioEffect(p.first) ? "yes" : "no",
            desc.toStdString()
        });
        ++count;
    }

    if (count > 0) {
        m_app.log(tp.render());
    } else {
        m_app.log("No effects found" +
                  (m_search.empty() ? std::string{} : (" matching \"" + m_search + "\"")));
    }

    return 0;
}
