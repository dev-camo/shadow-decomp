#ifndef GAME_PLAYERBEHAVIOREXTERNALCONTROL_H
#define GAME_PLAYERBEHAVIOREXTERNALCONTROL_H

#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsExternalControl (class name from RTTI at USA 0x804AFD20, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for ExternalControl (id 0x20),
 * 0x1C bytes. Layout inferred from ExternalControl::fn_802EB4B8's reads at 0x8, 0x10, 0x14, and
 * 0x18. */
class InitializeArgsExternalControl : public InitializeArgs {
  public:
    InitializeArgsExternalControl(const boost::weak_ptr<CharInfo> &target,
                                  const Fn8040Vector3 *position, const UnkRotation3 *angles,
                                  u32 flags)
        : InitializeArgs(0x20), field_0x8(target), field_0x10(position), field_0x14(angles),
          field_0x18(flags) {}
    virtual ~InitializeArgsExternalControl() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> field_0x8;
    /* 0x10 */ const Fn8040Vector3 *field_0x10;
    /* 0x14 */ const UnkRotation3 *field_0x14;
    /* 0x18 */ u32 field_0x18;
};
CHECK_SIZEOF(InitializeArgsExternalControl, 0x1C);

/* Player::Behavior::ExternalControl (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player external-control behaviour with id 0x20 (0x34 bytes). Parameter and private
 * member names are inferred. */
class ExternalControl : public Behavior {
  public:
    /* Leaves m_posPtr, m_rotPtr, and m_controlFlags uninitialized; fn_802EB4B8() must run before
     * Update() or fn_802EB454(). */
    ExternalControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ExternalControl();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters ExternalControl: dynamic_casts &args to const InitializeArgsExternalControl *
     * (unchecked non-null), copies field_0x8/0x10/0x14/0x18 into m_controller, m_posPtr, m_rotPtr,
     * and m_controlFlags, clears m_flags, sets player flag 0x29 and clears flag 2, sets
     * field_0xA0 bit 1 when (m_controlFlags & 0x1) != 0, and when (m_controlFlags & 0x2) != 0 and
     * !m_controller.expired() locks m_controller and sends a new RideCommand(m_player->field_0x260,
     * &m_player->m_position) via fn_801DC980(). m_player must be non-null (unchecked); when the
     * RideCommand path observes !m_controller.expired(), the controller must remain live until the
     * subsequent lock() succeeds (unchecked; the resulting shared_ptr keeps it live across
     * dispatch). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Requires fn_802EB4B8() to have initialized m_controlFlags before calling. Exits
     * ExternalControl: clears player flag 0x29, resets field_0xA0 bit 1, and when
     * (m_controlFlags & 0x2) != 0 and !m_controller.expired() locks m_controller and sends a new
     * LeaveCommand(m_player->field_0x260, m_player->m_position) via fn_801DC980(). m_player must
     * be non-null (unchecked); when the LeaveCommand path observes !m_controller.expired(), the
     * controller must remain live until the subsequent lock() succeeds (unchecked; the resulting
     * shared_ptr keeps it live across dispatch). */
    virtual void fn_802EB454(int nextId);
    /* For command type 0x12C, sets bit 0 of m_flags (requesting exit on the next Update()) and
     * marks command->m_flags |= 0x2. command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Requires fn_802EB4B8() to have initialized m_posPtr, m_rotPtr, and m_controlFlags before the
     * first call. When (m_controlFlags & 0x2) != 0 and m_controller.expired(), sets bit 0 of
     * m_flags. Copies *m_posPtr to m_player->m_position when (m_controlFlags & 0x4) != 0 and
     * *m_rotPtr to m_player->m_rotation when (m_controlFlags & 0x8) != 0 (each enabled pointer
     * must be non-null and its storage must survive controller expiry and any further Update()
     * calls, since controller expiry only sets m_flags bit 0 before these reads and an executer
     * decline leaves ExternalControl active, unchecked). Calls fn_8009339C(m_player,
     * &m_player->field_0xF4); if bit 0 of m_flags is set, requests behaviour 2 via
     * m_player->field_0x22C->fn_800A7F14(InitializeArgs(2)) (the executer can decline, leaving
     * ExternalControl active). m_player and m_player->field_0x22C (when bit 0 of m_flags is set)
     * must be non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates an ExternalControl for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ boost::weak_ptr<CharInfo> m_controller;
    /* 0x24 */ const Fn8040Vector3 *m_posPtr;
    /* 0x28 */ const UnkRotation3 *m_rotPtr;
    /* 0x2C */ u32 m_controlFlags;
    /* 0x30 */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(ExternalControl, 0x34);

} // namespace Behavior
} // namespace Player

/* ExternalControl's behaviour record (placeholder name, USA GUPE8P address 0x804AFD74). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFD74;

#endif
