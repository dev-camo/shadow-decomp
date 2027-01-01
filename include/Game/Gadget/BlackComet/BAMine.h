#ifndef GAME_GADGET_BLACKCOMET_BAMINE_H
#define GAME_GADGET_BLACKCOMET_BAMINE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace BAMine {

/* The gadget's parameters, in the order of the descriptor's table ("X", "Y", "Z", "second"). */
struct BAMineParams {
    BAMineParams() : x(0.0f), y(0.0f), z(0.0f), second(0.0f) {}

    /* x, y, z: the offset from the owner's position to the far end of the movement (inferred). */
    /* 0x0 */ float x;
    /* 0x4 */ float y;
    /* 0x8 */ float z;
    /* 0xC */ float second; /* the nominal time of one movement there and back (inferred) */
};
CHECK_SIZEOF(BAMineParams, 0x10);

/* BAMine::BAMine (class name from RTTI; the gadget's descriptor is "BA Mine"): the BAMINE.BIN
 * model, moving from the owner's position towards that position plus the offset (X, Y, Z) and back
 * along a cosine curve, one movement in a nominal "second" seconds: the update whose timer passes
 * "second" restarts it at 0 and discards the excess, so large time steps skip parts of the movement
 * (with "second" 1 and steps of 2 it stays at the start). With "second" not positive it does not
 * move and stays at the owner's position. SE_Z9051_FLOATING can play at two points of a movement,
 * but either can be skipped (see UpdateMove). The callbacks OnHitBefore and OnDamage, which the
 * constructor installs when the model has an attack object, can make it explode at the next update
 * once it is running (STATE_RUN): it creates a CommonBomb at its position, plays SE_Z9052_EXPLOSION
 * and finishes. A VacuumCommand in STATE_RUN hands its model to CreateVacuumBomb and finishes it
 * without an explosion; in any other state the command only gets marked (see OnCommand; behaviour
 * inferred). Method, member and constant names are inferred. */
class BAMine : public Gadget {
  public:
    /* m_state values (names inferred from what each state does). */
    enum State { STATE_START, STATE_RUN, STATE_FINISH, STATE_EXPLODE };

    /* m_moveFlags bits (names inferred). */
    enum MoveFlag {
        MOVE_STILL,       /* the gadget does not move ("second" not positive) */
        MOVE_PLAY_SOUND,  /* play SE_Z9051_FLOATING at this update */
        MOVE_SOUND_START, /* the sound was played when the timer passed 0.5 seconds */
        MOVE_SOUND_HALF   /* the sound was played when the timer passed half of "second" plus 0.5 */
    };

    BAMine(Task *parent, SetAdapter *owner);
    virtual ~BAMine();
    /* Advances the model when the model pointer is non-null, then runs the state: STATE_START
     * enters STATE_RUN; STATE_RUN moves the gadget and places the model (UpdateMove,
     * UpdateModelMatrix); STATE_FINISH finishes the gadget; STATE_EXPLODE explodes and finishes
     * it. */
    virtual void UpdateBody(float dt);
    /* Rereads the owner (ReadOwner), places the model (UpdateModelMatrix) and draws a debug line
     * from the character info's position to that position plus the offset. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests BAMINE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and its rotation (converted to radians). Copies the owner's
     * parameters only when the owner's parameter size equals sizeof(BAMineParams), 0x10
     * (SetAdapter::GetParams); otherwise m_params keeps its previous values. Then enters
     * STATE_START, keeps the position as the start of the movement, sets the angle speed to 360 /
     * "second" (0 when "second" is 0), restarts the timer, and sets MOVE_STILL in m_moveFlags when
     * "second" is not positive and clears it otherwise. */
    void ReadOwner(SetAdapter *owner);
    /* When the model pointer is non-null (OnCommand releases the model), places the model at the
     * character info's position, turned about the y axis by the character info's rotation. When
     * the target pointer is non-null, copies that position to the target object. */
    void UpdateModelMatrix();
    /* Unless MOVE_STILL is set ("second" not positive), advances the timer by dt and tests it in
     * this order, each test strictly greater than: above "second", it restarts the timer at 0,
     * discarding the excess, and clears the flags; otherwise, above half of "second" plus 0.5, it
     * plays SE_Z9051_FLOATING unless MOVE_SOUND_HALF is set; otherwise, above 0.5, it plays the
     * sound unless MOVE_SOUND_START is set. Each sound plays at most once per movement and can be
     * skipped: because the restart test comes first, neither sound test can trigger when
     * 0 < "second" <= 0.5 and the half-way one cannot when 0 < "second" <= 1; a time step from at
     * most 0.5 to above half of "second" plus 0.5 skips the 0.5-second sound, and a step past
     * "second" skips any sound not yet played. Then places the character info at the start
     * position plus the offset's direction scaled by half its length times
     * 1 - cos(m_angleSpeed * m_timer), the angle in degrees; with MOVE_STILL set the timer stays
     * 0, so this is the start position. */
    void UpdateMove(float dt);
    /* The damage callback. In STATE_RUN, a body blow, a Chaos Blast, a bullet, a stick, a laser or
     * an explosion gets ATTACK_RESULT_DESTROYED and makes the mine explode (STATE_EXPLODE). Every
     * other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack object's callback before a hit: enters STATE_EXPLODE from STATE_RUN. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The character info's command handler. A VacuumCommand, in STATE_RUN, calls the model's
     * DisableAllCollisionSettings, passes the command, the model, the character info's position and
     * its rotation to CreateVacuumBomb, releases the model and enters STATE_FINISH. Every command
     * is marked as received. */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ State m_state; /* STATE_START until the first update after construction or reset */
    /* 0x4C */ BAMineParams m_params;
    /* 0x5C */ Vector3 m_startPosition; /* the owner's position */
    /* 0x68 */ float m_angleSpeed;      /* degrees per second */
    /* 0x6C */ float m_timer;           /* seconds into the current movement */
    /* 0x70 */ BitSet32 m_moveFlags;    /* MoveFlag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(BAMine, 0x78);
CHECK_SIZEOF_PS2(BAMine, 0x80);

} // namespace BAMine

#endif
