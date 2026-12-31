#ifndef GAME_GADGET_COMMON_WEIGHT_H
#define GAME_GADGET_COMMON_WEIGHT_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weight {

/* The gadget parameters in the order of the WEIGHT descriptor's table, whose entry names give the
 * member names. The constructor stores the table's default values. */
struct WeightParams {
    /* The values of type and sw, named after the table's labels "type : Piston", "type : Fall",
     * "switch : disable" and "switch : enable". */
    enum Type { TYPE_PISTON = 0, TYPE_FALL = 1 };
    enum SwitchMode { SWITCH_DISABLE = 0, SWITCH_ENABLE = 1 };

    WeightParams()
        : type(TYPE_PISTON), height(0.0f), intervalUpper(0.0f), intervalLower(0.0f),
          intervalDamage(0.0f), sw(SWITCH_DISABLE), scaleX(1.0f), scaleY(1.0f), scaleZ(1.0f) {}

    /* 0x00 */ s32 type;             /* Type */
    /* 0x04 */ float height;         /* how far above the owner's position the weight rests */
    /* 0x08 */ float intervalUpper;  /* "intv upper(sec)": the wait at the top */
    /* 0x0C */ float intervalLower;  /* "intv lower(sec)": the wait at the bottom */
    /* 0x10 */ float intervalDamage; /* "intv damage(sec)": the pause after the health runs out */
    /* 0x14 */ s32 sw;               /* SwitchMode */
    /* 0x18 */ float scaleX;
    /* 0x1C */ float scaleY;
    /* 0x20 */ float scaleZ;
};
CHECK_SIZEOF(WeightParams, 0x24);

/* Weight::Weight (class name from RTTI; the gadget's descriptor is "WEIGHT"): a WEIGHT.BIN model on
 * a character info that rests "height" above the owner's position and drops to it (behaviour
 * inferred). It falls 2.5 units and rises 1 unit per update, until its height is <= the bottom or
 * >= the top. Its timed waits subtract dt from their timer each update and end only when the result
 * is <= 0 (a NaN timer never ends). At the bottom it tries to play SE_CN25_WEIGHT, waits "intv
 * lower(sec)" and then rises. Back at the top it loads "intv upper(sec)" into the timer: a weight
 * of TYPE_PISTON counts that wait down and drops when it ends, and one of TYPE_FALL, whose wait at
 * the top is not counted down, drops when a player touches its trigger box while it waits there.
 * ReadOwner sets the timer to 0 and the state to STATE_START, or to STATE_INACTIVE (an empty case
 * of the update) when "height" <= 0. From STATE_START with SWITCH_DISABLE, the first update starts
 * the wait at the top with that timer of 0 (when no pause has started before it), so a weight of
 * TYPE_PISTON switches to falling at the second update when that update's dt is >= 0 (a negative or
 * NaN dt keeps it waiting) and no pause starts in between. From STATE_START with any other value of
 * "sw", the first update puts the weight at the bottom, where it waits until the switch of its com
 * id is on (SwitchManager); its bottom wait then starts with a timer of 0 and ends under the same
 * conditions. With SWITCH_ENABLE, a weight that is back at the top while the switch is off waits
 * for that instead, and its wait at the top then starts with a timer of 0. While it falls, each
 * player that touches the press box is sent commands that place it at its own x and z one unit
 * above the owner's height, a DamageCommand of 1.0, a command that starts external control and one
 * that clears its velocity (CatchChar). Only the last one caught is kept. When the weight is back
 * at the top with the caught flag set, it tries to send that character a
 * Player::EndExternalControlCommand if the character still exists (a failed allocation passes a
 * null command), and clears the caught flag either way. Outside the pause, a jump is blocked and
 * leaves the health unchanged. Any other attack gets ATTACK_RESULT_DAMAGED and subtracts its damage
 * from the health, which ReadOwner sets to 10. When the health is then <= 0 (a NaN is not), the
 * callback saves the current state, switches to STATE_PAUSED with the timer at "intv damage(sec)"
 * and refills the health. The following updates count the pause down. When its timer runs out the
 * saved state comes back, with its wait restarted only if it is the top or bottom wait. During the
 * pause every attack is blocked. Method and member names are inferred from the code. */
