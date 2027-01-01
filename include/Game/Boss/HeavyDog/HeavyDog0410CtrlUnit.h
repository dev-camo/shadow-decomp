#ifndef GAME_BOSS_HEAVYDOG_HEAVYDOG0410CTRLUNIT_H
#define GAME_BOSS_HEAVYDOG_HEAVYDOG0410CTRLUNIT_H

#include "Game/Boss/BossCharInfo.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Boss/HeavyDog/HeavyDog.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RwFrame;

/* The control units of the HEAVY_DOG_0410 boss (class names and bases from RTTI; see HeavyDog.h).
 * The parameter types are inferred from the boss task, which passes its HeavyDog0410VarParam. */

/* The constructor and the destructor are inline; the copies the linker keeps (constructor
 * 0x8024EB1C, destructor 0x8024EA8C) and the vtable are those of the HEAVY_DOG_0410 unit. The
 * constructor keeps param at 0xC as well. */
class HeavyDog0410CtrlUnit : public HeavyDogCtrlUnit {
  public:
    HeavyDog0410CtrlUnit(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDogCtrlUnit(param), m_heavyDog0410Param(param) {}
    virtual ~HeavyDog0410CtrlUnit() {}

    /* 0x0C */ HeavyDog0410VarParam *m_heavyDog0410Param;
};
CHECK_SIZEOF(HeavyDog0410CtrlUnit, 0x20);

/* The constructor is inline: the boss task's copy (0x8024E9E0) is the one the linker keeps. Its
 * vtable (0x80549280-0x805492B8, USA) points to the destructor, Update and CreateUnit declared
 * below; its other function entries are adjustment thunks. The words after the vtable are
 * CreateUnit's switch table. */
class HeavyDog0410ModeCtrlUnit : public HeavyDog0410CtrlUnit, public BossModeCtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param), BossModeCtrlUnit(param) {}
    virtual ~HeavyDog0410ModeCtrlUnit();
    virtual bool Update(float arg);
    virtual BossCtrlUnit *CreateUnit(int mode);
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit, 0x2C);

/* The three classes below are defined in HeavyDog0410CtrlUnit.cpp. */

/* Moves the boss (see Update in HeavyDog0410CtrlUnit.cpp). */
class HeavyDog0410CtrlUnit_Move : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410CtrlUnit_Move(HeavyDog0410VarParam *param);
    virtual ~HeavyDog0410CtrlUnit_Move();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(HeavyDog0410CtrlUnit_Move, 0x20);

/* Holds HEAVY_DOG_EFFECT_BSSMOKE. The constructor creates it and, when it exists, makes the
 * position of the boss its translation source and g_gameState.frameTime.character.scale its time
 * scale source. The destructor asks the effect to stop when it still exists, and Update passes
 * SE_ZD060_HDHOVERING_LP to AudioManager::Play at the position of the boss with this unit as its
 * owner and returns false. */
class HeavyDog0410CtrlUnit_Dust : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410CtrlUnit_Dust(HeavyDog0410VarParam *param);
    virtual ~HeavyDog0410CtrlUnit_Dust();
    virtual bool Update(float arg);

    /* The result of EffectManager::Create (name inferred). */
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(HeavyDog0410CtrlUnit_Dust, 0x28);

/* A mine that the ATK_MINE mode unit throws (see the functions in HeavyDog0410CtrlUnit.cpp). The
 * constructor's parameter names are inferred from what it does with them: position, velocity and
 * destination are copied to m_position, m_velocity and m_destination. */
class HeavyDog0410CtrlUnit_Mine : public HeavyDog0410CtrlUnit, public AttackCallbackContainer {
  public:
    /* Values stored in m_state (names inferred from Update and OnDamage; m_state stays s32 because
     * the PS2 release accesses it as a four-byte word). */
    enum State {
        STATE_ACTIVE = 0,
        STATE_HIT_BLINK = 1,
        STATE_BLINK = 2,
        STATE_EXPLODE = 3,
        STATE_WAIT_REMOVE = 4
    };

    HeavyDog0410CtrlUnit_Mine(HeavyDog0410VarParam *param, const Vector3 *position,
                              const Vector3 *velocity, const Vector3 *destination);
    virtual ~HeavyDog0410CtrlUnit_Mine();
    virtual bool Update(float arg);
    /* Overrides the container's damage callback (0x8026C7C4; the container's vtable reaches it
     * through the adjustment thunk 0x8026D50C). When the constructor gets a collision object and
     * its attack object still exists, it installs this function there (GetDamageCallback). */
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* Clones of BOMB.DFF and BOMBLIGHT.DFF, and their frames (names inferred). In matching builds
     * the constructor writes m_clumps[i] only when its resource exists and m_frames[i] only when
     * the clone is non-null; portable builds zero both arrays first. */
    /* 0x14 */ RpClump *m_clumps[2];
    /* 0x1C */ RwFrame *m_frames[2];
    /* Current mine state (State; see Update). */
    /* 0x24 */ s32 m_state;
    /* A time that Update adds its argument to and compares with the limits of the states (name
     * inferred). Update clears it when STATE_ACTIVE becomes STATE_BLINK and when STATE_HIT_BLINK or
     * STATE_BLINK becomes STATE_EXPLODE, but not when STATE_EXPLODE becomes STATE_WAIT_REMOVE;
     * OnDamage clears it on every call. */
    /* 0x28 */ float m_time;
    /* When the state was not STATE_WAIT_REMOVE at its start, Update adds the acceleration
     * (m_destination - m_position) * HeavyDog0410VarParam::m_mineSpring - m_velocity * m_mineDrag
     * times its argument to m_velocity, and then m_velocity times its argument to m_position (names
     * inferred). */
    /* 0x2C */ Vector3 m_position;
    /* 0x38 */ Vector3 m_velocity;
    /* 0x44 */ Vector3 m_destination;
    /* A character info of the mine's own, the owner of m_colli and m_target (names inferred
     * from the factories' parameters). */
    /* 0x50 */ boost::shared_ptr<BossCharInfo> m_charInfo;
    /* 0x58 */ boost::shared_ptr<Target> m_target;
    /* 0x60 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor destroys both clumps, which a memberwise copy would share.
     * Declared and not defined. */
    HeavyDog0410CtrlUnit_Mine(const HeavyDog0410CtrlUnit_Mine &);
    HeavyDog0410CtrlUnit_Mine &operator=(const HeavyDog0410CtrlUnit_Mine &);
};
CHECK_SIZEOF_GC(HeavyDog0410CtrlUnit_Mine, 0x78);
CHECK_SIZEOF_PS2(HeavyDog0410CtrlUnit_Mine, 0x90);

#endif
