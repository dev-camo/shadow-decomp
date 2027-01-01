#ifndef GAME_BOSS_EGGMECA_EGGMECA511_H
#define GAME_BOSS_EGGMECA_EGGMECA511_H

#include "Game/Boss/BossRootTask.h"
#include "Game/Boss/EggMeca/EggMecaVarParam.h"
#include "layout_check.h"

class SetAdapter;

/* EggMeca511 (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget type
 * "EGG_MECA_0511". It owns its variables, an EggMecaVarParam. */
class EggMeca511 : public BossRootTask {
  public:
    EggMeca511(Task *parent, SetAdapter *owner, bool startInWait);
    virtual ~EggMeca511();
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
CHECK_SIZEOF_GC(EggMeca511, 0x288);
CHECK_SIZEOF_PS2(EggMeca511, 0x2F0);

#endif
