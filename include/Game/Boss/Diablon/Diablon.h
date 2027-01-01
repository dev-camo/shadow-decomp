#ifndef GAME_BOSS_DIABLON_DIABLON_H
#define GAME_BOSS_DIABLON_DIABLON_H

#include "Game/Common/CharInfo.h"
#include "Game/System/BitSet.h"
#include "Game/System/MaterialParam.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommandUnit;
class Task;

namespace Boss {
namespace Diablon {

class Controller;
class Effect;
class Executer;
namespace Parts {
class PartsBase;
}

/* One of the three parameter tables g_diablonStage611Params, g_diablonStage613Params and
 * g_diablonDefaultParams (USA (GUPE8P) 0x80558710, 0x805587F4 and 0x805588D8; struct, global and
 * all member names inferred). DiablonSet::CreateDiablon (0x802D8F54) passes one of them to
 * Diablon::Create (0x802D9B18) for Diablon::m_params: g_diablonStage611Params when
 * g_gameState.currentStage.stageNumber is 611, g_diablonStage613Params when it is 613 and
 * g_diablonDefaultParams for any other value. The tables are 0xE4 bytes apart. */
struct DiablonParams {
    /* The upper bound of Diablon::m_hp: CreateTasks starts m_hp at it, AddHp clamps m_hp to it and
     * GetHpRatio divides by it. */
    /* 0x00 */ s32 maxHp;
    /* Parts::Charge's time per charge level in seconds. */
    /* 0x04 */ float chargeInterval;
    /* Parts::Barrier activation delay in seconds. */
    /* 0x08 */ float barrierDelay;
    /* Behavior::Idle: initial timer (idleTime), remaining-timer lower bound applied via Max when
     * FLAG_BARRIER_HIT triggers (returns idleBarrierHitMinTime when m_timer is less; keeps m_timer
     * on unordered inputs), facing-cone half-angle in degrees, yaw angular acceleration in deg/s^2,
     * and max yaw angular speed in deg/s. */
    /* 0x0C */ float idleTime;
    /* 0x10 */ float idleBarrierHitMinTime;
    /* 0x14 */ float idleFacingHalfAngleDeg;
    /* 0x18 */ float idleYawAccelDeg;
    /* 0x1C */ float idleYawMaxSpeedDeg;
    /* Desire::Move and Behavior::Move: desire fill time (must be nonzero on the in-cone,
     * out-of-range path), acceleration, damping, approach stop threshold, direction threshold used
     * by Behavior::Move::Initialize, retreat stop threshold used by Behavior::Move::Update,
     * forward-cone half-angle in degrees, and min/max target distances. */
    /* 0x20 */ float moveDesireFillTime;
    /* 0x24 */ float moveAccel;
    /* 0x28 */ float moveDrag;
    /* 0x2C */ float moveApproachStopDist;
    /* 0x30 */ float moveApproachDist;
    /* 0x34 */ float moveRetreatStopDist;
    /* 0x38 */ float moveConeHalfAngleDeg;
    /* 0x3C */ float moveMinDist;
    /* 0x40 */ float moveMaxDist;
    /* Desire::Beam fill times when Diablon::FLAG_TO_UNDER is set (Under) or clear (Normal); both
     * must be nonzero on Desire::Beam::Update's in-cone, in-range path. */
    /* 0x44 */ float beamDesireFillTimeUnder;
    /* 0x48 */ float beamDesireFillTimeNormal;
    /* Parts::Beam target-sampling delay, pitch limit in degrees, sweep angle in degrees and sweep
     * duration in seconds (Behavior::Beam also waits for beamSweepDuration). */
    /* 0x4C */ float beamAimDelay;
    /* 0x50 */ float beamMaxPitchDeg;
    /* 0x54 */ float beamSweepAngleDeg;
    /* 0x58 */ float beamSweepDuration;
    /* Desire::Beam forward-cone half-angle in degrees, min target distance when FLAG_TO_UNDER is
     * set, max target distance, and min target Y when FLAG_TO_UNDER is clear. */
    /* 0x5C */ float beamConeHalfAngleDeg;
    /* 0x60 */ float beamMinDistUnder;
    /* 0x64 */ float beamMaxDist;
    /* 0x68 */ float beamMinTargetYNormal;
    /* Desire::Bomb fill time (must be nonzero on Desire::Bomb::Update's active path), Parts::Bomb
     * target radius and growth duration (Behavior::Bomb also waits for bombGrowDuration), and
     * Desire::Bomb min/max target distances. */
    /* 0x6C */ float bombDesireFillTime;
    /* 0x70 */ float bombMaxRadius;
    /* 0x74 */ float bombGrowDuration;
    /* 0x78 */ float bombMinDist;
    /* 0x7C */ float bombMaxDist;
    /* Desire::Wipe fill time (must be nonzero on Desire::Wipe::Update's active path), forward-cone
     * half-angle in degrees, and min/max target distances. */
    /* 0x80 */ float wipeDesireFillTime;
    /* 0x84 */ float wipeConeHalfAngleDeg;
    /* 0x88 */ float wipeMinDist;
    /* 0x8C */ float wipeMaxDist;
    /* Message/voice ids passed to MessageManager::EntryMessage: Behavior::Event uses introMessageId
     * (EVENT_INTRO), toUnderMessageId1/2 (EVENT_TO_UNDER at its end) and defeatMessageId1/2
     * (EVENT_DEFEAT at its start); Parts::Body uses firstDamageMessageId1/2 on the first damage hit
     * (when FLAG_FIRST_DAMAGE is clear); Behavior::Wipe uses wipeMessageId, Behavior::Beam
     * beamMessageId and Behavior::Bomb bombMessageId. */
    /* 0x90 */ s32 introMessageId;
    /* 0x94 */ s32 firstDamageMessageId1;
    /* 0x98 */ s32 firstDamageMessageId2;
    /* 0x9C */ s32 toUnderMessageId1;
    /* 0xA0 */ s32 toUnderMessageId2;
    /* 0xA4 */ s32 defeatMessageId1;
    /* 0xA8 */ s32 defeatMessageId2;
    /* 0xAC */ s32 wipeMessageId;
    /* 0xB0 */ s32 beamMessageId;
    /* 0xB4 */ s32 bombMessageId;
    /* Message ids that Parts::Charge passes to MessageManager::EntryMessage: chargeStartMessageId
     * on its first charging update after a TYPE_CONSUME_BOMB_CHARGE action, chargeFullMessageId
     * when the charge level reaches 5. */
    /* 0xB8 */ s32 chargeStartMessageId;
    /* 0xBC */ s32 chargeFullMessageId;
    /* Boss Sonic's work points at the same tables (BossSonicWork::m_params). Its desires read
     * 0xC0 to 0xCC and 0xD4 to 0xE0 as floats (USA (GUPE8P) 0x80338BD8, 0x80338910, 0x80338A30,
     * 0x803386D0, 0x80337E78, 0x8033A468, 0x8033A348 and 0x8033A304). */
    /* The time in which Boss Sonic's Move desire fills; 0 or less fills it in one update. */
    /* 0xC0 */ float sonicMoveDesireFillTime;
    /* If the target lies within 90 degrees of the partner's forward direction and their horizontal
     * separation is below this threshold, SelectNormalGoal aims for the point in front of the
     * partner. */
    /* 0xC4 */ float sonicMoveNearPartnerDist;
    /* SelectNormalGoal's sideways offset from the partner-target midpoint. */
    /* 0xC8 */ float sonicMoveMidpointSideOffset;
    /* SelectUnderGoal's sideways offset from the point in front of its partner. */
    /* 0xCC */ float sonicMoveUnderSideOffset;
    /* When the horizontal distance to the movement goal is below this threshold,
     * ControlAI::MoveToGoal sets Boss Sonic's state to WorkState::ACTION_IDLE (USA
     * 0x80294A64-0x80294A7C). */
    /* 0xD0 */ float sonicMoveGoalStopDist;
    /* The time in which Boss Sonic's CounterAttack desire fills while it can counter; 0 or less
     * fills it in one update. */
    /* 0xD4 */ float sonicCounterAttackDesireFillTime;
    /* The time in which Boss Sonic's Attack desire fills while it can attack; 0 or less fills it
     * in one update. */
    /* 0xD8 */ float sonicAttackDesireFillTime;
    /* The greatest distance at which the Attack desire can attack. */
    /* 0xDC */ float sonicAttackMaxDist;
    /* The Attack desire's half-angle in degrees around the direction Boss Sonic faces within
     * which the target must lie. */
    /* 0xE0 */ float sonicAttackConeHalfAngleDeg;
};
CHECK_SIZEOF(Boss::Diablon::DiablonParams, 0xE4);

/* Boss::Diablon::Diablon (class name from RTTI, with CharInfo as its only base): the boss's
 * character info. Create allocates 0xD4 bytes. */
class Diablon : public CharInfo {
  public:
    /* Bits of m_flags (all names inferred from their writers and readers). */
    enum Flag {
        /* Set in Behavior::Event::StartEvent (EVENT_TO_UNDER, <= 80% HP) alongside sending
         * ToUnderCommand to m_partner; switches Body's motion variant, enables Desire::Move and
         * Desire::Wipe, and switches Desire::Beam to its Under fill time and minimum-distance
         * check. */
        FLAG_TO_UNDER = 0,
        /* Set by Behavior::Idle and Behavior::Move, cleared on Exit and by Parts::Charge on
         * TYPE_DEFEAT_START; lets Parts::Charge accumulate charge while m_chargeLevel < 5. */
        FLAG_CHARGING = 1,
        /* Set and cleared by Parts::Barrier when enabling and disabling the barrier; tested by
         * Parts::Barrier (collision update) and Parts::Shoulder (barrier motion and effects). */
        FLAG_BARRIER_ACTIVE = 2,
        /* Set by Behavior::Idle and Behavior::Move, cleared on Exit; tested by Parts::Barrier to
         * start barrier activation or disable an active barrier. */
        FLAG_BARRIER_REQUESTED = 3,
        /* Copied each frame by Parts::Body::Update from its motion player's work flag 3 (set when
         * a one-shot motion ends or a looping motion wraps); tested by Beam, Bomb and Wipe. */
        FLAG_BODY_MOTION_END = 4,
        /* Set by Parts::Barrier::OnDamage when hit; tested and cleared by Behavior::Idle::Update to
         * keep m_timer at least m_params->idleBarrierHitMinTime. */
        FLAG_BARRIER_HIT = 5,
        /* Tested and set by Parts::Body::OnAction (TYPE_DAMAGE) so the first-damage message pair
         * plays once. */
        FLAG_FIRST_DAMAGE = 6,
        /* Set by Beam, Bomb, Wipe and Event behaviors; forwarded by Controller::Impl::Update to
         * Boss::Desire::DesireManager::FLAG_PAUSE_UPDATE. */
        FLAG_PAUSE_DESIRE_UPDATE = 7,
        /* Set by Event, Idle and Move behaviors (and cleared by Idle once its timer expires);
         * forwarded by Controller::Impl::Update to DesireManager::FLAG_PAUSE_SELECT. */
        FLAG_PAUSE_DESIRE_SELECT = 8
    };

