#include "Game/EggLastMechAIState.h"
#include "Game/AngleConversion.h"
#include "Game/BossFile.h"
#include "Game/BossMotionId.h"
#include "Game/CsdOneShot.h"
#include "Game/EggLastMechCamera.h"
#include "Game/EggLastMechTask.h"
#include "Game/MetersToUnits.h"
#include "Game/SharedConstants.h"
#include "Game/GameState.h"
#include "Game/Random.h"
#include "Game/StageActionManager.h"
#include "Game/StageStatus.h"
#include "Game/SetControl.h"
#include "Game/EnemyMotion.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/SoundId.h"
#include <cmath>

namespace EggLastMech {
namespace AIState {

/* An event that the Event state plays (names inferred from their use). */
struct EventInfo {
    /* The camera motion played when the event starts (EggLastMechCamera::PlayMotion). */
    /* 0x00 */ int enterCamera;
    /* The camera motion played at the player once the first has ended, or -1 when the event ends
     * there. */
    /* 0x04 */ int executeCamera;
    /* 0x08 */ u16 motion;
    /* The sound played when the event starts, or 0xFFFF for none. */
    /* 0x0A */ u16 sound;
    /* The message shown when the event starts (EggLastMech::ShowMessage), or -1 for none. */
    /* 0x0C */ MessageId message;
    /* Whether the boss stays where it is. Otherwise the event moves it to the origin and Exit
     * puts it back. */
    /* 0x10 */ bool keepPosition;
};
CHECK_SIZEOF(EventInfo, 0x14);

/* The events by EventId, which BeginEvent stores in the boss's m_currentEvent. It must be 0 to 7:
 * BeginEvent and the Event state index the table without a check. */
static const EventInfo s_events[] = {
    /* EVENT_START */
    {EggLastMechFile::CAM_EGGLAST_START_CAMERA1_SNB, -1, EggLastMechMotion::EGGLASTBOSS_START,
     0xFFFF, MESSAGE_START, false},
    /* EVENT_HALF_HEALTH */
    {EggLastMechFile::CAM_EGGLAST_DAMAGE_CAMERA1_SNB, -1, EggLastMechMotion::EGGLASTBOSS_DAMAGE,
     SE_ZF055_DAMAGE2, MESSAGE_HALF_HEALTH, true},
    /* EVENT_END */
    {EggLastMechFile::CAM_EGGLAST_END_CAMERA1_SNB, -1, EggLastMechMotion::EGGLASTBOSS_END,
     SE_ZF056_THEEND, MESSAGE_END, false},
    /* EVENT_FEVER_PAWN */
    {EggLastMechFile::CAM_EGGLAST_FEVER_OTHER_CAMERA1_SNB,
     EggLastMechFile::CAM_EGGLAST_FEVER_OTHER2_CAMERA1_SNB,
     EggLastMechMotion::EGGLASTBOSS_FEVEROTHER, 0xFFFF, MESSAGE_NONE, true},
    /* EVENT_FEVER_BOMB */
    {EggLastMechFile::CAM_EGGLAST_FEVER_BOMB_CAMERA1_SNB, -1,
     EggLastMechMotion::EGGLASTBOSS_FEVERBOMB, 0xFFFF, MESSAGE_NONE, true},
    /* EVENT_FEVER_SHADOW */
    {EggLastMechFile::CAM_EGGLAST_FEVER_OTHER_CAMERA1_SNB,
     EggLastMechFile::CAM_EGGLAST_FEVER_OTHER2_CAMERA1_SNB,
     EggLastMechMotion::EGGLASTBOSS_FEVEROTHER, 0xFFFF, MESSAGE_NONE, true},
    /* EVENT_FEVER_MISSILE */
    {EggLastMechFile::CAM_EGGLAST_FEVER_MISSILE_CAMERA1_SNB, -1,
     EggLastMechMotion::EGGLASTBOSS_FEVERMSL, 0xFFFF, MESSAGE_NONE, true},
    /* EVENT_FEVER_RING */
    {EggLastMechFile::CAM_EGGLAST_FEVER_OTHER_CAMERA1_SNB,
     EggLastMechFile::CAM_EGGLAST_FEVER_OTHER2_CAMERA1_SNB,
     EggLastMechMotion::EGGLASTBOSS_FEVEROTHER, 0xFFFF, MESSAGE_NONE, true},
};

/* The boss's position and rotation before an event that moves it (names inferred). */
static Vector3 s_savedPosition(0.0f, 0.0f, 0.0f);
static Angle3 s_savedRotation;
/* Nothing in this file reads this value; that it is a length is inferred. */
static const float s_unusedValue = MetersToUnits(30.0f);
/* The distance from the player within which FeverPawn wakes objects (name inferred). */
static const float s_wakeUpRange = MetersToUnits(10.0f);

/* Fills the dark gauge (name inferred). */
static void FillDarkGauge() {
    StageStatus::Instance()->m_gauges.Set(HeroDarkGauges::DARK, g_gaugeMax);
}

/* Creates the fever ring generator at EggLastMech::GetArenaCenter() with 30 rings (name inferred).
 * The player is not used. */
static void SpawnFeverRings(const boost::shared_ptr<CharInfo> &player) {
    EggLastMechFeverRingParams params;
    params.position = GetArenaCenter();
    params.ringCount = 30;
    EggLastMechFeverRing::CreateFeverRingGenerator(&params);
}

/* Wakes the objects of group 100 within s_wakeUpRange of the player (SetControl::WakeupByRange;
 * name inferred). */
static void WakeNearbyObjects(const boost::shared_ptr<CharInfo> &player) {
    SetControl::WakeupByRange(100, player->m_position, s_wakeUpRange * s_wakeUpRange);
}

Nop *Nop::Instance() {
    static Nop instance;
    return &instance;
}

void Nop::Enter(EggLastMech *mech, std::intptr_t arg) {}

void Nop::Execute(EggLastMech *mech) {}

void Nop::Exit(EggLastMech *mech) {}

EventStart *EventStart::Instance() {
    static EventStart instance;
    return &instance;
}

void EventStart::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->LockStateMachine();
    m_event = static_cast<EventId>(arg);
}

void EventStart::Execute(EggLastMech *mech) {
    if (mech->IsStopped()) {
        mech->ChangeState(Event::Instance(), m_event);
    }
}

void EventStart::Exit(EggLastMech *mech) {
    mech->UnlockStateMachine();
}

Event *Event::Instance() {
    static Event instance;
    return &instance;
}

/* Starts event index: requests StageAction::Event, records the event in m_currentEvent and
 * m_playedEvents, starts its motion, saves the boss's position and rotation, and starts its first
 * camera motion at the boss, or at the origin after moving the boss there and clearing its vectors
 * when the event does not keep the position (name inferred). */
static void BeginEvent(EggLastMech *mech, EventId index) {
    StageActionManager::Instance()->ChangeEntry(StageAction::Event, false);
    mech->m_currentEvent = index;
    mech->m_playedEvents.Set(index);
    const EventInfo *event = &s_events[index];
    mech->GetMotionControl()->PlayMotion(event->motion, 0.0f, ST_MTN_BLEND_TYPE_TRANS);
    s_savedPosition = mech->m_position;
    s_savedRotation = mech->m_rotation;
    if (event->keepPosition) {
        mech->GetCamera()->PlayMotion(event->enterCamera, mech->m_position, mech->m_rotation);
    } else {
        mech->m_position.Clear();
        mech->m_rotation.Clear();
        mech->m_acceleration.Clear();
        mech->m_velocity.Clear();
        mech->GetCamera()->PlayMotion(event->enterCamera, g_zeroVector, g_zeroRotation);
    }
}

/* Ends the current event: puts the boss back where it was when the event moved it, ends the camera
 * motion and requests StageAction::Play (name inferred). */
static void EndEvent(EggLastMech *mech) {
    const EventInfo *event = &s_events[mech->m_currentEvent];
    if (!event->keepPosition) {
        mech->m_position = s_savedPosition;
        mech->m_rotation = s_savedRotation;
    }
    mech->GetCamera()->EndMotion();
    StageActionManager::Instance()->ChangeEntry(StageAction::Play, false);
}

/* Plays the current event's sound and shows its message (name inferred). */
static void PlayEventCue(EggLastMech *mech) {
    const EventInfo *event = &s_events[mech->m_currentEvent];
    if (event->sound != 0xFFFF) {
        mech->GetEffectController()->PlaySound2D(event->sound);
    }
    if (event->message != MESSAGE_NONE) {
        EggLastMech::ShowMessage(event->message);
    }
}

void Event::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->LockStateMachine();
    mech->m_phase = 0;
    BeginEvent(mech, static_cast<EventId>(arg));
}

