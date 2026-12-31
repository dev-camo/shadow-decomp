/* EnemyWalker (class name from RTTI): abstract walking-enemy base extending EnemyWalkerCommon.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Enemy/EnemyWalker.h"

EnemyWalker::EnemyWalker(EnemyKind kind) : EnemyWalkerCommon(kind) {
    SetEnemy(this);
}

EnemyWalker::~EnemyWalker() {}
