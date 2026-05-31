#pragma once

#include "../command.h"
#include "../../app.h"

class TrackAddCommand : public Command {
public:
    explicit TrackAddCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_trackName;
    std::string m_trackType;
};
