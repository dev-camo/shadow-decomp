#ifndef GAME_FN_80169BB0_H
#define GAME_FN_80169BB0_H

#include "Game/CharInfo.h"
#include "Game/Geometry.h"
#include "Game/VibrationRequest.h"
#include "boost/weak_ptr.hpp"

extern "C" {
/* These two take the character whose pad should vibrate, but ignore it and pass the pad 0 on. The
 * PS2 release (SLUS-21261, 0x3F4F60 and 0x3F4F40) and the North American Xbox release (0x181ED0 and
 * 0x181DF0) do the same. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169BB0(const boost::weak_ptr<CharInfo> &target,
                                                      int kind);
boost::weak_ptr<Vibration::RequestHandle> fn_80169B4C(const boost::weak_ptr<CharInfo> &target,
                                                      int kind);
/* These three pass Vibration::PAD_ALL on. */
boost::weak_ptr<Vibration::RequestHandle> fn_80169B80(int kind, const Vector3 *position);
boost::weak_ptr<Vibration::RequestHandle> fn_80169B1C(int kind, const Vector3 *position);
boost::weak_ptr<Vibration::RequestHandle> fn_80169AEC(int kind, float totalDuration,
                                                      const Vector3 *position);
}

#endif
