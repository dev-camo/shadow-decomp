#ifndef GAME_BOSS_BLACKDOOM_BLACKDOOMMODECTRLUNITMODES_H
#define GAME_BOSS_BLACKDOOM_BLACKDOOMMODECTRLUNITMODES_H

#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/GameState/GameState.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Random.h"
#include "Game/Common/MessageManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* Header name inferred: only the mode-unit file uses these classes, so they are kept apart from
 * BlackDoomModeCtrlUnit.h, which the BLACK_DOOM unit includes for the inline constructor. */

/* The units that BlackDoomModeCtrlUnit::CreateUnit creates, one for each mode (class names and
 * bases from RTTI). As for the other bosses, a unit requests the next mode by storing a
 * BlackDoomCtrlUnit::Mode value in BossVarParam::m_nextMode (see BossVarParam; the word "mode" is
 * inferred from the class names). The constructors are inline: the copies the linker keeps follow
 * CreateUnit in the mode-unit file. The motions are numbered from the base id at
 * BossVarParam::m_motionIdBase: a unit passes that word plus a BlackDoomMotion::Id as a 16-bit
 * motion id. Several constructors also play a voice line chosen by the stage number (the three
 * Black Doom stages 610, 616 and 617). */

class BlackDoomModeCtrlUnit_WAIT : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_WAIT(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_time(0.0f) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_comboHits = 0;
        m_time = 0.0f;
        m_blackDoomParam->m_moveAcceleration = m_blackDoomParam->m_params.moveAcceleration;
    }
    virtual ~BlackDoomModeCtrlUnit_WAIT();
    virtual bool Update(float arg);

    /* The time spent in this mode (name inferred). */
    /* 0x0C */ float m_time;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_WAIT, 0x20);

class BlackDoomModeCtrlUnit_EDIT : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_EDIT(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_STAND);
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
    }
    virtual ~BlackDoomModeCtrlUnit_EDIT();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_EDIT, 0x1C);

class BlackDoomModeCtrlUnit_GET_COMBO : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_GET_COMBO(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_STAND);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 30.0f);
    }
    virtual ~BlackDoomModeCtrlUnit_GET_COMBO();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_GET_COMBO, 0x1C);

class BlackDoomModeCtrlUnit_GET_ATK : public BlackDoomCtrlUnit {
  public:
    /* Starts BLACKDOOM_HIT from its first frame, blending into it unless it is already playing. */
    BlackDoomModeCtrlUnit_GET_ATK(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        u16 motionId = m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_HIT;
        u16 current = stMtnGetMotionId(m_blackDoomParam->m_motion, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_PARA, -1, -1);
            stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                     m_blackDoomParam->m_motionIdBase +
                                         BlackDoomMotion::BLACKDOOM_HIT);
            stMtnRequestBlendRatio(m_blackDoomParam->m_motion, 0, 0.0f);
            stMtnRequestNodeBlendRatio(m_blackDoomParam->m_motion, 0, 30, 0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_blackDoomParam->m_motion, 0, 0.0f);
        }
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_comboHits++;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            AudioManager::Instance()->PlaySerif(0xC0D, 0, -1);
            break;
        case 616:
            AudioManager::Instance()->PlaySerif(0xC83, 0, -1);
            break;
        case 617:
            AudioManager::Instance()->PlaySerif(0xC95, 0, -1);
            break;
        }
        //! @bug m_time is not set here, but Update adds to it while the variables' m_damageDisabled
        //! is set, which this constructor does: the first updates add the frame time to whatever
        //! the allocation held.
#ifndef SHADOW_MATCHING
        m_time = 0.0f;
#endif
    }
    virtual ~BlackDoomModeCtrlUnit_GET_ATK();
    virtual bool Update(float arg);

    /* The time since the mode started, counted while the variables' m_damageDisabled is set (name
     * inferred). */
    /* 0x0C */ float m_time;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_GET_ATK, 0x20);

/* Chooses the next attack after a wait (behaviour from Update). */
class BlackDoomModeCtrlUnit_ATK_READY : public BlackDoomCtrlUnit {
  public:
    /* Mode states stored in m_state (names inferred from Update; m_state stays s32 because the PS2
     * release SLUS-21261 accesses it as a four-byte word at 0x567318, 0x5697C4, 0x56984C,
     * 0x569A40, and 0x569A58). */
    enum State { STATE_WAIT_FADE_IN = 0, STATE_WAIT_ALTER_EGOS = 1, STATE_SELECT_ATTACK = 2 };