void Event::Execute(EggLastMech *mech) {
    g_gameState.frameTime.play.scale = 1.0f;
    switch (mech->m_phase) {
    case 0:
        PlayEventCue(mech);
        mech->m_phase = 1;
        break;
    case 1:
        if (mech->GetCamera()->IsMotionFinished()) {
            const EventInfo *event = &s_events[mech->m_currentEvent];
            if (event->executeCamera < 0) {
                switch (mech->m_currentEvent) {
                case EVENT_START:
                    mech->ChangeState(Event::Instance(), EVENT_FEVER_MISSILE);
                    break;
                case EVENT_FEVER_BOMB:
                    if (mech->GetSlotManager()->m_result.m_side == SLOT_SIDE_PLAYER) {
                        mech->ChangeState(FeverBombFailed::Instance(), 0);
                    } else {
                        mech->ChangeState(Pursuit::Instance(), 0);
                    }
                    break;
                default:
                    mech->ChangeState(Idle::Instance(), 0);
                    break;
                }
            } else {
                mech->GetCamera()->EndMotion();
                /* The player reference is released before the phase changes (USA (GUPE8P)
                 * 0x80311FF8..0x80312008). */
                {
                    boost::shared_ptr<CharInfo> player = mech->GetPlayer().lock();
                    if (player.get() == 0) {
                        mech->ChangeState(Idle::Instance(), 0);
                        return;
                    }
                    PlayerManager::Instance()->ShowPlayers();
                    switch (mech->m_currentEvent) {
                    case EVENT_FEVER_RING: {
                        SpawnFeverRings(player);
                        Angle3 rotation(
                            0.0f, std::atan2(player->m_position.x, player->m_position.z), 0.0f);
                        rotation.y = NormalizeAngle(rotation.y - DegreesToRadians(45.0f));
                        mech->GetCamera()->PlayMotion(event->executeCamera, GetArenaCenter(),
                                                      rotation);
                        break;
                    }
                    case EVENT_FEVER_PAWN:
                        WakeNearbyObjects(player);
                        mech->GetCamera()->PlayMotion(event->executeCamera, player->m_position,
                                                      player->m_rotation);
                        break;
                    case EVENT_FEVER_SHADOW:
                        FillDarkGauge();
                        mech->GetCamera()->PlayMotion(event->executeCamera, player->m_position,
                                                      player->m_rotation);
                        break;
                    default:
                        mech->ChangeState(Idle::Instance(), 0);
                        return;
                    }
                }
                mech->m_phase = 2;
            }
        }
        break;
    case 2:
        if (mech->GetCamera()->IsMotionFinished()) {
            mech->ChangeState(Idle::Instance(), 0);
        }
        break;
    }
}

