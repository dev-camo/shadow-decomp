#ifndef GAME_VEHICLEARROW_H
#define GAME_VEHICLEARROW_H

#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The implementation object, defined in the arrow's file (class name from the RTTI name of its
 * draw callback's binder). */
class VehicleArrowImpl;

/* VehicleArrow (class name from the RTTI names of boost::checked_deleter<VehicleArrow> and of the
 * shared_ptr counter that deletes it): an arrow of the in-game display, a copy of the CSD project
 * VHArrow drawn where a 3D position appears on the screen. Player::Control::UserInput holds one
 * through boost::shared_ptr (fn_8033A9B8 returns it). It owns an implementation object, and its
 * two setters store into that object's members. Method and member names and the parameter types
 * are inferred; the scoped_ptr member follows from the member destructor's call to checked_delete
 * (USA (GUPE8P) 0x8033AC9C). Unchecked contract: the implementation's allocation succeeded; the
 * constructor stores its result without a check and both setters dereference it. */
class VehicleArrow {
  public:
    /* Requires a live layer manager from UnkLayerManager_80046178::Instance and a layer from
     * fn_8004E24C for the draw callback. Without the shared project loaded by fn_8033A938, the
     * implementation has no copy and draws nothing. */
    VehicleArrow();
    ~VehicleArrow();

    /* Sets whether the arrow is drawn (false until set). */
    void SetVisible(bool visible);
    /* Sets the 3D position that the arrow is drawn at once projected (the const reference is
     * inferred). */
    void SetPosition(const Fn8040Vector3 &position);

    /* 0x0 */ boost::scoped_ptr<VehicleArrowImpl> m_impl;
};
CHECK_SIZEOF(VehicleArrow, 0x4);

/* The arrow file's functions that take no arrow (placeholder names). PlayerShadow calls
 * fn_8033A938 and fn_8033A8F0. */
extern "C" {
/* Deletes the project that every arrow copies, when there is one, and clears its pointer. */
void fn_8033A8F0(void);
/* Creates the project that every arrow copies, unless it exists, and loads the project file
 * CsdFiles/VHArrow into it (the file name goes through fn_800423B8). Unchecked contract: the
 * allocation succeeds; the load is called on its result without a check. */
void fn_8033A938(void);
/* Returns a new arrow, or an empty pointer when the shared project is not loaded. */
boost::shared_ptr<VehicleArrow> fn_8033A9B8(void);
}

#endif
