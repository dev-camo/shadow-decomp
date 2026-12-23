#ifndef GAME_CAMERAMODEUSER_H
#define GAME_CAMERAMODEUSER_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkViewAngles_80171D6C.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkCameraParams_8000B31C;

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraAdjust;
class CameraMode;

/* SonicteamUSA::System::Camera::CameraRequest (class name from RTTI: the camera manager allocates
 * 0x18 bytes, constructs the record with 0x8000ED58 and hands it to a shared pointer whose counter
 * is sp_counted_base_impl<SonicteamUSA::System::Camera::CameraRequest *, ...>, USA (GUPE8P)
 * 0x8026F490-0x8026F4E0). The manager passes it to the camera mode's virtual functions. Its first two
 * words hold a shared pointer to the camera mode that the manager calls with it: the manager loads
 * the first word as the object it calls (for example at 0x80270298), or copies the pointer with
 * 0x80009804 (at 0x802706BC) and calls the copy. Defined in Game/CameraRequest.cpp. */
struct CameraRequest {
    /* Copies mode, stores priority, adjustId and, at 0x14, arg4, then creates the adjuster for
     * adjustId from params with the manager's factory (0x8000ED58). params must point to a
     * parameter block unless that id has no create function (see fn_8000EC44). */
    CameraRequest(boost::shared_ptr<CameraMode> mode, int priority, int adjustId,
                  const UnkCameraParams_8000B31C *params, int arg4);
    /* Destroys the adjuster (0x8000ECDC). */
    ~CameraRequest();

    /* Replaces the adjuster (0x8000EC44; placeholder name). Taken as a member because it receives
     * the request first and its file holds the class's constructor and destructor; the code would
     * be the same for a free function. Returns 0 and changes nothing while the current adjuster's
     * m_status is 1; otherwise deletes it, stores adjustId, creates the adjuster for that id from
     * params with the manager's factory and returns 1. params may be null only when the id has no
     * create function, which then never reads it (PJSCamera::CameraModeGeneral passes id 0 and a
     * null pointer). */
    int fn_8000EC44(int adjustId, const UnkCameraParams_8000B31C *params);

    /* Returns a copy of m_mode (name inferred). The linked copy at USA 0x801CA8B0 follows the stage
     * camera manager's state change (0x801C9EA4), its first caller. */
    boost::shared_ptr<CameraMode> GetMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<CameraMode> m_mode;
    /* The camera manager keeps its requests in the order of this word (fn_8000EC28), the highest
     * first; StageCameraPostProcess::Update compares it with 0 and 0x400 as signed (USA
     * 0x801CC58C). The camera window of the E3 2005 prototype (G9SJ8P, 0x8000D12C) prints it as
     * "Prio" (name inferred from this label). */
    /* 0x08 */ int m_priority;
    /* The id of the adjuster at 0x10, whose registered name the same window prints after "Adjust:"
     * (name inferred). PJSCamera::CameraModeTestPlayer's UnkSlot2 compares it with 0 as signed
     * (0x801C60E4). */
    /* 0x0C */ int m_adjustId;
    /* The adjuster that the camera manager's factory created for the id at 0xC, owned by the
     * request: fn_8000EC44 and the destructor delete it (name inferred). Null when that id has no
     * create function. */
    /* 0x10 */ CameraAdjust *m_adjust;
    /* Flag bits: the UnkSlot2 of PJSCamera::CameraModeFixLook and CameraModeFixLook2 test 0x4 and
     * then 0x8 (0x801C1054 and 0x801C1068, 0x801C139C and 0x801C13B0). */
    /* 0x14 */ u32 field_0x14;

