#ifndef GAME_PLAYERBEHAVIORFALL_H
#define GAME_PLAYERBEHAVIORFALL_H

#include "Game/PlayerBehavior.h"
#include "Game/TBlockManage.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsEdgeHang (class name from RTTI at 0x804AFE10, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for the behaviour with id 0xC,
 * 0x28 bytes. Player::Behavior::Fall builds it from the two vectors and the target that
 * fn_80097EB0 returns. The constructor and the destructor are defined in the class (inferred);
 * their copies (0x80080BA0 and 0x80080B30 in USA (GUPE8P)) and the vtable (0x8052061C) are in
 * Fall's file. Member names are placeholders. */
class InitializeArgsEdgeHang : public InitializeArgs {
  public:
    InitializeArgsEdgeHang(const Fn8040Vector3 &vector0, const Fn8040Vector3 &vector1,
                           const boost::weak_ptr<CharInfo> &target)
        : InitializeArgs(0xC), field_0x8(vector0), field_0x14(vector1), field_0x20(target) {}
    virtual ~InitializeArgsEdgeHang() {}

    /* 0x08 */ Fn8040Vector3 field_0x8;
    /* 0x14 */ Fn8040Vector3 field_0x14;
    /* 0x20 */ boost::weak_ptr<CharInfo> field_0x20;
};
CHECK_SIZEOF(InitializeArgsEdgeHang, 0x28);

/* Player::Behavior::Fall (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player falling behaviour with id 2 (0x60 bytes). Parameter, helper and private member names are
 * inferred. */
class Fall : public Behavior {
  public:
    /* Leaves m_timer and m_effectMatrix uninitialized; fn_802EB4B8() must run before Update(). */
    Fall(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Fall();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Fall: clears player flag 2, sets flag 0 and bits 3 and 7 of field_0xA0, and sets
     * m_timer to 0.5f (required before Update() reads it). Then by previousId:
     * - 9: sets bits 2 and 6 of field_0xA0 and starts the trail effect (fn_800806D0).
     * - 5: sets bit 6, sets m_timer to 0.0f and, unless player flag 0x1E is set, sets bit 2 and
     *   starts the trail effect.
     * - 6: sets m_timer to 0.0f and starts the trail effect.
     * - 0x1D: stores fn_8003A154(&m_player->m_position) in m_idList.
     * Unless previousId is 9, plays motion 3 (blend 10.0f) on m_player->field_0x230. m_player and
     * m_player->field_0x230 must be non-null (unchecked); starting the trail effect also needs
     * m_player->field_0x234 and m_player->field_0x23C. */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits Fall: stops the trail effect (fn_80080628), clears player flag 0 and resets bits 3, 7,
     * 6 and 2 of field_0xA0. m_player must be non-null (unchecked), and m_player->field_0x234 when
     * the character's trail flag is set. */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Requires fn_802EB4B8() to have initialized m_timer before the first call. Adds
     * field_0xB8 * 220.0f to m_player->field_0x24. Unless m_idList is set and fn_80039EDC accepts
     * it, releases m_idList, runs fn_80079720 and, when player flag 0x1B is set and flag 0x3C is
     * not, fn_80093AF8(m_player, 15.0f * dt). Then runs fn_8009728C(m_player, 0), refreshes
     * m_effectMatrix (fn_80080784) and subtracts dt from m_timer. Once m_timer reaches 0.0f it
     * stays at 0.0f and every update calls fn_80097EB0; when that finds a hold point, Update()
     * requests behaviour 0xC (InitializeArgsEdgeHang) and returns at once, whether the executer
     * accepts or declines. Otherwise, while m_effect is live, mirrors m_player->fn_80073A20() onto
     * its ELEMENT_FLAG_8; then requests behaviour 3 (InitializeArgs(3)) either when the record at
     * m_player->field_0x278 is active (byte 0x24 and bit 0 of the word at 0x18), its vector at 0xC
     * points against m_player->field_0x18 and its float at 0x20 is below fn_8009325C(m_player),
     * or when player flag 2 is set. Each request can be declined, leaving Fall active. m_player,
     * m_player->field_0x22C (when a request is made), m_player->field_0x230 and
     * m_player->field_0x278 must be non-null (unchecked); m_effect must stay live between its
     * expiry check and lock(). */
    virtual void Update(float dt);

    /* Allocates a Fall for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Recomputes m_effectMatrix from motion record 0's matrix, a translation by
     * -m_player->fn_8007E514() along y and a rotation by -90 degrees (fn_8040B1B0). */
    void fn_80080784();
    /* When the character's trail flag (lbl_804F1834[m_player->field_0x64].field_0xA) is set: sets
     * player flag 0x35, starts attack 4 on m_player->field_0x234, creates the character's trail
     * effect on m_player->field_0x23C at m_effectMatrix into m_effect and refreshes the matrix. */
    void fn_800806D0();
    /* When the character's trail flag is set: clears player flag 0x35, ends the attack on
     * m_player->field_0x234 and, if m_effect is live, clears its ELEMENT_ACTIVE flag and releases
     * it. */
    void fn_80080628();

    /* 0x1C */ float m_timer;
    /* 0x20 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x28 */ Fn8040Matrix34 m_effectMatrix;
    /* 0x58 */ boost::shared_ptr<TBlockManage::forBlockCheck> m_idList;
};
CHECK_SIZEOF(Fall, 0x60);

} // namespace Behavior
} // namespace Player

/* Fall's behaviour record (placeholder name, USA (GUPE8P) address 0x804AFDD0). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFDD0;

#endif