void Event::Exit(EggLastMech *mech) {
    mech->UnlockStateMachine();
    EndEvent(mech);
}

Start *Start::Instance() {
    static Start instance;
    return &instance;
}

void Start::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->LockStateMachine();
}

void Start::Execute(EggLastMech *mech) {
    if (StageActionManager::Instance()->m_actionId == StageAction::Play) {
        CreateCsdOneShot("csdFiles/BChara_EDealer", "bchara", "open");
        mech->ChangeState(Event::Instance(), EVENT_START);
        EggLastMech::ShowMessage(MESSAGE_CLEAR);
    }
}

void Start::Exit(EggLastMech *mech) {
    mech->UnlockStateMachine();
}

Idle *Idle::Instance() {
    static Idle instance;
    return &instance;
}

void Idle::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_STAND, 30.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
    const float *time = reinterpret_cast<const float *>(arg);
    if (time != 0) {
        mech->GetTimer()->Set(*time);
    } else {
        mech->GetTimer()->Set(1.0f);
    }
}

void Idle::Execute(EggLastMech *mech) {
    if (mech->GetTimer()->IsExpired()) {
        mech->ChangeState(Flee::Instance(), 0);
    }
}

void Idle::Exit(EggLastMech *mech) {}

/* While ArenaGrid::IsBossInCorner is true, starts EGGLASTBOSS_TURNL or EGGLASTBOSS_TURNR when
 * EGGLASTBOSS_RUNF plays and the boss moves faster than 300; otherwise goes back from a turn to
 * EGGLASTBOSS_RUNF (name inferred). */
