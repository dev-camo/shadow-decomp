#ifndef GAME_BOSS_EGGMECA_EGGMECA310_H
#define GAME_BOSS_EGGMECA_EGGMECA310_H

#include "Game/Boss/BossRootTask.h"
#include "Game/Boss/EggMeca/EggMecaVarParam.h"
#include "layout_check.h"

class SetAdapter;

/* EggMeca310 (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget type
 * "EGG_MECA_0310". It owns its variables, an EggMecaVarParam. */
class EggMeca310 : public BossRootTask {
  public:
    EggMeca310(Task *parent, SetAdapter *owner, bool startInWait);
    virtual ~EggMeca310();
    virtual void Init();

    /* Registers the boss's resource file under RESOURCE_BOSS and fetches the boss stage's effect
     * launcher (name inferred). */
    static void Initialize();
    /* Removes RESOURCE_BOSS and releases the effect launcher (name inferred). */
    static void Finalize();
    /* Creates the boss under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);

    /* 0x38 */ EggMecaVarParam m_varParam;
};
CHECK_SIZEOF_GC(EggMeca310, 0x288);
CHECK_SIZEOF_PS2(EggMeca310, 0x2F0);

#endif
