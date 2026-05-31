#pragma once

#include "../command.h"
#include "../../app.h"

class CreateCommand : public Command {
public:
    explicit CreateCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_name;
    int m_videoTracks = 1;
    int m_audioTracks = 1;
    std::string m_outputDir;
    std::string m_profile;
};
