#pragma once

#include "command.h"
#include "../app.h"

class ClipsCommand : public Command {
public:
    explicit ClipsCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    int doAdd();
    int doRemove();
    int doList();

    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_assetName;
    std::string m_trackName;
    std::string m_position;
    std::string m_inPoint;
    std::string m_outPoint;
    bool m_audioOnly = false;
    bool m_videoOnly = false;
    int m_clipId = -1;
    bool m_json = false;
};