    /* Constructs CharInfo with ID_DIABLON, sets the category to CATEGORY_ENEMY, creates the command
     * unit and clears m_controller, m_executer, m_effect and m_params. */
    Diablon();
    /* Its vtable (0x80558C54) replaces the destructor (0x802D97EC) and ReceiveCommand
     * (0x802D976C) and keeps CharInfo's other slots. */
    virtual ~Diablon();
    /* Passes command to m_commandUnit (SendCommand) when there is one, else deletes it. */
    virtual void ReceiveCommand(CharCommand *command);

    /* Allocates a Diablon (0xD4 bytes) and takes it into a shared pointer, stores resourceKey in
     * m_resourceKey and params in m_params, stores the shared pointer in m_self, then calls
     * CreateTasks with parent and returns it. Only the constructor call is skipped when the
     * allocation fails; the stores that follow use the pointer without a check (name inferred). */
    static boost::shared_ptr<Diablon> Create(Task *parent, s32 resourceKey,
                                             const DiablonParams *params);

    /* Sets m_hp to m_params->maxHp and m_chargeLevel to 0, then creates the Controller task under
     * the Controller root, the Executer task under parent and the Effect task under the Executer,
     * stores 8 in the byte at 0xBC and has the Executer build the parts (CreateParts). m_self must
     * hold a live pointer (the Executer stores itself through it), m_params must be valid, and both
     * task allocations must succeed: the Executer is used through m_executer, and a failed Effect
     * allocation leaves m_effect null while the parts that CreateParts creates request effects
     * through it (Body's StartEffects calls m_effect->RequestEffect) (name inferred). */
    void CreateTasks(Task *parent);

