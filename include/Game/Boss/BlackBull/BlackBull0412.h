#ifndef GAME_BOSS_BLACKBULL_BLACKBULL0412_H
#define GAME_BOSS_BLACKBULL_BLACKBULL0412_H

#include "Game/Boss/BlackBull/BlackBull.h"
#include "Game/Boss/BossRootTask.h"
#include "layout_check.h"

class SetAdapter;

/* BlackBull0412 (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget
 * type "BLACK_BULL_0412". It owns its variables, a BlackBull0412VarParam. */
class BlackBull0412 : public BossRootTask {
  public:
    BlackBull0412(Task *parent, SetAdapter *owner, bool startInWait)
        : BossRootTask(parent, owner, startInWait, &m_varParam) {}
    virtual ~BlackBull0412();
    virtual void Init();

    /* Registers the boss's resource file under RESOURCE_BOSS and fetches the boss stage's effect
     * launcher (name inferred). */
    static void Initialize();
    /* Removes RESOURCE_BOSS and releases the effect launcher (name inferred). */
    static void Finalize();
    /* Creates the boss under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);

    /* 0x38 */ BlackBull0412VarParam m_varParam;
};
CHECK_SIZEOF_GC(BlackBull0412, 0x1F0);
CHECK_SIZEOF_PS2(BlackBull0412, 0x260);

#endif
