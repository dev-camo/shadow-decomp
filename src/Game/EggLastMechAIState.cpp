#include "Game/EggLastMechAIState.h"
#include "Game/AngleConversion.h"
#include "Game/CsdOneShot.h"
#include "Game/EggLastMechCamera.h"
#include "Game/EggLastMechTask.h"
#include "Game/PlayerManage.h"
#include "Game/SharedConstants.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include <cmath>

namespace EggLastMech {
namespace AIState {

/* An event that the Event state plays (names inferred from their use). */
struct EventInfo {
    /* The camera motion played when the event starts (EggLastMechCamera::fn_8031309C). */
    /* 0x00 */ int enterCamera;
    /* The camera motion played at the player once the first has ended, or -1 when the event ends
     * there. */
    /* 0x04 */ int executeCamera;
    /* 0x08 */ u16 motion;
    /* The sound played when the event starts, or 0xFFFF for none. */
    /* 0x0A */ u16 sound;
    /* The message shown when the event starts (EggLastMech::fn_802FAB88), or -1 for none. */
    /* 0x0C */ int message;
    /* Whether the boss stays where it is. Otherwise the event moves it to the origin and Exit
     * puts it back. */
    /* 0x10 */ bool keepPosition;
};
CHECK_SIZEOF(EventInfo, 0x14);

/* The events by number, which fn_80312174 stores in the boss's field_0x10C. The number must be 0
 * to 7: fn_80312174 and the Event state index the table without a check. */
static const EventInfo s_events[] = {
    /* 0 */ {24, -1, 13, 0xFFFF, 0, false},
    /* 1 */ {18, -1, 1, 0x7F37, 2, true},
    /* 2 */ {19, -1, 2, 0x7F38, 3, false},
    /* 3 */ {23, 22, 7, 0xFFFF, -1, true},
    /* 4 */ {20, -1, 3, 0xFFFF, -1, true},
    /* 5 */ {23, 22, 7, 0xFFFF, -1, true},
    /* 6 */ {21, -1, 5, 0xFFFF, -1, true},
    /* 7 */ {23, 22, 7, 0xFFFF, -1, true},
};

/* The boss's position and rotation before an event that moves it (names inferred). */
static Vector3 s_savedPosition(0.0f, 0.0f, 0.0f);
static UnkRotation3 s_savedRotation(0.0f, 0.0f, 0.0f);
/* Nothing in this file reads this float; the original only stores 300 in it at startup.
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the original type of this variable
 * and gives it the startup store of the original (a constant float initialiser would be emitted as
 * initialised data instead). Revisit when the original wrapper type or a reader is found. */
static UnkStartupFloat_800E2570 s_unusedValue(300.0f);
/* The distance from the player within which FeverPawn wakes objects (name inferred).
 * Matching workaround: as for s_unusedValue, the original stores 100 in it at startup; revisit
 * when the original wrapper type is found. */
static const float s_wakeUpRange = UnkStartupFloat_800E2570(100.0f).value;

/* Passes 30000 to entry 1 of the state at 0x70C of UnkManager_80079808 (fn_8016F178). */
static void fn_80312600() {
    fn_8016F178(&UnkManager_80079808::Instance()->field_0x70C, 1, lbl_805F4BF0);
}

/* Creates the fever ring generator at the position that EggLastMech::fn_80334918 returns, with
 * 30 (fn_803577D4). The player is not used. */
static void fn_803125B4(const boost::shared_ptr<CharInfo> &player) {
    UnkParams_803577D4 params;
    params.position = fn_80334918();
    params.field_0xC = 30;
    fn_803577D4(&params);
}

/* Wakes the objects of group 100 within s_wakeUpRange of the player (fn_801ED4B0). */
static void fn_80312584(const boost::shared_ptr<CharInfo> &player) {
    fn_801ED4B0(100, player->m_position, s_wakeUpRange * s_wakeUpRange);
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
    mech->fn_802FCFD0();
    m_event = arg;
}

void EventStart::Execute(EggLastMech *mech) {
    if (mech->fn_802FAC7C()) {
        mech->fn_802FCFE4(Event::Instance(), m_event);
    }
}

void EventStart::Exit(EggLastMech *mech) {
    mech->fn_802FCFBC();
}

Event *Event::Instance() {
    static Event instance;
    return &instance;
}

/* Starts event index: passes 4 to the manager's fn_80175EEC, records the event in field_0x10C and
 * field_0x110, starts its motion, saves the boss's position and rotation, and starts its first
 * camera motion at the boss, or at the origin after moving the boss there and clearing its
 * vectors when the event does not keep the position. */
static void fn_80312174(EggLastMech *mech, int index) {
    UnkManager_80074470::Instance()->fn_80175EEC(4, false);
    mech->field_0x10C = index;
    mech->field_0x110.Set(index);
    const EventInfo *event = &s_events[index];
    mech->fn_802FB5F4()->fn_801A4898(event->motion, MOTION_BLEND_TIMED, 0.0f);
    s_savedPosition = mech->m_position;
    s_savedRotation = mech->m_rotation;
    if (event->keepPosition) {
        mech->GetCamera()->fn_8031309C(event->enterCamera, mech->m_position, mech->m_rotation);
    } else {
        mech->m_position.Clear();
        fn_8040E970(&mech->m_rotation);
        mech->field_0x24.Clear();
        mech->field_0x18.Clear();
        mech->GetCamera()->fn_8031309C(event->enterCamera, lbl_805E07A0, lbl_805E07B8);
    }
}

/* Ends the current event: puts the boss back where it was when the event moved it, ends the
 * camera motion and passes 3 to the manager's fn_80175EEC. */
static void fn_803120EC(EggLastMech *mech) {
    const EventInfo *event = &s_events[mech->field_0x10C];
    if (!event->keepPosition) {
        mech->m_position = s_savedPosition;
        mech->m_rotation = s_savedRotation;
    }
    mech->GetCamera()->fn_80312814();
    UnkManager_80074470::Instance()->fn_80175EEC(3, false);
}

/* Plays the current event's sound and shows its message. */
static void fn_80312090(EggLastMech *mech) {
    const EventInfo *event = &s_events[mech->field_0x10C];
    if (event->sound != 0xFFFF) {
        mech->field_0xFC->fn_80336B1C(event->sound);
    }
    if (event->message != -1) {
        EggLastMech::fn_802FAB88(event->message);
    }
}

void Event::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FCFD0();
    mech->m_phase = 0;
    fn_80312174(mech, arg);
}

void Event::Execute(EggLastMech *mech) {
    lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
    switch (mech->m_phase) {
    case 0:
        fn_80312090(mech);
        mech->m_phase = 1;
        break;
    case 1:
        if (mech->GetCamera()->fn_8031280C()) {
            const EventInfo *event = &s_events[mech->field_0x10C];
            if (event->executeCamera < 0) {
                switch (mech->field_0x10C) {
                case 0:
                    mech->fn_802FCFE4(Event::Instance(), 6);
                    break;
                case 4:
                    if (mech->GetField0xEC()->field_0x8.field_0x10 == 0) {
                        mech->fn_802FCFE4(FeverBombFailed::Instance(), 0);
                    } else {
                        mech->fn_802FCFE4(Pursuit::Instance(), 0);
                    }
                    break;
                default:
                    mech->fn_802FCFE4(Idle::Instance(), 0);
                    break;
                }
            } else {
                mech->GetCamera()->fn_80312814();
                /* The player reference is released before the phase changes (USA (GUPE8P)
                 * 0x80311FF8..0x80312008). */
                {
                    boost::shared_ptr<CharInfo> player = mech->fn_802FB1B8().lock();
                    if (player.get() == 0) {
                        mech->fn_802FCFE4(Idle::Instance(), 0);
                        return;
                    }
                    fn_800A8DFC(UnkManager_80074194::Instance());
                    switch (mech->field_0x10C) {
                    case 7: {
                        fn_803125B4(player);
                        UnkRotation3 rotation(
                            0.0f, std::atan2(player->m_position.x, player->m_position.z), 0.0f);
                        rotation.y = fn_8040E99C(rotation.y - DegreesToRadians(45.0f));
                        mech->GetCamera()->fn_8031309C(event->executeCamera, fn_80334918(),
                                                       rotation);
                        break;
                    }
                    case 3:
                        fn_80312584(player);
                        mech->GetCamera()->fn_8031309C(event->executeCamera, player->m_position,
                                                       player->m_rotation);
                        break;
                    case 5:
                        fn_80312600();
                        mech->GetCamera()->fn_8031309C(event->executeCamera, player->m_position,
                                                       player->m_rotation);
                        break;
                    default:
                        mech->fn_802FCFE4(Idle::Instance(), 0);
                        return;
                    }
                }
                mech->m_phase = 2;
            }
        }
        break;
    case 2:
        if (mech->GetCamera()->fn_8031280C()) {
            mech->fn_802FCFE4(Idle::Instance(), 0);
        }
        break;
    }
}

void Event::Exit(EggLastMech *mech) {
    mech->fn_802FCFBC();
    fn_803120EC(mech);
}

Start *Start::Instance() {
    static Start instance;
    return &instance;
}

void Start::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FCFD0();
}