static void UpdateCornerMotion(EggLastMech *mech) {
    if (mech->GetArenaGrid()->IsBossInCorner()) {
        if (mech->GetMotionControl()->GetMotionId() == EggLastMechMotion::EGGLASTBOSS_RUNF &&
            mech->m_velocity.Length() > 300.0f) {
            if (mech->GetPathNavigator()->m_direction == PATH_DIRECTION_BACKWARD) {
                mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_TURNR, 10.0f,
                                                     ST_MTN_BLEND_TYPE_TRANS);
            } else {
                mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_TURNL, 10.0f,
                                                     ST_MTN_BLEND_TYPE_TRANS);
            }
        }
    } else {
        if (mech->GetMotionControl()->GetMotionId() == EggLastMechMotion::EGGLASTBOSS_TURNL ||
            mech->GetMotionControl()->GetMotionId() == EggLastMechMotion::EGGLASTBOSS_TURNR) {
            mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_RUNF, 10.0f,
                                                 ST_MTN_BLEND_TYPE_TRANS);
        }
    }
}

Flee *Flee::Instance() {
    static Flee instance;
    return &instance;
}

void Flee::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetPathNavigator()->SelectDirection(-mech->GetVectorToPlayer());
    mech->GetTimer()->Set(RandomRange(8.0f, 12.0f));
    mech->m_phase = 0;
    if (mech->GetSlotManager()->m_reaction >= 0) {
        mech->GetSlotManager()->StartNewRound();
    }
    if (mech->GetArenaGrid()->GetCellDistance() <= 2) {
        mech->m_reverseFlee = true;
    } else {
        mech->m_reverseFlee = false;
    }
    if (mech->m_reverseFlee) {
        mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_RUNR, 10.0f,
                                             ST_MTN_BLEND_TYPE_TRANS);
    } else {
        mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_RUNF, 10.0f,
                                             ST_MTN_BLEND_TYPE_TRANS);
    }
    mech->StartEffect(EFFECT_MODE_0);
    mech->StartEffect(EFFECT_MODE_3);
    mech->GetEffectController()->PlaySoundAtMech(SE_ZF047_FOOTSTEP);
}

