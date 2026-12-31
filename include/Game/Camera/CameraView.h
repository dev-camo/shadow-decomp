#ifndef GAME_CAMERA_CAMERAVIEW_H
#define GAME_CAMERA_CAMERAVIEW_H

#include "Game/System/BitSet.h"
#include "Game/Math/ViewAngles.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The default values of a view, which its default constructor copies (names inferred): an eye at
 * (0, 20, 20), a look point at the origin, no roll, view angles of 63.25015 and 53.130096 degrees
 * (in radians) and y as the up direction. The parameters of the camera modes have the same
 * defaults. Defined in CameraView.cpp. */
extern const Vector3 g_defaultEye;
extern const Vector3 g_defaultLook;
extern const float g_defaultRoll;
extern const ViewAngles g_defaultViewAngles;
extern const Vector3 g_defaultUp;

/* The view of a camera: the point it is at (the eye) and the point it looks at (the look point),
 * its roll, its view angles and its up direction (name inferred). Every camera mode starts with
 * one, the camera manager's units, the camera adjusters and PJSCamera::CameraModeGeneral's state
 * hold more of them, and some live on the stack (for example the one assigned at 0x802707B4).
 *
 * The words eye and look are the game's own: they are in the names of the camera modes FixEye and
 * FixLook, and the set camera editor of the North American Xbox release labels the two points of a
 * mode's parameters EYE and LOOK (0x16785F and 0x16797B).
 *
 * The functions' names are inferred from their bodies. That they are members follows from the North
 * American Xbox release, whose functions take the view in ecx and remove their other arguments from
 * the stack themselves: SetViewAngle at 0x274A0 and GetAxes to SetDistance at 0x27670 to 0x27CDD
 * (GetDirection, Move and GetRollMatrix are expanded there).
 *
 * The functions defined here are inline in the original too. Their copies stand behind the first
 * function that calls each: the game has those of GetDirection (USA (GUPE8P) 0x8000A3BC), SetLook
 * (0x8000A4E0), SetUp (0x8000ACE4), SetViewAngles (0x8000AF60) and GetViewAngles (0x801C2508), the
 * PS2 release (SLUS-21261) those of GetEye (0x2B2530), GetLook (0x2D84C0), GetRoll (0x2B29C0) and
 * GetUp (0x31AFA0).
 *
 * Matching workaround: SetEye and SetRoll are inferred inline functions, of which no copy is known.
 * CameraMode's SetRoll (USA 0x8000DAB0) is a single store and nevertheless stays a call, so it
 * contains a call that could be expanded as well. SetEye is inferred as the counterpart of SetLook
 * from CameraModeMtnViewer's OnSwitchOn, which sets one point after the other. For the new eye it
 * calls the vector's constructor (0x80008DD0), as this compiler does in the arguments of an inline
 * call that is a whole statement. A call of GetLook would stay there as well, so the inline
 * function takes the look point from the view itself. Revisit if a build with a copy turns up. */
class CameraView {
  public:
    /* The default view: the default values above and no flags. */
    CameraView();
    /* A view with the default up direction and no flags (0x8000A9E8). */
    CameraView(const Vector3 &eye, const Vector3 &look, float roll, const ViewAngles &viewAngles);
    /* Empty (0x8000A9AC). */
    ~CameraView();
    /* The assignment is the implicit one: the copy the link kept, CameraAdjust's (0x8000B074),
     * assigns the three vectors and the flags through their assignments, copies the float and
     * copies the pair at 0x1C as two words, as a compiler-generated assignment does. */

    /* Set the eye and the look point, and the roll too in the second and the third function; the
     * third takes all of them over from view. eye may be the view's own eye and look its own look
     * point. */
    void SetPoints(const Vector3 &eye, const Vector3 &look);
    void SetPoints(const Vector3 &eye, const Vector3 &look, float roll);
    void SetPoints(const CameraView &view);
    const Vector3 &GetEye() const {
        return m_eye;
    }
    void SetEye(const Vector3 &eye) {
        SetPoints(eye, m_look);
    }
    const Vector3 &GetLook() const {
        return m_look;
    }
    void SetLook(const Vector3 &look) {
        SetPoints(m_eye, look);
    }
    /* Adds offset to both points. */
    void Move(const Vector3 &offset);

    /* These keep the eye and move the look point: to direction from the eye; to distance from it in
     * the present direction; and to the present distance from it in the direction (0, 0, -1)
     * rotated about the x axis by angles.x and then about the y axis by angles.y, which also sets
     * the roll to angles.z. */
    void SetDirection(const Vector3 &direction);
    void SetDistance(float distance);
    void SetAngles(const Angle3 &angles);

    /* The look point minus the eye. */
    Vector3 GetDirection() const {
        return m_look - m_eye;
    }
    /* The angles of the direction and the roll. */
    Angle3 GetAngles() const;

    float GetRoll() const {
        return m_roll;
    }
    void SetRoll(float roll) {
        m_roll = roll;
    }
    const Vector3 &GetUp() const {
        return m_up;
    }
    void SetUp(const Vector3 &up) {
        m_up = up;
    }

    /* The horizontal and the vertical view angle, in radians. SetViewAngle takes the horizontal one
     * and computes the other (HorizontalToViewAngles). */
    const ViewAngles &GetViewAngles() const {
        return m_viewAngles;
    }
    void SetViewAngles(const ViewAngles &angles) {
        m_viewAngles = angles;
    }
    void SetViewAngle(float angle);

    /* The view's side (up x viewing direction, so the left), up and viewing directions, from m_up
     * and the direction to the look point, turned about the viewing direction by the negated roll
     * when the roll is not near zero; each output pointer may be null. The directions are defined
     * only when the points differ and m_up is not parallel to the viewing direction:
     * Vector3::Normalize turns vectors shorter than 1e-6 into zero. */
    void GetAxes(Vector3 *side, Vector3 *up, Vector3 *forward) const;
    Vector3 GetSideAxis() const;
    Vector3 GetUpAxis() const;
    /* The matrix whose columns are the three axes and the eye. */
    Matrix34 GetMatrix() const;
    /* The matrix that looks from the eye to the look point. */
    Matrix34 GetViewMatrix() const;
    /* Stores the rotation about axis by the negated roll in matrix. */
    void GetRollMatrix(Matrix34 *matrix, const Vector3 &axis) const;

    /* 0x00 */ Vector3 m_eye;
    /* 0x0C */ Vector3 m_look;
    /* The names of the next three members are inferred from GetAxes and from ProjectPosition, which
     * divides the projected x and y by the tangents of half the view angles.
     * PJSCamera::GeneralImpl::UpdateLook multiplies by them to get back to angles. */
    /* 0x18 */ float m_roll;
    /* 0x1C */ ViewAngles m_viewAngles;
    /* 0x24 */ Vector3 m_up;
    /* Flag bits (name inferred): both constructors clear them. No code that sets or tests one is
     * known. */
    /* 0x30 */ BitSet32 m_flags;
};
CHECK_OFFSETOF(CameraView, m_viewAngles, 0x1C);
CHECK_OFFSETOF(CameraView, m_up, 0x24);
CHECK_SIZEOF(CameraView, 0x34);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
