#pragma once

#include "../command.h"
#include "../../app.h"

class TrackEffectRemoveCommand : public Command {
public:
    explicit TrackEffectRemoveCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_trackName;
    std::string m_effectId;
};
