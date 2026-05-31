#pragma once

#include "../command.h"
#include "../../app.h"

class TrackEffectSetCommand : public Command {
public:
    explicit TrackEffectSetCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_trackName;
    std::string m_effectId;
    std::string m_paramName;
    double m_value = 0;
};
