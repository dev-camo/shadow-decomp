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

/* Player::Behavior::InitializeArgsEdgeHang (class name from RTTI at 0x804AFE10 in USA (GUPE8P),
 * with Player::Behavior::InitializeArgs as its only base): the arguments for EdgeHang, 0x28 bytes.
 * Player::Behavior::Fall builds it from the two vectors and the target that FindHangEdge returns.
 * The constructor and the destructor are defined in the class (inferred); their copies (0x80080BA0
 * and 0x80080B30) and the vtable (0x8052061C) are in Fall's file. Member names are placeholders. */
class InitializeArgsEdgeHang : public InitializeArgs {
  public:
    InitializeArgsEdgeHang(const Vector3 &vector0, const Vector3 &vector1,
                           const boost::weak_ptr<CharInfo> &target)
        : InitializeArgs(Type::EdgeHang), field_0x8(vector0), field_0x14(vector1),
          field_0x20(target) {}
    virtual ~InitializeArgsEdgeHang() {}

    /* 0x08 */ Vector3 field_0x8;
    /* 0x14 */ Vector3 field_0x14;
    /* 0x20 */ boost::weak_ptr<CharInfo> field_0x20;
};
CHECK_SIZEOF(InitializeArgsEdgeHang, 0x28);

/* Player::Behavior::EdgeHang (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the EdgeHang behaviour (0x50 bytes). m_mode, m_restTime and m_passedUpTime have their names from
 * the debug display of the E3 2005 prototype (G9SJ8P, 0x8009A8B8), which labels them "Mode",
 * "RestTime" and "PassedUpTime"; the other names are inferred. */
class EdgeHang : public Behavior {
  public:
    /* Leaves m_mode, m_subState, m_action, m_restTime, m_passedUpTime, m_edgePos and m_edgeNormal
     * uninitialized; Initialize() must run before Update(). */
    EdgeHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~EdgeHang();
    /* Returns false when the status bit HoldObject is set or when m_player->m_ground is active
     * (byte 0x24) with field_0x20 < 20.0f; otherwise returns true. m_player and m_ground must be
     * non-null (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters EdgeHang from args (dynamic_cast to InitializeArgsEdgeHang, unchecked): sets flags,
     * zeroes velocity, starts STATE_EDGE_HANG, copies edge position/normal/info, binds fn_8007F228
     * as the CharaColliMove callback, registers the move record, and triggers effect/sound.
     * m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits EdgeHang: clears hang/collision flags and unregisters the CharaColliMove callback and
     * record. m_player must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles command 0x104 (climb, m_action = 1) and 0x106 (drop, m_action = 2), marking each
     * handled; ignores 0x105. command must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Dispatches to fn_8007F52C (state 0, hanging) or fn_8007F318 (state 1, climbing). */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* Allocates an EdgeHang for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_8007F52C(float dt);
    void fn_8007F318(float dt);
    void fn_8007F228(CharaColliMoveArgs &args);
    void fn_8007F11C(float dt);
    bool fn_8007F058();

    /* 0x1C */ int m_mode;
    /* 0x20 */ int m_subState;
    /* 0x24 */ int m_action;
    /* 0x28 */ float m_restTime;
    /* 0x2C */ float m_passedUpTime;
    /* 0x30 */ Vector3 m_edgePos;
    /* 0x3C */ Vector3 m_edgeNormal;
    /* 0x48 */ boost::weak_ptr<CharInfo> m_edgeInfo;
};
CHECK_SIZEOF(EdgeHang, 0x50);

extern const BehaviorDesc g_edgeHangBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
