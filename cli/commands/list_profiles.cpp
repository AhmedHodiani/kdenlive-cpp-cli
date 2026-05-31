#include "list_profiles.h"

#include "profiles/profilerepository.hpp"

#include <QString>
#include <sstream>
#include <iomanip>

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

    if (m_json) {
        std::ostringstream out;
        out << "[\n";

        bool first = true;
        for (const auto& p : profiles) {
            const QString searchTerm = QString::fromStdString(m_search);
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

    size_t maxDesc = 0;
    for (const auto& p : profiles) {
        maxDesc = std::max(maxDesc, static_cast<size_t>(p.first.length()));
    }

    int count = 0;
    for (const auto& p : profiles) {
        const QString searchTerm = QString::fromStdString(m_search);
        if (!searchTerm.isEmpty()) {
            if (!p.first.contains(searchTerm, Qt::CaseInsensitive) &&
                !p.second.contains(searchTerm, Qt::CaseInsensitive)) {
                continue;
            }
        }
        std::ostringstream line;
        line << std::left << std::setw(static_cast<int>(maxDesc + 2))
             << p.first.toStdString()
             << p.second.toStdString();
        m_app.log(line.str());
        ++count;
    }

    if (count == 0) {
        m_app.log("No profiles found" +
                  (m_search.empty() ? std::string{} : (" matching \"" + m_search + "\"")));
    }

    return 0;
}
