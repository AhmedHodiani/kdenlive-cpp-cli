#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsAddCommand : public Command {
public:
    explicit ClipsAddCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_assetName;
    std::string m_trackName;
    std::string m_position;
    std::string m_inPoint;
    std::string m_outPoint;
    std::string m_name;
    bool m_audioOnly = false;
    bool m_videoOnly = false;
    int m_afterClipId = -1;
    int m_beforeClipId = -1;
    int m_alignClipId = -1;
};
