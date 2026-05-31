#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsEffectRemoveCommand : public Command {
public:
    explicit ClipsEffectRemoveCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    std::string m_effectId;
};