void Start::Execute(EggLastMech *mech) {
    if (UnkManager_80074470::Instance()->field_0x8 == 3) {
        fn_8035367C("csdFiles/BChara_EDealer", "bchara", "open");
        mech->fn_802FCFE4(Event::Instance(), 0);
        EggLastMech::fn_802FAB88(-2);
    }
}

void Start::Exit(EggLastMech *mech) {
    mech->fn_802FCFBC();
}

Idle *Idle::Instance() {
    static Idle instance;
    return &instance;
}

void Idle::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FB5F4()->fn_801A4898(12, MOTION_BLEND_TIMED, 30.0f);
    const float *time = reinterpret_cast<const float *>(arg);
    if (time != 0) {
        mech->GetTimer()->Set(*time);
    } else {
        mech->GetTimer()->Set(1.0f);
    }
}

void Idle::Execute(EggLastMech *mech) {
    if (mech->GetTimer()->IsExpired()) {
        mech->fn_802FCFE4(Flee::Instance(), 0);
    }
}

void Idle::Exit(EggLastMech *mech) {}

/* While the part at 0xF8 says so (Unk80334C78::fn_8033496C), starts motion 14 or 15 when motion
 * 10 plays and the boss moves faster than 300; otherwise goes back from motion 14 or 15 to 10. */
