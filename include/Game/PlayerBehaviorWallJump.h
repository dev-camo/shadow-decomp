#ifndef GAME_PLAYERBEHAVIORWALLJUMP_H
#define GAME_PLAYERBEHAVIORWALLJUMP_H

#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::WallJump (class name from RTTI at USA (GUPE8P) 0x804B13E8, with
 * Player::Behavior::Behavior as its only base): player wall-jump behaviour (id 0x10), 0x3C bytes.
 * Member names and private helper signatures are inferred from its implementation and vtable
 * (USA (GUPE8P) 0x80520BF4). */
class WallJump : public Behavior {
  public:
    /* Constructs WallJump with name "WallJump" and behaviour id 0x10. Leaves m_jumpDir, m_prevVel,
     * field_0x34, and m_timer uninitialized; Initialize() initializes m_jumpDir, field_0x34, and
     * m_timer before Update() runs, and Update() writes m_prevVel before fn_8009728C() triggers
     * collision callbacks. */
    WallJump(const boost::shared_ptr<PlayerBase> &player);
    virtual ~WallJump();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters WallJump: dynamic_casts &args to InitializeArgsWallJump (unchecked), registers
     * fn_80092500 on m_player->m_collisionEventHandler, plays motion 0x10 (blend 10.0f), copies
     * jump direction, zeroes field_0x34, probes ahead via fn_80092694 to choose either a
     * wall-to-wall jump (timer 4.0f, speed 200.0f, effect fn_800A2D54(5.0f)) or a normal jump (the
     * status bit Gravity, timer 0.75f, speed 60.0f), and plays sound 3. m_player and its m_motion,
     * m_effect, and m_sound must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits WallJump: clears the status bits Gravity and JumpDash, clears
     * m_player->m_collisionEventHandler, and calls fn_800A2D30(m_player->m_effect). m_player and
     * its m_effect must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Advances WallJump: decrements m_timer and requests behaviour 2 when negative; applies
     * directional acceleration (400.0f with the status bit Gravity, otherwise 450.0f and zeroes
     * m_timer if the 113.6f probe along velocity fails); runs PlayerBase::UpdatePosition, clears
     * the status bit HasInput, runs fn_80093AF8(20.0f * dt), saves velocity into m_prevVel, runs
     * fn_8009728C(0), and requests behaviour 3 when the status bit OnGround is set. m_player and
     * its m_executer must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a WallJump for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty behaviour-record init callback (field_0x4 of lbl_804B13DC). */
    static void fn_800924B4(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Probes along normalized jumpDir scaled by 80.0f * (1.0f / dot(dir, wallNormal)) from player
     * position via fn_800925FC. jumpDir must not be perpendicular to wallNormal (unchecked
     * division by dot(dir, wallNormal)). */
    bool fn_80092694(const Vector3 &wallNormal, const Vector3 &jumpDir);
    /* Casts a segment from pos to pos + offset via fn_800979E8 and returns whether the hit
     * attribute shares a bit with lbl_805E4514. When fn_800979E8 finds no usable hit, attr is
     * read uninitialized in the matching build (as in the original) and zero-initialized in
     * portable builds. */
    bool fn_800925FC(const Vector3 &pos, const Vector3 &offset);
    /* Collision callback registered on m_player->m_collisionEventHandler: when the hit normal
     * opposes m_prevVel (dot <= 0.0f), transitions to WallHang (id 0xD) if the status bit Gravity
     * is clear and the hit attribute clears lbl_805E4518 and shares a bit with lbl_805E4514,
     * otherwise transitions to behaviour 2. event.field_0x8, event.field_0x8->hit, m_player, and
     * m_player->m_executer must be non-null (unchecked). */
    void fn_80092500(CollisionEventArgs &event);

    /* 0x1C */ Vector3 m_jumpDir;
    /* 0x28 */ Vector3 m_prevVel;
    /* 0x34 */ int field_0x34;
    /* 0x38 */ float m_timer;
};
CHECK_SIZEOF(WallJump, 0x3C);

} // namespace Behavior
} // namespace Player

/* WallJump's behaviour record (placeholder name, USA GUPE8P address 0x804B13DC). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B13DC;

#endif