void Flee::Execute(EggLastMech *mech) {
    if (mech->m_slotSelectedThisFrame) {
        if (mech->GetSlotManager()->AreAllDifferent()) {
            mech->GetTimer()->Set(1.0f);
        } else {
            mech->GetTimer()->Set(RandomRange(8.0f, 12.0f));
        }
    }
    if (mech->GetTimer()->IsExpired()) {
        SlotManager *slots = mech->GetSlotManager();
        slots->SelectSlot(slots->GetFirstSpinningSlot(), SLOT_SIDE_BOSS, SLOT_MARK_NONE);
        if (mech->GetSlotManager()->AreAllDifferent()) {
            mech->GetTimer()->Set(1.0f);
        } else {
            mech->GetTimer()->Set(10.0f);
            if (mech->GetSlotManager()->GetSpinningMask()) {
                mech->ChangeState(Brake::Instance(),
                                  reinterpret_cast<std::intptr_t>(
                                      static_cast<EggLastMechAIStateBase *>(Idle::Instance())));
                return;
            }
        }
    }
    if (mech->GetTimer()->GetRatio() < 0.7f && mech->GetArenaGrid()->GetCellDistance() >= 2 &&
        mech->m_reverseFlee) {
        mech->m_reverseFlee = false;
        mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_RUNF, 10.0f,
                                             ST_MTN_BLEND_TYPE_TRANS);
    }
    UpdateCornerMotion(mech);

    Vector3 destination;
    Vector3 direction;
    //! @bug SampleNextPoint returns without writing either vector when its MoveToNearestPoint call
    //! fails (USA (GUPE8P) 0x8032D568), and the code below reads both.
    /* Matching workaround: the original leaves both unset. Builds without SHADOW_MATCHING start
     * from zero vectors. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    destination = g_zeroVector;
    direction = g_zeroVector;
#endif
    mech->GetPathNavigator()->SampleNextPoint(&destination, &direction);
    float speed;
    if (mech->m_reverseFlee) {
        speed = 0.6f * mech->m_moveSpeed;
    } else {
        speed = mech->m_moveSpeed;
    }
    mech->m_acceleration = (destination - mech->m_position).Normalized() * speed;
    mech->m_acceleration -= mech->m_velocity;
    if (mech->m_reverseFlee) {
        mech->TurnYawToPosition(mech->m_position - direction, 4.0f);
    } else {
        mech->TurnYawToPosition(mech->m_position + direction, 4.0f);
    }
}

void Flee::Exit(EggLastMech *mech) {
    mech->StopEffect(EFFECT_MODE_0);
    mech->StopEffect(EFFECT_MODE_3);
}

Pursuit *Pursuit::Instance() {
    static Pursuit instance;
    return &instance;
}

void Pursuit::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_RUNF, 30.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
    mech->m_reverseFlee = false;
    mech->GetTimer()->Set(10.0f);
    mech->GetPathNavigator()->SelectDirection(mech->GetVectorToPlayer());
    m_savedSpeed = mech->m_moveSpeed;
    mech->m_moveSpeed = 800.0f;
    m_bombTimer = 0.6f;
    mech->StartEffect(EFFECT_MODE_0);
    mech->GetEffectController()->PlaySoundAtMech(SE_ZF047_FOOTSTEP);
}

void Pursuit::Execute(EggLastMech *mech) {
    if (mech->GetTimer()->IsExpired()) {
        mech->ChangeState(Brake::Instance(),
                          reinterpret_cast<std::intptr_t>(
                              static_cast<EggLastMechAIStateBase *>(Idle::Instance())));
        return;
    }
    if (mech->GetTimer()->GetRemaining() > 1.0f) {
        if ((m_bombTimer -= mech->GetDeltaTime()) < 0.0f) {
            m_bombTimer = 0.6f;
            mech->SpawnBomb(SLOT_SIDE_BOSS);
        }
    }
    UpdateCornerMotion(mech);

    Vector3 destination;
    Vector3 direction;
    //! @bug SampleNextPoint returns without writing either vector when its MoveToNearestPoint call
    //! fails (USA (GUPE8P) 0x8032D568), and the code below reads both.
    /* Matching workaround: the original leaves both unset. Builds without SHADOW_MATCHING start
     * from zero vectors. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    destination = g_zeroVector;
    direction = g_zeroVector;
#endif
    mech->GetPathNavigator()->SampleNextPoint(&destination, &direction);
    float speed = mech->m_moveSpeed;
    mech->m_acceleration = (destination - mech->m_position).Normalized() * speed;
    mech->m_acceleration -= mech->m_velocity;
    mech->TurnYawToPosition(mech->m_position + direction, -1.0f);
}

void Pursuit::Exit(EggLastMech *mech) {
    mech->m_moveSpeed = m_savedSpeed;
    mech->StopEffect(EFFECT_MODE_2);
    mech->StopEffect(EFFECT_MODE_0);
}

Brake *Brake::Instance() {
    static Brake instance;
    return &instance;
}

void Brake::Enter(EggLastMech *mech, std::intptr_t arg) {
    m_next = reinterpret_cast<EggLastMechAIStateBase *>(arg);
    if (mech->m_reverseFlee) {
        mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_STOPR, 10.0f,
                                             ST_MTN_BLEND_TYPE_TRANS);
    } else {
        mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_STOPF, 10.0f,
                                             ST_MTN_BLEND_TYPE_TRANS);
    }
    mech->StartEffect(EFFECT_MODE_4);
    mech->GetEffectController()->PlaySoundAtMech(SE_ZF048_STOP);
}

void Brake::Execute(EggLastMech *mech) {
    if (mech->IsStopped()) {
        mech->ChangeState(m_next, 0);
    }
}

void Brake::Exit(EggLastMech *mech) {
    mech->StopEffect(EFFECT_MODE_4);
}

FeverMissile *FeverMissile::Instance() {
    static FeverMissile instance;
    return &instance;
}

void FeverMissile::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_STAND, 10.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
    mech->m_phase = 0;
}

void FeverMissile::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->IsStopped()) {
            mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVERMSLNOCAM,
                                                 10.0f, ST_MTN_BLEND_TYPE_TRANS);
            mech->GetEffectController()->PlaySoundAtMech(SE_ZF060_MISSILEFEVER1);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->GetMotionControl()->HasReachedMotionEnd()) {
            if (mech->GetSlotManager()->m_result.m_side == SLOT_SIDE_PLAYER) {
                /* Matching workaround: the original sets this float to 2.5 when it first gets here,
                 * so its initialiser calls an inline function. MetersToUnits gives that code, but
                 * a time is no length. Revisit if the function for times is found. */
                static const float s_idleTime = MetersToUnits(0.25f);
                mech->ChangeState(Idle::Instance(), reinterpret_cast<std::intptr_t>(&s_idleTime));
            } else {
                mech->ChangeState(Idle::Instance(), 0);
            }
        }
        break;
    }
}

