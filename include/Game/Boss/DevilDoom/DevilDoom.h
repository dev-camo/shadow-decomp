#ifndef GAME_BOSS_DEVILDOOM_DEVILDOOM_H
#define GAME_BOSS_DEVILDOOM_DEVILDOOM_H

#include "Game/Boss/BossRootTask.h"
#include "Game/Boss/DevilDoom/DevilDoomVarParam.h"
#include "layout_check.h"

class SetAdapter;

/* DevilDoom (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget type
 * "DEVIL_DOOM". It owns its variables, a DevilDoomVarParam. */
class DevilDoom : public BossRootTask {
  public:
    DevilDoom(Task *parent, SetAdapter *owner, bool startInWait);
    virtual ~DevilDoom();
    virtual void Init();

    /* Registers the boss's resource file under RESOURCE_BOSS and fetches the boss stage's effect
     * launcher (name inferred). */
    static void Initialize();
    /* Removes RESOURCE_BOSS and releases the effect launcher (name inferred). */
    static void Finalize();
    /* Creates the boss under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);

    /* 0x38 */ DevilDoomVarParam m_varParam;
};
CHECK_SIZEOF_GC(DevilDoom, 0x670);
CHECK_SIZEOF_PS2(DevilDoom, 0x8A0);

#endif