static void fn_80311900(EggLastMech *mech) {
    if (mech->GetField0xF8()->fn_8033496C()) {
        if (mech->fn_802FB5F4()->fn_801A4494() == 10 && mech->field_0x18.Length() > 300.0f) {
            if (mech->GetField0xF0()->field_0x5C == 1) {
                mech->fn_802FB5F4()->fn_801A4898(15, MOTION_BLEND_TIMED, 10.0f);
            } else {
                mech->fn_802FB5F4()->fn_801A4898(14, MOTION_BLEND_TIMED, 10.0f);
            }
        }
    } else {
        if (mech->fn_802FB5F4()->fn_801A4494() == 14 || mech->fn_802FB5F4()->fn_801A4494() == 15) {
            mech->fn_802FB5F4()->fn_801A4898(10, MOTION_BLEND_TIMED, 10.0f);
        }
    }
}

Flee *Flee::Instance() {
    static Flee instance;
    return &instance;
}

void Flee::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->GetField0xF0()->fn_8032D674(-mech->fn_802FB504());
    mech->GetTimer()->Set(fn_8040EC80(8.0f, 12.0f));
    mech->m_phase = 0;
    if (mech->GetField0xEC()->field_0x4 >= 0) {
        mech->GetField0xEC()->fn_80313C8C();
    }
    if (mech->GetField0xF8()->fn_803349A0() <= 2) {
        mech->field_0x124 = true;
    } else {
        mech->field_0x124 = false;
    }
    if (mech->field_0x124) {
        mech->fn_802FB5F4()->fn_801A4898(11, MOTION_BLEND_TIMED, 10.0f);
    } else {
        mech->fn_802FB5F4()->fn_801A4898(10, MOTION_BLEND_TIMED, 10.0f);
    }
    mech->fn_802FB644(0);
    mech->fn_802FB644(3);
    mech->field_0xFC->fn_80336B58(0x7F2F);
}

