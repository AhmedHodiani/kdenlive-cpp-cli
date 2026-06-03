#pragma once

#include "../command.h"
#include "../../app.h"

class ClipsRenameCommand : public Command {
public:
    explicit ClipsRenameCommand(KdenliveApp& app);
    void registerCommand(CLI::App& app) override;
    int execute() override;

private:
    KdenliveApp& m_app;
    std::string m_filePath;
    int m_clipId = -1;
    std::string m_newName;
};
