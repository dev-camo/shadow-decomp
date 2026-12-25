#include "Game/EggLastMechAIState.h"
#include "Game/AngleConversion.h"
#include "Game/CsdOneShot.h"
#include "Game/EggLastMechCamera.h"
#include "Game/EggLastMechTask.h"
#include "Game/MetersToUnits.h"
#include "Game/PlayerManage.h"
#include "Game/SharedConstants.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/SetControl.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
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

/* The events by number, which BeginEvent stores in the boss's m_currentEvent. The number must be 0
 * to 7: BeginEvent and the Event state index the table without a check. */
static const EventInfo s_events[] = {
    /* 0 */ {24, -1, 13, 0xFFFF, MESSAGE_START, false},
    /* 1 */ {18, -1, 1, 0x7F37, MESSAGE_HALF_HEALTH, true},
    /* 2 */ {19, -1, 2, 0x7F38, MESSAGE_END, false},
    /* 3 */ {23, 22, 7, 0xFFFF, MESSAGE_NONE, true},
    /* 4 */ {20, -1, 3, 0xFFFF, MESSAGE_NONE, true},
    /* 5 */ {23, 22, 7, 0xFFFF, MESSAGE_NONE, true},
    /* 6 */ {21, -1, 5, 0xFFFF, MESSAGE_NONE, true},
    /* 7 */ {23, 22, 7, 0xFFFF, MESSAGE_NONE, true},
};

/* The boss's position and rotation before an event that moves it (names inferred). */
static Vector3 s_savedPosition(0.0f, 0.0f, 0.0f);
static UnkRotation3 s_savedRotation;
/* Nothing in this file reads this value; that it is a length is inferred. */
static const float s_unusedValue = MetersToUnits(30.0f);
/* The distance from the player within which FeverPawn wakes objects (name inferred). */
static const float s_wakeUpRange = MetersToUnits(10.0f);

/* Passes lbl_805F4BF0 (30000) to entry 1 (the dark gauge) of UnkManager_80079808::field_0x70C via
 * fn_8016F178 (name inferred). */
static void FillDarkGauge() {
    fn_8016F178(&UnkManager_80079808::Instance()->field_0x70C, 1, lbl_805F4BF0);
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

/* Starts event index: passes StageAction::Event to the manager's fn_80175EEC, records the event in
 * m_currentEvent and m_playedEvents, starts its motion, saves the boss's position and rotation, and
 * starts its first camera motion at the boss, or at the origin after moving the boss there and
 * clearing its vectors when the event does not keep the position (name inferred). */
static void BeginEvent(EggLastMech *mech, EventId index) {
    UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Event, false);
    mech->m_currentEvent = index;
    mech->m_playedEvents.Set(index);
    const EventInfo *event = &s_events[index];
    mech->GetMotionControl()->fn_801A4898(event->motion, ST_MTN_BLEND_TYPE_TRANS, 0.0f);
    s_savedPosition = mech->m_position;
    s_savedRotation = mech->m_rotation;
    if (event->keepPosition) {
        mech->GetCamera()->PlayMotion(event->enterCamera, mech->m_position, mech->m_rotation);
    } else {
        mech->m_position.Clear();
        fn_8040E970(&mech->m_rotation);
        mech->field_0x24.Clear();
        mech->field_0x18.Clear();
        mech->GetCamera()->PlayMotion(event->enterCamera, lbl_805E07A0, lbl_805E07B8);
    }
}

/* Ends the current event: puts the boss back where it was when the event moved it, ends the
 * camera motion and passes StageAction::Play to the manager's fn_80175EEC (name inferred). */
