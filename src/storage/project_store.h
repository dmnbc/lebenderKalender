#pragma once

#include "core/lifecycle.h"
#include "storage/storage.h"

namespace lk::storage {

class ProjectStore
{
public:
    explicit ProjectStore(Storage &storage);

    QList<Project> projects(bool *ok = nullptr);
    std::optional<Project> project(Id id, bool *ok = nullptr);
    Id createProject(const Project &project, bool *ok = nullptr);
    bool updateProject(const Project &project, bool *ok = nullptr);
    bool changeStatus(Id projectId, ProjectStatus target, const QDateTime &now, Project &updated);
    QString lastError() const;

private:
    bool fail(const QString &message);

    Storage &m_storage;
    QString m_lastError;
};

}
