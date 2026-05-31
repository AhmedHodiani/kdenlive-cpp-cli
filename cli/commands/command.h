#pragma once

#include <cli11_wrapper.h>

class Command {
public:
    virtual ~Command() = default;
    virtual void registerCommand(CLI::App& app) = 0;
    virtual int execute() = 0;
};
