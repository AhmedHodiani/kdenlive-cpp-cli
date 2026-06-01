#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsAlignCommand : public Command {
public:
    explicit ClipsAlignCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    std::string m_alignIn;
    std::string m_alignOut;
    std::string m_targetTimecode;
};
