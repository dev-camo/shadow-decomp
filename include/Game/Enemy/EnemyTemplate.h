#ifndef GAME_ENEMY_ENEMYTEMPLATE_H
#define GAME_ENEMY_ENEMYTEMPLATE_H

#include "Game/Enemy/TEnemySetTask.h"

class SetAdapter;

/* Original RTTI name (e.g. EnemyTemplate<BkWingSmallBase, BkWingSmallAI>): joins an enemy body,
 * its AI and the task that runs it. Every instantiation's constructor points the shared
 * EnemyReferer at the enemy and makes the AI its control component. */
template <class Base, class AI> class EnemyTemplate : public Base, public AI, public TEnemySetTask {
  public:
    EnemyTemplate(Task *parent, SetAdapter *owner) : Base(), AI(), TEnemySetTask(parent, owner) {
        SetEnemy(this);
        this->m_control = this;
    }
    virtual ~EnemyTemplate() {}
    virtual SetAdapter *GetSetAdapter() {
        return TEnemySetTask::m_owner;
    }
};

#endif
