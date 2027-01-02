/* EnemyTarget (class name from the RTTI name strings of its shared pointer's counter): the Target
 * objects of an enemy. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/EnemyTarget.h"
#include "Game/Common/CharInfo.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

boost::shared_ptr<EnemyTarget> EnemyTarget::Create(Enemy *enemy, const EnemyTargetDesc *descs) {
    /* The original builds a temporary, copies it to a second object and copies that to the
     * result, so the result is returned through a copy-initialised local. */
    boost::shared_ptr<EnemyTarget> target =
        boost::shared_ptr<EnemyTarget>(new EnemyTarget(enemy, descs));

    return target;
}

EnemyTarget::EnemyTarget(Enemy *enemy, const EnemyTargetDesc *descs)
    : m_enemy(enemy), m_descs(descs), m_count(0) {
    /* Add the enemy group's bit to the target flags. Keep the case order of the original
     * code. Numeric order reverses the placement of the Black Arms and Eggman cases. */
    unsigned int flags = 0;

    switch (m_enemy->m_parameter->GetGroup()) {
    case ENEMY_GROUP_GUN:
        flags |= Target::Status::GroupGun;
        break;
    case ENEMY_GROUP_BK:
        flags |= Target::Status::GroupBk;
        break;
    case ENEMY_GROUP_EGG:
        flags |= Target::Status::GroupEgg;
        break;
    }

    /* An object keeps its record's index, and m_count counts the objects created. */
    for (int i = 0; i < kTargetCount; i++) {
        if (m_descs[i].nodeId >= 0) {
            m_targets[i] = Target::Create(boost::weak_ptr<CharInfo>(m_enemy->GetCharInfo()),
                                          flags | m_descs[i].flags);
            m_targets[i]->SetFlags(Target::Status::Enabled);
            m_count++;
        }
    }

    /* The USA versions (GUPE8P and SLUS-21261) have no call here, the others end the constructor
     * with this one. */
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    UpdatePositions();
#endif
}

EnemyTarget::~EnemyTarget() {
    /* Resets the slots from m_count - 1 down to 0, before the array's destructors run. */
    for (int i = m_count - 1; i >= 0; i--) {
        m_targets[i].reset();
    }
}

void EnemyTarget::UpdatePositions() {
    for (int i = 0; i < m_count; i++) {
        boost::shared_ptr<Target> target = m_targets[i];

        if (target && target->IsEnabled()) {
            Matrix34 *matrix = m_enemy->m_display->GetNodeMatrix(m_descs[i].nodeId);

            if (matrix) {
                target->SetPosition(GetTranslation(matrix));
            }
        }
    }
}

void EnemyTarget::Enable() {
    for (int i = 0; i < m_count; i++) {
        if (m_targets[i]) {
            m_targets[i]->SetFlags(Target::Status::Enabled);
        }
    }
}

void EnemyTarget::Disable() {
    for (int i = 0; i < m_count; i++) {
        if (m_targets[i]) {
            m_targets[i]->ClearFlags(Target::Status::Enabled);
        }
    }
}

boost::shared_ptr<Target> EnemyTarget::GetTarget(int index) {
    if (index >= 0 && index < m_count) {
        return m_targets[index];
    }

    return boost::shared_ptr<Target>();
}
