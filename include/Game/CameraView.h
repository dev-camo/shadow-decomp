#ifndef GAME_CAMERAVIEW_H
#define GAME_CAMERAVIEW_H

#include "Game/BitSet.h"
#include "Game/UnkViewAngles_80171D6C.h"
#include "Game/Geometry.h"
#include "layout_check.h"

/* The view's default start point (0, 20, 20), set by the static initializer of
 * Game/fn_8000A2D4.cpp. The view's default constructor (0x8000AA70, which also reads the two
 * vectors after it from the same base) and the constructor at 0x801C0F90 in
 * PJSCamera::CameraModeFixEye2's file copy it (placeholder name). */
extern Vector3 lbl_8056EE28;
/* The default end point (0, 0, 0), which the view's default constructor copies through the
 * address of lbl_8056EE28 plus 0xC and the constructor at 0x801C1804 in
 * PJSCamera::CameraModeFixLook2's file copies through its own address (placeholder name). */
extern Vector3 lbl_8056EE34;
/* The default view angles, 63.25015 and 53.130096 degrees in radians (placeholder name). */
extern UnkViewAngles_80171D6C g_unk805EDFA8;
/* The up direction (0, 1, 0) that the view's constructors copy into it (placeholder name). */
extern Vector3 lbl_8056EE40;
/* The default roll, 0.0 (placeholder name). */
extern const float g_unk805F1708;

/* The view of a camera: the point it is at and the point it looks at, its roll, its view angles and
 * its up direction (placeholder name after its default constructor at 0x8000AA70; the original
 * class is unknown). Every camera mode starts with one, the camera manager's units, the camera
 * adjusters and PJSCamera::CameraModeGeneral's state hold more of them, and some live on the stack
 * (for example the one assigned at 0x802707B4).
 *
 * The functions' names are inferred from their bodies. That they are members follows from the North
 * American Xbox release, whose functions take the view in ecx and remove their other arguments from
 * the stack themselves: SetViewAngle at 0x274A0 and GetAxes to SetDistance at 0x27670 to 0x27CDD
 * (GetDirection, Move and GetRollMatrix are expanded there).
 *
 * The functions defined here are inline in the original too. Their copies stand behind the first
 * function that calls each: the game has those of SetEnd (USA (GUPE8P) 0x8000A4E0), SetUp
 * (0x8000ACE4), SetViewAngles (0x8000AF60) and GetViewAngles (0x801C2508), the PS2 release
 * (SLUS-21261) those of GetStart (0x2B2530), GetEnd (0x2D84C0), GetRoll (0x2B29C0) and GetUp
 * (0x31AFA0).
 *
 * Matching workaround: SetStart and SetRoll are inferred inline functions, of which no copy is
 * known. CameraMode's SetRoll (USA 0x8000DAB0) is a single store and nevertheless stays a call, so
 * it contains a call that could be expanded as well. SetStart is inferred as the counterpart of
 * SetEnd from CameraModeMtnViewer's UnkSlot2, which sets one point after the other. For the new
 * start point it calls the vector's constructor (0x80008DD0), as this compiler does in the
 * arguments of an inline call that is a whole statement. A call of GetEnd would stay there as well,
 * so the inline function takes the end point from the view itself. Revisit if a build with a copy
 * turns up. */
class UnkCameraModePoints_8000AA70 {
  public:
    /* The default view: the default values above and no flags. */
    UnkCameraModePoints_8000AA70();
    /* A view with the default up direction and no flags (0x8000A9E8). */
    UnkCameraModePoints_8000AA70(const Vector3 &start, const Vector3 &end, float roll,
                                 const UnkViewAngles_80171D6C &viewAngles);
    /* Empty (0x8000A9AC). */
    ~UnkCameraModePoints_8000AA70();
    /* The assignment is the implicit one: the copy the link kept, CameraAdjust's (0x8000B074),
     * assigns the three vectors and the flags through their assignments, copies the float and
     * copies the pair at 0x1C as two words, as a compiler-generated assignment does. */

    /* Set the points, and the roll too in the second and the third function; the third takes all of
     * them over from view. start may be the view's own start point and end its own end point. */
    void SetPoints(const Vector3 &start, const Vector3 &end);
    void SetPoints(const Vector3 &start, const Vector3 &end, float roll);
    void SetPoints(const UnkCameraModePoints_8000AA70 &view);
    const Vector3 &GetStart() const {
        return m_start;
    }
    void SetStart(const Vector3 &start) {
        SetPoints(start, m_end);
    }
    const Vector3 &GetEnd() const {
        return m_end;
    }
    void SetEnd(const Vector3 &end) {
        SetPoints(m_start, end);
    }
    /* Adds offset to both points. */
    void Move(const Vector3 &offset);

    /* These keep the start point and move the end point: to direction from the start point; to
     * distance from it in the present direction; and to the present distance from it in the
     * direction (0, 0, -1) rotated about the x axis by angles.x and then about the y axis by
     * angles.y, which also sets the roll to angles.z. */
    void SetDirection(const Vector3 &direction);
    void SetDistance(float distance);
    void SetAngles(const Angle3 &angles);

    /* The end point minus the start point. */
    Vector3 GetDirection() const;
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
     * and computes the other (fn_8000F41C). */
    const UnkViewAngles_80171D6C &GetViewAngles() const {
        return m_viewAngles;
    }
    void SetViewAngles(const UnkViewAngles_80171D6C &angles) {
        m_viewAngles = angles;
    }
    void SetViewAngle(float angle);

    /* The view's side (up x viewing direction, so the left), up and viewing directions, from m_up
     * and the direction to the end point, turned about the viewing direction by the negated roll
     * when the roll is not near zero; each output pointer may be null. The directions are defined
     * only when the points differ and m_up is not parallel to the viewing direction:
     * Vector3::Normalize turns vectors shorter than 1e-6 into zero. */
    void GetAxes(Vector3 *side, Vector3 *up, Vector3 *forward) const;
    Vector3 GetSideAxis() const;
    Vector3 GetUpAxis() const;
    /* The matrix whose columns are the three axes and the start point. */
    Matrix34 GetMatrix() const;
    /* The matrix that looks from the start point to the end point. */
    Matrix34 GetViewMatrix() const;
    /* Stores the rotation about axis by the negated roll in matrix. */
    void GetRollMatrix(Matrix34 *matrix, const Vector3 &axis) const;

    /* The two points that SetPoints sets (names inferred). */
    /* 0x00 */ Vector3 m_start;
    /* 0x0C */ Vector3 m_end;
    /* The names of the next three members are inferred from GetAxes and from fn_8000F57C, which
     * divides the projected x and y by the tangents of half the view angles, as
     * PJSCamera::CameraModeGeneral's fn_801C21D8 does. */
    /* 0x18 */ float m_roll;
    /* 0x1C */ UnkViewAngles_80171D6C m_viewAngles;
    /* 0x24 */ Vector3 m_up;
    /* Both constructors build it with no bits set; what uses it is not mapped. */
    /* 0x30 */ BitSet32 field_0x30;
};
CHECK_OFFSETOF(UnkCameraModePoints_8000AA70, m_viewAngles, 0x1C);
CHECK_OFFSETOF(UnkCameraModePoints_8000AA70, m_up, 0x24);
CHECK_SIZEOF(UnkCameraModePoints_8000AA70, 0x34);

#endif
