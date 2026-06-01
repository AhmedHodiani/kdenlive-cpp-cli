#pragma once

#include "../command.h"
#include "../../app.h"

class KdenliveApp;

class ClipsExtractImageCommand : public Command {
public:
    explicit ClipsExtractImageCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    std::string m_position;
    bool m_last = false;
    std::string m_output;
};
