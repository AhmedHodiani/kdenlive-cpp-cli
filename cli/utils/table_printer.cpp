#include "table_printer.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace cli {
namespace table {

void TablePrinter::setColumns(const std::vector<std::string>& headers)
{
    m_headers = headers;
    m_minWidths.assign(headers.size(), 0);
    for (size_t i = 0; i < headers.size(); ++i) {
        m_minWidths[i] = std::max(m_minWidths[i], static_cast<int>(headers[i].size()));
    }
}

void TablePrinter::addRow(const std::vector<std::string>& cells)
{
    if (cells.empty()) return;
    m_rows.push_back(cells);

    // Expand column widths
    if (m_minWidths.size() < cells.size()) {
        m_minWidths.resize(cells.size(), 0);
    }
    for (size_t i = 0; i < cells.size(); ++i) {
        m_minWidths[i] = std::max(m_minWidths[i], static_cast<int>(cells[i].size()));
    }
}

std::string TablePrinter::render() const
{
    std::ostringstream out;

    if (!m_headers.empty()) {
        for (size_t i = 0; i < m_headers.size(); ++i) {
            if (i > 0) out << "  ";
            out << std::left << std::setw(m_minWidths[i]) << m_headers[i];
        }
        out << "\n";
    }

    for (const auto& row : m_rows) {
        for (size_t i = 0; i < row.size(); ++i) {
            if (i > 0) out << "  ";
            out << std::left << std::setw(m_minWidths[i]) << row[i];
        }
        out << "\n";
    }

    return out.str();
}

} // namespace table
} // namespace cli
