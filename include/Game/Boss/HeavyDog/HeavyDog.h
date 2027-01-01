#ifndef GAME_BOSS_HEAVYDOG_HEAVYDOG_H
#define GAME_BOSS_HEAVYDOG_HEAVYDOG_H

#include "Game/Boss/AttackCallbackContainer.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/System/Callback.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "Game/Boss/MotionCallbackContainer.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Target;
struct RpClump;
struct RwFrame;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
}
} // namespace System
} // namespace SonicteamUSA

namespace Vibration {
class RequestHandle;
}

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

/* The control units of the Heavy Dog bosses (class names and bases from RTTI; see BossCtrlUnit.h),
 * defined in HeavyDog.cpp (0x802498AC-0x8024E104, USA (GUPE8P)). The constructors and destructors
 * marked inline have their kept copies there too, among the file's inline copies. The method names
 * are the vtable slots' (fn_ placeholders) or inferred from behaviour, and the parameter names are
 * inferred. The HEAVY_DOG_0410 and HEAVY_DOG_0510 units create these units with their own
 * HeavyDog0410VarParam or HeavyDog0510VarParam. */

class HeavyDogCtrlUnit : public virtual BossCtrlUnit {
  public:
    /* Mode numbers stored in BossVarParam::m_mode and m_nextMode (names inferred from the
     * HeavyDog0410ModeCtrlUnit_* and HeavyDog0510ModeCtrlUnit_* RTTI class names). */
    enum Mode {
        MODE_NONE = 0,
        MODE_EDIT = 1,
        MODE_WAIT = 2,
        MODE_CHASE = 3,
        MODE_ESCAPE = 4,
        MODE_GET_ATK = 5,
        MODE_START = 6,
        MODE_BELOW_HALF = 7,
        MODE_DESTROY = 8,
        MODE_ATK_ROCKET = 9,
        MODE_ATK_BARRIER = 10,
        MODE_ATK_MINE = 11,
        MODE_MOVETEST = 12
    };

    //! @bug The virtual base is given m_heavyDogParam before it is set. The read never happens:
    //! HeavyDogCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit
    //! itself.
#ifdef SHADOW_MATCHING
    HeavyDogCtrlUnit(HeavyDogVarParam *param)
        : BossCtrlUnit(m_heavyDogParam), m_heavyDogParam(param) {}
#else
    HeavyDogCtrlUnit(HeavyDogVarParam *param) : BossCtrlUnit(param), m_heavyDogParam(param) {}
#endif
    virtual ~HeavyDogCtrlUnit() {}

    /* 0x08 */ HeavyDogVarParam *m_heavyDogParam;
};
CHECK_SIZEOF(HeavyDogCtrlUnit, 0x1C);

class HeavyDogCtrlUnit_AttackCallback : public HeavyDogCtrlUnit, public AttackCallbackContainer {
  public:
    HeavyDogCtrlUnit_AttackCallback(HeavyDogVarParam *param, int colliIndex);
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
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(HeavyDogCtrlUnit_AttackCallbackCanopy, 0x20);

/* The attack callback units' destructors and AttackCallback's Update are inline: their kept
 * copies (0x8024DB40-0x8024DD44, USA (GUPE8P)) sit with the other inline copies at the end of
 * the file's functions, and the vtables come out in the original order only this way. */

class HeavyDogCtrlUnit_AttackCallbackBody : public HeavyDogCtrlUnit_AttackCallback {
  public:
    HeavyDogCtrlUnit_AttackCallbackBody(HeavyDogVarParam *param, int index)
        : BossCtrlUnit(param), HeavyDogCtrlUnit_AttackCallback(param, index) {}
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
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

class HeavyDogCtrlUnit_RocketLauncher : public HeavyDogCtrlUnit,
                                        public AttackCallbackContainer,
                                        public MotionCallbackContainer {
  public:
    HeavyDogCtrlUnit_RocketLauncher(HeavyDogVarParam *param, int node);
    virtual ~HeavyDogCtrlUnit_RocketLauncher();
    virtual bool Update(float arg);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* The time argument of the last Update. */
    /* 0x14 */ float m_frameTime;
    /* The index of this launcher's entry in the variables' m_launchers, or -1 without one. */
    /* 0x18 */ s32 m_index;
    /* The model node of the launcher; its barrel is node m_node + 1. */
    /* 0x1C */ s32 m_node;
    /* The time since the last shot, up to the variables' m_params.launcherReloadTime. */
    /* 0x20 */ float m_reloadTime;
    /* The barrel's elevation. */
    /* 0x24 */ float m_aimAngle;
    /* Set once m_reloadTime has reached its limit. */
    /* 0x28 */ u8 m_loaded;
    /* Set once the barrel has reached its elevation. */
    /* 0x29 */ u8 m_aimed;
    /* Set while the launcher raises its barrel. */
    /* 0x2A */ u8 m_aiming;
    /* 0x2C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x34 */ boost::shared_ptr<Target> m_target;
    /* 0x3C */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
    /* The explosion effect of a destroyed launcher. */
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_RocketLauncher, 0x60);

class HeavyDogCtrlUnit_Engine : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_Engine(HeavyDogVarParam *param, int node);
    virtual ~HeavyDogCtrlUnit_Engine();
    virtual bool Update(float arg);

