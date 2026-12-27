#pragma once

#include "core/types.h"

namespace lk {

bool canTransition(ProjectStatus from, ProjectStatus to);
bool isTerminalStatus(ProjectStatus status);
QList<Id> futureFixedBlockIds(const QList<Block> &blocks, Id projectId, const QDateTime &now);

}