void Flee::Execute(EggLastMech *mech) {
    if (mech->field_0x105) {
        if (mech->GetField0xEC()->fn_80314190()) {
            mech->GetTimer()->Set(1.0f);
        } else {
            mech->GetTimer()->Set(fn_8040EC80(8.0f, 12.0f));
        }
    }
    if (mech->GetTimer()->IsExpired()) {
        Unk803142C0 *reaction = mech->GetField0xEC();
        reaction->fn_80314004(reaction->fn_80313F48(), 1, UNK_CHOICE_NONE);
        if (mech->GetField0xEC()->fn_80314190()) {
            mech->GetTimer()->Set(1.0f);
        } else {
            mech->GetTimer()->Set(10.0f);
            if (mech->GetField0xEC()->GetField0x54()) {
                mech->fn_802FCFE4(Brake::Instance(),
                                  reinterpret_cast<std::intptr_t>(
                                      static_cast<EggLastMechAIStateBase *>(Idle::Instance())));
                return;
            }
        }
    }
    if (mech->GetTimer()->GetRatio() < 0.7f && mech->GetField0xF8()->fn_803349A0() >= 2 &&
        mech->field_0x124) {
        mech->field_0x124 = false;
        mech->fn_802FB5F4()->fn_801A4898(10, MOTION_BLEND_TIMED, 10.0f);
    }
    fn_80311900(mech);

    Vector3 destination;
    Vector3 direction;
    //! @bug fn_8032D518 returns without writing either vector when its fn_80018150 call fails
    //! (USA (GUPE8P) 0x8032D568), and the code below reads both.
    /* Matching workaround: the original leaves both unset. Builds without SHADOW_MATCHING start
     * from zero vectors. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    destination = lbl_805E07A0;
    direction = lbl_805E07A0;
#endif
    mech->GetField0xF0()->fn_8032D518(&destination, &direction);
    float speed;
    if (mech->field_0x124) {
        speed = 0.6f * mech->field_0xAC;
    } else {
        speed = mech->field_0xAC;
    }
    mech->field_0x24 = (destination - mech->m_position).Normalized() * speed;
    mech->field_0x24 -= mech->field_0x18;
    if (mech->field_0x124) {
        fn_8029EB5C(mech, mech->m_position - direction, 4.0f);
    } else {
        fn_8029EB5C(mech, mech->m_position + direction, 4.0f);
    }
}

void Flee::Exit(EggLastMech *mech) {
    mech->fn_802FB618(0);
    mech->fn_802FB618(3);
}

Pursuit *Pursuit::Instance() {
    static Pursuit instance;
    return &instance;
}

void Pursuit::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FB5F4()->fn_801A4898(10, MOTION_BLEND_TIMED, 30.0f);
    mech->field_0x124 = false;
    mech->GetTimer()->Set(10.0f);
    mech->GetField0xF0()->fn_8032D674(mech->fn_802FB504());
    m_savedSpeed = mech->field_0xAC;
    mech->field_0xAC = 800.0f;
    m_effectTimer = 0.6f;
    mech->fn_802FB644(0);
    mech->field_0xFC->fn_80336B58(0x7F2F);
}

void Pursuit::Execute(EggLastMech *mech) {
    if (mech->GetTimer()->IsExpired()) {
        mech->fn_802FCFE4(Brake::Instance(),
                          reinterpret_cast<std::intptr_t>(
                              static_cast<EggLastMechAIStateBase *>(Idle::Instance())));
        return;
    }
    if (mech->GetTimer()->GetRemaining() > 1.0f) {
        if ((m_effectTimer -= mech->fn_8019FFE0()) < 0.0f) {
            m_effectTimer = 0.6f;
            mech->fn_802FACE8(1);
        }
    }
    fn_80311900(mech);

    Vector3 destination;
    Vector3 direction;
    //! @bug fn_8032D518 returns without writing either vector when its fn_80018150 call fails
    //! (USA (GUPE8P) 0x8032D568), and the code below reads both.
    /* Matching workaround: the original leaves both unset. Builds without SHADOW_MATCHING start
     * from zero vectors. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    destination = lbl_805E07A0;
    direction = lbl_805E07A0;
#endif
    mech->GetField0xF0()->fn_8032D518(&destination, &direction);
    float speed = mech->field_0xAC;
    mech->field_0x24 = (destination - mech->m_position).Normalized() * speed;
    mech->field_0x24 -= mech->field_0x18;
    fn_8029EB5C(mech, mech->m_position + direction, -1.0f);
}

void Pursuit::Exit(EggLastMech *mech) {
    mech->field_0xAC = m_savedSpeed;
    mech->fn_802FB618(2);
    mech->fn_802FB618(0);
}

Brake *Brake::Instance() {
    static Brake instance;
    return &instance;
}

void Brake::Enter(EggLastMech *mech, std::intptr_t arg) {
    m_next = reinterpret_cast<EggLastMechAIStateBase *>(arg);
    if (mech->field_0x124) {
        mech->fn_802FB5F4()->fn_801A4898(21, MOTION_BLEND_TIMED, 10.0f);
    } else {
        mech->fn_802FB5F4()->fn_801A4898(20, MOTION_BLEND_TIMED, 10.0f);
    }
    mech->fn_802FB644(4);
    mech->field_0xFC->fn_80336B58(0x7F30);
}

void Brake::Execute(EggLastMech *mech) {
    if (mech->fn_802FAC7C()) {
        mech->fn_802FCFE4(m_next, 0);
    }
}

void Brake::Exit(EggLastMech *mech) {
    mech->fn_802FB618(4);
}

FeverMissile *FeverMissile::Instance() {
    static FeverMissile instance;
    return &instance;
}

void FeverMissile::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FB5F4()->fn_801A4898(12, MOTION_BLEND_TIMED, 10.0f);
    mech->m_phase = 0;
}

void FeverMissile::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->fn_802FAC7C()) {
            mech->fn_802FB5F4()->fn_801A4898(6, MOTION_BLEND_TIMED, 10.0f);
            mech->field_0xFC->fn_80336B58(0x7F3C);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->fn_802FB5F4()->fn_801A4810()) {
            if (mech->GetField0xEC()->field_0x8.field_0x10 == 0) {
                /* Matching workaround: as for s_unusedValue, the original stores 2.5 in this
                 * float when it first gets here; revisit when the original wrapper type is
                 * found. */
                static const float s_idleTime = UnkStartupFloat_800E2570(2.5f).value;
                mech->fn_802FCFE4(Idle::Instance(), reinterpret_cast<std::intptr_t>(&s_idleTime));
            } else {
                mech->fn_802FCFE4(Idle::Instance(), 0);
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
    mech->fn_802FB5F4()->fn_801A4898(12, MOTION_BLEND_TIMED, 10.0f);
    mech->m_phase = 0;
}

