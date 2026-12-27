#ifndef GAME_BLACKBULL0412MODECTRLUNIT_H
#define GAME_BLACKBULL0412MODECTRLUNIT_H

#include "Game/AttackCallbackContainer.h"
#include "Game/BlackBull0412CtrlUnit.h"
#include "Game/BlackBullCtrlUnit.h"
#include "Game/BossCtrlUnit.h"
#include "Game/Callback.h"
#include "Game/CharaColliBase.h"
#include "Game/CsdOneShot.h"
#include "Game/EffectElement.h"
#include "Game/MotionCallbackContainer.h"
#include "Game/SharedConstants.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/SetControl.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include "Game/UnkManager_80109D64.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The units that the BLACK_BULL_0412 boss's mode unit (BlackBull0412ModeCtrlUnit, declared in
 * BlackBull0412CtrlUnit.h) creates, one for each mode (class names and bases from RTTI). As for
 * the other bosses, a unit requests the next mode by storing it in BossVarParam::field_0x14, and
 * BlackBull0412ModeCtrlUnit::CreateUnit maps it to a unit: 1 EDIT, 4 ESCAPE, 6 GET_COMBO,
 * 7 GET_ATK, 8 BELOW_HALF, 9 DEATH, 10 ATK_BREATH, 11 ATK_WAVERING, 12 ATK_CHARGE,
 * 13 ATK_CLOSERANGE, 14 START, and WAIT for any other value. The mode units' constructors are
 * inline: the copies the linker keeps are those of BlackBull0412ModeCtrlUnit.cpp, which follow
 * CreateUnit. */

/* Resets the counter that GET_COMBO and GET_ATK compare (m_comboHits) and sends the boss back to
 * its home point (m_homePosition). Update counts m_waitTimer down. */
class BlackBull0412ModeCtrlUnit_WAIT : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_WAIT(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), m_waitTimer(0.0f) {
        m_blackBull0412Param->m_moveStopped = 0;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_faceVelocity = 0;
        m_blackBull0412Param->field_0x18 = 0;
        m_blackBull0412Param->m_comboHits = 0;
        if (!m_blackBull0412Param->m_skipWaitDelay) {
            m_waitTimer = m_blackBull0412Param->m_params.waitTime;
        }
        m_blackBull0412Param->m_skipWaitDelay = 0;
        m_blackBull0412Param->m_goalPosition = m_blackBull0412Param->m_homePosition;
    }
    virtual ~BlackBull0412ModeCtrlUnit_WAIT();
    virtual bool Update(float arg);

    /* Time left before the next attack: m_params.waitTime unless the previous unit set
     * m_skipWaitDelay, 0 then (name inferred). */
    /* 0x10 */ float m_waitTimer;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_WAIT, 0x24);

class BlackBull0412ModeCtrlUnit_EDIT : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_EDIT(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 5);
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
    }
    virtual ~BlackBull0412ModeCtrlUnit_EDIT();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_EDIT, 0x20);

/* Raises the boss: Update accelerates it upward by m_stageParams.escapeAccel until its height
 * reaches m_stageParams.escapeHeight. */
class BlackBull0412ModeCtrlUnit_ESCAPE : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ESCAPE(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->field_0x18 = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        //! @bug m_speed is not set here, but Update adds to it while the variables' m_moveStopped
        //! is set, which this constructor does: the first update starts from whatever the
        //! allocation held.
#ifndef SHADOW_MATCHING
        m_speed = 0.0f;
#endif
    }
    virtual ~BlackBull0412ModeCtrlUnit_ESCAPE();
    virtual bool Update(float arg);

    /* The upward speed (name inferred from its use). */
    /* 0x10 */ float m_speed;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ESCAPE, 0x24);

class BlackBull0412ModeCtrlUnit_GET_COMBO : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_GET_COMBO(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        m_blackBull0412Param->m_moveStopped = 1;
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 5);
        stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 10.0f);
    }
    virtual ~BlackBull0412ModeCtrlUnit_GET_COMBO();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_GET_COMBO, 0x20);

/* Restarts the hit motion (field_0x44 + 6), blending into it unless it already plays, and counts
 * the hit (m_comboHits). */
class BlackBull0412ModeCtrlUnit_GET_ATK : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_GET_ATK(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), m_time(0.0f) {
        u16 motionId = m_blackBull0412Param->field_0x44 + 6;
        u16 current = stMtnGetMotionId(m_blackBull0412Param->field_0x3C, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, ST_MTN_BLEND_TYPE_PARA,
                                        -1, -1);
            stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                     m_blackBull0412Param->field_0x44 + 6);
            stMtnRequestBlendRatio(m_blackBull0412Param->field_0x3C, 0, 0.0f);
            stMtnRequestNodeBlendRatio(m_blackBull0412Param->field_0x3C, 0, 5010, 0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_blackBull0412Param->field_0x3C, 0, 0.0f);
        }
        m_blackBull0412Param->field_0x18 = 1;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_comboHits++;
    }
    virtual ~BlackBull0412ModeCtrlUnit_GET_ATK();
    virtual bool Update(float arg);

    /* The time since the hit while the variables' field_0x18 is set (name inferred). */
    /* 0x10 */ float m_time;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_GET_ATK, 0x24);

