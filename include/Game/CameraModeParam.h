#ifndef GAME_CAMERAMODEPARAM_H
#define GAME_CAMERAMODEPARAM_H

#include "Game/UnkViewAngles_80171D6C.h"
#include "Game/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkCameraModePoints_8000AA70;

/* Three floats of the parameter block (placeholder name after its member at USA (GUPE8P)
 * 0x801C0F74; the original class is unknown). The component names are inferred: that member
 * copies them to the x, y and z of a vector. */
struct UnkVector3_801C0F74 {
    UnkVector3_801C0F74() {}
    UnkVector3_801C0F74(const UnkVector3_801C0F74 &other) : x(other.x), y(other.y), z(other.z) {}

    /* Returns the components as a vector (placeholder name after its copy at 0x801C0F74, which
     * follows the first function that needs it, as an inline function's copy does). */
    Vector3 fn_801C0F74() const {
        return Vector3(x, y, z);
    }

    /* 0x0 */ float x;
    /* 0x4 */ float y;
    /* 0x8 */ float z;
};
CHECK_SIZEOF(UnkVector3_801C0F74, 0xC);

/* The 0x24-byte part at 0x0 of UnkCameraModeParams_8000EBB0 (placeholder name; the original class
 * is unknown): two points, a float and a pair of floats, laid out like the start of
 * UnkCameraModePoints_8000AA70. The block's constructors build it first and its destructor
 * destroys it as a member (with -1, where a base class gets 0). */
class UnkCameraModePart_8000B4AC {
  public:
    /* Copies the view's default points, 0.0 and the default pair (0x8000B4AC). */
    UnkCameraModePart_8000B4AC();
    /* Copies its arguments (0x8000B464). */
    UnkCameraModePart_8000B4AC(const Vector3 &eye, const Vector3 &look, float value,
                               const UnkViewAngles_80171D6C &pair);
    /* Empty (0x8000B428). */
    ~UnkCameraModePart_8000B4AC();

    /* Return and store the view angles at 0x1C (names inferred). That they are members of the part
     * is inferred: the block's functions of the same names stay calls, so each of them contains a
     * call that could be expanded as well, and the block's getter passes its own object on to the
     * copy of the part's (USA (GUPE8P) 0x801C51C0).
     * Matching workaround: SetViewAngles is an inferred inline member, of which no copy is known.
     * Only the block's SetViewAngles, which stays a call in PlayerEffect.cpp (0x800A5CD0), speaks
     * for it. Revisit when a release with a copy turns up. */
    UnkViewAngles_80171D6C GetViewAngles() const {
        return UnkViewAngles_80171D6C(field_0x1C, field_0x20);
    }
    void SetViewAngles(const UnkViewAngles_80171D6C &value) {
        field_0x1C = value.x;
        field_0x20 = value.y;
    }

    /* The point of the eye and the point that the camera looks at, which become the start and the
     * end point of the camera mode's record. They are separate floats: every function here copies
     * them component by component and builds vectors from them (fn_8000B398, fn_8000B37C,
     * fn_8000B3B4). */
    /* 0x00 */ float m_eyeX;
    /* 0x04 */ float m_eyeY;
    /* 0x08 */ float m_eyeZ;
    /* 0x0C */ float m_lookX;
    /* 0x10 */ float m_lookY;
    /* 0x14 */ float m_lookZ;
    /* 0x18 */ float field_0x18;
    /* The pair of floats at 0x1C is two members too: the parameter block's assignment
     * (0x8000EA28) copies them as floats, where the assignment of UnkCameraModePoints_8000AA70
     * copies its UnkViewAngles_80171D6C member as two words (0x8000B074). */
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
};
CHECK_OFFSETOF(UnkCameraModePart_8000B4AC, field_0x18, 0x18);
CHECK_OFFSETOF(UnkCameraModePart_8000B4AC, field_0x1C, 0x1C);
CHECK_OFFSETOF(UnkCameraModePart_8000B4AC, field_0x20, 0x20);
CHECK_SIZEOF(UnkCameraModePart_8000B4AC, 0x24);

/* The bit of UnkCameraModeParams_8000EBB0::m_modeFlag for which the set camera editor of the North
 * American Xbox release has a check box, with the label UseDefaultParam (0x16AB96). The name of the
 * type is a placeholder. */
enum UnkCameraModeFlag_8000EBB0 { CAMERA_MODE_FLAG_USE_DEFAULT_PARAM = 0x1 };

