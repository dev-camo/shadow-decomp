#ifndef GAME_BOSS_HEAVYDOG_HEAVYDOG0410_H
#define GAME_BOSS_HEAVYDOG_HEAVYDOG0410_H

#include "Game/Boss/BossRootTask.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "layout_check.h"

class SetAdapter;

/* HeavyDog0410 (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget
 * type "HEAVY_DOG_0410". It owns its variables, a HeavyDog0410VarParam. */
class HeavyDog0410 : public BossRootTask {
  public:
    HeavyDog0410(Task *parent, SetAdapter *owner, bool startInWait)
        : BossRootTask(parent, owner, startInWait, &m_varParam) {}
    virtual ~HeavyDog0410();
    virtual void Init();

    /* Registers the boss's resource file under RESOURCE_BOSS and fetches the boss stage's effect
     * launcher (name inferred). */
    static void Initialize();
    /* Removes RESOURCE_BOSS and releases the effect launcher (name inferred). */
    static void Finalize();
    /* Creates the boss under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);

    /* 0x38 */ HeavyDog0410VarParam m_varParam;
};
CHECK_SIZEOF_GC(HeavyDog0410, 0x238);
CHECK_SIZEOF_PS2(HeavyDog0410, 0x2A0);

#endif
