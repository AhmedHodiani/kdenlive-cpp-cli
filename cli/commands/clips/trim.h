#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsTrimCommand : public Command {
public:
    explicit ClipsTrimCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    std::string m_inPoint;
    std::string m_outPoint;
    int m_matchId = -1;
    std::string m_extendTo;
    int m_snapOutId = -1;
};
