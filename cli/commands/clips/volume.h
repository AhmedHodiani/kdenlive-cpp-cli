#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsVolumeCommand : public Command {
public:
    explicit ClipsVolumeCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    double m_db = 0;
};