class Weight : public Gadget {
  public:
    /* m_state values (names inferred from what each state does). STATE_TOP_WAIT_SWITCH and
     * STATE_BOTTOM_WAIT_SWITCH wait for the switch; STATE_PAUSED is the pause after the health ran
     * out. */
    enum State {
        STATE_START,
        STATE_TOP_WAIT_SWITCH,
        STATE_BOTTOM_WAIT_SWITCH,
        STATE_TOP_WAIT,
        STATE_BOTTOM_WAIT,
        STATE_RISE,
        STATE_FALL,
        STATE_PAUSED,
        STATE_INACTIVE
    };

    Weight(Task *parent, SetAdapter *owner);
    virtual ~Weight();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);
    /* Requests WEIGHT.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and com id from the owner, and the parameters when the owner's
     * block is 0x24 bytes (SetAdapter::GetParams); raises the character info by "height" above the
     * position, which it keeps as m_baseY; sets the timer to 0, the health to 10 and clears the
     * flags; then sets m_state and m_resumeState to STATE_INACTIVE when "height" <= 0, and to
     * STATE_START otherwise (also for a NaN). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model, when there is one, at the character info, turned about y by its rotation
     * and scaled by the scale parameters. When there is a trigger box, moves it to the owner's
     * position and rotation; without an owner it passes a zero rotation and a position left
     * uninitialised (original behaviour). */
    void UpdateModelMatrix();
    /* Scales the unscaled sizes by the scale parameters and applies them to whichever of the model
     * and the two boxes exist: all three axes for the model's collision 0 (SetCollisionSize, then
     * SetCollisionOffset with (0, the scaled height, 0)); x and z for the boxes' SetSize, the press
     * box keeping its unscaled height and the trigger box taking half of "height", which it also
     * passes to SetRangeCenter as (0, that height, 0). */
    void ApplyScale();
    /* The model attack object's callback (behaviour in the class comment). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The press box's collision callback: while the weight falls (STATE_FALL), passes the hits to
     * the catching callback with the owner's height; when that callback caught a character, sets
     * bit 0 of m_holdFlags and keeps the last character caught in m_target. */
    void OnPressCollision(ColliDetectArgs &args);
    /* The trigger box's collision callback: a weight of TYPE_FALL waiting at the top
     * (STATE_TOP_WAIT) starts to fall when a player touches the box. */
    void OnTriggerCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x38 */ WeightParams m_params;
    /* 0x5C */ State m_state;
    /* The state that STATE_PAUSED returns to: OnDamage saves m_state here when the pause starts,
     * and ReadOwner sets it to the starting state. */
    /* 0x60 */ State m_resumeState;
    /* 0x64 */ float m_timer;
    /* 0x68 */ float m_baseY; /* the owner's height: the bottom of the drop */
    /* 0x6C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x74 */ boost::shared_ptr<GadgetCharCollision> m_pressCollision;
    /* 0x7C */ boost::shared_ptr<GadgetCharCollision> m_triggerCollision;
    /* 0x84 */ boost::weak_ptr<CharInfo> m_target; /* the last character caught */
    /* 0x8C */ float m_health;
    /* 0x90 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* Bit 0 is set by OnPressCollision when it catches a character and cleared when the weight is
     * back at the top (after the EndExternalControlCommand attempt); the constructor and ReadOwner
     * clear all bits. m_target itself is not cleared. */
    /* 0x94 */ BitSet32 m_holdFlags;
};
CHECK_SIZEOF(Weight, 0x98);

} // namespace Weight

#endif
