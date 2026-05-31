#pragma once

#include "../command.h"
#include "../../app.h"

class ListProfilesCommand : public Command {
public:
    explicit ListProfilesCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_search;
    bool m_json = false;
};
