#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsRemoveCommand : public Command {
public:
    explicit ClipsRemoveCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
};
