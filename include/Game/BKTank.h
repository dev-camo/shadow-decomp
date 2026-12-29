#ifndef GAME_BKTANK_H
#define GAME_BKTANK_H

#include "Game/PathObject.h"
#include "Game/Target.h"
#include "Game/BitSet.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class GadgetCharInfo;
class GadgetModelInfo;
class GadgetCharCollision;
namespace GadgetParticle {
class GadgetParticleCtrl;
}
namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace BKTank {

/* BKTank::SetBKTank (class name from RTTI, with PathObject as its only base): the object of
 * BKTANK.BIN that this file creates together with its BKTankController::Controller (0x80321E44);
 * the BK_TANK descriptor has no create function. Hits lower its health (350 at construction). Until
 * 50 are left the hits go to its barrier, a sphere around the tank (m_charCollision), which turns
 * red on the way; then the barrier breaks and the model's own collision object takes the hits
 * (SetStage(STAGE_BARRIER_BROKEN)); at 0 or less the tank breaks up (SetStage(STAGE_DESTROYED)) and
 * starts a 1.5 second countdown, and IsFinished becomes true one update after that has run out (see
 * Update and OnDamage). It keeps up to ten effects, six of which Update moves to node 10 of its
 * model's motion, and plays sounds that depend on whether its character info moved. Behaviour
 * inferred; method, member and constant names are inferred unless PathObject gives them, and so are
 * the parameters' reference and const spellings. */
class SetBKTank : public PathObject {
  public:
    /* The values of m_state (names inferred from what each state does and from the effects that the
     * tank plays, see m_effects). Nothing stores 1. */
    enum State {
        STATE_START = 0,
        STATE_BARRIER = 2,     /* until m_health is 149.98999 or less */
        STATE_BARRIER_RED = 3, /* until m_health is 50 or less; then STAGE_BARRIER_BROKEN */
        STATE_NO_BARRIER = 4,  /* until m_health is 0 or less; then STAGE_DESTROYED */
        STATE_COUNTDOWN = 5,   /* until m_timer is 0 or less */
        STATE_FINISHING = 6,   /* sets FLAG_FINISHED */
        STATE_FINISHED = 7
    };

    /* The values of SetStage's parameter (names inferred from what each stage does). */
    enum Stage { STAGE_BARRIER_BROKEN = 0, STAGE_DESTROYED = 1 };

    /* The bit of m_flags (name inferred): set on leaving STATE_FINISHING; IsFinished returns it.
     * The constructor clears the flags (the flags constructor) and Initialize clears them again
     * (Clear); nothing else in this file clears them. */
    enum Flag { FLAG_FINISHED = 0 };

    /* Stores 350 in m_health and constructs the members, which clears m_flags; the other scalar
     * members are first set by Initialize or Update (m_jumpHomingHits and m_speed by Update). */
    SetBKTank();
    /* Destroys the members only. */
    virtual ~SetBKTank();

    /* Computes m_speed, advances the model, m_particleCtrl and the timers, moves the effects 0, 9,
     * 7, 1, 2 and 6 to the GetNodeMatrix matrix (SetBaseMatrix) and runs the state (see State;
     * leaving STATE_NO_BARRIER also sets m_timer to 1.5). While m_damageTimer is above 0 it
     * subtracts dt from it, and only when the result is below 0 (USA (GUPE8P) 0x8031FACC) does it
     * set m_damageTimer to 0, request the effects 1 and 2 to stop (RequestStop) and clear
     * m_barrierShown: a result of exactly 0 requests no stop and leaves m_barrierShown as it was.
     * Then, whenever m_damageTimer is 0 (in that same update too, and after a result of exactly 0),
     * it sets bit 0 of m_target's flags and clears m_jumpHomingHits. A speed of 1800 or more resets
     * m_speed to 0 and stops the effects 0 and 7; once it is lower again, effect 0 (PlayStageEffect
     * id 0x11) is created if it has expired and effect 8 (0x70) is created. On stopping, effect 9
     * (0x6F) is created if it has expired and effect 0 stops; on starting to move, effect 0 (0x11)
     * is created if it has expired and effect 9 stops. Effect 7 stops when m_speed falls below 180.
     * Sounds at the character info's position: SE_Z1079_BKTANK3_LP (AudioManager::Play) while
     * stationary, SE_Z1077_BKTANK1_LP (AudioManager::Play) while moving and SE_Z1090_WARPHOLE
     * (AudioManager::Play) on starting to move. Stopping an effect here clears its ELEMENT_ACTIVE,
     * and only effects that still exist are changed. */
    virtual void Update(float dt);
    /* Builds the character info (CreateGadgetCharInfo with ID_BK_TANK and "SetBKTank"), adds it to
     * the table of character infos (CharInfoTable::Add, result unused), sets its m_rotateOrder to
     * 1, builds the model and passes 0 to the model's CreateModel (with 0), SetupMotion,
     * EnableMotionLoop and RequestMotion; it creates the model's collision 0 for the character info
     * (EnableCollisionSetting) without testing the result. When that collision (GetCollision) still
     * exists, it calls its UnkSlot20 with 0x100000 and -1; when the attack object that CreateAttack
     * makes for it still exists, it gives that object an attack with its body (strength 1, damage
     * 1) and the callbacks OnHitBefore and OnHitAfter (SetAttack). Then it creates the barrier, a
     * sphere of radius 56 around the character info (CreateSphere with 0x100000,
     * CULLING_GROUP_ENEMY, 0 and g_zeroVector), wraps it in m_charCollision with the callbacks
     * enabled and, when the barrier's attack object (CreateAttack) still exists, gives that object
     * the same attack with the strength 0 and the same two callbacks, and installs OnDamage with
     * the defense 1 (SetDamageCallback). Last, it places the model, keeps the character info's
     * position in m_previousPosition, creates m_target, sets the three timers to 0, m_barrierShown,
     * m_moving and m_speedExceeded to false and m_stationary to true, resets the state and clears
     * the flags. */
    virtual void Initialize();
    /* Removes the character info from the table of character infos (CharInfoTable::Remove) and
     * clears ELEMENT_ACTIVE of every effect that still exists. */
    virtual void UnkSlot3();
    /* When there is a model, places it at the character info's matrix; when m_target is not null,
     * moves it to the character info's position. */
    virtual void UpdateModelMatrix();
    /* Whether FLAG_FINISHED is set. */
    virtual bool IsFinished();
    /* A weak pointer to the character info. */
    virtual boost::weak_ptr<CharInfo> GetCharInfo();
    virtual void UnkSlot7();
    virtual void UnkSlot8();
    virtual void OnCommand(CharCommand &command);

    /* The damage callback (name inferred). An attack is blocked while m_hitTimer is above 0, when
     * its attack object no longer exists, and when it is only a body blow, a dash or fire. A jump
     * or a homing attack increments m_jumpHomingHits, and when that is then 3 or more it clears bit
     * 0 of m_target's flags (the pointer is not tested) and is blocked too. Otherwise the callback
     * subtracts param's m_damage from m_health, sets m_hitTimer to 0.05 and m_damageTimer to 2, and
     * creates an effect at param's m_point and m_normal (PlayStageEffect): effect 3 (0x71) when
     * m_health is now above 149.98999 (it also fetches the effect manager and discards it), effect
     * 4 (0x64) when it is above 50 and effect 6 (0x7F) otherwise, playing SE_Z1080_BKTANK4 for the
     * first two and SE_Z1082_BKTANK6 for the last. When m_barrierShown is clear, it creates effect
     * 1 (0x12) when m_health is above 149.98999, or effect 2 (0x63) when it is above 50, and sets
     * m_barrierShown in either case. When m_barrierShown is set and m_health has dropped from above
     * 149.98999 to that or less in this hit, it requests effect 1 to stop (RequestStop) and creates
     * effect 2 (0x63); otherwise, when it has dropped from above 50 to 50 or less, it requests
     * effect 2 to stop, creates effect 5 (0x13) and plays SE_Z1081_BKTANK5. The result is
     * ATTACK_RESULT_DAMAGED while m_health stays above 0 and ATTACK_RESULT_DESTROYED otherwise. The
     * effects 1, 2 and 5 are created at the GetNodeMatrix matrix, the sounds play at the character
     * info's position, and a stop is requested only when the effect still exists. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback before a hit (name inferred): stores (0, 1, 0) in param's m_direction
     * and 1 in m_speed and m_damage. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback after a hit (name inferred); it does nothing. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* When there is a model and the data has a part 1 (GadgetModelInfo::GetPartInfo), breaks the
     * clump that ResourceManager::GetData returns for the part's name (key RESOURCE_STAGE_GADGET;
     * not tested) into pieces at the character info's place (SetEffectCrash3D_R): with a speed of 2
     * and a time of 150, and the clump's particle effects play. In every case it then plays
     * SE_Z1083_BKTANK7 at the character info's position. */
    void StartCrashEffect();
    /* STAGE_BARRIER_BROKEN resets m_charCollision and, when the model's collision 0
     * (GadgetModelInfo::GetCollision) still exists and CharaColliManager::GetAttack gives it an
     * attack object that still exists, installs OnDamage there (SetDamageCallback(1)).
     * STAGE_DESTROYED calls StartCrashEffect and the model's ReleaseAllMotions and DeleteAllModels
     * (the model pointer is not tested) and clears ELEMENT_ACTIVE of the effects 7, 9 and 0 when
     * they still exist. Both pass 8, the character info's position and -2 to fn_8034DE08 and
     * discard the result; other values do nothing. */
    void SetStage(Stage stage);
    /* The matrix of node 10 of the model's motion 0 (stMtnGetNodeTransform, converted with
     * MotionMatrixToMatrix34), or g_identityMatrix when that motion has expired. The model pointer
     * is not tested. */
    Matrix34 GetNodeMatrix();

    /* 0x04 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x0C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* Nothing in this file sets it; Update advances it by dt when it is not null. */
    /* 0x14 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x1C */ float m_health; /* 350 at construction; OnDamage subtracts param's m_damage */
    /* 0.05 after an accepted hit; OnDamage ignores hits while it is above 0. */
    /* 0x20 */ float m_hitTimer;
    /* 0x24 */ float m_timer; /* 1.5 on entering STATE_COUNTDOWN */
    /* 2 after an accepted hit; see Update for what happens when it runs out and while it is 0. */
    /* 0x28 */ float m_damageTimer;
    /* The jumps and homing attacks that have passed OnDamage's first tests; from the third on they
     * are blocked. Update clears it while m_damageTimer is 0. */
    /* 0x2C */ s32 m_jumpHomingHits;
    /* 0x30 */ State m_state;
    /* 0x34 */ BitSet32 m_flags; /* Flag bits */
    /* Target::Create(the character info, 0x22C00), created by Initialize */
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* The character info's position at the end of Initialize and of each Update. */
    /* 0x40 */ Vector3 m_previousPosition;
    /* The distance from the character info's position to m_previousPosition divided by dt,
     * computed by Update when dt is not 0. */
    /* 0x4C */ float m_speed;
    /* The barrier: Initialize creates it, SetStage(STAGE_BARRIER_BROKEN) resets it. */
    /* 0x50 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* Created by PlayStageEffect, with a position and a direction (3, 4 and 6) or with a matrix (0,
     * 1, 2, 5, 8 and 9); nothing in this file creates effect 7. The effect file of the stage
     * (stg0202/stg0202_fx.one on the disc) names them: 0 is "BK_TANK_always_FX" (0x11), 1 and 2
     * show the barrier, "bariiar" (0x12) and "bariiar_red" (0x63), 3 and 4 a hit on it,
     * "Tank_barriar_brk" (0x71) and "Tank_barriar_brk_red" (0x64), 5 its end,
     * "Tank_barriar_BRK_BIG" (0x13), 6 a hit that leaves 50 or less, "Break_effect_1" (0x7F), 8 is
     * "QuickMove" (0x70) and 9 "Hover" (0x6F). */
    /* 0x58 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[10];
    /* Set when OnDamage creates effect 1 or 2; cleared by the Update in which subtracting dt leaves
     * m_damageTimer below 0 (not when it leaves exactly 0). */
    /* 0xA8 */ bool m_barrierShown;
    /* Whether the character info's position equalled m_previousPosition in the last Update (true
     * after Initialize). */
    /* 0xA9 */ bool m_stationary;
    /* Whether m_speed was 180 or more in the last Update, after the 1800 test (which clears
     * m_speed). */
    /* 0xAA */ bool m_moving;
    /* Set when m_speed is 1800 or more; cleared by the next Update in which it is below 1800. */
    /* 0xAB */ bool m_speedExceeded;
};
CHECK_SIZEOF(SetBKTank, 0xAC);
CHECK_OFFSETOF(SetBKTank, m_effects, 0x58);
CHECK_OFFSETOF(SetBKTank, m_barrierShown, 0xA8);

/* Stage controller helpers called by Game/fn_8031E960.cpp (names and namespace placement inferred
 * from bodies and callers; cdecl in the North American Xbox release: CreateController at 0x1CFC60,
 * DestroyController at 0x1CF620 and RestartController at 0x1CFD50). */

/* Creates a SetBKTank and a BKTankController::Controller for it under the CharaColli root, which
 * becomes the file's controller (null when its allocation fails). */
void CreateController();
/* Destroys the controller when there is one. */
void DestroyController();
/* Does nothing (called by OnStageResume). */
void ResumeController();
/* Destroys the controller when there is one and creates a new SetBKTank with its controller
 * (CreateController). */
void RestartController();

} // namespace BKTank

#endif
