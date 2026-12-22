/* EnemyWalker (class name from RTTI): abstract walking-enemy base extending EnemyWalkerCommon.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/EnemyWalker.h"

EnemyWalker::EnemyWalker(UnkEnemyKind kind) : EnemyWalkerCommon(kind) {
    m_enemy = this;
}

EnemyWalker::~EnemyWalker() {}
