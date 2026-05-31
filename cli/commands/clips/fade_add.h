#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsFadeAddCommand : public Command {
public:
    explicit ClipsFadeAddCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    bool m_fadeIn = false;
    bool m_fadeOut = false;
    int m_duration = 0;
    bool m_audioFade = true;
    bool m_videoFade = false;
};