void FeverMissile::Exit(EggLastMech *mech) {}

FeverBomb *FeverBomb::Instance() {
    static FeverBomb instance;
    return &instance;
}

void FeverBomb::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_STAND, 10.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
    mech->m_phase = 0;
}

void FeverBomb::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->IsStopped()) {
            mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVERBOMBNOCAM,
                                                 10.0f, ST_MTN_BLEND_TYPE_TRANS);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->GetMotionControl()->HasReachedMotionEnd()) {
            if (mech->GetSlotManager()->m_result.m_side == SLOT_SIDE_PLAYER) {
                mech->ChangeState(FeverBombFailed::Instance(), 0);
            } else {
                mech->ChangeState(Pursuit::Instance(), 0);
            }
        }
        break;
    }
}

void FeverBomb::Exit(EggLastMech *mech) {}

FeverBombFailed *FeverBombFailed::Instance() {
    static FeverBombFailed instance;
    return &instance;
}

void FeverBombFailed::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVERBOMBFAILEDA, 10.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
    mech->GetTimer()->Set(5.0f / 6.0f);
    mech->m_phase = 0;
}

void FeverBombFailed::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->GetTimer()->IsExpired()) {
            mech->GetEffectController()->PlaySoundAtMech(SE_ZF055_DAMAGE2);
            mech->StartEffect(EFFECT_MODE_1);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->GetMotionControl()->HasReachedMotionEnd()) {
            mech->SpawnBomb(SLOT_SIDE_PLAYER);
            mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVERBOMBFAILEDB,
                                                 10.0f, ST_MTN_BLEND_TYPE_TRANS);
            mech->GetTimer()->Set(2.0f);
            mech->m_phase = 2;
        }
        break;
    case 2:
        if (mech->GetTimer()->IsExpired()) {
            mech->StopEffect(EFFECT_MODE_1);
            mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVERBOMBFAILEDC,
                                                 10.0f, ST_MTN_BLEND_TYPE_TRANS);
            mech->m_phase = 3;
        }
        break;
    case 3:
        if (mech->GetMotionControl()->HasReachedMotionEnd()) {
            mech->ChangeState(Idle::Instance(), 0);
        }
        break;
    }
}

