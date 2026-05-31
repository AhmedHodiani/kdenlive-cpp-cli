#pragma once

#include "command.h"
#include "../app.h"

class AssetsCommand : public Command {
public:
    explicit AssetsCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    int doImport();
    int doRemove();
    int doList();

    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_importPath;
    std::string m_importName;
    std::string m_removeName;
    bool m_json = false;
};
