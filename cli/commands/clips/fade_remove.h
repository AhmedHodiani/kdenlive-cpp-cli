#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsFadeRemoveCommand : public Command {
public:
    explicit ClipsFadeRemoveCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    bool m_fadeIn = false;
    bool m_fadeOut = false;
};
