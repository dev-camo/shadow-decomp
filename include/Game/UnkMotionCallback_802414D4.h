#ifndef GAME_UNKMOTIONCALLBACK_802414D4_H
#define GAME_UNKMOTIONCALLBACK_802414D4_H

#include "Game/MotionCallbackContainer.h"
#include "layout_check.h"

/* A 12-byte holder of a motion callback (placeholder name; the original type is unknown), used by
 * boss control units such as BlackBullCtrlUnit_AdjustNeck, BlackBullCtrlUnit_AdjustEye,
 * EggMecaCtrlUnit_DispEye, EggMecaCtrlUnit_RollUpper, HeavyDogCtrlUnit_Engine and
 * HeavyDogCtrlUnit_RocketLauncher to register callbacks with motion nodes.
 * The holder, not a bare boost::function1, follows from the merged weak copies in the shared
 * BlackBull file: its destructor at USA (GUPE8P) 0x802414D4 destroys the function as a member
 * (flag -1), its default constructor at 0x80241858 and its assignment at 0x802416D0 only forward
 * to boost::function1's. The motion callback (fn_80335844) reads the function from the start of
 * the holder. (UnkMotionCallback_80051EB4 in Game/UnkParams_80051D10.h has the same 12-byte layout
 * around a different boost::function1 signature, suggesting a shared template or wrapper.) */
struct UnkMotionCallback_802414D4 {
    UnkMotionCallback_802414D4 &operator=(const boost::function1<void, _stMtnCallbackParam &> &f) {
        function = f;
        return *this;
    }

    boost::function1<void, _stMtnCallbackParam &> function;
};
CHECK_SIZEOF(UnkMotionCallback_802414D4, 0xC);

#endif