  private:
    /* Reconstruction safeguards: copying would share m_adjust; no copy is known. */
    CameraRequest(const CameraRequest &);
    CameraRequest &operator=(const CameraRequest &);
};

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
CHECK_OFFSETOF(SonicteamUSA::System::Camera::CameraRequest, m_priority, 0x8);
CHECK_OFFSETOF(SonicteamUSA::System::Camera::CameraRequest, m_adjustId, 0xC);
CHECK_OFFSETOF(SonicteamUSA::System::Camera::CameraRequest, m_adjust, 0x10);
CHECK_OFFSETOF(SonicteamUSA::System::Camera::CameraRequest, field_0x14, 0x14);
/* The size that the camera manager allocates (0x8026F490). */
CHECK_SIZEOF(SonicteamUSA::System::Camera::CameraRequest, 0x18);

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

    /* Return and store the pair at 0x1C. That they are members of the part is inferred: the block's
     * accessors fn_801C5194 and fn_800A5E78 stay calls, so each of them contains a call that could
     * be expanded as well, and fn_801C5194 passes its own object on to the getter's copy (USA
     * (GUPE8P) 0x801C51C0).
     * Matching workaround: SetPair is an inferred inline member (name inferred), of which no copy
     * is known. Only fn_800A5E78, which stays a call in PlayerEffect.cpp (0x800A5CD0), speaks for
     * it. Revisit when a release with a copy turns up. */
    UnkViewAngles_80171D6C fn_801C51C0() const {
        return UnkViewAngles_80171D6C(field_0x1C, field_0x20);
    }
    void SetPair(const UnkViewAngles_80171D6C &value) {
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

    /* Inline accessors with placeholder names after their copies (USA (GUPE8P) addresses). Each
     * copy stands behind the first function that calls it, as an inline function's copy does:
     * 0x801C0F44 behind the constructor of CameraModeFixEye2, 0x801C17D4 behind that of
     * CameraModeFixLook2, 0x801C5194 behind that of CameraModeLookFront and 0x800A5E78 behind
     * fn_800A5C74 in PlayerEffect.cpp. */
    Vector3 fn_801C0F44() const {
        return m_extraEye.fn_801C0F74();
    }
    Vector3 fn_801C17D4() const {
        return m_extraLook.fn_801C0F74();
    }
    UnkViewAngles_80171D6C fn_801C5194() const {
        return field_0x0.fn_801C51C0();
    }
    void fn_800A5E78(const UnkViewAngles_80171D6C &value) {
        field_0x0.SetPair(value);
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
extern const UnkCameraModeParams_8000EBB0 lbl_805812E4;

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
    void SetAngles(const UnkRotation3 &angles);

    /* The end point minus the start point. */
    Vector3 GetDirection() const;
    /* The angles of the direction and the roll. */
    UnkRotation3 GetAngles() const;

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
    /* 0x30 */ UnkBitFlags_80014E04 field_0x30;
};
CHECK_OFFSETOF(UnkCameraModePoints_8000AA70, m_viewAngles, 0x1C);
CHECK_OFFSETOF(UnkCameraModePoints_8000AA70, m_up, 0x24);
CHECK_SIZEOF(UnkCameraModePoints_8000AA70, 0x34);

namespace SonicteamUSA {
namespace System {
namespace Camera {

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
    void SetAngles(const UnkRotation3 &angles) {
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

/* Callback wrapper used by CameraModeUser's switch and update events (placeholder name; same 0xC
 * wrapper pattern as UnkAttackCallback_8005A98C in CharaColliAttack.h: its destructor passes -1
 * to boost::function1's destructor, proving function1 is a member rather than a base). */
template <class T> class UnkCameraCallback_80009D58 {
  public:
    UnkCameraCallback_80009D58() {}
    ~UnkCameraCallback_80009D58() {}

    /* Check and dispatch helpers (names inferred). */
    bool IsEmpty() const {
        return field_0x0.empty();
    }

    void Invoke(T &args) {
        if (!field_0x0.empty()) {
            field_0x0(args);
        }
    }

    UnkCameraCallback_80009D58 &operator=(const boost::function1<void, T &> &callback) {
        field_0x0 = callback;
        return *this;
    }

    /* 0x0 */ boost::function1<void, T &> field_0x0;
};

/* SonicteamUSA::System::Camera::CameraModeUser (class name from RTTI): the camera mode that
 * fn_80009704 creates. Its create function allocates 0xD0 bytes (0x800098AC), and its constructor
 * sets the class's vtable and constructs the three callback wrappers at 0xAC, 0xB8, and 0xC4. */
class CameraModeUser : public CameraMode {
  public:
    /* The arguments of the camera's update event (class name from RTTI; member names inferred:
     * m_request from CameraModeUser::UnkSlot1 at 0x800099B8, m_dt from the call chain: the camera
     * manager's Update, CameraManagerUnit::Update, fn_8000E928 at 0x802706D4, UnkSlot1). */
    class UpdateEventArgs {
      public:
        /* 0x0 */ float m_dt;
        /* 0x4 */ CameraRequest *m_request;
    };
    /* The arguments of the camera's switch events (class name from RTTI; member name inferred
     * from CameraModeUser::UnkSlot2/UnkSlot3 at 0x8000996C/0x800098E4). */
    class SwitchEventArgs {
      public:
        /* 0x0 */ CameraRequest *m_request;
    };

    CameraModeUser(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Creates a mode with new (0x80009894; name inferred): it allocates 0xD0 bytes, the end of
     * the callback at 0xC4. CameraFactory's constructor (0x8000BD6C) registers it with the id
     * -0x3FE and the name "User". */
    static CameraMode *Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns -0x3FE (0x80009610). */
    virtual int UnkSlot0();
    /* When the callback at 0xC4 is not empty, calls it with a 2-word record that holds arg1 at 0x0
     * and entry at 0x4 (0x800099B8). */
    virtual void UnkSlot1(CameraRequest *entry, float arg1);
    /* When the member at 0xAC (UnkSlot2, 0x8000996C) or 0xB8 (UnkSlot3, 0x800098E4) is not empty,
     * calls it with a 1-word record that holds entry. */
    virtual void UnkSlot2(CameraRequest *entry);
    virtual void UnkSlot3(CameraRequest *entry);
    /* The deleting destructor (0x80009A50); 0x8026F928 calls it through the vtable with 1 to
     * delete a mode. */
    virtual ~CameraModeUser();

    /* The switch callbacks that UnkSlot2 (field_0xAC) and UnkSlot3 (field_0xB8) call when they
     * are not empty, constructed by 0x80009D58. LamborghiniImpl's constructor assigns them through
     * the wrapper's assignment operator (0x800A6A24). */
    /* 0xAC */ UnkCameraCallback_80009D58<SwitchEventArgs> field_0xAC;
    /* 0xB8 */ UnkCameraCallback_80009D58<SwitchEventArgs> field_0xB8;
    /* Called with the update event arguments. */
    /* 0xC4 */ UnkCameraCallback_80009D58<UpdateEventArgs> m_callback;
};
CHECK_SIZEOF(CameraModeUser::UpdateEventArgs, 0x8);
CHECK_SIZEOF(CameraModeUser::SwitchEventArgs, 0x4);
CHECK_OFFSETOF(CameraModeUser, field_0xAC, 0xAC);
CHECK_OFFSETOF(CameraModeUser, field_0xB8, 0xB8);
CHECK_OFFSETOF(CameraModeUser, m_callback, 0xC4);
/* The size that the create function allocates (0x800098AC). */
CHECK_SIZEOF(CameraModeUser, 0xD0);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

typedef SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs CameraUpdateEventArgs;

/* The type of CameraModeUser's callback (name inferred). */
typedef boost::function1<void, CameraUpdateEventArgs &> CameraUpdateCallback;

/* The type of CameraModeUser's switch callbacks (name inferred). */
typedef boost::function1<void, SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &>
    CameraSwitchCallback;

/* A track of a camera motion (placeholder name). fn_8000F9E8 selects the value a track drives
 * from the bits above the low byte of its first word and has fn_80011A34 or fn_8001188C read the
 * track at a time; the fields below are the ones those readers use. The resource byte-order pass
 * visits each track (USA (GUPE8P) 0x800112DC, 0x28-byte steps at 0x800115B8). */
struct UnkCameraTrack_8000F9E8 {
    /* 0x00 */ s32 field_0x0; /* bit 0x10: the keys hold angles */
    /* The range mode in bits 16 to 23 (0x10000 none, 0x20000 clamp, 0x40000 loop) and the
     * interpolation type in the low halfword (2 and 4 linear, 0x20 Hermite). */
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u8 field_0x8[0x14 - 0x8];
    /* 0x14 */ float field_0x14; /* the start time */
    /* 0x18 */ float field_0x18; /* the end time */
    /* 0x1C */ u32 field_0x1C;   /* the number of keys */
    /* 0x20 */ u8 field_0x20[0x24 - 0x20];
    /* 0x24 */ const void *field_0x24; /* the keys; their layout depends on the bits above */
};
CHECK_SIZEOF(UnkCameraTrack_8000F9E8, 0x28);

/* A camera motion that UnkResourceManager_800122D4::GetCameraMotion returns from the resources
 * (placeholder name; the original class is unknown). fn_80011B7C reads the flags at 0x0 and the
 * times at 0x4 and 0x8, and fn_8000F9E8 the tracks at 0xC and 0x10; only those are mapped. */
struct UnkCameraMotion_80012510 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ float field_0x4; /* the start time (inferred) */
    /* 0x08 */ float field_0x8; /* the end time (inferred) */
    /* 0x0C */ s32 field_0xC;   /* the number of tracks */
    /* 0x10 */ const UnkCameraTrack_8000F9E8 *field_0x10;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkCameraMotion_80012510, 0x14);

/* The values of a camera motion at one time (placeholder name): fn_8000F9E8 sets a value's bit
 * of the flags when its track's reader returns nonzero. The constructor initialises nothing, so
 * only the flags are always written. The start and end points are the camera's points, and the
 * two angles are in units of a half turn per 0x8000 (their use in fn_8000FBFC and fn_80010010). */
struct UnkCameraMotionSample_8000F9E8 {
    /* Does nothing; called out of line (0x8001000C). */
    UnkCameraMotionSample_8000F9E8();

    /* 0x00 */ Vector3 m_start; /* flags 0x1, 0x2 and 0x4 */
    /* 0x0C */ Vector3 m_end;   /* flags 0x8, 0x10 and 0x20 */
    /* 0x18 */ s32 field_0x18;  /* flag 0x40 */
    /* 0x1C */ s32 field_0x1C;  /* flag 0x80: the view angle */
    /* 0x20 */ u32 m_flags;
};
CHECK_SIZEOF(UnkCameraMotionSample_8000F9E8, 0x24);

extern "C" {
/* Creates a camera mode user (behaviour from its body: calls fn_8026F6A4(-0x3FE, params, arg1)
 * and dynamic_pointer_casts the result to CameraModeUser). */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser>
fn_80009704(const UnkCameraModeParams_8000EBB0 *params, int arg1);
/* Resets a CameraModeUser shared_ptr (behaviour from its body: calls mode.reset()). */
void fn_80009618(boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> &mode);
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
/* Creates a camera mode for camera unit arg2 with the create function that the camera manager's
 * factory has under the id arg0 (CameraFactory::fn_8000BB00), and registers it with that unit
 * (CameraManagerUnit::AddMode) (behaviour from its body). The camera demo of Game/PlayerEffect.cpp
 * passes 0xB ("LookFront" in PJSCameraFactory) and unit 0; Player::Control::Bukuu passes 3
 * ("TestPlayerNoRot"), no parameter block and the player's word at 0x54 as the unit. */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode>
fn_8026F6A4(int arg0, const UnkCameraModeParams_8000EBB0 *params, int arg2);
void fn_8026F684(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> &mode);
/* Returns the horizontal and the vertical view angle that belong to angle, the diagonal one, at the
 * aspect ratio lbl_805EA980 (behaviour from its body). All are in radians; more than 180 degrees
 * count as 179. */
UnkViewAngles_80171D6C fn_8000F2E8(float angle);
/* Stores the tangents of half of each of the two angles (behaviour from its body; its caller at
 * USA (GUPE8P) 0x80271CF4 passes the result on to RwCameraSetViewWindow). */
void fn_8000F860(Vector2 *tangents, const UnkViewAngles_80171D6C *angles);
/* Advances time by speed and, when it reaches or passes an end (field_0x8 moving forward,
 * field_0x4 moving back), applies the range mode in bits 16 to 23 of the flags and returns 1;
 * otherwise returns 0 (behaviour from its body). The result is not always within the range: mode
 * 0x10000 and any unknown mode leave the time past the end, and mode 0x80000 reflects it once and
 * reverses speed, so a single reflection can leave the time outside the range when the overshoot
 * exceeds the range (with limits 0 and 10 and step 12, time 1 gives 7 but time 9 gives -1 and
 * speed -12). The loop mode 0x40000 needs field_0x8 above field_0x4 and a length large enough to
 * change the time, or it does not terminate. */
int fn_80011B7C(const UnkCameraMotion_80012510 *motion, float *time, float *speed);
/* A chunk of the camera resources that fn_80010290 passes to fn_8000F8B4 when its type byte is
 * 'C' (placeholder names; the meaning of the words is unknown). */
struct UnkCameraChunkData_8000F8B4 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ u32 field_0x10;
    /* 0x14 */ u32 field_0x14;
    /* 0x18 */ u8 field_0x18[0x20 - 0x18];
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ u8 field_0x24[0x2C - 0x24];
    /* 0x2C */ u32 field_0x2C;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkCameraChunkData_8000F8B4, 0x30);
struct UnkCameraChunk_8000F8B4 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ UnkCameraChunkData_8000F8B4 *field_0x4;
};
CHECK_SIZEOF(UnkCameraChunk_8000F8B4, 0x8);
/* Reverses the byte order of the chunk's first word and, when that word is then 0xFF, of eight
 * words of the record it points to (behaviour from its body). */
void fn_8000F8B4(UnkCameraChunk_8000F8B4 *chunk);
/* Read the track at time into value (fn_80011A34 a float, fn_8001188C an integer) and return
 * nonzero when time lies within the track's range after its range mode is applied, except that the
 * integer reader returns 0 for type 4 when bit 0x10 of the track's first word is clear (behaviour
 * from their bodies). A nonzero result does not guarantee a write: an unsupported interpolation
 * type returns 1 without storing (USA (GUPE8P) 0x80011B3C to 0x80011B68; 0x800119A0 to 0x80011A20
 * in the integer reader). The track must point to valid key storage. */
int fn_80011A34(float *value, const UnkCameraTrack_8000F9E8 *track, float time);
int fn_8001188C(s32 *value, const UnkCameraTrack_8000F9E8 *track, float time);
/* Fills sample with the values the motion's tracks give at time (behaviour from its body). The
 * motion must hold valid tracks with supported encodings for the values to be set. */
void fn_8000F9E8(UnkCameraMotionSample_8000F9E8 *sample, const UnkCameraMotion_80012510 *motion,
                 float time);
/* Applies the camera motion at time, transformed by matrix, to the camera mode (behaviour
 * inferred; the by-value pointer and the const qualifiers are inferred). motion must not be null;
 * it is skipped unless the low halfword of its flags is 2, and on that path mode and matrix must
 * be live. Values without a flag keep their defaults before the matrix is applied: start
 * (0, 0, -1), end (0, 0, 0). */
void fn_8000FBFC(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode,
                 const UnkCameraMotion_80012510 *motion, const Matrix34 *matrix, float time);
/* Applies the camera motion at time to the mode of camera unit 0 (behaviour from its body).
 * motion must not be null; it is skipped unless the low halfword of its flags is 2. offset, when
 * not null, is added only to the coordinates whose flags are set: the others keep their defaults,
 * start (0, 0, -1) and end (0, 0, 0), so a missing start z stays -1 whatever the offset. */
void fn_80010010(const UnkCameraMotion_80012510 *motion, float time, const Vector3 *offset);
/* Functions that create and reset camera requests (behaviour from their bodies; names unknown,
 * parameter types inferred). fn_8026F464 allocates a 0x18-byte record (constructor fn_8000ED58)
 * that holds a copy of mode, priority, adjustId, fn_8000BAB4's result for adjustId and params, and
 * arg4 at 0x14, adds it to the requests of the mode's camera unit (CameraManagerUnit::AddRequest)
 * and returns the shared pointer that holds it.
 * Precondition: mode must hold a live CameraMode pointer (fn_8026F464 loads mode's pointer and
 * reads its word at 0xA0 without a null check). fn_8026F444 resets entry: fn_801CF6E4 swaps it with
 * an empty shared pointer (fn_801CF72C) and destroys that one. */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest>
fn_8026F464(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int priority,
            int adjustId, const UnkCameraParams_8000B31C *params, int arg4);
void fn_8026F444(boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> &entry);
/* Returns whether a's priority is at least b's, compared as signed (0x8000EC28; its caller at
 * USA (GUPE8P) 0x802701E8 passes two requests' pointers; neither may be null). */
bool fn_8000EC28(const SonicteamUSA::System::Camera::CameraRequest *a,
                 const SonicteamUSA::System::Camera::CameraRequest *b);
/* Resets mode: calls the shared pointer's reset (its out-of-line copy at 0x801C9298), which swaps
 * it with an empty shared pointer and destroys that one (behaviour from its body; the reference
 * spelling is inferred, as for fn_8026F444). */
void fn_8026F684(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> &mode);
/* Returns angle, the horizontal view angle, and the vertical one that belongs to it at the aspect
 * ratio lbl_805EA980 (0x8000F41C; behaviour from its body). Both are in radians; more than 180
 * degrees count as 179. */
UnkViewAngles_80171D6C fn_8000F41C(float angle);
}

#endif
