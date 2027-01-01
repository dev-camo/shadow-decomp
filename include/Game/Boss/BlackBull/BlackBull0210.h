#ifndef GAME_BOSS_BLACKBULL_BLACKBULL0210_H
#define GAME_BOSS_BLACKBULL_BLACKBULL0210_H

#include "Game/Boss/BlackBull/BlackBull0210CtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBull.h"
#include "Game/Boss/BossRootTask.h"
#include "layout_check.h"

class SetAdapter;

/* BlackBull0210 (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget
 * type "BLACK_BULL_0210". It owns its variables, a BlackBull0210VarParam. */
class BlackBull0210 : public BossRootTask {
  public:
    BlackBull0210(Task *parent, SetAdapter *owner, bool startInWait)
        : BossRootTask(parent, owner, startInWait, &m_varParam) {}
    virtual ~BlackBull0210();
    virtual void Init();

    /* Registers the boss's resource file under RESOURCE_BOSS and fetches the boss stage's effect
     * launcher (name inferred). */
    static void Initialize();
    /* Removes RESOURCE_BOSS and releases the effect launcher (name inferred). */
    static void Finalize();
    /* Creates the boss under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);

    /* 0x38 */ BlackBull0210VarParam m_varParam;
};
CHECK_SIZEOF_GC(BlackBull0210, 0x1C8);
CHECK_SIZEOF_PS2(BlackBull0210, 0x230);

#endif
