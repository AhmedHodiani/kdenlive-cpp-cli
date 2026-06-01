#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsMoveCommand : public Command {
public:
    explicit ClipsMoveCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    std::string m_trackName;
    std::string m_position;
    bool m_noMirror = false;
    int m_snapToId = -1;
    int m_snapBeforeId = -1;
    double m_gap = 0.0;
};
