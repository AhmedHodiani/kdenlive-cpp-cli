#include "headless.h"
#include "core.h"
#include "project/projectmanager.h"
#include "timeline2/model/timelineitemmodel.hpp"
#include "bin/projectitemmodel.h"
#include "doc/kdenlivedoc.h"
#include "utils/timecode.h"

#include <QCoreApplication>
#include <QUrl>

namespace cli {
namespace headless {

bool openProject(const QString& filePath)
{
    pCore->initHeadless(QUrl::fromLocalFile(filePath));
    QCoreApplication::processEvents();
    return pCore->projectManager()->getTimeline() != nullptr;
}

bool saveProject(const QString& filePath)
{
    return pCore->projectManager()->testSaveFileAs(filePath);
}

void closeProject()
{
    pCore->projectManager()->closeCurrentDocument(false, false);
    QCoreApplication::processEvents();
}

// --- ProjectSession ---

ProjectSession::~ProjectSession()
{
    close();
}

bool ProjectSession::open(const QString& filePath)
{
    m_path = filePath;
    pCore->initHeadless(QUrl::fromLocalFile(filePath));
    QCoreApplication::processEvents();
    m_opened = true;
    if (!pCore->projectManager()->getTimeline()) {
        close();
        return false;
    }
    return true;
}

bool ProjectSession::save()
{
    return pCore->projectManager()->testSaveFileAs(m_path);
}

void ProjectSession::close()
{
    if (m_opened) {
        pCore->projectManager()->closeCurrentDocument(false, false);
        QCoreApplication::processEvents();
        m_opened = false;
    }
}

std::shared_ptr<TimelineItemModel> ProjectSession::timeline()
{
    return pCore->projectManager()->getTimeline();
}

std::shared_ptr<ProjectItemModel> ProjectSession::itemModel()
{
    return pCore->projectItemModel();
}

Timecode ProjectSession::timecode() const
{
    return pCore->timecode();
}

KdenliveDoc* ProjectSession::currentDoc() const
{
    return pCore->currentDoc();
}

} // namespace headless
} // namespace cli