    BlackDoomModeCtrlUnit_ATK_READY(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_STAND);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        if (m_blackDoomParam->m_fadeOut) {
            AudioManager::Instance()->Play(
                SE_ZG047_BDMOVE2, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        m_blackDoomParam->m_fadeOut = 0;
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveAcceleration = m_blackDoomParam->m_params.moveAcceleration;
        m_blackDoomParam->m_comboDamage = 0.0f;
        m_state = STATE_WAIT_FADE_IN;
    }
    virtual ~BlackDoomModeCtrlUnit_ATK_READY();
    virtual bool Update(float arg);

    /* The time waited in STATE_SELECT_ATTACK (name inferred). Set to the variables' m_attackWait
     * when STATE_SELECT_ATTACK begins and counted up from there; not set by the constructor
     * (Update writes it before it reads it). */
    /* 0x0C */ float m_time;
    /* Current mode state (State; see Update). */
    /* 0x10 */ s32 m_state;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_ATK_READY, 0x24);

/* Throws two disks, one from each hand, when the motion event at the variables' m_motionAttribute
 * arrives (behaviour from Update; member names inferred). */
class BlackDoomModeCtrlUnit_ATK_DISK : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_ATK_DISK(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase +
                                     BlackDoomMotion::BLACKDOOM_ATTACKA);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        UpdateHands();
        boost::shared_ptr<Effect::System::EffectElement> effect;
        for (int i = 0; i < 2; i++) {
            m_effects[i] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                    m_blackDoomParam->m_effectLaunchInfo),
                BLACK_DOOM_EFFECT_BLACK_HOLE);
            effect = m_effects[i].lock();
            if (effect) {
                effect->SetTranslationSource(&m_hands[i]);
                effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
            }
        }
        m_blackDoomParam->m_motionAttribute = 0;
        m_remaining = 2;
        //! @bug RandomFloat() can round to 1.0f, giving hand 2, past m_hands: the original does
        //! not check it. Builds without SHADOW_MATCHING keep the last hand instead.
        m_hand = static_cast<int>(2.0f * RandomFloat());
#ifndef SHADOW_MATCHING
        if (m_hand > 1) {
            m_hand = 1;
        }
#endif
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(255, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(373, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(387, 0, 0, 0);
            break;
        }
    }
    virtual ~BlackDoomModeCtrlUnit_ATK_DISK();
    virtual bool Update(float arg);

    /* Places the two hands at their offsets from the boss, turned with it (name inferred). */
    void UpdateHands() {
        Matrix34 matrix(g_identityMatrix);
        matrix.Translate(m_blackDoomParam->m_charInfo->m_position);
        matrix.RotateY(m_blackDoomParam->m_charInfo->m_rotation.y);
        Vector3 offsets[2] = {
            Vector3(30.0f, 20.0f, 0.0f),
            Vector3(-30.0f, 20.0f, 0.0f),
        };
        for (int i = 0; i < 2; i++) {
            m_hands[i] = matrix.TransformPoint(offsets[i]);
        }
    }

    /* 0x0C */ Vector3 m_hands[2];
    /* 0x24 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[2];
    /* The disks still to throw. */
    /* 0x34 */ s32 m_remaining;
    /* The hand of the next disk (0 or 1); the first is random, then they alternate. */
    /* 0x38 */ s32 m_hand;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_ATK_DISK, 0x4C);

/* Drops five meteors from five points around the boss, one at a time, once the motion event at
 * the variables' m_motionAttribute says so (behaviour from Update; member names inferred). */
class BlackDoomModeCtrlUnit_ATK_METEOR : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_ATK_METEOR(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase +
                                     BlackDoomMotion::BLACKDOOM_ATTACKC);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        UpdatePoints();
        m_blackDoomParam->m_motionAttribute = 0;
        m_remaining = 5;
        //! @bug RandomFloat() can round to 1.0f, giving point 5, past m_points: the original
        //! does not check it. Builds without SHADOW_MATCHING keep the last point instead.
        m_point = static_cast<int>(5.0f * RandomFloat());
#ifndef SHADOW_MATCHING
        if (m_point > 4) {
            m_point = 4;
        }
