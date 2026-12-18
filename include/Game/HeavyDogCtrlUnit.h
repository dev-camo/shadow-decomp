#ifndef GAME_HEAVYDOGCTRLUNIT_H
#define GAME_HEAVYDOGCTRLUNIT_H

#include "Game/AttackCallbackContainer.h"
#include "Game/BossCtrlUnit.h"
#include "Game/EffectElement.h"
#include "Game/HeavyDogVarParam.h"
#include "Game/MotionCallbackContainer.h"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RwFrame;
struct _stMtnCallbackParam;
namespace Vibration {
class RequestHandle;
}

/* The control units of the Heavy Dog bosses (class names and bases from RTTI; see BossCtrlUnit.h).
 * They are defined at 0x802498AC-0x8024E104 apart from the constructors marked inline, whose
 * copies the linker keeps from the HEAVY_DOG_0410 unit. Only the classes that the HEAVY_DOG_0410
 * and HEAVY_DOG_0510 boss tasks and mode units create, and their bases, are declared. Each
 * declares its destructor and, where its vtable shows an override, Update;
 * HeavyDogCtrlUnit_AttackCallbackCanopy and HeavyDogCtrlUnit_AttackCallbackBody also declare their
 * overrides of container slots 0 and 2, and HeavyDogCtrlUnit_Barrier its override of slot 0.
 * Other overrides and further virtual functions are not declared yet. The parameter types are
 * inferred from the callers, which pass their HeavyDog0410VarParam or HeavyDog0510VarParam, and
 * the parameter names (index, arg, resourceIndex, position) are inferred. Regions marked unknown
 * are set up by the out-of-line constructors and not mapped yet. */

class HeavyDogCtrlUnit : public virtual BossCtrlUnit {
  public:
    HeavyDogCtrlUnit(HeavyDogVarParam *param);
    virtual ~HeavyDogCtrlUnit();

    /* 0x08 */ HeavyDogVarParam *m_heavyDogParam;
};
CHECK_SIZEOF(HeavyDogCtrlUnit, 0x1C);

/* Hooks probe index of the boss's collision to this unit's attack callbacks (behaviour from the
 * constructor). The destructors and Update of this class, of the canopy and body callbacks and of
 * HeavyDogCtrlUnit_CheckMotionAttribute are defined in their classes: their copies are the inline
 * copies at the end of 0x802498AC-0x8024E104 (0x8024DB40-0x8024DDDC), and the thunks after them
 * follow the order of the classes' first out-of-line virtual functions, which these definitions
 * give (the canopy and body vtables are then emitted with their hit callbacks in this unit). */
