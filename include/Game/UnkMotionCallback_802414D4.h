#ifndef GAME_UNKMOTIONCALLBACK_802414D4_H
#define GAME_UNKMOTIONCALLBACK_802414D4_H

#include "Game/fn_804157E8_motion_control.h"
#include "boost/function.hpp"
#include "layout_check.h"

/* A 12-byte holder of the motion callback that BlackBullCtrlUnit_AdjustNeck and
 * BlackBullCtrlUnit_AdjustEye register with their motion nodes, and the
 * HeavyDogCtrlUnit_Engine and HeavyDogCtrlUnit_RocketLauncher units with theirs (placeholder name; the original
 * type is unknown). The holder, not a bare boost::function1, follows from the local copies in the
 * shared BlackBull file: its destructor at USA (GUPE8P) 0x802414D4 destroys the function as a
 * member (flag -1), its default constructor at 0x80241858 and its assignment at 0x802416D0 only
 * forward to boost::function1's. The motion callback (fn_80335844) reads the function from the
 * start of the holder. */
struct UnkMotionCallback_802414D4 {
    UnkMotionCallback_802414D4 &operator=(const boost::function1<void, _stMtnCallbackParam &> &f) {
        function = f;
        return *this;
    }

    boost::function1<void, _stMtnCallbackParam &> function;
};
CHECK_SIZEOF(UnkMotionCallback_802414D4, 0xC);

#endif
