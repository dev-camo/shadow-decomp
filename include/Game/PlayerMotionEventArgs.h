#ifndef GAME_PLAYERMOTIONEVENTARGS_H
#define GAME_PLAYERMOTIONEVENTARGS_H

#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
struct Fn8040Vector3;
struct MotionNodeCallbackData;

namespace SonicteamUSA {
namespace System {
namespace Collision {
struct CollisionResult;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

namespace Player {

class PlayerBase;

/* The callback binders name this type in RTTI (e.g. Player::Behavior::WallHang's collision
 * callback at USA (GUPE8P) 0x80091528 and WallJump's at 0x80092500). Constructed at USA (GUPE8P)
 * 0x80099014 and destroyed at 0x80098FB8 in PlayerCharaColli.cpp. */
struct CollisionEventArgs {
    /* 0x0 */ boost::shared_ptr<PlayerBase> field_0x0;
    /* 0x8 */ SonicteamUSA::System::Collision::CollisionResult *field_0x8;
    /* 0xC */ boost::weak_ptr<CharInfo> field_0xC;
};
CHECK_SIZEOF(CollisionEventArgs, 0x14);
CHECK_OFFSETOF(CollisionEventArgs, field_0x8, 0x8);
CHECK_OFFSETOF(CollisionEventArgs, field_0xC, 0xC);

typedef boost::function1<void, CollisionEventArgs &> CollisionEventCallback;
CHECK_SIZEOF(CollisionEventCallback, 0xC);

/* Wrapper around CollisionEventCallback at PlayerBase::field_0x68 (placeholder name after its
 * constructor at USA (GUPE8P) 0x8007A3D4; destructor at 0x80079C74). Both IsValid (inferred name;
 * out-of-line copy at USA (GUPE8P) 0x80098A28) and operator bool (out-of-line copy at USA (GUPE8P)
 * 0x80098A08) exist in the original binary. */
class UnkCollisionEventCallback_8007A3D4 {
  public:
    UnkCollisionEventCallback_8007A3D4() {}
    ~UnkCollisionEventCallback_8007A3D4() {}

    bool IsValid() const {
        return !m_callback.empty();
    }

    operator bool() const {
        return IsValid();
    }

    void operator()(CollisionEventArgs &args) {
        if (!m_callback.empty()) {
            m_callback(args);
        }
    }

    /* 0x0 */ CollisionEventCallback m_callback;
};
CHECK_SIZEOF(UnkCollisionEventCallback_8007A3D4, 0xC);

/* The callback binders name this type in RTTI. The event loop copies the halfword id and payload
 * pointer into a temporary before dispatch; member names and this accessed view are inferred. */
struct MotionEventArgs {
    MotionEventArgs(u16 id, void *data) : field_0x0(id), field_0x4(data) {}

    /* 0x0 */ u16 field_0x0;
    /* 0x4 */ void *field_0x4;
};
/* Checks the accessed view; the full event extent remains unknown. */
CHECK_SIZEOF(MotionEventArgs, 0x8);

typedef boost::function1<void, MotionEventArgs &> MotionEventCallback;
CHECK_SIZEOF(MotionEventCallback, 0xC);

/* Wrapper around MotionEventCallback at PlayerBase::field_0x74 (placeholder name after its
 * constructor at USA (GUPE8P) 0x8007A390; destructor at 0x80079D6C). */
class UnkMotionEventCallback_8007A390 {
  public:
    UnkMotionEventCallback_8007A390() {}
    ~UnkMotionEventCallback_8007A390() {}

    /* 0x0 */ MotionEventCallback m_callback;
};
CHECK_SIZEOF(UnkMotionEventCallback_8007A390, 0xC);

/* The argument of the callbacks that Player::Shadow::ShadowMotion's IK targets call (type name from
 * the RTTI of the callback binders). The target code builds it on the stack from the motion
 * node it is processing and the vector that receives the target position; member names and this
 * accessed view are inferred. */
struct IKEventArgs {
    /* 0x0 */ MotionNodeCallbackData *field_0x0;
    /* 0x4 */ Fn8040Vector3 *field_0x4;
};
CHECK_SIZEOF(IKEventArgs, 0x8);

typedef boost::function1<void, IKEventArgs &> IKEventCallback;
CHECK_SIZEOF(IKEventCallback, 0xC);

} // namespace Player

/* Native callback helpers. Their owning class/template names are not recovered; these signatures
 * are inferred from the receiver at PlayerBase +0x74 and its two-word event temporary. */
extern "C" {
void fn_800AA344(Player::UnkMotionEventCallback_8007A390 *callback, Player::MotionEventArgs &event);
bool fn_800AA370(const Player::UnkMotionEventCallback_8007A390 *callback);
bool fn_800AA390(const Player::UnkMotionEventCallback_8007A390 *callback);
/* Assigns or clears the motion-event callback at PlayerBase::field_0x74 (signatures inferred from
 * Player::Behavior::ChaosBlast and callers; return value matches the holder's *this return). */
Player::UnkMotionEventCallback_8007A390 *
fn_8007B470(Player::UnkMotionEventCallback_8007A390 *callback,
            const Player::MotionEventCallback &value);
Player::UnkMotionEventCallback_8007A390 *
fn_8007AFE8(Player::UnkMotionEventCallback_8007A390 *callback);
/* Assigns or clears the collision-event callback at PlayerBase::field_0x68 (signatures inferred
 * from Player::Behavior::HomingAttack, WallHang, WallJump, and JumpDash).
 * Matching workaround: from the original bytes, fn_80086228 forwards to
 * boost::function1::operator=(const function1 &) (USA (GUPE8P) 0x80086258) and returns the
 * callback, and fn_800858B0 forwards to boost::function1::clear() (USA (GUPE8P) 0x80079D08) and
 * returns the callback. Keep these inline stand-ins declared consistently across all translation
 * units until the callback wrapper's original name is recovered. */
inline Player::UnkCollisionEventCallback_8007A3D4 *
fn_80086228(Player::UnkCollisionEventCallback_8007A3D4 *callback,
            const Player::CollisionEventCallback &value) {
    callback->m_callback = value;
    return callback;
}

inline Player::UnkCollisionEventCallback_8007A3D4 *
fn_800858B0(Player::UnkCollisionEventCallback_8007A3D4 *callback) {
    callback->m_callback.clear();
    return callback;
}
}

#endif
