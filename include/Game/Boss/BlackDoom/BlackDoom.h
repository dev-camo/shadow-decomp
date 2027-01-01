#ifndef GAME_BOSS_BLACKDOOM_BLACKDOOM_H
#define GAME_BOSS_BLACKDOOM_BLACKDOOM_H

#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
#include "Game/Boss/BossRootTask.h"
#include "layout_check.h"

class SetAdapter;

/* BlackDoom (class name from RTTI; bases BossRootTask and Task): the boss task of the gadget type
 * "BLACK_DOOM". It owns its variables, a BlackDoomVarParam. */
class BlackDoom : public BossRootTask {
  public:
    BlackDoom(Task *parent, SetAdapter *owner, bool startInWait);
    virtual ~BlackDoom();
    virtual void Init();

    /* Registers the boss's resource file under RESOURCE_BOSS and fetches the boss stage's effect
     * launcher (name inferred). */
    static void Initialize();
    /* Removes RESOURCE_BOSS and releases the effect launcher (name inferred). */
    static void Finalize();
    /* Creates the boss under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);

    /* 0x38 */ BlackDoomVarParam m_varParam;
};
CHECK_SIZEOF_GC(BlackDoom, 0x2C0);
CHECK_SIZEOF_PS2(BlackDoom, 0x410);

#endif