void FeverBombFailed::Exit(EggLastMech *mech) {
    mech->StopEffect(EFFECT_MODE_1);
}

FeverPawn *FeverPawn::Instance() {
    static FeverPawn instance;
    return &instance;
}

void FeverPawn::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVEROTHERNOCAM, 30.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
    mech->GetEffectController()->PlaySoundAtMech(SE_ZF063_PAWNFEVER1);
}

void FeverPawn::Execute(EggLastMech *mech) {
    if (mech->GetMotionControl()->HasReachedMotionEnd()) {
        boost::shared_ptr<CharInfo> player = mech->GetPlayer().lock();
        if (player.get() != 0) {
            WakeNearbyObjects(player);
            mech->GetEffectController()->PlaySoundAtMech(SE_ZF064_PAWNFEVER2);
        }
        mech->ChangeState(Idle::Instance(), 0);
    }
}

void FeverPawn::Exit(EggLastMech *mech) {}

FeverShadow *FeverShadow::Instance() {
    static FeverShadow instance;
    return &instance;
}

void FeverShadow::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetEffectController()->PlaySoundAtMech(SE_ZF067_SHADOWFEVER);
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVEROTHERNOCAM, 30.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
}

void FeverShadow::Execute(EggLastMech *mech) {
    if (mech->GetMotionControl()->HasReachedMotionEnd()) {
        FillDarkGauge();
        mech->ChangeState(Idle::Instance(), 0);
    }
}

void FeverShadow::Exit(EggLastMech *mech) {}

FeverRing *FeverRing::Instance() {
    static FeverRing instance;
    return &instance;
}

void FeverRing::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_FEVEROTHERNOCAM, 30.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
}

void FeverRing::Execute(EggLastMech *mech) {
    if (mech->GetMotionControl()->HasReachedMotionEnd()) {
        boost::shared_ptr<CharInfo> player = mech->GetPlayer().lock();
        if (player.get() != 0) {
            SpawnFeverRings(player);
        }
        mech->ChangeState(Idle::Instance(), 0);
    }
}

void FeverRing::Exit(EggLastMech *mech) {}

/* Wakes the objects of the group (name inferred): SetControl::Wakeup uses the low byte of group as
 * the com id, so a cleared cell (-1) wakes the objects with the com id 255, not every object.
 * Matching workaround: an inferred inline wrapper. BreakTime::Execute calls GetArenaGrid and
 * GetPlayerCell out of line for the group (USA (GUPE8P) 0x80310274 and 0x80310278), as MWCC does
 * for the arguments of an inline call that makes up a whole statement. A direct call to
 * SetControl::Wakeup expands both. Revisit if a direct form is found that keeps both calls out of
 * line. */
static inline void WakeUpGroup(int group) {
    SetControl::Wakeup(group);
}

BreakTime *BreakTime::Instance() {
    static BreakTime instance;
    return &instance;
}

void BreakTime::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetMotionControl()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_STAND, 30.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
    mech->GetTimer()->Set(1.0f);
}

void BreakTime::Execute(EggLastMech *mech) {
    if (mech->GetTimer()->IsExpired()) {
        WakeUpGroup(mech->GetArenaGrid()->GetPlayerCell());
        mech->ChangeState(Flee::Instance(), 0);
    }
}

void BreakTime::Exit(EggLastMech *mech) {}

End *End::Instance() {
    static End instance;
    return &instance;
}

void End::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->LockStateMachine();
    mech->m_phase = 0;
    BeginEvent(mech, EVENT_END);
    PlayEventCue(mech);
}

void End::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->GetCamera()->GetRemainingTime() < 180.0f) {
            EggLastMechSlotDisp2D::UnloadProject();
            StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
            mech->m_phase = 1;
        }
        break;
    case 1:
        break;
    }
}

void End::Exit(EggLastMech *mech) {
    mech->UnlockStateMachine();
}

} // namespace AIState
} // namespace EggLastMech
