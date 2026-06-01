#include "app.h"
#include "core.h"
#include "mltconnection.h"
#include "bin/projectitemmodel.h"

#include <QApplication>
#include <cstdio>
#include <iostream>
#include <mlt++/MltFactory.h>
#include <mlt++/MltRepository.h>

KdenliveApp::KdenliveApp() = default;

KdenliveApp::~KdenliveApp()
{
    cleanup();
}

bool KdenliveApp::init()
{
    if (m_initialized) return true;

    freopen("/dev/null", "w", stderr);

    QHashSeed::setDeterministicGlobalSeed();
    qputenv("MLT_REPOSITORY_DENY", "libmltqt:libmltglaxnimate:libmltmovit:libmltrtaudio");

    std::unique_ptr<Mlt::Repository> repo(Mlt::Factory::init(nullptr));
    if (!Core::build(LinuxPackageType::Unknown, true)) {
        logError("Failed to initialize Kdenlive Core");
        return false;
    }
    MltConnection::construct(QString());
    pCore->projectItemModel()->buildPlaylist(QUuid());

    m_initialized = true;
    return true;
}

void KdenliveApp::cleanup()
{
    if (!m_initialized) return;
    pCore->projectItemModel()->clean();
    pCore->cleanup();
    m_initialized = false;
}

void KdenliveApp::processEvents()
{
    if (QCoreApplication::instance()) {
        QCoreApplication::processEvents();
    }
}

void KdenliveApp::log(const std::string& msg) const
{
    if (!m_quiet) {
        std::cout << msg << std::endl;
    }
}

void KdenliveApp::logError(const std::string& msg) const
{
    std::cout << "Error: " << msg << std::endl;
}

void KdenliveApp::logDebug(const std::string& msg) const
{
    if (m_verbose) {
        std::cout << "[debug] " << msg << std::endl;
    }
}
