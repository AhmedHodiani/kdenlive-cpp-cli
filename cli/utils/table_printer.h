#pragma once

#include <string>
#include <vector>
#include <cstddef>

namespace cli {
namespace table {

class TablePrinter {
public:
    TablePrinter() = default;

    void setColumns(const std::vector<std::string>& headers);
    void addRow(const std::vector<std::string>& cells);
    std::string render() const;

private:
    std::vector<std::string> m_headers;
    std::vector<int> m_minWidths;
    std::vector<std::vector<std::string>> m_rows;
};

} // namespace table
} // namespace cli
