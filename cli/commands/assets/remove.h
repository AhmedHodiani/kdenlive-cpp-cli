#pragma once

#include "../command.h"
#include "../../app.h"

class AssetsRemoveCommand : public Command {
public:
    explicit AssetsRemoveCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_removeName;
};