void FeverBomb::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->fn_802FAC7C()) {
            mech->fn_802FB5F4()->fn_801A4898(4, MOTION_BLEND_TIMED, 10.0f);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->fn_802FB5F4()->fn_801A4810()) {
            if (mech->GetField0xEC()->field_0x8.field_0x10 == 0) {
                mech->fn_802FCFE4(FeverBombFailed::Instance(), 0);
            } else {
                mech->fn_802FCFE4(Pursuit::Instance(), 0);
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
    mech->fn_802FB5F4()->fn_801A4898(17, MOTION_BLEND_TIMED, 10.0f);
    mech->GetTimer()->Set(5.0f / 6.0f);
    mech->m_phase = 0;
}

void FeverBombFailed::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->GetTimer()->IsExpired()) {
            mech->field_0xFC->fn_80336B58(0x7F37);
            mech->fn_802FB644(1);
            mech->m_phase = 1;
        }
        break;
    case 1:
        if (mech->fn_802FB5F4()->fn_801A4810()) {
            mech->fn_802FACE8(0);
            mech->fn_802FB5F4()->fn_801A4898(18, MOTION_BLEND_TIMED, 10.0f);
            mech->GetTimer()->Set(2.0f);
            mech->m_phase = 2;
        }
        break;
    case 2:
        if (mech->GetTimer()->IsExpired()) {
            mech->fn_802FB618(1);
            mech->fn_802FB5F4()->fn_801A4898(19, MOTION_BLEND_TIMED, 10.0f);
            mech->m_phase = 3;
        }
        break;
    case 3:
        if (mech->fn_802FB5F4()->fn_801A4810()) {
            mech->fn_802FCFE4(Idle::Instance(), 0);
        }
        break;
    }
}

void FeverBombFailed::Exit(EggLastMech *mech) {
    mech->fn_802FB618(1);
}

