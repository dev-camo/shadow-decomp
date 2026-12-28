#ifndef GAME_CAMERAMODE_H
#define GAME_CAMERAMODE_H

#include "Game/CameraModeParam.h"
#include "Game/CameraView.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
struct CameraRequest;

/* SonicteamUSA::System::Camera::CameraMode (class name from RTTI): the base class of
 * CameraModeUser, whose type info (0x805E3470) lists this class's type info (0x805E3468) as its
 * base. The class is polymorphic: fn_80009DC8 converts a CameraMode pointer to a CameraModeUser
 * pointer with __dynamic_cast, passing 0xA8 as the offset of the vtable pointer, and
 * CameraModeUser's constructor (0x80009CC0) stores its vtable at 0xA8 after it has called this
 * class's constructor (0x8000E9BC) and constructs its own first member at 0xAC, so this class ends
 * at 0xAC.
 *
 * The virtual functions are declared in the order of this class's vtable (0x8051C598, stored by
 * the constructor and by the destructor at 0x8000E954): its first four entries are null (pure),
 * the fifth is the empty function at 0x80008D48 and the sixth is the destructor. CameraModeUser
 * (0x8051C484), CameraModeMtnViewer (0x8051C40C) and CameraModeStop (0x8051C43C), all with type
 * info names from RTTI, fill the first four and keep the fifth. The UnkSlot names are placeholders.
 * The parameter kinds (a word, a float) follow the implementations and callers given in the
 * comments, but the exact prototypes are inferred: the return types (the callers at 0x801CA5C8
 * and 0x801CA5E0 compare two UnkSlot0 results for equality at 0x801CA5F0, which does not show their
 * signedness, and the callers found for the other slots, for example 0x802706D4 for UnkSlot1, do
 * not use r3), the pointer spelling of the entry parameters and the parameter names. */
class CameraMode {
  public:
    /* The constructor (0x8000E9BC) constructs this record first and the destructor (0x8000E954)
     * destroys it last (name inferred). */
    /* 0x00 */ UnkCameraModePoints_8000AA70 m_points;
    /* The constructor copies its parameter block argument into this member when the argument is
     * not null (name inferred). */
    /* 0x34 */ UnkCameraModeParams_8000EBB0 m_params;
    /* The constructor's int argument: the index of the mode's camera unit. fn_8026F6A4's deleter
     * passes it to the camera manager's GetUnit (0x8026F900) and PJSCamera::CameraModeFixEye to
     * GetTargetInfo (0x801C0B5C). */
    /* 0xA0 */ int field_0xA0;
    /* Cleared by the constructor; fn_8000E8D8 and fn_8000E88C count with it (see UnkSlot2 and
     * UnkSlot3). */
    /* 0xA4 */ int field_0xA4;
    /* 0xA8: vtable */

    /* 0x8000E9BC: copies params into m_params when it is not null and stores arg1 in field_0xA0
     * (the parameter names are inferred). */
    CameraMode(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns a constant per class: -0x3FF in CameraModeMtnViewer (0x80008D40), -0x400 in
     * CameraModeStop (0x800092CC) and -0x3FE in CameraModeUser (0x80009610). The caller at
     * 0x801CA5C8 compares the results of two modes for equality. */
    virtual int UnkSlot0() = 0;
    /* Called through fn_8000E928 (from 0x802706D4) with an entry and a float.
     * CameraModeUser's implementation passes both to its update callback. The two parameters are
     * passed in different register files, so their order is not established. */
    virtual void UnkSlot1(CameraRequest *entry, float arg1) = 0;
    /* fn_8000E8D8 calls this when the word at 0xA4 is 0, then increments that word. */
    virtual void UnkSlot2(CameraRequest *entry) = 0;
    /* fn_8000E88C decrements the word at 0xA4 when it is positive and calls this when the word
     * becomes 0. */
    virtual void UnkSlot3(CameraRequest *entry) = 0;
    /* Does nothing. The callers at 0x801CAECC and 0x801CAEF4 pass a mask whose bits 0 and 1 come
     * from two flag tests. Defined in the class (inferred): its copy (0x80008D48) is emitted
     * with CameraModeMtnViewer's vtable, after that class's UnkSlot0 (0x80008D40), while this
     * class's own vtable (0x8051C598), which its constructor and destructor store, is elsewhere. */
    virtual void UnkSlot4(int flags) {}
    /* 0x8000E954. */
    virtual ~CameraMode();

    /* Decrements field_0xA4 when it is positive and calls UnkSlot3 when it reaches 0
     * (placeholder name; called by CameraManagerUnit's AddRequest and RemoveRequest). */
    void fn_8000E88C(CameraRequest *entry);
    /* Calls UnkSlot2 when field_0xA4 is 0, then increments it (placeholder name). */
    void fn_8000E8D8(CameraRequest *entry);
    /* Calls UnkSlot1 with its arguments (placeholder name). */
    void fn_8000E928(CameraRequest *entry, float arg1);

    /* Set parts of the view through the function of the same name of m_points (names inferred).
     * SetStart, SetEnd, SetRoll and SetViewAngles call an inline function of the view, so this
     * compiler does not expand them. The game has their copies behind the camera manager's
     * functions of the same names, of which the linker removed all but SetRoll: SetEnd at USA
     * (GUPE8P) 0x8000DB50, SetStart at 0x8000DB78, SetRoll at 0x8000DAB0, SetViewAngles at
     * 0x8000D968.
     *
     * Matching workaround: SetPoints, SetAngles and SetViewAngle are inferred inline functions, of
     * which no copy is known. Where they are used, the smart pointer's operator-> in front of the
     * view's function stays a call (0x8000DA1C, called by fn_8000FBFC for example): this compiler
     * does not expand the calls in the object expression and the arguments of an inline call that
     * is a whole statement. A direct call of the view's function expands operator->. Revisit if a
     * build with a copy turns up. */
    void SetPoints(const Vector3 &start, const Vector3 &end) {
        m_points.SetPoints(start, end);
    }
    void SetStart(const Vector3 &start) {
        m_points.SetStart(start);
    }
    void SetEnd(const Vector3 &end) {
        m_points.SetEnd(end);
    }
    void SetAngles(const Angle3 &angles) {
        m_points.SetAngles(angles);
    }
    void SetRoll(float roll) {
        m_points.SetRoll(roll);
    }
    void SetViewAngle(float angle) {
        m_points.SetViewAngle(angle);
    }
    void SetViewAngles(const UnkViewAngles_80171D6C &angles) {
        m_points.SetViewAngles(angles);
    }
    u32 GetFieldA0() const {
        return field_0xA0;
    }
};
CHECK_SIZEOF(CameraMode, 0xAC);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Creates a camera mode for camera unit arg2 with the create function that the camera manager's
 * factory has under the id arg0 (CameraFactory::fn_8000BB00), and registers it with that unit
 * (CameraManagerUnit::AddMode) (behaviour from its body). The camera demo of Game/PlayerEffect.cpp
 * passes 0xB ("LookFront" in PJSCameraFactory) and unit 0; Player::Control::Bukuu passes 3
 * ("TestPlayerNoRot"), no parameter block and the player's m_userID as the unit. */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode>
fn_8026F6A4(int arg0, const UnkCameraModeParams_8000EBB0 *params, int arg2);
/* Resets mode: calls the shared pointer's reset (its out-of-line copy at 0x801C9298), which swaps
 * it with an empty shared pointer and destroys that one (behaviour from its body; the reference
 * spelling is inferred, as for fn_8026F444). */
void fn_8026F684(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> &mode);
}

#endif
