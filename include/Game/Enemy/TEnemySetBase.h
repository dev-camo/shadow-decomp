#ifndef GAME_ENEMY_TENEMYSETBASE_H
#define GAME_ENEMY_TENEMYSETBASE_H

#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyReferer.h"
#include "Game/System/TBlockManage.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* Original RTTI name. Replaces the first nine EnemySetFunc slots and adds the virtual destructor
 * (0x30). */
class TEnemySetBase : public virtual EnemyReferer, public EnemySetFunc {
  public:
    /* The PS2 release (SLUS-21261, 0x47D724) reads a byte here. GameCube and the North
     * American Xbox release (0xCC040) compare a signed word with 3. Enum and names inferred. */
    enum State {
        STATE_WAIT_RESOURCES = 1,
        STATE_WAIT_BLOCK,
        STATE_WAIT_APPEARANCE, // Setup is complete, but the enemy may still be hidden.
        STATE_ACTIVE
    };

    TEnemySetBase();

    // Slots 0x08, 0x0C, 0x10 and 0x28 are defined in the class: the DOL keeps the EggPawn file's
    // copies (0x8017B538-0x8017B554, USA), among that file's copies for EggPawn's vtable.
    virtual bool IsFinishRequested() {
        return m_finishRequested;
    }
    virtual bool IsDeactivated() {
        return m_deactivated;
    }
    virtual void RequestFinish() {
        m_finishRequested = true;
    }
    virtual void DeactivateAndKeepState();
    virtual void DeactivateUntilOutOfRange();
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    virtual void UpdateSet(float dt);
    virtual bool IsSetupComplete() {
        return m_state >= STATE_WAIT_APPEARANCE;
    }
    virtual ~TEnemySetBase();

    void SetupPlacement(SetAdapter *owner);

    /* 0x08 */ State m_state;
    /* 0x0C */ boost::shared_ptr<TBlockManage::forBlockCheck> m_blockCheck;
    /* 0x14 */ bool m_finishRequested;
    /* 0x15 */ bool m_deactivated;
};
CHECK_OFFSETOF(TEnemySetBase, m_state, 0x8);
CHECK_OFFSETOF(TEnemySetBase, m_finishRequested, 0x14);
CHECK_OFFSETOF(TEnemySetBase, m_deactivated, 0x15);
CHECK_SIZEOF(TEnemySetBase, 0x1C);

#endif
