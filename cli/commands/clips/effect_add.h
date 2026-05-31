#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsEffectAddCommand : public Command {
public:
    explicit ClipsEffectAddCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    std::string m_effectId;
};
