#include "core/lifecycle.h"

namespace lk {

bool canTransition(ProjectStatus from, ProjectStatus to)
{
    if (from == ProjectStatus::Geplant) {
        return to == ProjectStatus::Aktiv || to == ProjectStatus::Abgebrochen;
    }
    if (from == ProjectStatus::Aktiv) {
        return to == ProjectStatus::Abgeschlossen || to == ProjectStatus::VorzeitigBeendet
            || to == ProjectStatus::Abgebrochen;
    }
    return false;
}

bool isTerminalStatus(ProjectStatus status)
{
    return status == ProjectStatus::Abgeschlossen || status == ProjectStatus::VorzeitigBeendet
        || status == ProjectStatus::Abgebrochen;
}

QList<Id> futureFixedBlockIds(const QList<Block> &blocks, Id projectId, const QDateTime &now)
{
    QList<Id> ids;
    for (const Block &block : blocks) {
        if (block.projectId == projectId && block.fixed && block.begin.isValid() && now.isValid()
            && block.begin > now) {
            ids.append(block.id);
        }
    }
    return ids;
}

}
