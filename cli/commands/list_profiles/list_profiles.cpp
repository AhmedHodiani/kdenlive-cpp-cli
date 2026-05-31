#include "list_profiles.h"
#include "../../utils/table_printer.h"

#include "profiles/profilerepository.hpp"

#include <QString>
#include <sstream>

ListProfilesCommand::ListProfilesCommand(KdenliveApp& app) : m_app(app) {}

void ListProfilesCommand::registerCommand(CLI::App& app)
{
    auto* cmd = app.add_subcommand("list-profiles", "List all available project profiles");
    cmd->add_option("--search", m_search, "Filter profiles by name or path substring");
    cmd->add_flag("--json", m_json, "Output in JSON format");

    cmd->footer(R"(
Examples:
  kdenlive-cpp-cli list-profiles
  kdenlive-cpp-cli list-profiles --search "1080"
  kdenlive-cpp-cli list-profiles --search "dv" --json)");

    cmd->callback([this]() { m_app.setExitCode(execute()); });
}

int ListProfilesCommand::execute()
{
    if (!m_app.init()) return 1;

    const auto profiles = ProfileRepository::get()->getAllProfiles();
    const QString searchTerm = QString::fromStdString(m_search);

    if (m_json) {
        std::ostringstream out;
        out << "[\n";

        bool first = true;
        for (const auto& p : profiles) {
            if (!searchTerm.isEmpty()) {
                if (!p.first.contains(searchTerm, Qt::CaseInsensitive) &&
                    !p.second.contains(searchTerm, Qt::CaseInsensitive)) {
                    continue;
                }
            }
            if (!first) out << ",\n";
            first = false;
            out << "  {"
                << "\"description\": \"" << p.first.toStdString() << "\", "
                << "\"path\": \"" << p.second.toStdString() << "\""
                << "}";
        }

        out << (first ? "" : "\n") << "]\n";
        m_app.log(out.str());
        return 0;
    }

    int count = 0;
    cli::table::TablePrinter tp;
    tp.setColumns({"Description", "Path"});

    for (const auto& p : profiles) {
        if (!searchTerm.isEmpty()) {
            if (!p.first.contains(searchTerm, Qt::CaseInsensitive) &&
                !p.second.contains(searchTerm, Qt::CaseInsensitive)) {
                continue;
            }
        }
        tp.addRow({p.first.toStdString(), p.second.toStdString()});
        ++count;
    }

    if (count > 0) {
        m_app.log(tp.render());
    } else {
        m_app.log("No profiles found" +
                  (m_search.empty() ? std::string{} : (" matching \"" + m_search + "\"")));
    }

    return 0;
}
