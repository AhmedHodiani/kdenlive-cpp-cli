#pragma once

#include <QString>
#include <memory>

class TimelineItemModel;
class ProjectItemModel;
class Timecode;
class KdenliveDoc;

namespace cli {
namespace headless {

bool openProject(const QString& filePath);
bool saveProject(const QString& filePath);
void closeProject();

class ProjectSession {
public:
    ProjectSession() = default;
    ~ProjectSession();
    ProjectSession(const ProjectSession&) = delete;
    ProjectSession& operator=(const ProjectSession&) = delete;

    bool open(const QString& filePath);
    bool save();
    void close();

    // Accessors (only valid after successful open())
    std::shared_ptr<TimelineItemModel> timeline();
    std::shared_ptr<ProjectItemModel> itemModel();
    Timecode timecode() const;
    KdenliveDoc* currentDoc() const;

private:
    bool m_opened = false;
    QString m_path;
};

} // namespace headless
} // namespace cli
