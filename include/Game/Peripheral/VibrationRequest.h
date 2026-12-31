#ifndef GAME_PERIPHERAL_VIBRATIONREQUEST_H
#define GAME_PERIPHERAL_VIBRATIONREQUEST_H

#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

/* The functions that make a pad vibrate. They stand in the namespace of the classes behind them
 * (Vibration.h); their names are inferred.
 *
 * presetType is the index of the pattern (GetPreset, 0 to 12). pad is the number of the user whose
 * pad vibrates, or PAD_ALL. The functions with a position weaken the vibration with the distance
 * between it and the user's character. Each returns the handle for Stop, or an empty one when
 * nothing was started, for example because the rumble is switched off. */
namespace Vibration {

class RequestHandle;

/* The pads of all users (name inferred). */
enum PadTarget { PAD_ALL = -2 };

/* These two play the pattern once. */
boost::weak_ptr<RequestHandle> Start(int presetType, int pad);
boost::weak_ptr<RequestHandle> StartWithPos(int presetType, const Vector3 *position, int pad);

/* These two repeat the pattern until Stop. */
boost::weak_ptr<RequestHandle> StartLoop(int presetType, int pad);
boost::weak_ptr<RequestHandle> StartLoopWithPos(int presetType, const Vector3 *position, int pad);

/* These two repeat the pattern for totalDuration seconds. The order of their parameters is from the
 * North American Xbox release (0x2AA080 and 0x2AA170). */
boost::weak_ptr<RequestHandle> StartTimed(int presetType, float totalDuration, int pad);
boost::weak_ptr<RequestHandle> StartTimedWithPos(int presetType, float totalDuration,
                                                 const Vector3 *position, int pad);

/* Ends the vibration of handle, if it still runs, and empties handle. */
void Stop(boost::weak_ptr<RequestHandle> &handle);

} // namespace Vibration

#endif
