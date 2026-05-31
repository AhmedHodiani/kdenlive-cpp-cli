#pragma once

#include <memory>
#include <string>

class QApplication;

class KdenliveApp {
public:
    KdenliveApp();
    ~KdenliveApp();

    bool init();
    void cleanup();
    void processEvents();

    bool verbose() const { return m_verbose; }
    bool quiet() const { return m_quiet; }
    void setVerbose(bool v) { m_verbose = v; }
    void setQuiet(bool q) { m_quiet = q; }

    void log(const std::string& msg) const;
    void logError(const std::string& msg) const;
    void logDebug(const std::string& msg) const;

    void setExitCode(int code) { m_exitCode = code; }
    int exitCode() const { return m_exitCode; }

private:
    bool m_verbose = false;
    bool m_quiet = false;
    bool m_initialized = false;
    int m_exitCode = 0;
};