static void EndEvent(EggLastMech *mech) {
    const EventInfo *event = &s_events[mech->m_currentEvent];
    if (!event->keepPosition) {
        mech->m_position = s_savedPosition;
        mech->m_rotation = s_savedRotation;
    }
    mech->GetCamera()->EndMotion();
    UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Play, false);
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
    g_gameState.frameTime.playTimeScale = 1.0f;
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
                    fn_800A8DFC(UnkManager_80074194::Instance());
                    switch (mech->m_currentEvent) {
                    case EVENT_FEVER_RING: {
                        SpawnFeverRings(player);
                        UnkRotation3 rotation(
                            0.0f, std::atan2(player->m_position.x, player->m_position.z), 0.0f);
                        rotation.y = fn_8040E99C(rotation.y - DegreesToRadians(45.0f));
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
    if (UnkManager_80074470::Instance()->field_0x8 == StageAction::Play) {
        fn_8035367C("csdFiles/BChara_EDealer", "bchara", "open");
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
    mech->GetMotionControl()->fn_801A4898(12, ST_MTN_BLEND_TYPE_TRANS, 30.0f);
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

/* While ArenaGrid::IsBossInCorner is true, starts motion 14 or 15 when motion 10 plays and the
 * boss moves faster than 300; otherwise goes back from motion 14 or 15 to 10 (name inferred). */
static void UpdateCornerMotion(EggLastMech *mech) {
    if (mech->GetArenaGrid()->IsBossInCorner()) {
        if (mech->GetMotionControl()->fn_801A4494() == 10 && mech->field_0x18.Length() > 300.0f) {
            if (mech->GetPathNavigator()->m_direction == 1) {
                mech->GetMotionControl()->fn_801A4898(15, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
            } else {
                mech->GetMotionControl()->fn_801A4898(14, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
            }
        }
    } else {
        if (mech->GetMotionControl()->fn_801A4494() == 14 ||
            mech->GetMotionControl()->fn_801A4494() == 15) {
            mech->GetMotionControl()->fn_801A4898(10, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
        }
    }
}

Flee *Flee::Instance() {
    static Flee instance;
    return &instance;
}

void Flee::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetPathNavigator()->SelectDirection(-mech->GetVectorToPlayer());
    mech->GetTimer()->Set(fn_8040EC80(8.0f, 12.0f));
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
        mech->GetMotionControl()->fn_801A4898(11, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    } else {
        mech->GetMotionControl()->fn_801A4898(10, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    }
    mech->StartEffect(EFFECT_MODE_0);
    mech->StartEffect(EFFECT_MODE_3);
    mech->GetEffectController()->PlaySoundAtMech(0x7F2F);
}

void Flee::Execute(EggLastMech *mech) {
    if (mech->m_slotSelectedThisFrame) {
        if (mech->GetSlotManager()->AreAllDifferent()) {
            mech->GetTimer()->Set(1.0f);
        } else {
            mech->GetTimer()->Set(fn_8040EC80(8.0f, 12.0f));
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
        mech->GetMotionControl()->fn_801A4898(10, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    }
    UpdateCornerMotion(mech);

    Vector3 destination;
    Vector3 direction;
    //! @bug SampleNextPoint returns without writing either vector when its fn_80018150 call fails
    //! (USA (GUPE8P) 0x8032D568), and the code below reads both.
    /* Matching workaround: the original leaves both unset. Builds without SHADOW_MATCHING start
     * from zero vectors. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    destination = lbl_805E07A0;
    direction = lbl_805E07A0;
#endif
    mech->GetPathNavigator()->SampleNextPoint(&destination, &direction);
    float speed;
    if (mech->m_reverseFlee) {
        speed = 0.6f * mech->field_0xAC;
    } else {
        speed = mech->field_0xAC;
    }
    mech->field_0x24 = (destination - mech->m_position).Normalized() * speed;
    mech->field_0x24 -= mech->field_0x18;
    if (mech->m_reverseFlee) {
        mech->fn_8029EB5C(mech->m_position - direction, 4.0f);
    } else {
        mech->fn_8029EB5C(mech->m_position + direction, 4.0f);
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
    mech->GetMotionControl()->fn_801A4898(10, ST_MTN_BLEND_TYPE_TRANS, 30.0f);
    mech->m_reverseFlee = false;
    mech->GetTimer()->Set(10.0f);
    mech->GetPathNavigator()->SelectDirection(mech->GetVectorToPlayer());
    m_savedSpeed = mech->field_0xAC;
    mech->field_0xAC = 800.0f;
    m_bombTimer = 0.6f;
    mech->StartEffect(EFFECT_MODE_0);
    mech->GetEffectController()->PlaySoundAtMech(0x7F2F);
}

void Pursuit::Execute(EggLastMech *mech) {
    if (mech->GetTimer()->IsExpired()) {
        mech->ChangeState(Brake::Instance(),
                          reinterpret_cast<std::intptr_t>(
                              static_cast<EggLastMechAIStateBase *>(Idle::Instance())));
        return;
    }
    if (mech->GetTimer()->GetRemaining() > 1.0f) {
        if ((m_bombTimer -= mech->fn_8019FFE0()) < 0.0f) {
            m_bombTimer = 0.6f;
            mech->SpawnBomb(SLOT_SIDE_BOSS);
        }
    }
    UpdateCornerMotion(mech);

    Vector3 destination;
    Vector3 direction;
    //! @bug SampleNextPoint returns without writing either vector when its fn_80018150 call fails
    //! (USA (GUPE8P) 0x8032D568), and the code below reads both.
    /* Matching workaround: the original leaves both unset. Builds without SHADOW_MATCHING start
     * from zero vectors. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    destination = lbl_805E07A0;
    direction = lbl_805E07A0;
#endif
    mech->GetPathNavigator()->SampleNextPoint(&destination, &direction);
    float speed = mech->field_0xAC;
    mech->field_0x24 = (destination - mech->m_position).Normalized() * speed;
    mech->field_0x24 -= mech->field_0x18;
    mech->fn_8029EB5C(mech->m_position + direction, -1.0f);
}

void Pursuit::Exit(EggLastMech *mech) {
    mech->field_0xAC = m_savedSpeed;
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
        mech->GetMotionControl()->fn_801A4898(21, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    } else {
        mech->GetMotionControl()->fn_801A4898(20, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    }
    mech->StartEffect(EFFECT_MODE_4);
    mech->GetEffectController()->PlaySoundAtMech(0x7F30);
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
    mech->GetMotionControl()->fn_801A4898(12, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    mech->m_phase = 0;
}

void FeverMissile::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->IsStopped()) {
            mech->GetMotionControl()->fn_801A4898(6, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
            mech->GetEffectController()->PlaySoundAtMech(0x7F3C);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->GetMotionControl()->fn_801A4810()) {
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
    mech->GetMotionControl()->fn_801A4898(12, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    mech->m_phase = 0;
}

void FeverBomb::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->IsStopped()) {
            mech->GetMotionControl()->fn_801A4898(4, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->GetMotionControl()->fn_801A4810()) {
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
    mech->GetMotionControl()->fn_801A4898(17, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
    mech->GetTimer()->Set(5.0f / 6.0f);
    mech->m_phase = 0;
}

void FeverBombFailed::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->GetTimer()->IsExpired()) {
            mech->GetEffectController()->PlaySoundAtMech(0x7F37);
            mech->StartEffect(EFFECT_MODE_1);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->GetMotionControl()->fn_801A4810()) {
            mech->SpawnBomb(SLOT_SIDE_PLAYER);
            mech->GetMotionControl()->fn_801A4898(18, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
            mech->GetTimer()->Set(2.0f);
            mech->m_phase = 2;
        }
        break;
    case 2:
        if (mech->GetTimer()->IsExpired()) {
            mech->StopEffect(EFFECT_MODE_1);
            mech->GetMotionControl()->fn_801A4898(19, ST_MTN_BLEND_TYPE_TRANS, 10.0f);
            mech->m_phase = 3;
        }
        break;
    case 3:
        if (mech->GetMotionControl()->fn_801A4810()) {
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
    mech->GetMotionControl()->fn_801A4898(8, ST_MTN_BLEND_TYPE_TRANS, 30.0f);
    mech->GetEffectController()->PlaySoundAtMech(0x7F3F);
}

void FeverPawn::Execute(EggLastMech *mech) {
    if (mech->GetMotionControl()->fn_801A4810()) {
        boost::shared_ptr<CharInfo> player = mech->GetPlayer().lock();
        if (player.get() != 0) {
            WakeNearbyObjects(player);
            mech->GetEffectController()->PlaySoundAtMech(0x7F40);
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
    mech->GetEffectController()->PlaySoundAtMech(0x7F47);
    mech->GetMotionControl()->fn_801A4898(8, ST_MTN_BLEND_TYPE_TRANS, 30.0f);
}

void FeverShadow::Execute(EggLastMech *mech) {
    if (mech->GetMotionControl()->fn_801A4810()) {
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
    mech->GetMotionControl()->fn_801A4898(8, ST_MTN_BLEND_TYPE_TRANS, 30.0f);
}

void FeverRing::Execute(EggLastMech *mech) {
    if (mech->GetMotionControl()->fn_801A4810()) {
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
    mech->GetMotionControl()->fn_801A4898(12, ST_MTN_BLEND_TYPE_TRANS, 30.0f);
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
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Goal, false);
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
