#pragma once

#include "../command.h"
#include "../../app.h"

class TrackEffectListCommand : public Command {
public:
    explicit TrackEffectListCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_trackName;
    bool m_json = false;
};
