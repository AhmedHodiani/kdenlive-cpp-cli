#pragma once

#include "../command.h"
#include "../../app.h"

class AssetsListCommand : public Command {
public:
    explicit AssetsListCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    bool m_json = false;
};
