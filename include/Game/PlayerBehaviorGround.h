#ifndef GAME_PLAYERBEHAVIORGROUND_H
#define GAME_PLAYERBEHAVIORGROUND_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct Vector3;

namespace Player {
namespace Behavior {

/* Player::Behavior::Ground (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the Ground behaviour with id 0x1 (0x40 bytes). Parameter, helper and private member names are
 * inferred. */
class Ground : public Behavior {
  public:
    /* Initializes m_accelMin/m_accelMax via fn_80082CC8(), sets m_accel = m_accelMin and m_turnRate
     * = 2.0f. Leaves m_state, m_subState and m_inputDifference uninitialized; Initialize() must run
     * before Update(). */
    Ground(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Ground();
    /* Returns true unconditionally. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Ground from args (static_cast to InitializeArgsGround): refreshes acceleration bounds
     * via fn_80082CC8(), sets m_accel to m_accelMax when args.field_0x8 is set or calls
     * fn_80082C48() otherwise, resets m_state/m_subState, updates flags, enables PlayerMotion via
     * fn_800AA700(true), plays motion 1 (blend 15.0f), and clears m_loopPath. m_player and
     * m_player->field_0x230 must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Ground: clears flags, disables PlayerMotion via fn_800AA700(false) when non-null,
     * releases m_loopPath via fn_80082D4C(), and calls fn_800A2C98(field_0x23C). m_player and
     * m_player->field_0x23C must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles CharCommands while m_state == 0: SetLoopPathCommand (0x10C, marks the command as
     * received and starts loop path via fn_80082D9C when player flags permit) and motion switches
     * 0x124 / 0x125. command, m_player, and m_player->field_0x230 must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances Ground movement (with weapon weight scaling when carrying a weapon), dispatches
     * state updates, updates speed flags, and transitions to Ottotto (id 4), Fall (id 2), or
     * Idle (id 0). m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Ground for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of Ground's behaviour record (lbl_804B0000). */
    static void fn_80082BFC(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_800831D8(float dt);
    void fn_80082FF4(float dt);
    void fn_80082F04(float dt);
    int fn_80082DF0(const Vector3 &inputDir);
    void fn_80082D9C(const UnkHandle_800ABCE8 &path);
    void fn_80082D4C();
    void fn_80082CC8();
    void fn_80082C48();

    /* 0x1C */ int m_state;
    /* 0x20 */ int m_subState;
    /* 0x24 */ float m_accelMin;
    /* 0x28 */ float m_accelMax;
    /* 0x2C */ float m_accel;
    /* 0x30 */ float m_turnRate;
    /* The angle between the input and the player's front in radians, or 360 while there is little
     * input; nothing in this file reads it. The debug display of the E3 2005 prototype (G9SJ8P,
     * 0x8009DCE0) prints it in degrees as "InputDifference" (name inferred from this label). */
    /* 0x34 */ float m_inputDifference;
    /* 0x38 */ UnkHandle_800ABCE8 m_loopPath;
};
CHECK_SIZEOF(Ground, 0x40);

} // namespace Behavior
} // namespace Player

/* Behaviour table record for Ground (USA (GUPE8P) 0x804B0000). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0000;

#endif
