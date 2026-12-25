#ifndef GAME_FN_80169BB0_H
#define GAME_FN_80169BB0_H

#include "Game/CharInfo.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

/* Functions that start a pad vibration of a given kind and return the weak pointer to its
 * Vibration::RequestHandle that Vibration::Manager::StartRequestWithPos and StartRequest return.
 * Most callers discard the result; SuctionPillar keeps the one from fn_80169B1C and stops it
 * through fn_8034DB60. */
namespace Vibration {
class RequestHandle;
}

extern "C" {
/* Requests a vibration of the given kind and returns a weak pointer to its handle (behaviour
 * inferred). The body ignores target and passes only the kind and pad 0 on to fn_8034DF48; the hit
 * callbacks of CircusBall, DashPanel, DashRing, JumpBoard, LongSpring and Spring and Catapult's
 * launch discard the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169BB0(const boost::weak_ptr<CharInfo> &target,
                                                      int kind);
/* Requests a timed-loop vibration (MODE_LOOP_TIMED) of the given kind for totalDuration seconds on
 * pad (PAD_ALL for every active pad) at position and returns a weak pointer to its handle
 * (behaviour inferred: passes kind, GetPreset(kind), position and totalDuration to
 * Vibration::Manager::StartRequestWithPos). FallRoad passes the position of its character info.
 * The kind comes first, as in fn_8034DF48, which fn_80169BB0 calls with its kind and 0;
 * FallRoad's call evaluates the float before the position, so totalDuration precedes position
 * here, though its exact place before it is inferred. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DD24(int kind, float totalDuration,
                                                      const Vector3 *position, int pad);
/* Requests a one-shot vibration (MODE_ONCE) of the given kind on pad (PAD_ALL for every active
 * pad) and returns a weak pointer to its handle (behaviour inferred). fn_80169BB0 passes its kind
 * and 0 and returns the result to its caller; GravityChangeZone passes 5 and -2 when a character
 * touches its zone, and SpringPanel's hit callback passes 5 and -2 when it launches a character;
 * both discard the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DF48(int kind, int pad);
/* Requests a looping vibration (MODE_LOOP) of the given kind at position on pad (PAD_ALL for every
 * active pad) and returns a weak pointer to its handle (behaviour inferred from its body and its
 * wrapper fn_80169B1C). HeavyDogCtrlUnit_Barrier passes 8, its position and -2. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DD9C(int kind, const Vector3 *position, int pad);
/* Requests a vibration of the given kind at position: forwards to fn_8034DD9C with -2 as its last
 * argument (behaviour inferred from the 0x30-byte wrapper). SuctionPillar keeps the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169B1C(int kind, const Vector3 *position);
/* Stops the vibration: unless the handle has expired, passes a locked copy of it to
 * Vibration::Manager::Stop; then empties the weak pointer (behaviour inferred). SuctionPillar calls
 * it when it stops rising and from its destructor. */
void fn_8034DB60(boost::weak_ptr<Vibration::RequestHandle> &handle);
/* Requests a timed-loop vibration of the given kind at position: forwards to fn_8034DD24 with -2
 * as its last argument (behaviour inferred from the 0x30-byte wrapper). MagmaGuard passes 7 and
 * 2.0 at its character info's position when its health is used up and discards the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169AEC(int kind, float totalDuration,
                                                      const Vector3 *position);
/* Requests a looping vibration (MODE_LOOP) of the given kind on pad (PAD_ALL for every active pad)
 * via Vibration::Manager::StartRequest (behaviour inferred from its body). The Tornado gadget's
 * towing task passes 7 and -2 and keeps the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DEE4(int kind, int pad);
/* Requests a timed-loop vibration (MODE_LOOP_TIMED) of the given kind on pad (PAD_ALL for every
 * active pad) for totalDuration seconds via Vibration::Manager::StartRequest (behaviour inferred
 * from its body; the order of the integer and float parameters is inferred). The DEVIL_DOOM boss's
 * ATK_PSYCHO_PREPARE mode unit passes 8, -2 and 3.0 and discards the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DE74(int kind, int pad, float totalDuration);
/* Requests a one-shot vibration (MODE_ONCE) of the given kind at position on pad (PAD_ALL for
 * every active pad) via Vibration::Manager::StartRequestWithPos (behaviour inferred from its body).
 * The ELEC_CORE gadget passes 9 and -2 at its character info's position when it breaks and discards
 * the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DE08(int kind, const Vector3 *position, int pad);
/* Requests a vibration of the given kind at position: forwards to fn_8034DE08 with -2 as its last
 * argument (behaviour inferred from the 0x30-byte wrapper). The RAIL SWITCH gadget passes 9 at its
 * character info's position when an attack toggles it, and the BA GUNSHIP gadget passes 3 at its
 * character info's position when it breaks; both discard the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169B80(int kind, const Vector3 *position);
/* Forwards kind and 0 to fn_8034DEE4 and returns its result; the body ignores target (behaviour
 * inferred from the 0x34-byte wrapper). The ROCKET gadget's rocket passes its rider and 11 when it
 * launches and keeps the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169B4C(const boost::weak_ptr<CharInfo> &target,
                                                      int kind);
}

#endif
