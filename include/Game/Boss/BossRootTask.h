#ifndef GAME_BOSS_BOSSROOTTASK_H
#define GAME_BOSS_BOSSROOTTASK_H

#include "Game/Effect/EffectLaunchInfoUSA.h"
#include "Game/System/Task.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct BossVarParam;
class SetAdapter;

/* BossRootTask (class name from RTTI, with Task as its only base): the task of a boss. Like a
 * Gadget it registers with a SetAdapter; it also keeps a pointer to the boss's variables, which the
 * derived class owns. The layout comes from its constructor (0x8027E028). */
class BossRootTask : public Task {
  public:
    /* Stores owner in m_owner and registers the task with it (SetAdapter::AttachTask) only when
     * owner is not null; when it is null, the constructor does not write m_owner. */
    BossRootTask(Task *parent, SetAdapter *owner, bool startInWait, BossVarParam *varParam);
    /* When m_owner is not null, releases the task from it (SetAdapter::DetachTask) and clears
     * m_owner. */
    virtual ~BossRootTask();
    /* Until m_initialized is set, it waits for ResourceManager::GetLoadState to give LOAD_FINISHED
     * for resource key RESOURCE_BOSS (the key under which the recovered boss files register their
     * .one file) and, tested only then, for the running stage action to be StageAction::Play; it
     * then calls Init and goes on in the same call. With an owner, it requests mode 2 when the
     * current mode is 1 (m_nextMode and m_mode of the variables, see BossVarParam.h) and
     * finishes the task when SetAdapter::MustFinish is true. Its branch for SetAdapter::IsEditing
     * being true never runs, because SetAdapter::IsEditing returns false unconditionally in this
     * build (see Gadget.h), so Update never calls ReadOwner. */
    virtual void Update(float dt);
    /* Sets up the boss once its resources are loaded (name inferred). */
    virtual void Init() = 0;

    /* Copies the owner's position and rotation into the character info of the variables
     * (SetAdapter::GetPosition, SetAdapter::GetRotation) and passes each of the three angles
     * through NormalizeAngle (name inferred). It does not test m_owner. Update's call to it is in
     * the branch that never runs; the Init of each recovered boss file calls it without a test. */
    void ReadOwner();

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

    /* 0x28 */ SetAdapter *m_owner;
    /* 0x2C */ BossVarParam *m_param;
    /* 0x30 */ bool m_initialized; /* name inferred */
    /* Copied from the constructor's startInWait (name inferred); derived bosses' Init starts in
     * MODE_WAIT when set (and sets m_battleActive = 1 in EggMeca310, EggMeca411 and EggMeca511)
     * and in MODE_START otherwise. All nine recovered Create hooks pass false. */
    /* 0x31 */ bool m_startInWait;
};
CHECK_SIZEOF(BossRootTask, 0x38);

/* The effect launcher shared by the boss tasks (name and behaviour inferred): the BossRootTask file
 * constructs it at startup, every boss's load hook sets it from
 * GetEffectLauncher(EFFECT_LAUNCHER_BOSS), and its Init copies it into
 * BossVarParam::m_effectLaunchInfo. */
extern boost::shared_ptr<SonicteamUSA::System::Effect::EffectLaunchInfoUSA> g_bossEffectLaunchInfo;

#endif