class HeavyDogCtrlUnit_AttackCallback : public HeavyDogCtrlUnit, public AttackCallbackContainer {
  public:
    HeavyDogCtrlUnit_AttackCallback(HeavyDogVarParam *param, int index);
    virtual ~HeavyDogCtrlUnit_AttackCallback() {}
    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(HeavyDogCtrlUnit_AttackCallback, 0x20);

class HeavyDogCtrlUnit_AttackCallbackCanopy : public HeavyDogCtrlUnit_AttackCallback {
  public:
    HeavyDogCtrlUnit_AttackCallbackCanopy(HeavyDogVarParam *param, int index)
        : BossCtrlUnit(param), HeavyDogCtrlUnit_AttackCallback(param, index) {}
    virtual ~HeavyDogCtrlUnit_AttackCallbackCanopy() {}
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(HeavyDogCtrlUnit_AttackCallbackCanopy, 0x20);

class HeavyDogCtrlUnit_AttackCallbackBody : public HeavyDogCtrlUnit_AttackCallback {
  public:
    HeavyDogCtrlUnit_AttackCallbackBody(HeavyDogVarParam *param, int index)
        : BossCtrlUnit(param), HeavyDogCtrlUnit_AttackCallback(param, index) {}
    virtual ~HeavyDogCtrlUnit_AttackCallbackBody() {}
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(HeavyDogCtrlUnit_AttackCallbackBody, 0x20);

class HeavyDogCtrlUnit_GetStatus : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_GetStatus(HeavyDogVarParam *param);
    virtual ~HeavyDogCtrlUnit_GetStatus();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(HeavyDogCtrlUnit_GetStatus, 0x1C);

class HeavyDogCtrlUnit_Rotate : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_Rotate(HeavyDogVarParam *param);
    virtual ~HeavyDogCtrlUnit_Rotate();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(HeavyDogCtrlUnit_Rotate, 0x1C);

/* One of the boss's rocket launchers (behaviour from the bodies; member names inferred). The
 * constructor takes the next free entry of HeavyDogVarParam::field_0x144 (none once
 * LAUNCHER_COUNT are taken) and, unless it took the last one, a hit sphere at motion node nodeId
 * and a lock-on target. The motion callback raises the launcher at node nodeId + 1 towards
 * field_0x17C while it is the selected launcher (HeavyDogVarParam::field_0x138) and ready, and
 * Update fires a missile (bullet kind 0x13) once it is raised and reloaded, then selects the next
 * launcher that is up and not destroyed. A hit on the sphere costs the boss health and the
 * launcher's share (field_0xE8); when that runs out, the launcher is destroyed: Update drops an
 * item and plays the explosion effects. */
class HeavyDogCtrlUnit_RocketLauncher : public HeavyDogCtrlUnit,
                                        public AttackCallbackContainer,
                                        public MotionCallbackContainer {
  public:
    /* The number of launchers that HeavyDogVarParam::field_0x144 holds. */
    static const int LAUNCHER_COUNT;

    HeavyDogCtrlUnit_RocketLauncher(HeavyDogVarParam *param, int nodeId);
    virtual ~HeavyDogCtrlUnit_RocketLauncher();
    virtual bool Update(float arg);
    /* Overrides container slot 2 (the hit sphere's callback). */
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Overrides the motion container's slot 0 (the callback of node nodeId + 1). */
    virtual void fn_803365D4(_stMtnCallbackParam &param);

    /* The time step of the last update. */
    /* 0x14 */ float m_time;
    /* The entry of HeavyDogVarParam::field_0x144 (-1 when there was none, or the sphere or
     * target could not be created). */
    /* 0x18 */ s32 m_index;
    /* 0x1C */ s32 m_nodeId;
    /* 0x20 */ float m_reloadTime;
    /* 0x24 */ float m_angle;
    /* 0x28 */ u8 m_loaded;
    /* 0x29 */ u8 m_raised;
    /* 0x2A */ u8 m_ready;
    /* 0x2C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x34 */ boost::shared_ptr<Target> m_target;
    /* 0x3C */ boost::function1<void, _stMtnCallbackParam &> m_callback;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_RocketLauncher, 0x60);

/* An engine of the boss (behaviour from the bodies; member names inferred). The constructor binds
 * four motion node callbacks, at nodes nodeId, nodeId + 1, nodeId + 10 to 12 and nodeId + 20 to
 * 21, when the boss has a motion. fn_8024B33C keeps node nodeId's translation with no rotation
 * while BossVarParam::field_0x1A is set; fn_8024B128 tilts node nodeId + 1 by up to 20 degrees
 * either way, following the boss's velocity field_0x128, and sets m_active when the boss moves
 * against the node's offset; fn_8024AFD4 and fn_8024AE34 place effect 0xE at their nodes (slots 0
 * to 2 and 3 to 4 of m_effects), the latter only while m_active is set. */
class HeavyDogCtrlUnit_Engine : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_Engine(HeavyDogVarParam *param, int nodeId);
    virtual ~HeavyDogCtrlUnit_Engine();
    virtual bool Update(float arg);
    /* The motion node callbacks (names after their addresses). */
    void fn_8024AE34(_stMtnCallbackParam &param);
    void fn_8024AFD4(_stMtnCallbackParam &param);
    void fn_8024B128(_stMtnCallbackParam &param);
    void fn_8024B33C(_stMtnCallbackParam &param);

    /* 0x0C */ s32 m_nodeId;
    /* 0x10 */ u8 m_active;
    /* 0x14 */ Fn8040Vector3 m_position;
    /* The time step of the last update. */
    /* 0x20 */ float m_time;
    /* 0x24 */ float m_angle;
    /* 0x28 */ float m_angularVelocity;
    /* 0x2C */ boost::weak_ptr<Effect::System::EffectElement> m_effects[5];
    /* 0x54 */ boost::function1<void, _stMtnCallbackParam &> m_positionCallback;
    /* 0x60 */ boost::function1<void, _stMtnCallbackParam &> m_tiltCallback;
    /* 0x6C */ boost::function1<void, _stMtnCallbackParam &> m_effectCallback;
    /* 0x78 */ boost::function1<void, _stMtnCallbackParam &> m_activeEffectCallback;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_Engine, 0x94);

class HeavyDogCtrlUnit_CheckLauncherNum : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_CheckLauncherNum(HeavyDogVarParam *param, int soundId);
    virtual ~HeavyDogCtrlUnit_CheckLauncherNum();
    virtual bool Update(float arg);

