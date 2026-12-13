#ifndef GAME_PLAYERBEHAVIOREDGEHANG_H
#define GAME_PLAYERBEHAVIOREDGEHANG_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class CharInfo;
struct CharaColliMoveArgs;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsEdgeHang (class name and base from RTTI): InitializeArgs
 * payload for EdgeHang (id 0xC). Member names and layout inferred from EdgeHang::fn_802EB4B8. */
class InitializeArgsEdgeHang : public InitializeArgs {
  public:
    /* 0x08 */ Fn8040Vector3 field_0x8;
    /* 0x14 */ Fn8040Vector3 field_0x14;
    /* 0x20 */ boost::weak_ptr<CharInfo> field_0x20;
};
CHECK_SIZEOF(InitializeArgsEdgeHang, 0x28);

/* Player::Behavior::EdgeHang (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the EdgeHang behaviour with id 0xC (0x50 bytes). Parameter, helper and private member names are
 * inferred. */
class EdgeHang : public Behavior {
  public:
    /* Leaves m_state, m_subState, m_action, m_lockTimer, m_climbTimer, m_edgePos and m_edgeNormal
     * uninitialized; fn_802EB4B8() must run before Update(). */
    EdgeHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~EdgeHang();
    /* Returns false when player flag 0x1E is set or when m_player->field_0x278 is active (byte
     * 0x24) with field_0x20 < 20.0f; otherwise returns true. m_player and field_0x278 must be
     * non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters EdgeHang from args (dynamic_cast to InitializeArgsEdgeHang, unchecked): sets flags,
     * zeroes velocity, starts motion 0xD, copies edge position/normal/info, binds fn_8007F228 as
     * the CharaColliMove callback, registers the move record, and triggers effect/sound. m_player
     * and referenced sub-tasks must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits EdgeHang: clears hang/collision flags and unregisters the CharaColliMove callback and
     * record. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles command 0x104 (climb, m_action = 1) and 0x106 (drop, m_action = 2), marking each
     * handled; ignores 0x105. command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Dispatches to fn_8007F52C (state 0, hanging) or fn_8007F318 (state 1, climbing). */
    virtual void Update(float dt);
    virtual void fn_80076CA4();

    /* Allocates an EdgeHang for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of EdgeHang's behaviour record (lbl_804AFCBC). */
    static void fn_8007F00C(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_8007F52C(float dt);
    void fn_8007F318(float dt);
    void fn_8007F228(CharaColliMoveArgs &args);
    void fn_8007F11C(float dt);
    bool fn_8007F058();

    /* 0x1C */ int m_state;
    /* 0x20 */ int m_subState;
    /* 0x24 */ int m_action;
    /* 0x28 */ float m_lockTimer;
    /* 0x2C */ float m_climbTimer;
    /* 0x30 */ Fn8040Vector3 m_edgePos;
    /* 0x3C */ Fn8040Vector3 m_edgeNormal;
    /* 0x48 */ boost::weak_ptr<CharInfo> m_edgeInfo;
};
CHECK_SIZEOF(EdgeHang, 0x50);

} // namespace Behavior
} // namespace Player

/* Behaviour table record for EdgeHang (USA (GUPE8P) 0x804AFCBC). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFCBC;

#endif
