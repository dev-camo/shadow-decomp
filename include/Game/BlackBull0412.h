#ifndef GAME_BLACKBULL0412_H
#define GAME_BLACKBULL0412_H

#include "Game/BlackBullCtrlUnit.h"
#include "Game/BossRootTask.h"
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* BlackBull0412 (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget
 * type "BLACK_BULL_0412". It owns its variables, a BlackBull0412VarParam. */
class BlackBull0412 : public BossRootTask {
  public:
    BlackBull0412(Task *parent, UnkGadgetOwner_800C9CD0 *owner, bool flag)
        : BossRootTask(parent, owner, flag, &m_varParam) {}
    virtual ~BlackBull0412();
    virtual void Init();

    /* Creates the boss under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* 0x38 */ BlackBull0412VarParam m_varParam;
};
CHECK_SIZEOF(BlackBull0412, 0x1F0);

#endif
