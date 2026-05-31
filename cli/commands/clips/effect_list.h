#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsEffectListCommand : public Command {
public:
    explicit ClipsEffectListCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    bool m_json = false;
};
