#include "headless.h"
#include "core.h"
#include "project/projectmanager.h"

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

} // namespace headless
} // namespace cli
