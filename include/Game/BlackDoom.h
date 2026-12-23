#ifndef GAME_BLACKDOOM_H
#define GAME_BLACKDOOM_H

#include "Game/BlackDoomVarParam.h"
#include "Game/BossRootTask.h"
#include "layout_check.h"

class SetAdapter;

/* BlackDoom (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget type
 * "BLACK_DOOM". It owns its variables, a BlackDoomVarParam. */
class BlackDoom : public BossRootTask {
  public:
    BlackDoom(Task *parent, SetAdapter *owner, bool flag);
    virtual ~BlackDoom();
    virtual void Init();

    /* Creates the boss under task root 14 (name inferred). */
    static void Create(SetAdapter *owner);

    /* 0x38 */ BlackDoomVarParam m_varParam;
};
CHECK_SIZEOF(BlackDoom, 0x2C0);

#endif
