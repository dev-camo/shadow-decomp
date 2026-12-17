#ifndef GAME_BLACKDOOM_H
#define GAME_BLACKDOOM_H

#include "Game/BlackDoomVarParam.h"
#include "Game/BossRootTask.h"
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* BlackDoom (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget type
 * "BLACK_DOOM". It owns its variables, a BlackDoomVarParam. */
class BlackDoom : public BossRootTask {
  public:
    BlackDoom(Task *parent, UnkGadgetOwner_800C9CD0 *owner, bool flag);
    virtual ~BlackDoom();
    virtual void Init();

    /* Creates the boss under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* 0x38 */ BlackDoomVarParam m_varParam;
};
CHECK_SIZEOF(BlackDoom, 0x2C0);

#endif