    /* The motion callbacks that the constructor registers (see their definitions; names inferred
     * from what those callbacks do). */
    void OnBackExhaustNode(_stMtnCallbackParam &param);
    void OnExhaustNode(_stMtnCallbackParam &param);
    void OnTiltNode(_stMtnCallbackParam &param);
    void OnPositionNode(_stMtnCallbackParam &param);

    /* The first of the engine's model nodes (the constructor's argument). */
    /* 0x0C */ s32 m_node;
    /* Set while the engine tilts backwards; the callback of nodes + 20 and + 21 shows its
     * effects only then. */
    /* 0x10 */ u8 m_flag;
    /* The translation of node m_node. */
    /* 0x14 */ Vector3 m_position;
    /* The time argument of the last Update. */
    /* 0x20 */ float m_frameTime;
    /* The tilt of node m_node + 1 and its speed. */
    /* 0x24 */ float m_angle;
    /* 0x28 */ float m_angularSpeed;
    /* 0x2C */ boost::weak_ptr<Effect::System::EffectElement> m_effects[5];
    /* The motion callbacks of node m_node (OnPositionNode), m_node + 1 (OnTiltNode), m_node + 10
     * to + 12 (OnExhaustNode) and m_node + 20 and + 21 (OnBackExhaustNode); the names are inferred
     * from what those callbacks do. Separate members: the destructor destroys them one by one, not
     * as an array. */
    /* 0x54 */ CallbackSlot<void, _stMtnCallbackParam &> m_positionCallback;
    /* 0x60 */ CallbackSlot<void, _stMtnCallbackParam &> m_tiltCallback;
    /* 0x6C */ CallbackSlot<void, _stMtnCallbackParam &> m_exhaustCallback;
    /* 0x78 */ CallbackSlot<void, _stMtnCallbackParam &> m_backExhaustCallback;
};
CHECK_SIZEOF_GC(HeavyDogCtrlUnit_Engine, 0x94);
CHECK_SIZEOF_PS2(HeavyDogCtrlUnit_Engine, 0xB0);

class HeavyDogCtrlUnit_CheckLauncherNum : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_CheckLauncherNum(HeavyDogVarParam *param, int soundId);
    virtual ~HeavyDogCtrlUnit_CheckLauncherNum();
    virtual bool Update(float arg);

    /* The sound that Update plays when the launcher count drops (name inferred from its use). */
    /* 0x0C */ s32 m_soundId;
    /* The variables' m_remainingLaunchers at the last update. */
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
    /* Stores the payload of MOTION_EVENT_ATTRIBUTE at HeavyDogVarParam::m_motionAttribute
     * (0x8024A590). */
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(HeavyDogCtrlUnit_CheckMotionAttribute, 0x24);

/* resourceIndex is passed with resource key RESOURCE_BOSS to a lookup in the resource manager
 * (behaviour inferred), as in EggMecaCtrlUnit_DispCanopy. */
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
    /* The energy level of the last Update (0 to 4, see Update). */
    /* 0x14 */ s32 m_level;
    /* 0x18 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(HeavyDogCtrlUnit_DispEnergy, 0x30);

/* Constructor at 0x80249A8C. */
class HeavyDogCtrlUnit_DestroyEffect : public HeavyDogCtrlUnit {
  public:
    HeavyDogCtrlUnit_DestroyEffect(HeavyDogVarParam *param);
    virtual ~HeavyDogCtrlUnit_DestroyEffect();
    virtual bool Update(float arg);

    /* The COMMON_EFFECT_BOSS_END created by the constructor at m_position, which Update keeps at
     * the translation of model node 4010; the destructor requests its stop. */
    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ Vector3 m_rotation;
};
CHECK_SIZEOF_GC(HeavyDogCtrlUnit_DestroyEffect, 0x3C);
CHECK_SIZEOF_PS2(HeavyDogCtrlUnit_DestroyEffect, 0x50);

/* Constructor at 0x8024AC10. It copies the vector at position to 0x20 and stores arg as a byte at
 * 0x10 (the parameter names and the type of arg are inferred). */
class HeavyDogCtrlUnit_Barrier : public HeavyDogCtrlUnit, public AttackCallbackContainer {
  public:
    /* Inferred from Update's growth and full-radius phases (m_state is a 4-byte word in the PS2
     * release SLUS-21261 at 0x51A604, 0x51A890 and 0x51ABC0). */
    enum State { STATE_GROWING = 0, STATE_ACTIVE = 1 };

    HeavyDogCtrlUnit_Barrier(HeavyDogVarParam *param, const Vector3 *position, bool arg);
    virtual ~HeavyDogCtrlUnit_Barrier();
    virtual bool Update(float arg);
    /* Overrides container slot 0 (0x8024A74C; the container's vtable reaches it through the
     * adjustment thunk 0x8024DFE0). */
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* The constructor's arg; only selects between two identical effect requests there. */
    /* 0x10 */ u8 m_flag;
    /* STATE_GROWING while the barrier grows, STATE_ACTIVE once it has its full radius. */
    /* 0x14 */ s32 m_state;
    /* 0x18 */ float m_time;
    /* 0x1C */ float m_radius;
    /* 0x20 */ Vector3 m_position;
    /* 0x2C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* The attacking collision object of the current update, replaced every update. */
    /* 0x34 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x3C */ boost::weak_ptr<Vibration::RequestHandle> m_vibration;
};
CHECK_SIZEOF_GC(HeavyDogCtrlUnit_Barrier, 0x54);
CHECK_SIZEOF_PS2(HeavyDogCtrlUnit_Barrier, 0x60);

#endif
