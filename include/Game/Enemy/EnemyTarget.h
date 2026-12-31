#ifndef GAME_ENEMY_ENEMYTARGET_H
#define GAME_ENEMY_ENEMYTARGET_H

#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Enemy;
class Target;
struct EnemyTargetDesc;

/* EnemyTarget owns up to two Target objects for one enemy. The constructor checks
 * the first two records from GetTargetDescs and skips negative node ids. The class
 * name comes from the RTTI of the shared pointer's counter. Member names are inferred. */
class EnemyTarget {
  public:
    /* The number of records to check, including empty slots. */
    static const int kTargetCount = 2;

    EnemyTarget(Enemy *enemy, const EnemyTargetDesc *descs);
    ~EnemyTarget();

    /* Creates the object in a shared pointer (name inferred; that it is a static member is
     * inferred too). */
    static boost::shared_ptr<EnemyTarget> Create(Enemy *enemy, const EnemyTargetDesc *descs);

    /* Updates each enabled target in the first m_count slots when the display
     * supplies a matrix for its node. */
    void UpdatePositions();
    /* Status::Enabled controls whether a target appears in the search list. */
    void Enable();
    void Disable();
    /* Returns m_targets[index], or an empty pointer when index is negative or not below m_count
     * (name inferred). */
    boost::shared_ptr<Target> GetTarget(int index);

    /* 0x00 */ Enemy *m_enemy;
    /* 0x04 */ const EnemyTargetDesc *m_descs;
    /* 0x08 */ boost::shared_ptr<Target> m_targets[kTargetCount];
    /* 0x18 */ int m_count; /* The number of objects created. */
};
CHECK_SIZEOF(EnemyTarget, 0x1C);

#endif
