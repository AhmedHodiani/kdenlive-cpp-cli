#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsCutCommand : public Command {
public:
    explicit ClipsCutCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    std::string m_position;
    std::string m_rightName;
};