/* The parameter block that fn_8026F6A4 takes (placeholder name; the original class is unknown). Its
 * constructor (0x8000EBB0) builds the 0x24-byte part at 0x0 with that part's default constructor
 * (0x8000B4AC, which copies two points and a float from constants and the pair at 0x1C from
 * another), clears the words at 0x24 and 0x28, stores 0.0 in the six floats at 0x34 (0x8000EBE4),
 * then clears the eight bytes at 0x2C (0x8000EBFC) and the 0x20 bytes at 0x4C; its destructor
 * (0x8000EAE8) destroys the part at 0x0 (0x8000B428). The set camera record keeps such a block, and
 * the members are named after the labels of its editor in the North American Xbox release: EYE and
 * LOOK (0x16785F, 0x16797B), then MODEFLAG, UINT, INT0, EXTRA CAMERA with EYE and LOOK, and F0
 * (0x169F26 to 0x16A547). */
class UnkCameraModeParams_8000EBB0 {
  public:
    UnkCameraModeParams_8000EBB0();
    UnkCameraModeParams_8000EBB0(const Vector3 &eye, const Vector3 &look, float value,
                                 const UnkViewAngles_80171D6C &pair, int modeFlag);
    ~UnkCameraModeParams_8000EBB0();

    /* Inline accessors (USA (GUPE8P) addresses; the first two have placeholder names, the names of
     * the others are inferred). Each copy stands behind the first function that calls it, as an
     * inline function's copy does: 0x801C0F44 behind the constructor of CameraModeFixEye2,
     * 0x801C17D4 behind that of CameraModeFixLook2, GetViewAngles (0x801C5194) behind that of
     * CameraModeLookFront and SetViewAngles (0x800A5E78) behind CameraDemo::StartLookFront in
     * PlayerEffect.cpp. */
    Vector3 fn_801C0F44() const {
        return m_extraEye.fn_801C0F74();
    }
    Vector3 fn_801C17D4() const {
        return m_extraLook.fn_801C0F74();
    }
    UnkViewAngles_80171D6C GetViewAngles() const {
        return field_0x0.GetViewAngles();
    }
    void SetViewAngles(const UnkViewAngles_80171D6C &value) {
        field_0x0.SetViewAngles(value);
    }

    /* 0x00 */ UnkCameraModePart_8000B4AC field_0x0;
    /* 0x24 */ u32 m_modeFlag;
    /* What m_uint, m_int and m_float mean depends on their reader.
     * UnkCameraTrigger_801C8AD0::CheckHit passes m_uint to Gravity::Utility::GetVector as the index
     * of a direction (loaded at 0x801C891C, the call is at 0x801C8920). */
    /* 0x28 */ u32 m_uint;
    /* 0x2C */ u32 m_int[2];
    /* The second eye and look points, which PJSCamera::CameraModeFixEye2 and CameraModeFixLook2
     * read through fn_801C0F44 and fn_801C17D4. */
    /* 0x34 */ UnkVector3_801C0F74 m_extraEye;
    /* 0x40 */ UnkVector3_801C0F74 m_extraLook;
    /* 0x4C */ float m_float[8];
};
CHECK_SIZEOF(UnkCameraModeParams_8000EBB0, 0x6C);
CHECK_OFFSETOF(UnkCameraModeParams_8000EBB0, m_uint, 0x28);
CHECK_OFFSETOF(UnkCameraModeParams_8000EBB0, m_extraEye, 0x34);
CHECK_OFFSETOF(UnkCameraModeParams_8000EBB0, m_extraLook, 0x40);

extern const UnkCameraModeParams_8000EBB0 lbl_805812E4;

extern "C" {
/* Builds a view from the two points, the float and the pair of floats at the start of params
 * (0x8000B3B4, through the constructor at 0x8000A9E8; behaviour from its body, name unknown). It
 * passes its return slot on to that constructor, so it returns the view by value rather than
 * being a constructor itself. */
UnkCameraModePoints_8000AA70 fn_8000B3B4(const UnkCameraModeParams_8000EBB0 &params);
/* Returns the eye point of params (behaviour from its body; the parameter type is inferred:
 * the function reads only the part at 0x0 of the block). */
Vector3 fn_8000B398(const UnkCameraModeParams_8000EBB0 *params);
/* Returns the look point of params (behaviour from its body; the parameter type is inferred
 * as for fn_8000B398). */
Vector3 fn_8000B37C(const UnkCameraModeParams_8000EBB0 *params);
}

#endif
