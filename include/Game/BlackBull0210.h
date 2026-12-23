#ifndef GAME_BLACKBULL0210_H
#define GAME_BLACKBULL0210_H

#include "Game/BlackBull0210CtrlUnit.h"
#include "Game/BlackBullCtrlUnit.h"
#include "Game/BossRootTask.h"
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* BlackBull0210 (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget
 * type "BLACK_BULL_0210". It owns its variables, a BlackBull0210VarParam. */
class BlackBull0210 : public BossRootTask {
  public:
    BlackBull0210(Task *parent, UnkGadgetOwner_800C9CD0 *owner, bool flag)
        : BossRootTask(parent, owner, flag, &m_varParam) {}
    virtual ~BlackBull0210();
    virtual void Init();

    /* Creates the boss under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* 0x38 */ BlackBull0210VarParam m_varParam;
};
CHECK_SIZEOF(BlackBull0210, 0x1C8);

#endif