class BlackBull0412ModeCtrlUnit_BELOW_HALF : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_BELOW_HALF(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 20.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 1);
        m_blackBull0412Param->field_0x18 = 1;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->AddCtrlUnit(
            new BossCtrlUnit_PlayCameraMotion(m_blackBull0412Param, 7, 0.0f, 0.0f));
        m_blackBull0412Param->field_0x1A = 0;
        fn_8034DF48(12, -2);
    }
    virtual ~BlackBull0412ModeCtrlUnit_BELOW_HALF();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_BELOW_HALF, 0x20);

class BlackBull0412ModeCtrlUnit_DEATH : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_DEATH(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), m_goalRequested(0) {
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 2);
        m_blackBull0412Param->m_charInfo->m_position.y = -60.0f;
        m_blackBull0412Param->field_0x18 = 1;
        m_blackBull0412Param->m_eyeTrackEnabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->AddCtrlUnit(
            new BossCtrlUnit_PlayCameraMotion(m_blackBull0412Param, 9, 0.0f, 0.0f));
        m_blackBull0412Param->field_0x1A = 0;
        m_blackBull0412Param->m_motionAttribute = 0;
        UnkManager_80109D64::Instance()->EntryMessage(179, 2, 0, 0);
        fn_8034DF48(7, -2);
    }
    virtual ~BlackBull0412ModeCtrlUnit_DEATH();
    virtual bool Update(float arg);

    /* Effect created when m_motionAttribute is set; the destructor requests its stop (name
     * inferred). */
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update sets it when calling fn_80175EEC, and skips the call while set (name inferred). */
    /* 0x18 */ u8 m_goalRequested;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_DEATH, 0x2C);

class BlackBull0412ModeCtrlUnit_ATK_BREATH : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ATK_BREATH(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 3);
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0412ModeCtrlUnit_ATK_BREATH();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_BREATH, 0x20);

/* Starts the same motion as ATK_CLOSERANGE, clears its ring count and sets the vertical speed
 * bringing the boss to height m_stageParams.waveringStartHeight when Update's arguments add up to
 * 1.25. */
class BlackBull0412ModeCtrlUnit_ATK_WAVERING : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ATK_WAVERING(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 4);
        m_blackBull0412Param->m_eyeTrackEnabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_shotCount = 0;
        m_speed = (m_blackBull0412Param->m_stageParams.waveringStartHeight -
                   m_blackBull0412Param->m_charInfo->m_position.y) /
                  1.25f;
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0412ModeCtrlUnit_ATK_WAVERING();
    virtual bool Update(float arg);

    /* Fire rings sent so far; Update restarts the motion until reaching m_params.waveringShotCount
     * (name inferred). */
    /* 0x10 */ s32 m_shotCount;
    /* The vertical speed that Update applies to the boss (name inferred from its use). */
    /* 0x14 */ float m_speed;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_WAVERING, 0x28);

/* Charges at the player: Update moves the boss from m_start towards the target in the variables'
 * m_targetPosition (following m_playerPosition while m_playerGrinding is set), stopping 95 units
 * short of it, over the charge motion (field_0x44 + 12). When that motion ends it plays field_0x44
 * + 13 with two attack probes of radius m_stageParams.chargeProbeRadius that the motion callback
 * moves to two model frames, then field_0x44 + 14, and requests WAIT. */
class BlackBull0412ModeCtrlUnit_ATK_CHARGE : public BlackBull0412CtrlUnit,
                                             public AttackCallbackContainer,
                                             public MotionCallbackContainer {
  public:
    BlackBull0412ModeCtrlUnit_ATK_CHARGE(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_targetLocked = 1;
        m_state = 0;
        m_start = m_blackBull0412Param->m_charInfo->m_position;
        m_blackBull0412Param->m_targetPosition.y = -20.0f;
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 12);
        m_probeIndex = 0;
    }
    virtual ~BlackBull0412ModeCtrlUnit_ATK_CHARGE();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* 0, 1 and 2 for the charge, attack and recovery motions (names inferred). */
    /* 0x18 */ s32 m_state;
    /* The boss's position when the charge started. */
    /* 0x1C */ Vector3 m_start;
    /* 0x28 */ u8 field_0x28[0x34 - 0x28]; // not accessed by the decompiled code
    /* The probe that the next motion callback moves: 0 or 1, toggled by every call. */
    /* 0x34 */ s32 m_probeIndex;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probes[2];
    /* 0x48 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_CHARGE, 0x64);

class BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 4);
        m_blackBull0412Param->m_eyeTrackEnabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE, 0x20);

class BlackBull0412ModeCtrlUnit_START : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_START(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackBull0412Param->field_0x3C,
                                 m_blackBull0412Param->field_0x44 + 10);
        m_blackBull0412Param->field_0x18 = 1;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackBull0412Param, 8, &g_zeroVector, &g_zeroRotation, 0.0f, 0.0f));
        m_blackBull0412Param->field_0x1A = 0;
        UnkManager_80109D64::Instance()->EntryMessage(176, 0, 0, 0);
        CreateCsdOneShot("CsdFiles/BChara_BBull", "bchara", "open");
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0412ModeCtrlUnit_START();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_START, 0x20);

#endif
