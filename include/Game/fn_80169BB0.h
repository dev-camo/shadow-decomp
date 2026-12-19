#ifndef GAME_FN_80169BB0_H
#define GAME_FN_80169BB0_H

#include "Game/CharInfo.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

/* Functions that start a pad vibration of a given kind and return the weak pointer to its
 * Vibration::RequestHandle that Vibration::Manager's request functions (USA 0x8034AF24 and
 * 0x8034B0A8) return. Most callers discard the result; SuctionPillar keeps the one from
 * fn_80169B1C and stops it through fn_8034DB60. */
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
/* Requests a vibration of the given kind on pad (-2 for every active pad) at position and returns a
 * weak pointer to its handle (behaviour inferred: the kind also selects the value that fn_8034DAF0
 * returns for it, and both are passed on to fn_8034AF24 with arg1, position and pad; arg1 is not
 * understood). FallRoad passes the position of its character info. The kind comes first, as in
 * fn_8034DF48, which fn_80169BB0 calls with its kind and 0; FallRoad's call evaluates the float
 * before the position, so the float precedes the position here, but its exact place before it is
 * not known. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DD24(int kind, float arg1,
                                                      const Fn8040Vector3 *position, int pad);
/* Requests a vibration of the given kind on pad (-2 for every active pad) and returns a weak
 * pointer to its handle (behaviour inferred). fn_80169BB0 passes its kind and 0 and returns the
 * result to its caller; GravityChangeZone passes 5 and -2 when a character touches its zone, and
 * SpringPanel's hit callback passes 5 and -2 when it launches a character; both discard the
 * result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DF48(int kind, int pad);
/* Requests a vibration of the given kind at position on pad (-2 for every active pad) and
 * returns a weak pointer to its handle (behaviour inferred from its wrapper fn_80169B1C).
 * HeavyDogCtrlUnit_Barrier passes 8, its position and -2. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DD9C(int kind, const Fn8040Vector3 *position,
                                                      int pad);
/* Requests a vibration of the given kind at position: forwards to fn_8034DD9C with -2 as its last
 * argument (behaviour inferred from the 0x30-byte wrapper). SuctionPillar keeps the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169B1C(int kind, const Fn8040Vector3 *position);
/* Stops the vibration: unless the handle has expired, passes a locked copy of it to
 * Vibration::Manager::Stop on fn_80177F38's result; then empties the weak pointer (behaviour
 * inferred). SuctionPillar calls it when it stops rising and from
 * its destructor. */
void fn_8034DB60(boost::weak_ptr<Vibration::RequestHandle> &handle);
/* Requests a vibration of the given kind at position: forwards to fn_8034DD24 with -2 as its last
 * argument (behaviour inferred from the 0x30-byte wrapper). MagmaGuard passes 7 and 2.0 at its
 * character info's position when its health is used up and discards the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169AEC(int kind, float arg1,
                                                      const Fn8040Vector3 *position);
/* As fn_8034DF48, except that it passes 1 instead of 0 in r7 to fn_8034B0A8 (behaviour inferred
 * from its body; purpose unknown). The Tornado gadget's towing task passes 7 and -2 and keeps the
 * result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DEE4(int kind, int pad);
/* As fn_8034DF48, except that it passes 2 instead of 0 in r7 to fn_8034B0A8, together with arg2 in
 * f1 (behaviour inferred from its body; purpose unknown; the order of the integer and float
 * parameters is inferred). The DEVIL_DOOM boss's ATK_PSYCHO_PREPARE mode unit passes 8, -2 and 3.0
 * and discards the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DE74(int kind, int pad, float arg2);
/* Requests a vibration of the given kind at position, as fn_8034DD9C does but passing 0 where that
 * function passes 1 to fn_8034AF24, on pad (-2 for every active pad) (behaviour inferred from the
 * two bodies). The ELEC_CORE gadget passes 9 and -2 at its character info's position when it breaks
 * and discards the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DE08(int kind, const Fn8040Vector3 *position,
                                                      int pad);
/* Requests a vibration of the given kind at position: forwards to fn_8034DE08 with -2 as its last
 * argument (behaviour inferred from the 0x30-byte wrapper). The RAIL SWITCH gadget passes 9 at its
 * character info's position when an attack toggles it, and the BA GUNSHIP gadget passes 3 at its
 * character info's position when it breaks; both discard the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169B80(int kind, const Fn8040Vector3 *position);
/* Requests a vibration of the given kind at position on pad (-2 for every active pad), passing 1
 * to fn_8034AF24 where fn_8034DE08 passes 0 (behaviour inferred from the body). fn_80169B1C
 * forwards to it. */
boost::weak_ptr<Vibration::RequestHandle> fn_8034DD9C(int kind, const Fn8040Vector3 *position,
                                                      int pad);
/* Forwards kind and 0 to fn_8034DEE4 and returns its result; the body ignores target (behaviour
 * inferred from the 0x34-byte wrapper). The ROCKET gadget's rocket passes its rider and 11 when it
 * launches and keeps the result. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169B4C(const boost::weak_ptr<CharInfo> &target,
                                                      int kind);
}

#endif