    /* The sound Update plays when HeavyDogVarParam::field_0x140 falls (the constructor's arg). */
    /* 0x0C */ s32 m_soundId;
    /* HeavyDogVarParam::field_0x140 at the last update (and at the constructor). */
    /* 0x10 */ s32 m_count;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_CheckLauncherNum, 0x24);

class HeavyDogCtrlUnit_CheckMotionAttribute : public HeavyDogCtrlUnit,
                                              public BossCtrlUnit_CheckMotionAttribute {
  public:
    HeavyDogCtrlUnit_CheckMotionAttribute(HeavyDogVarParam *param)
        : BossCtrlUnit(param), HeavyDogCtrlUnit(param), BossCtrlUnit_CheckMotionAttribute(param) {}
    virtual ~HeavyDogCtrlUnit_CheckMotionAttribute() {}
    virtual bool Update(float arg) {
        return BossCtrlUnit_CheckMotionAttribute::Update(arg);
    }
    /* Stores the payload of event 0x5000 at HeavyDogVarParam::field_0x1D4 (0x8024A590). */
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(HeavyDogCtrlUnit_CheckMotionAttribute, 0x24);

/* resourceIndex is passed with resource key 0x16 to a lookup in the resource manager (behaviour
 * inferred), as in EggMecaCtrlUnit_DispCanopy. */
class HeavyDogCtrlUnit_DispCanopy : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_DispCanopy(HeavyDogVarParam *param, int resourceIndex);
    virtual ~HeavyDogCtrlUnit_DispCanopy();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_DispCanopy, 0x24);

/* resourceIndex as in HeavyDogCtrlUnit_DispCanopy. */
class HeavyDogCtrlUnit_DispEnergy : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_DispEnergy(HeavyDogVarParam *param, int resourceIndex);
    virtual ~HeavyDogCtrlUnit_DispEnergy();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
    /* The charge state that selected the current effect (0 to 4, see Update). */
    /* 0x14 */ s32 m_state;
    /* 0x18 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_DispEnergy, 0x30);

/* Constructor at 0x80249A8C. */
class HeavyDogCtrlUnit_DestroyEffect : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_DestroyEffect(HeavyDogVarParam *param);
    virtual ~HeavyDogCtrlUnit_DestroyEffect();
    virtual bool Update(float arg);

    /* Effect 0x228, created by the constructor; the destructor stops it when it is still alive. */
    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update copies the translation of motion node 4010 here every frame; the effect is created
     * with it (zero at the time) and the zero vector at 0x20 as its rotation. */
    /* 0x14 */ Fn8040Vector3 m_position;
    /* 0x20 */ Fn8040Vector3 m_rotation;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_DestroyEffect, 0x3C);

/* A barrier at position (effect 0x12 with a vibration): its radius grows from 0 to
 * m_params.field_0x5C over the first half second, and it ends after m_params.field_0x64 seconds.
 * While the point field_0x194 is inside the radius horizontally and within half of
 * m_params.field_0x60 vertically, each update creates a 10-unit attack there whose callback is
 * fn_80233574 (parameter names inferred; arg is kept and not read here). */
class HeavyDogCtrlUnit_Barrier : public HeavyDogCtrlUnit, public AttackCallbackContainer {
  public:
    HeavyDogCtrlUnit_Barrier(HeavyDogVarParam *param, const Fn8040Vector3 *position, bool arg);
    virtual ~HeavyDogCtrlUnit_Barrier();
    virtual bool Update(float arg);
    /* Overrides container slot 0 (0x8024A74C; the container's vtable reaches it through the
     * adjustment thunk 0x8024DFE0): the hit pushes away from the barrier's centre. */
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ bool m_arg;
    /* 0 while the barrier grows, then 1. */
    /* 0x14 */ s32 m_phase;
    /* 0x18 */ float m_time;
    /* 0x1C */ float m_radius;
    /* 0x20 */ Fn8040Vector3 m_position;
    /* 0x2C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x34 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_attack;
    /* 0x3C */ boost::weak_ptr<Vibration::RequestHandle> m_vibration;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_Barrier, 0x54);

#endif