    /* The three query helpers below are non-const: with const the compiler loads the fields of
     * GetHpRatio and GetTargetForwardDot in another order (measured); GetTargetDistanceXZ gives
     * the same code either way and follows its siblings. All five helpers below are member
     * functions in the North American Xbox release (this in ecx at 0x103160, 0x103040, 0x102A40,
     * 0x102B40 and 0x102B80); their names are inferred from behaviour. */
    /* Returns the horizontal (XZ) distance to locked m_target, or 0.0f if m_target is expired. */
    float GetTargetDistanceXZ();
    /* Returns the dot product of Diablon's horizontal forward vector (0, 0, -1) rotated by
     * m_rotation.y with the normalized horizontal vector to m_target, or -1.0f if m_target is
     * expired. For a live target at the boss's horizontal position (distance below 1e-6),
     * Vector3::Normalize leaves the zero vector and the result is 0. */
    float GetTargetForwardDot();
    /* Returns (float)m_hp / (float)m_params->maxHp, clamped to at most 1.0f with Min (requires
     * non-null m_params with a nonzero maxHp). */
    float GetHpRatio();
    /* Adds amount to m_hp and clamps the result to 0 through m_params->maxHp with Clamp (requires
     * non-null m_params). */
    void AddHp(s32 amount);
    /* Adds amount to m_chargeLevel and clamps the result to 0 through 5 with Clamp. */
    void AddChargeLevel(s32 amount);

