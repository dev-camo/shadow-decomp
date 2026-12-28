#ifndef GAME_CAMERAMODEPARAM_H
#define GAME_CAMERAMODEPARAM_H

#include "Game/ViewAngles.h"
#include "Game/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

class CameraView;

/* A point as three plain floats (name inferred). A Vector3 would not fit into a record that is read
 * from a file: in the PS2 release (SLUS-21261) it has a fourth word, in which the function that
 * returns the look point stores 1.0 (0x318030). */
struct PackedVector3 {
    PackedVector3() {}
    PackedVector3(const PackedVector3 &other) : x(other.x), y(other.y), z(other.z) {}

    /* Returns the components as a vector (name inferred). Its copy (USA (GUPE8P) 0x801C0F74) stands
     * behind the first function that needs it, as an inline function's copy does. */
    Vector3 ToVector3() const {
        return Vector3(x, y, z);
    }

    /* 0x0 */ float x;
    /* 0x4 */ float y;
    /* 0x8 */ float z;
};
CHECK_SIZEOF(PackedVector3, 0xC);

/* The view that a mode's parameters give (name inferred, like that of the parameters): the eye, the
 * look point, the roll and the view angles of a CameraView as plain floats. It is a member of the
 * parameters: their destructor destroys it with -1, where a base class gets 0. */
class CameraViewParam {
  public:
    /* The default values of a view. */
    CameraViewParam();
    CameraViewParam(const Vector3 &eye, const Vector3 &look, float roll,
                    const ViewAngles &viewAngles);
    ~CameraViewParam();

    /* The view that these values give, and its two points (names inferred). GetView is a member in
     * the North American Xbox release (0x284F0 takes the object in ecx). GetEye and GetLook are
     * inferred to be members too: they stand between this class's destructor and the constructors
     * of CameraAdjustParam, and they read only this part of the parameters. */
    CameraView GetView() const;
    Vector3 GetEye() const;
    Vector3 GetLook() const;

    /* Names inferred. That this class has these two is inferred as well: the functions of the same
     * names in CameraModeParam stay calls, so each of them contains a call that could be expanded
     * too, and GetViewAngles there passes its own object on to the copy of the one here (USA
     * (GUPE8P) 0x801C51C0).
     * Matching workaround: SetViewAngles is an inferred inline member, of which no copy is known.
     * Only CameraModeParam's SetViewAngles, which stays a call in PlayerEffect.cpp (0x800A5CD0),
     * speaks for it. Revisit when a release with a copy turns up. */
    ViewAngles GetViewAngles() const {
        return ViewAngles(m_viewAngleX, m_viewAngleY);
    }
    void SetViewAngles(const ViewAngles &viewAngles) {
        m_viewAngleX = viewAngles.x;
        m_viewAngleY = viewAngles.y;
    }

    /* The points are separate floats: every function here copies them component by component and
     * builds vectors from them. */
    /* 0x00 */ float m_eyeX;
    /* 0x04 */ float m_eyeY;
    /* 0x08 */ float m_eyeZ;
    /* 0x0C */ float m_lookX;
    /* 0x10 */ float m_lookY;
    /* 0x14 */ float m_lookZ;
    /* 0x18 */ float m_roll;
    /* Two floats and not a ViewAngles: the assignment of CameraModeParam (USA (GUPE8P) 0x8000EA28)
     * copies them as floats, where that of CameraView copies its ViewAngles as two words
     * (0x8000B074). */
    /* 0x1C */ float m_viewAngleX;
    /* 0x20 */ float m_viewAngleY;
};
CHECK_OFFSETOF(CameraViewParam, m_roll, 0x18);
CHECK_OFFSETOF(CameraViewParam, m_viewAngleX, 0x1C);
CHECK_OFFSETOF(CameraViewParam, m_viewAngleY, 0x20);
CHECK_SIZEOF(CameraViewParam, 0x24);

/* The parameters of a camera mode (name inferred from CameraMode). The set camera record keeps such
 * a block, and the members are named after the labels of its editor in the North American Xbox
 * release: EYE and LOOK (0x16785F, 0x16797B), then MODEFLAG, UINT, INT0, EXTRA CAMERA with EYE and
 * LOOK, and F0 (0x169F26 to 0x16A547). */
class CameraModeParam {
  public:
    /* The bit of m_modeFlag for which the set camera editor of the North American Xbox release has
     * a check box, with the label UseDefaultParam (0x16AB96). The name of the type is inferred. */
    enum Flag { FLAG_USE_DEFAULT_PARAM = 0x1 };

    /* Members without a parameter get their default value: that of a view, or 0. */
    CameraModeParam();
    CameraModeParam(const Vector3 &eye, const Vector3 &look, float roll,
                    const ViewAngles &viewAngles, int modeFlag);
    ~CameraModeParam();

    /* Inline accessors (names inferred). Each copy stands behind the first function that calls it,
     * as an inline function's copy does: GetExtraEye (USA (GUPE8P) 0x801C0F44) behind the
     * constructor of CameraModeFixEye2, GetExtraLook (0x801C17D4) behind that of
     * CameraModeFixLook2, GetViewAngles (0x801C5194) behind that of CameraModeLookFront and
     * SetViewAngles (0x800A5E78) behind CameraDemo::StartLookFront in PlayerEffect.cpp. */
    Vector3 GetExtraEye() const {
        return m_extraEye.ToVector3();
    }
    Vector3 GetExtraLook() const {
        return m_extraLook.ToVector3();
    }
    ViewAngles GetViewAngles() const {
        return m_viewParam.GetViewAngles();
    }
    void SetViewAngles(const ViewAngles &viewAngles) {
        m_viewParam.SetViewAngles(viewAngles);
    }

    /* 0x00 */ CameraViewParam m_viewParam;
    /* 0x24 */ u32 m_modeFlag;
    /* What m_uint, m_int and m_float mean depends on their reader.
     * PJSCamera::SetCameraTrigger::CheckHit passes m_uint to Gravity::Utility::GetVector as the
     * index of a direction. */
    /* 0x28 */ u32 m_uint;
    /* 0x2C */ int m_int[2];
    /* A second eye and a second look point. PJSCamera::CameraModeFixEye2 keeps its eye between the
     * two eyes. CameraModeFixLook2 moves its look point from the first to the second as the target
     * moves from the one eye to the other. */
    /* 0x34 */ PackedVector3 m_extraEye;
    /* 0x40 */ PackedVector3 m_extraLook;
    /* 0x4C */ float m_float[8];
};
CHECK_SIZEOF(CameraModeParam, 0x6C);
CHECK_OFFSETOF(CameraModeParam, m_uint, 0x28);
CHECK_OFFSETOF(CameraModeParam, m_extraEye, 0x34);
CHECK_OFFSETOF(CameraModeParam, m_extraLook, 0x40);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

extern const SonicteamUSA::System::Camera::CameraModeParam lbl_805812E4;

#endif
