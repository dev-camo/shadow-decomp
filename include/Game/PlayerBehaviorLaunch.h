#ifndef GAME_PLAYERBEHAVIORLAUNCH_H
#define GAME_PLAYERBEHAVIORLAUNCH_H

#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsLaunch (class name from RTTI, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for Launch (id 0x17),
 * 0xC bytes. Layout inferred from Launch::Initialize's read of the flag word at 0x8. */
class InitializeArgsLaunch : public InitializeArgs {
  public:
    InitializeArgsLaunch(u32 arg) : InitializeArgs(0x17), field_0x8(arg) {}
    virtual ~InitializeArgsLaunch() {}

    /* 0x8 */ u32 field_0x8;
};
CHECK_SIZEOF(InitializeArgsLaunch, 0xC);

/* Player::Behavior::Launch (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player launch behaviour with id 0x17 (0x2C bytes). Parameter and private member names are
 * inferred. */
class Launch : public Behavior {
  public:
    /* Leaves m_launchDir uninitialized; Initialize() must run before Update(). */
    Launch(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Launch();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Launch: clears m_flags, stores the normalized m_player->field_0x18 in m_launchDir
     * (required before Update() reads it), static_casts args to const InitializeArgsLaunch &
     * (caller must pass InitializeArgsLaunch, unchecked), sets m_flags bit 0 when (field_0x8 & 0x1)
     * != 0 and the status bit AimWithBody when (field_0x8 & 0x2) != 0, clears the status bit
     * OnGround, sets the status bits Gravity and KeepRotation, and then:
     * - when m_flags bit 0 is set: plays motion 0xC (blend 0.0f), sets the abilities HomingAttack
     *   and Attack, sets the status bit BehaviorAttack, and calls
     *   fn_80077950(m_player->field_0x234, 4);
     * - otherwise: sets the ability UseWeapon, plays motion 0x26 (blend 0.0f), and when
     *   m_player->field_0x54 != -1 and !g_gameState.currentStage.isTwoPlayer spawns effect 0x5C on
     *   m_player->field_0x23C (kind 1).
     * m_player, m_player->field_0x230, m_player->field_0x234 (when m_flags bit 0 is set), and
     * m_player->field_0x23C (when spawning effect 0x5C) must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Launch: clears the status bits Gravity, KeepRotation and AimWithBody, resets the
     * ability UseWeapon, calls m_player->field_0x230->fn_800AA700(false), and when m_flags bit 0 is
     * set resets the ability HomingAttack (unless nextId == 2), clears the status bit
     * BehaviorAttack, and calls fn_8007792C(m_player->field_0x234). m_player,
     * m_player->field_0x230, and m_player->field_0x234 (when m_flags bit 0 is set) must be non-null
     * (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Empty command-handler override. */
    virtual void fn_80072420(CharCommand *command);
    /* Requires Initialize() to have initialized m_launchDir before the first call. Adds
     * m_player->field_0xB8 * 220.0f to m_player->field_0x24 via Vector3::Add, calls
     * m_player->fn_80079720() and fn_8009728C(m_player, 0). When the touch flag LaunchContinue is
     * set, sets the status bit AimWithBody; otherwise, if the dot product of normalized
     * m_player->field_0x18 and m_launchDir is <= cos(45 deg), requests behaviour 2 via
     * fn_800A7F14(InitializeArgs(2)) and returns immediately regardless of whether the executer
     * accepts or declines; else if the status bit OnGround is set, requests behaviour 3 via
     * fn_800A7F14(InitializeArgs(3)) and returns immediately regardless of the executer's result.
     * Only frames that reach this tail without requesting a transition run the motion and rotation
     * updates: enables motion mode when m_player->field_0x230->fn_800AA640() is true; when m_flags
     * bit 0 is set, calls fn_80093AF8(m_player, 12.0f * dt) if the status bit HasInput is set;
     * otherwise computes up from m_player->fn_80079698() (substituting m_player->fn_800796DC() when
     * dot(up, forward) < -0.998f, or its negation when dot(up, forward) > 0.998f) and blends
     * m_player->m_rotation toward fn_80093D34(m_player, forward, up) at rate 12.0f * dt via
     * fn_8040F16C. m_player, m_player->field_0x230, and m_player->field_0x22C (when a transition is
     * requested) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Launch for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ UnkBitFlags_80014E04 m_flags;
    /* 0x20 */ Vector3 m_launchDir;
};
CHECK_SIZEOF(Launch, 0x2C);

} // namespace Behavior
} // namespace Player

/* Launch's behaviour record (placeholder name, USA GUPE8P address 0x804B08A0). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B08A0;

#endif
