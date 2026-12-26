#ifndef GAME_PLAYERBEHAVIORSOMETHINGHANG_H
#define GAME_PLAYERBEHAVIORSOMETHINGHANG_H

#include "Game/PlayerBehavior.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsSomethingHang (class name from RTTI name at 0x804B1C00 /
 * record at 0x805E4610 in USA (GUPE8P), with Player::Behavior::InitializeArgs as its only base):
 * the arguments for the behaviour with id 0xF (SomethingHang), 0x1C bytes. Its constructor
 * (0x8009BE98) passes 0xF to the base constructor, copies target to 0x8, and stores position,
 * angles and flags at 0x10, 0x14 and 0x18; its destructor is at 0x8009BE28. Parameter and member
 * names are inferred from Player::TouchHangCommand::fn_801D9CFC (0x8009BD80) and
 * Player::Behavior::SomethingHang. */
class InitializeArgsSomethingHang : public InitializeArgs {
  public:
    InitializeArgsSomethingHang(const boost::weak_ptr<CharInfo> &target, const Vector3 *position,
                                const UnkRotation3 *angles, u32 flags)
        : InitializeArgs(0xF), m_target(target), m_position(position), m_angles(angles),
          m_flags(flags) {}
    virtual ~InitializeArgsSomethingHang() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_target;
    /* 0x10 */ const Vector3 *m_position;
    /* 0x14 */ const UnkRotation3 *m_angles;
    /* 0x18 */ u32 m_flags;
};
CHECK_SIZEOF(InitializeArgsSomethingHang, 0x1C);

/* Player::Behavior::SomethingHang (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player hang-on-object behaviour with id 0xF (0x34 bytes). Parameter, member and
 * helper names are inferred. */
class SomethingHang : public Behavior {
  public:
    SomethingHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SomethingHang();
    /* Returns false when m_player->m_hangWaitTime > 0.0f or the status bit HoldObject is set; true
     * otherwise. m_player must be non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters SomethingHang: copies target, borrowed m_position/m_angles pointers and m_flags from
     * args (static_cast to InitializeArgsSomethingHang, unchecked), resets m_blendTimer to 0.1f,
     * sets the status bits NoChaosPower, Hang and KeepRotation and clears OnGround, requests motion
     * state 0xE with argument 2.0f via m_player->m_motion->fn_8006CB7C, zeroes
     * m_player->field_0x18, and when m_target has not expired sends RideCommand to the locked
     * target (target must lock to a non-null CharInfo, unchecked). The pointees of m_position and
     * m_angles must stay live while SomethingHang is active (unchecked). m_player and
     * m_player->m_motion must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits SomethingHang: clears the status bits NoChaosPower, Hang and KeepRotation and resets
     * the abilities Jump and UseWeapon; when m_target has not expired, locks m_target (must lock to
     * a non-null CharInfo, unchecked), sends CancelCommand when nextId is 0x1E or 0x1F, and sends
     * LeaveCommand; then sets m_player->m_hangWaitTime to 0.25f. m_player must be non-null
     * (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles commands while m_target has not expired:
     * - 1 (AccelerateInputCommand, static_cast unchecked): if m_target locks non-null, forwards a
     *   new AccelerateInputCommand with the same vector and arg 4.
     * - 0x106 (Player::StartActionCommand): when (m_flags & 4) == 0, requests behaviour 2 via
     *   m_player->m_executer->fn_800A7F14 (the executer can decline) and marks the command as
     *   received.
     * - 0x112 (Player::TouchHangCommand, static_cast unchecked): updates m_target if its locked
     *   pointer differs, replaces borrowed m_position/m_angles pointers and m_flags, and marks the
     *   command as received.
     * command, m_player, and m_player->m_executer (on command 0x106 with (m_flags & 4) == 0) must
     * be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* If m_target has expired, requests behaviour 2 and returns immediately. Otherwise sets the
     * ability Jump when m_flags bit 0 is set and UseWeapon when m_flags bit 1 is set (clear bits
     * leave those abilities unchanged; fn_802EB454 resets them on exit), counts m_blendTimer down
     * by dt when m_blendTimer > 0.0f (clamping to 0.0f and sending UseCommand to the locked target
     * when it reaches <= 0.0f; target must lock non-null, unchecked), calls fn_8008E16C(dt), and
     * when !fn_8000A950(dt) updates m_player->field_0x18 to (m_player->m_position -
     * m_player->m_previousPosition) / dt. m_player, m_player->m_executer (when expired), and
     * borrowed m_position/m_angles must be live (unchecked). */
    virtual void Update(float dt);

    /* Allocates a SomethingHang for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Returns the local hang offset rotated by *m_angles (YXZ order). m_angles must be non-null
     * (unchecked). */
    Vector3 fn_8008E2C8() const;
    /* Moves m_player->m_position and m_player->m_rotation toward *m_position - fn_8008E2C8() and
     * *m_angles, snapping when m_blendTimer == 0.0f or blending by min(dt / m_blendTimer, 1.0f).
     * m_player, m_position and m_angles must be non-null (unchecked). */
    void fn_8008E16C(float dt);

    /* 0x1C */ boost::weak_ptr<CharInfo> m_target;
    /* 0x24 */ const Vector3 *m_position;
    /* 0x28 */ const UnkRotation3 *m_angles;
    /* 0x2C */ float m_blendTimer;
    /* 0x30 */ u32 m_flags;
};
CHECK_SIZEOF(SomethingHang, 0x34);

} // namespace Behavior
} // namespace Player

/* SomethingHang's behaviour record (placeholder name, USA (GUPE8P) address 0x804B0D60). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0D60;

#endif