FeverPawn *FeverPawn::Instance() {
    static FeverPawn instance;
    return &instance;
}

void FeverPawn::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FB5F4()->fn_801A4898(8, MOTION_BLEND_TIMED, 30.0f);
    mech->field_0xFC->fn_80336B58(0x7F3F);
}

void FeverPawn::Execute(EggLastMech *mech) {
    if (mech->fn_802FB5F4()->fn_801A4810()) {
        boost::shared_ptr<CharInfo> player = mech->fn_802FB1B8().lock();
        if (player.get() != 0) {
            fn_80312584(player);
            mech->field_0xFC->fn_80336B58(0x7F40);
        }
        mech->fn_802FCFE4(Idle::Instance(), 0);
    }
}

void FeverPawn::Exit(EggLastMech *mech) {}

FeverShadow *FeverShadow::Instance() {
    static FeverShadow instance;
    return &instance;
}

void FeverShadow::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->field_0xFC->fn_80336B58(0x7F47);
    mech->fn_802FB5F4()->fn_801A4898(8, MOTION_BLEND_TIMED, 30.0f);
}

void FeverShadow::Execute(EggLastMech *mech) {
    if (mech->fn_802FB5F4()->fn_801A4810()) {
        fn_80312600();
        mech->fn_802FCFE4(Idle::Instance(), 0);
    }
}

void FeverShadow::Exit(EggLastMech *mech) {}

FeverRing *FeverRing::Instance() {
    static FeverRing instance;
    return &instance;
}

void FeverRing::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FB5F4()->fn_801A4898(8, MOTION_BLEND_TIMED, 30.0f);
}

void FeverRing::Execute(EggLastMech *mech) {
    if (mech->fn_802FB5F4()->fn_801A4810()) {
        boost::shared_ptr<CharInfo> player = mech->fn_802FB1B8().lock();
        if (player.get() != 0) {
            fn_803125B4(player);
        }
        mech->fn_802FCFE4(Idle::Instance(), 0);
    }
}

void FeverRing::Exit(EggLastMech *mech) {}

/* Wakes the objects of the group (name inferred): fn_801ED5A8 stores the low byte of group, and
 * the owner walk runs the wake-up callback of every active object whose group byte (0x22) equals
 * that byte. A cleared cell (-1) therefore wakes group 255, not every object. Matching workaround:
 * an inferred inline wrapper. BreakTime::Execute calls GetField0xF8 and GetPlayerCell out of line
 * for the group (USA (GUPE8P) 0x80310274 and 0x80310278), as MWCC does for the arguments of an
 * inline call that makes up a whole statement. A direct call to fn_801ED5A8 expands both. Revisit
 * if a direct form is found that keeps both calls out of line. */
static inline void WakeUpGroup(int group) {
    fn_801ED5A8(group);
}

BreakTime *BreakTime::Instance() {
    static BreakTime instance;
    return &instance;
}

void BreakTime::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FB5F4()->fn_801A4898(12, MOTION_BLEND_TIMED, 30.0f);
    mech->GetTimer()->Set(1.0f);
}

void BreakTime::Execute(EggLastMech *mech) {
    if (mech->GetTimer()->IsExpired()) {
        WakeUpGroup(mech->GetField0xF8()->GetPlayerCell());
        mech->fn_802FCFE4(Flee::Instance(), 0);
    }
}

void BreakTime::Exit(EggLastMech *mech) {}

End *End::Instance() {
    static End instance;
    return &instance;
}

void End::Enter(EggLastMech *mech, std::intptr_t arg) {
    mech->fn_802FCFD0();
    mech->m_phase = 0;
    fn_80312174(mech, 2);
    fn_80312090(mech);
}

void End::Execute(EggLastMech *mech) {
    switch (mech->m_phase) {
    case 0:
        if (mech->GetCamera()->fn_803127CC() < 180.0f) {
            fn_8032D970();
            UnkManager_80074470::Instance()->fn_80175EEC(6, false);
            mech->m_phase = 1;
        }
        break;
    case 1:
        break;
    }
}

void End::Exit(EggLastMech *mech) {
    mech->fn_802FCFBC();
}

} // namespace AIState
} // namespace EggLastMech
