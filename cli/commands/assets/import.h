#pragma once

#include "../command.h"
#include "../../app.h"

class AssetsImportCommand : public Command {
public:
    explicit AssetsImportCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_importPath;
    std::string m_importName;
};