#endif
        m_dropping = false;
        m_charging = false;
        m_time = 0.0f;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(256, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(374, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(388, 0, 0, 0);
            break;
        }
    }
    virtual ~BlackDoomModeCtrlUnit_ATK_METEOR();
    virtual bool Update(float arg);

    /* Places the five points at their offsets from the boss, turned with it (name inferred). */
    void UpdatePoints() {
        Matrix34 matrix(g_identityMatrix);
        matrix.Translate(m_blackDoomParam->m_charInfo->m_position);
        matrix.RotateY(m_blackDoomParam->m_charInfo->m_rotation.y);
        Vector3 offsets[5] = {
            Vector3(-25.0f, 10.0f, 0.0f), Vector3(-30.0f, 45.0f, 0.0f), Vector3(0.0f, 60.0f, 0.0f),
            Vector3(30.0f, 45.0f, 0.0f),  Vector3(25.0f, 10.0f, 0.0f),
        };
        for (int i = 0; i < 5; i++) {
            m_points[i] = matrix.TransformPoint(offsets[i]);
        }
    }

    /* 0x0C */ Vector3 m_points[5];
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[5];
    /* The time to the next meteor. */
    /* 0x70 */ float m_time;
    /* Set by the motion event of kind 2: the meteors start to drop. */
    /* 0x74 */ bool m_dropping;
    /* Set by the first motion event of kind 1: the charge sound loops from then on. */
    /* 0x75 */ bool m_charging;
    /* The meteors still to drop. */
    /* 0x78 */ s32 m_remaining;
    /* The point of the next meteor, chosen at random each time. */
    /* 0x7C */ s32 m_point;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_ATK_METEOR, 0x90);

/* Throws one boomerang at the player when the motion event at the variables' m_motionAttribute
 * arrives (behaviour from Update; member names inferred). */
class BlackDoomModeCtrlUnit_ATK_BOOMERANG : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_ATK_BOOMERANG(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase +
                                     BlackDoomMotion::BLACKDOOM_ATTACKB);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                m_blackDoomParam->m_effectLaunchInfo),
            BLACK_DOOM_EFFECT_AT_PRE_BOOMERANG);
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
        if (effect) {
            m_effectPosition = m_blackDoomParam->m_charInfo->m_position;
            m_effectPosition.y = 5.0f + (100.0f + m_blackDoomParam->m_homePosition.y);
            effect->SetTranslationSource(&m_effectPosition);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        AudioManager::Instance()->Play(
            SE_ZG055_BOOMERANG1, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        m_blackDoomParam->m_motionAttribute = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(257, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(375, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(389, 0, 0, 0);
            break;
        }
    }
    virtual ~BlackDoomModeCtrlUnit_ATK_BOOMERANG();
    virtual bool Update(float arg);

    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Above the boss: Update keeps it there. */
    /* 0x14 */ Vector3 m_effectPosition;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_ATK_BOOMERANG, 0x30);

class BlackDoomModeCtrlUnit_START : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_START(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_START);
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
        m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackDoomParam, BlackDoomFile::BKLASTBOSS_START_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackDoomParam->m_battleActive = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(251, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(369, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(383, 0, 0, 0);
            break;
        }
        CreateCsdOneShot("CsdFiles/BChara_BDoom", "bchara", "open");
    }
    virtual ~BlackDoomModeCtrlUnit_START();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_START, 0x1C);

class BlackDoomModeCtrlUnit_BELOW_HALF : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_BELOW_HALF(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 20.0f);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_DAMAGE);
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
        m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackDoomParam, BlackDoomFile::BKLASTBOSS_DAMAGE_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackDoomParam->m_battleActive = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(253, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(371, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(385, 0, 0, 0);
            break;
        }
        Vibration::Start(12, Vibration::PAD_ALL);
    }
    virtual ~BlackDoomModeCtrlUnit_BELOW_HALF();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_BELOW_HALF, 0x1C);

class BlackDoomModeCtrlUnit_DEATH : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_DEATH(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_goalRequested(0) {
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_END);
        m_blackDoomParam->m_charInfo->m_position.y = 0.0f;
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
        m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackDoomParam, BlackDoomFile::BKLASTBOSS_END_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackDoomParam->m_battleActive = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(254, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(372, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(386, 0, 0, 0);
            break;
        }
        Vibration::Start(7, Vibration::PAD_ALL);
    }
    virtual ~BlackDoomModeCtrlUnit_DEATH();
    virtual bool Update(float arg);

    /* Never assigned in retail; the destructor locks and stops it if set (name inferred). */
    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update sets it when it requests StageAction::Goal, and requests nothing while it is set (name
     * inferred). */
    /* 0x14 */ u8 m_goalRequested;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_DEATH, 0x28);

class BlackDoomModeCtrlUnit_MOVETEST : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_MOVETEST(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_moveAcceleration = m_blackDoomParam->m_params.moveAcceleration;
    }
    virtual ~BlackDoomModeCtrlUnit_MOVETEST();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_MOVETEST, 0x1C);

#endif
