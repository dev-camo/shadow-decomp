#ifndef GAME_GIMISSIONTARGET_H
#define GAME_GIMISSIONTARGET_H

#include "Game/UnkMissionType.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The implementation object, defined in the target's file (class name from the RTTI name of its
 * draw callback's binder). */
class GiMissionTargetImpl;

/* GiMissionTarget (class name from the RTTI names of boost::checked_deleter<GiMissionTarget> and of
 * the shared_ptr counter that deletes it): the mission target marker that the gadgets and enemies
 * of a mission show over themselves, the model common/mtargetr.dff (dark mission) or
 * common/mtargetb.dff (hero mission) drawn facing the camera while its mission is the active one.
 * It owns an implementation object; the functions below store into that object's members. The
 * scoped_ptr member follows from the member destructor's call to checked_delete (USA (GUPE8P)
 * 0x802B4604). Unchecked contract: the implementation's allocation succeeded; the constructor
 * stores its result without a check and every function below dereferences it. */
class GiMissionTarget {
  public:
    /* Requires a live layer manager from UnkLayerManager_80046178::Instance and a layer from
     * fn_8004E24C for the draw callback. mission is MISSION_DARK or MISSION_HERO (fn_802B4254
     * creates no other); upsideDown is inferred from the draw callback, which turns the model's up
     * axis downwards when it is nonzero. */
    GiMissionTarget(int mission, int upsideDown);
    ~GiMissionTarget();

    /* 0x0 */ boost::scoped_ptr<GiMissionTargetImpl> m_impl;
};
CHECK_SIZEOF(GiMissionTarget, 0x4);

/* The target file's functions (placeholder names). TGameInfomation loads and releases the two
 * shared models; the gadgets and enemies create targets and call the setters. */
extern "C" {
/* Releases the two shared models: each one that is in a world is removed from it first. */
void fn_802B4124(void);
/* Loads the shared model of the dark or the hero mission from its file (through fn_80051810); the
 * normal mission has none. Unchecked contract: a model already loaded for that mission is not
 * released first. */
void fn_802B4194(int mission);
/* Returns a new target for the dark or the hero mission and an empty pointer for any other (the
 * argument names are inferred from the constructor). */
boost::shared_ptr<GiMissionTarget> fn_802B4254(int mission, int upsideDown);
/* Returns the target's implementation object (an out-of-line function of the target's file that
 * three of the setters below call; the other dereferences m_impl itself). */
GiMissionTargetImpl *fn_802B4490(GiMissionTarget *object);
/* Sets the depth beyond which the target is not drawn (200.0 until set; name inferred from the
 * draw callback's test). */
void fn_802B4498(GiMissionTarget *object, float farDistance);
/* Sets the position that the target is drawn at. Unchecked contract: the position is set before
 * the target is first drawn while visible; until then it is the uninitialised Fn8040Vector3 of the
 * constructor (some users, such as ElecBomb, make the target visible before setting it). */
void fn_802B44C8(GiMissionTarget *object, const Fn8040Vector3 *position);
/* Sets whether the target is drawn (false until set) and returns the previous value. */
u8 fn_802B4510(GiMissionTarget *object, u8 visible);
/* Returns the visibility flag that fn_802B4510 sets (the draw callback's other conditions can
 * still keep a visible target from being drawn). */
u8 fn_802B4548(GiMissionTarget *object);
}

#endif
