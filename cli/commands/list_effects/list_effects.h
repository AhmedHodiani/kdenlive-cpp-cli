#pragma once

#include "../command.h"
#include "../../app.h"

class ListEffectsCommand : public Command {
public:
    explicit ListEffectsCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_search;
    bool m_json = false;
    bool m_audioOnly = false;
};