    /* The Boss::Diablon::Controller task that stores itself here in its constructor and clears
     * the pointer in its destructor (name inferred). */
    /* 0x64 */ Controller *m_controller;
    /* The Boss::Diablon::Executer task, which stores itself here in its constructor and clears
     * the pointer in its destructor (name inferred). */
    /* 0x68 */ Executer *m_executer;
    /* The Boss::Diablon::Effect task that stores itself here in its constructor and clears the
     * pointer in its destructor (name inferred). */
    /* 0x6C */ Effect *m_effect;
    /* The constructor calls weak_ptr<CharInfo>'s constructor here. Parts::Beam locks it and
     * copies the character's position when it is nonempty (name inferred). */
    /* 0x70 */ boost::weak_ptr<CharInfo> m_target;
    /* The partner character (Boss Sonic NPC), stored by DiablonSet::CreateBossSonic and read by
     * Behavior::Event (name inferred). */
    /* 0x78 */ boost::weak_ptr<CharInfo> m_partner;
    /* The root of the parts tree: Executer::Impl's constructor creates a PartsBase without a parent
     * and stores it here (0x802DA56C, 0x802DA580), the Body factory takes it as its parent, and the
     * Executer passes actions and updates down from it (name inferred). */
    /* 0x80 */ Parts::PartsBase *m_partsRoot;
    /* The resource key passed to ResourceManager for Diablon's clump, bone, motion and camera
     * motion lookups (name inferred). */
    /* 0x84 */ s32 m_resourceKey;
    /* State flags (see Flag; name inferred). */
    /* 0x88 */ BitArray<32> m_flags;
    /* The parameter table that Create stores (name inferred). */
    /* 0x8C */ const DiablonParams *m_params;
    /* Create stores the boss's own shared pointer here; CreateTasks locks it to hand the boss to
     * the tasks it creates (name inferred). */
    /* 0x90 */ boost::weak_ptr<Diablon> m_self;
    /* Constructed by the constructor (0x802D98C4). Parts::Body passes its address with
     * m_controller to CreateMaterialBlink when it receives damage. */
    /* 0x98 */ MaterialParam m_materialParam;
    /* The command unit that the constructor creates and ReceiveCommand passes commands to (name
     * inferred). */
    /* 0xC4 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
    /* Current health: checked <= 0 by Desire::Event::Update, clamped by AddHp and divided by
     * m_params->maxHp in GetHpRatio for Parts::HPGauge (name inferred). */
    /* 0xCC */ s32 m_hp;
    /* Charge level in 0 to 5: checked by Desire::Beam and Desire::Bomb, shown by Parts::Charge,
     * Parts::ChargeMeter and Parts::Head, and updated by AddChargeLevel (name inferred). */
    /* 0xD0 */ s32 m_chargeLevel;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the members include the parts root and pointers to the boss's tasks.
     * Declared and not defined. */
    Diablon(const Diablon &);
    Diablon &operator=(const Diablon &);
};
/* Matches Create's 0xD4 allocation size. */
CHECK_SIZEOF_GC(Boss::Diablon::Diablon, 0xD4);
CHECK_SIZEOF_PS2(Boss::Diablon::Diablon, 0xF0);

} // namespace Diablon
} // namespace Boss

/* The three parameter records (DiablonParam.cpp) that DiablonSetData and Boss Sonic choose from by
 * stage (names inferred). */
extern Boss::Diablon::DiablonParams g_diablonStage611Params;
extern Boss::Diablon::DiablonParams g_diablonStage613Params;
extern Boss::Diablon::DiablonParams g_diablonDefaultParams;

#endif
