#ifndef GAME_CAMERAMODEUSER_H
#define GAME_CAMERAMODEUSER_H

#include "Game/UnkBitFlags_80014E04.h"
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
    /* Copies mode, stores arg1 at 0x8, arg2 at 0xC and arg4 at 0x14, then creates the adjuster for
     * the id at 0xC from params with the manager's factory (0x8000ED58; the meaning of the integers
     * is not known). params must point to a parameter block unless that id has no create function
     * (see fn_8000EC44). */
    CameraRequest(boost::shared_ptr<CameraMode> mode, int arg1, int arg2,
                  const UnkCameraParams_8000B31C *params, int arg4);
    /* Destroys the adjuster (0x8000ECDC). */
    ~CameraRequest();

    /* Replaces the adjuster (0x8000EC44; placeholder name). Taken as a member because it receives
     * the request first and its file holds the class's constructor and destructor; the code would
     * be the same for a free function. Returns 0 and changes nothing while the current adjuster's
     * state (its field_0x0) is 1; otherwise deletes it, stores arg1 as the id at 0xC, creates the
     * adjuster for that id from params with the manager's factory and returns 1. params may be null
     * only when the id has no create function, which then never reads it
     * (PJSCamera::CameraModeGeneral passes id 0 and a null pointer). */
    int fn_8000EC44(int arg1, const UnkCameraParams_8000B31C *params);

    /* Returns a copy of m_mode (name inferred). The linked copy at USA 0x801CA8B0 follows the stage
     * camera manager's state change (0x801C9EA4), its first caller. */
    boost::shared_ptr<CameraMode> GetMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<CameraMode> m_mode;
    /* StageCameraPostProcess::Update compares it with 0 and 0x400 as signed (USA 0x801CC58C);
     * fn_8000EC28 compares two requests by it. */
    /* 0x08 */ int field_0x8;
    /* The id of the adjuster at 0x10. PJSCamera::CameraModeTestPlayer's UnkSlot2 compares it with
     * 0 as signed (0x801C60E4). */
    /* 0x0C */ int field_0xC;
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
CHECK_OFFSETOF(SonicteamUSA::System::Camera::CameraRequest, field_0x8, 0x8);
CHECK_OFFSETOF(SonicteamUSA::System::Camera::CameraRequest, field_0xC, 0xC);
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
    /* Copies the record's default points, 0.0 and the default pair (0x8000B4AC). */
    UnkCameraModePart_8000B4AC();
    /* Copies its arguments (0x8000B464). */
    UnkCameraModePart_8000B4AC(const Vector3 &start, const Vector3 &end, float value,
                               const Vector2 &pair);
    /* Empty (0x8000B428). */
    ~UnkCameraModePart_8000B4AC();

    /* Return and store the pair at 0x1C. That they are members of the part is inferred: the block's
     * accessors fn_801C5194 and fn_800A5E78 stay calls, so each of them contains a call that could
     * be expanded as well, and fn_801C5194 passes its own object on to the getter's copy (USA
     * (GUPE8P) 0x801C51C0).
     * Matching workaround: SetPair is an inferred inline member (name inferred), of which no copy
     * is known. Only fn_800A5E78, which stays a call in PlayerEffect.cpp (0x800A5CD0), speaks for
     * it. Revisit when a release with a copy turns up. */
    Vector2 fn_801C51C0() const {
        return Vector2(field_0x1C, field_0x20);
    }
    void SetPair(const Vector2 &value) {
        field_0x1C = value.x;
        field_0x20 = value.y;
    }

    /* The start and end points as separate floats: every function here copies them component by
     * component and builds vectors from them (fn_8000B398, fn_8000B37C, fn_8000B3B4). */
    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
    /* The pair of floats at 0x1C is two members too: the parameter block's assignment
     * (0x8000EA28) copies them as floats, where the assignment of UnkCameraModePoints_8000AA70
     * copies its Vector2 member as two words (0x8000B074). */
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
};
CHECK_OFFSETOF(UnkCameraModePart_8000B4AC, field_0x18, 0x18);
CHECK_OFFSETOF(UnkCameraModePart_8000B4AC, field_0x1C, 0x1C);
CHECK_OFFSETOF(UnkCameraModePart_8000B4AC, field_0x20, 0x20);
CHECK_SIZEOF(UnkCameraModePart_8000B4AC, 0x24);

/* The parameter block that fn_8026F6A4 takes (placeholder name; the original class is unknown).
 * Its constructor (0x8000EBB0) builds the 0x24-byte part at 0x0 with that part's default
 * constructor (0x8000B4AC, which copies two points and a float from constants and the pair at 0x1C
 * from another), clears the words at 0x24 and 0x28, stores 0.0 in the six floats at 0x34
 * (0x8000EBE4), then clears the eight bytes at 0x2C (0x8000EBFC) and the 0x20 bytes at 0x4C; its destructor
 * (0x8000EAE8) destroys the part at 0x0 (0x8000B428). Mapped are the members that
 * Game/PlayerEffect.cpp's camera demo writes and PJSCamera::CameraModeLookFront's constructor
 * reads, the pair at 0x1C and the first six floats at 0x4C, and the two vectors at 0x34 and 0x40,
 * which camera modes' constructors read through getters: fn_801C0F44 for 0x34 and fn_801C17D4 for
 * 0x40 (meanings unknown). */
class UnkCameraModeParams_8000EBB0 {
  public:
    UnkCameraModeParams_8000EBB0();
    UnkCameraModeParams_8000EBB0(const Vector3 &arg0, const Vector3 &arg1, float arg2,
                                 const Vector2 &arg3, int arg4);
    UnkCameraModeParams_8000EBB0(const UnkCameraModeParams_8000EBB0 &other);
    ~UnkCameraModeParams_8000EBB0();

    /* Inline accessors with placeholder names after their copies (USA (GUPE8P) addresses). Each
     * copy stands behind the first function that calls it, as an inline function's copy does:
     * 0x801C0F44 behind the constructor of CameraModeFixEye2, 0x801C17D4 behind that of
     * CameraModeFixLook2, 0x801C5194 behind that of CameraModeLookFront and 0x800A5E78 behind
     * fn_800A5C74 in PlayerEffect.cpp. */
    Vector3 fn_801C0F44() const {
        return field_0x34.fn_801C0F74();
    }
    Vector3 fn_801C17D4() const {
        return field_0x40.fn_801C0F74();
    }
    Vector2 fn_801C5194() const {
        return field_0x0.fn_801C51C0();
    }
    void fn_800A5E78(const Vector2 &value) {
        field_0x0.SetPair(value);
    }

    /* 0x00 */ UnkCameraModePart_8000B4AC field_0x0;
    /* 0x24 */ u32 field_0x24;
    /* Cleared by the constructor. UnkCameraTrigger_801C8AD0::CheckHit passes it to fn_80293B60
     * as the index of a direction (loaded at 0x801C891C, the call is at 0x801C8920). */
    /* 0x28 */ u32 field_0x28;
    /* 0x2C */ u32 field_0x2C[2];
    /* 0x34 */ UnkVector3_801C0F74 field_0x34;
    /* 0x40 */ UnkVector3_801C0F74 field_0x40;
    /* 0x4C */ float field_0x4C[8];
};
CHECK_SIZEOF(UnkCameraModeParams_8000EBB0, 0x6C);
CHECK_OFFSETOF(UnkCameraModeParams_8000EBB0, field_0x28, 0x28);
CHECK_OFFSETOF(UnkCameraModeParams_8000EBB0, field_0x34, 0x34);
CHECK_OFFSETOF(UnkCameraModeParams_8000EBB0, field_0x40, 0x40);

/* The record's default start point (0, 20, 20), set by the static initializer of
 * Game/fn_8000A2D4.cpp. The record's default constructor (0x8000AA70, which also reads the two
 * vectors after it from the same base) and the constructor at 0x801C0F90 in
 * PJSCamera::CameraModeFixEye2's file copy it (placeholder name). */
extern Vector3 lbl_8056EE28;
/* The default end point (0, 0, 0), which the record's default constructor copies through the
 * address of lbl_8056EE28 plus 0xC and the constructor at 0x801C1804 in
 * PJSCamera::CameraModeFixLook2's file copies through its own address (placeholder name). */
extern Vector3 lbl_8056EE34;
/* The default view angles, 63.25015 and 53.130096 degrees in radians (placeholder name). */
extern Vector2 g_unk805EDFA8;
/* The up direction (0, 1, 0) that the record's constructors copy into it (placeholder name). */
extern Vector3 lbl_8056EE40;
/* The default float at 0x18 of the record, 0.0 (placeholder name). */
extern const float g_unk805F1708;
extern const UnkCameraModeParams_8000EBB0 lbl_805812E4;

/* The record at the start of every camera mode (placeholder name after its default constructor at
 * 0x8000AA70; the original class is unknown). The default constructor copies the three vectors and
 * the pair of floats at 0x1C from static objects (0x8056EE28, 0x805EDFA8), stores a constant float
 * at 0x18 and constructs the flags at 0x30 with 0; the constructor at 0x8000A9E8 builds it from two points, a pair of
 * floats and the float (the vector at 0x24 from the static at 0x8056EE40). Records of this class
 * also live on the stack (for example the one assigned at 0x802707B4). */
class UnkCameraModePoints_8000AA70 {
  public:
    UnkCameraModePoints_8000AA70();
    /* Builds the record from the two points, the float at 0x18 and the pair at 0x1C, with the up
     * direction lbl_8056EE40 (0x8000A9E8). */
    UnkCameraModePoints_8000AA70(const Vector3 &start, const Vector3 &end, float value,
                                 const Vector2 &pair);
    /* Empty (0x8000A9AC). */
    ~UnkCameraModePoints_8000AA70();
    /* The assignment is the implicit one: the copy the link kept, CameraAdjust's (0x8000B074),
     * assigns the three vectors and the flags through their assignments, copies the float and
     * copies the pair at 0x1C as two words, as a compiler-generated assignment does. */
    /* Returns the pair at 0x1C (placeholder name after its copy at USA (GUPE8P) 0x801C2508). It is
     * an inline function: the copy stands behind CameraModeGeneral's fn_801C21D8, the first
     * function that calls it, while the PS2 release (SLUS-21261) has it at 0x2B2F50, behind the
     * first one there, CameraAdjust's fn_8000ADD0. */
    const Vector2 &fn_801C2508() const {
        return field_0x1C;
    }

    /* The two points that fn_8000A5D4 sets (names inferred). */
    /* 0x00 */ Vector3 m_start;
    /* 0x0C */ Vector3 m_end;
    /* CameraModeMtnViewer's UnkSlot2 stores 0 (0x80008DCC), fn_8000A588 and fn_8000A544 set it,
     * and AdjustLinerLocal's UnkSlot2 interpolates it. */
    /* 0x18 */ float field_0x18;
    /* The pair that fn_8000AF60 sets. fn_8000F57C divides the projected x and y by the tangents
     * of its two floats times a constant, and PJSCamera::CameraModeGeneral's fn_801C21D8 the
     * tangents of half of each (meaning inferred: the view angles). */
    /* 0x1C */ Vector2 field_0x1C;
    /* The up direction that fn_8000ACE4 sets (name inferred from its callers). */
    /* 0x24 */ Vector3 field_0x24;
    /* Both constructors build it with no bits set; what uses it is not mapped. */
    /* 0x30 */ UnkBitFlags_80014E04 field_0x30;
};
CHECK_OFFSETOF(UnkCameraModePoints_8000AA70, field_0x1C, 0x1C);
CHECK_OFFSETOF(UnkCameraModePoints_8000AA70, field_0x24, 0x24);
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
    /* The constructor's int argument. PJSCamera::CameraModeFixEye passes it to fn_801C0B98 as the
     * index of the manager's entry (0x801C0B58). */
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
     * (placeholder name; its callers, from 0x8026F444 on, are not recovered). */
    void fn_8000E88C(CameraRequest *entry);
    /* Calls UnkSlot2 when field_0xA4 is 0, then increments it (placeholder name). */
    void fn_8000E8D8(CameraRequest *entry);
    /* Calls UnkSlot1 with its arguments (placeholder name). */
    void fn_8000E928(CameraRequest *entry, float arg1);

    /* Passes start and end to fn_8000A5D4 (name inferred).
     * Matching workaround: this inline member stands for an unknown original helper. The calls in
     * its arguments stay calls, as those of Vector3's operators do and as in the original.
     * CameraModeMtnViewer's UnkSlot2 constructs each new point with the out-of-line copy of the
     * vector's three-float constructor before it calls fn_8000A5D4 (USA (GUPE8P) 0x80008DD0 and
     * 0x80008DF4); with the point declared as a local and fn_8000A5D4 called directly, the
     * components are stored in place (measured). Called through a smart pointer, it leaves the
     * smart pointer's operator-> out of line, as LamborghiniImpl::OnCameraUpdate does
     * (0x8031A344) and as the unrecovered caller at 0x801B78F0 does before its fn_8000A5D4 call;
     * a direct call to fn_8000A5D4 expands the operator in place (OnCameraUpdate 0xA4 bytes
     * instead of 0xA8). It is a member of this class because CameraModeMtnViewer derives from it
     * and not from CameraModeUser.
     * Coaster::OnPathCallback does not use it: the original passes its mode pointer to
     * fn_8000A5D4 with the operator expanded in place (through this member the function is one
     * instruction longer: measured). Revisit when the original helper is identified. Defined
     * after fn_8000A5D4's declaration below. */
    inline void SetPoints(const Vector3 &start, const Vector3 &end);
    /* Set the view angle (fn_8000A3F0) and turn the mode to angles (fn_8000A304) (names inferred).
     * Matching workaround: like SetPoints, these keep a smart pointer's operator-> out of line.
     * fn_8000FBFC calls it (USA (GUPE8P) 0x8000DA1C) before fn_8000A3F0 and fn_8000A304 (calls
     * at 0x8000FD58 and 0x8000FEAC); calling those directly expands the operator in place
     * (measured). AirWingCamera.cpp uses a file-local helper for the same fn_8000A304 call.
     * Revisit when the original helpers are identified. Defined after the declarations below. */
    inline void SetViewAngle(float angle);
    inline void SetAngles(const UnkRotation3 &angles);
    /* Set the pair of view angles (fn_8000D968; name inferred). Matching workaround: like
     * SetViewAngle, it keeps the smart pointer's operator-> and the pair's constructor out of line:
     * the camera track's fn_80171BA0 calls both (USA (GUPE8P) 0x80171D64 and 0x80171D6C) before
     * fn_8000D968, while a direct fn_8000D968 call expands them (measured). Defined after
     * fn_8000D968's declaration below. */
    inline void SetViewAngles(const Vector2 &angles);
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
     * m_request from CameraModeUser::UnkSlot1 at 0x800099B8, m_dt from the call chain
     * fn_8000D170(manager, dt) -> fn_80270618 -> fn_8000E928 at 0x802706D4 -> UnkSlot1). */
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

/* A camera motion that UnkResourceManager_800122D4::GetChunk returns from the resources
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
/* Pass the camera mode to fn_8000A5D4 with a new first point and the mode's own vector at 0xC as
 * the second (fn_8000DB78), or with the mode's own vector at 0x0 as the first point and a new
 * second (fn_8000DB50) (behaviour from their bodies; the const pointer spellings are inferred).
 * The WATCH CAMERA gadget passes its position to the first and the point it looks at to the
 * second. */
void fn_8000DB78(SonicteamUSA::System::Camera::CameraModeUser *mode, const Vector3 *start);
void fn_8000DB50(SonicteamUSA::System::Camera::CameraModeUser *mode, const Vector3 *end);
/* Sets the record's start and end points, the vectors at 0x0 and 0xC (behaviour from its body).
 * It takes the record, not the mode: the camera modes pass the record at the start of their own
 * object (CameraModeMtnViewer at 0x80008DE0 and 0x80009174), and PJSCamera::CameraModeGeneral's
 * functions pass the record at 0x74 of the object that the mode allocates separately (for
 * example 0x801C2284 in USA (GUPE8P)), sometimes with that record's own start point as start. */
void fn_8000A5D4(UnkCameraModePoints_8000AA70 *points, const Vector3 *start, const Vector3 *end);
/* Copies the vectors at 0x0 and 0xC and the float at 0x18 of view into the record's start and end
 * points and the float after them (behaviour from its body). It takes two records, not modes:
 * PJSCamera::AdjustOnlyAov passes the record at 0x64 of its CameraAdjust base (0x801CFD2C) and its
 * camera mode's record as view, and PJSCamera::CameraModeFree, CameraModeTestPlayer and
 * CameraModeTestPlayerNoRot pass their own record and the record that fn_80009370 returns for
 * entry 0. */
void fn_8000A544(UnkCameraModePoints_8000AA70 *points, const UnkCameraModePoints_8000AA70 *view);
/* Passes points and pair on to fn_8000AF60 (Game/CameraManager.cpp). */
void fn_8000D968(UnkCameraModePoints_8000AA70 *points, const Vector2 &pair);
/* Sets the record's start and end points and the float after them, the vectors at 0x0 and 0xC and
 * the float at 0x18 (behaviour from its body). CameraAdjust's fn_8000ADD0 and the adjusters
 * PJSCamera::AdjustLinerWorld, AdjustLinerLocal and AdjustCosRot pass the record at 0x64 of their
 * CameraAdjust base; fn_8000A304 passes its camera mode and that mode's own start point
 * (0x8000A3A4), so the two arguments can alias. The references are inferred from the code, which
 * is that of pointer parameters: AdjustLinerWorld's UnkSlot2 builds the end point first, in the
 * lower stack slot (USA (GUPE8P) 0x801CFC20), and two temporaries built in the call reproduce
 * that order. */
void fn_8000A588(UnkCameraModePoints_8000AA70 *points, const Vector3 &start, const Vector3 &end,
                 float value);
/* Adds offset to both points of the record (behaviour from its body, two calls of Vector3::Add).
 * In USA (GUPE8P), CameraModeFree passes its own record (0x801C1BD0), fn_8000EFC0 a local copy
 * of a record (0x8000F268), and three calls (0x801C2918, 0x801C29DC, 0x801C4018) the points
 * record at 0x74 of the object that PJSCamera::CameraModeGeneral allocates separately; that
 * object's constructor (0x801C4594) constructs points records at 0x74 and 0xA8. */
void fn_8000A508(UnkCameraModePoints_8000AA70 *points, const Vector3 *offset);
/* Sets the record's end point to its start point plus direction (behaviour from its body, which
 * passes the sum to fn_8000A4E0; that function passes the record, its start point and the new end
 * point to fn_8000A5D4). */
void fn_8000A49C(UnkCameraModePoints_8000AA70 *points, const Vector3 *direction);
/* Moves the record's end point to distance from its start point, keeping its direction (behaviour
 * from its body: fn_8000A3BC's difference normalised, scaled and passed to fn_8000A49C). */
void fn_8000A430(UnkCameraModePoints_8000AA70 *points, float distance);
/* Return the first and the second vector that fn_8000A800 computes for the record (behaviour from
 * their bodies; fn_801C21D8 uses them as the axes of its two turns). */
Vector3 fn_8000A770(const UnkCameraModePoints_8000AA70 *points);
Vector3 fn_8000A7B8(const UnkCameraModePoints_8000AA70 *points);
/* Keeps the camera mode's start point and the distance of its end point from it, turns the
 * direction to the end point to (0, 0, -1) rotated about the x axis by angles->x and then about
 * the y axis by angles->y, and stores angles->z in the float after the points (behaviour from
 * its body, which passes the points and the float to fn_8000A588). */
void fn_8000A304(SonicteamUSA::System::Camera::CameraMode *mode, const UnkRotation3 *angles);
/* Returns the record's end point minus its start point, the vector at 0xC minus the vector at 0x0
 * (behaviour from its body, which calls Vector3::Difference). The record type is inferred from the
 * callers, for example in USA (GUPE8P): PJSCamera::CameraModeSetCamEdit passes its own record
 * (0x801C5824, 0x801C59D4), fn_8000A304 its camera mode argument (0x8000A324) and fn_801C21D8
 * the record at 0x74 of its first argument (0x801C2300), and fn_8000A610 passes on the record it
 * receives (0x8000A62C). The caller at 0x80093F9C passes the address 0x9C bytes into the entry
 * that fn_8000D0F0 returns. */
Vector3 fn_8000A3BC(const UnkCameraModePoints_8000AA70 *points);
/* Copies up into the vector at 0x24 of the record (behaviour from its body). A header inline
 * (inferred): its body calls the vector's assignment, which is not expanded, so callers branch to
 * the copy the link kept, CameraAdjust's (0x8000ACE4), which follows fn_8000ABA8. It takes the record,
 * not the mode: PJSCamera::CameraModeGeneral's fn_801C4070 passes the record at 0x74 of the object
 * that the mode allocates separately (0x801C4088 in USA (GUPE8P)). The Coaster gadget passes the
 * up direction of the path that its follower moves along (inferred). */
inline void fn_8000ACE4(UnkCameraModePoints_8000AA70 *points, const Vector3 &up) {
    points->field_0x24 = up;
}
/* Builds a record from the two points, the float and the pair of floats at the start of params
 * (0x8000B3B4, through the constructor at 0x8000A9E8; behaviour from its body, name unknown). It
 * passes its return slot on to that constructor, so it returns the record by value rather than
 * being a constructor itself. */
UnkCameraModePoints_8000AA70 fn_8000B3B4(const UnkCameraModeParams_8000EBB0 &params);
/* Returns the vector at 0x0 of params (behaviour from its body; the parameter type is inferred:
 * the function reads only the part at 0x0 of the block). */
Vector3 fn_8000B398(const UnkCameraModeParams_8000EBB0 *params);
/* Returns the vector at 0xC of params (behaviour from its body; the parameter type is inferred
 * as for fn_8000B398). */
Vector3 fn_8000B37C(const UnkCameraModeParams_8000EBB0 *params);
/* Copies pair into the two floats at 0x1C of record (behaviour from its body). It takes the
 * record, not the mode: the caller at 0x8000AF1C passes the record at 0x64 of its own object and
 * the pair at 0x1C of its second argument, and PJSCamera::CameraModeLookFront's constructor
 * passes its own record and the pair at 0x1C of its parameter block, returned by value
 * (fn_8000D968 also calls it, passing its own two arguments on). The const
 * reference is inferred (the code is that of a pointer parameter): declared with a pointer
 * parameter and called with the address of a named const reference bound to the result,
 * CameraModeLookFront's constructor sets up the two arguments in the other order (measured). */
void fn_8000AF60(UnkCameraModePoints_8000AA70 *record, const Vector2 &pair);
/* Creates a camera mode from the parameter block (behaviour inferred; arg0 and arg2 are not
 * understood: the camera demo of Game/PlayerEffect.cpp passes 0xB and 0 for them, and
 * Player::Control::Bukuu passes 3 and the player's word at 0x54 with no parameter block). The new
 * mode is passed to fn_802704F4 of the object that fn_8000D0F0 returns for arg2. */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode>
fn_8026F6A4(int arg0, const UnkCameraModeParams_8000EBB0 *params, int arg2);
void fn_8026F684(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> &mode);
/* Returns two floats computed from angle (through std::atan, std::tan and std::cos; meaning
 * unknown). */
Vector2 fn_8000F2E8(float angle);
/* Stores the tangents of half of each of the two angles (behaviour from its body; its caller at
 * USA (GUPE8P) 0x80271CF4 passes the result on to RwCameraSetViewWindow). */
void fn_8000F860(Vector2 *tangents, const Vector2 *angles);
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
/* Applies the camera motion at time to the camera manager's entry 0 (behaviour from its body).
 * motion must not be null; it is skipped unless the low halfword of its flags is 2. offset, when
 * not null, is added only to the coordinates whose flags are set: the others keep their defaults,
 * start (0, 0, -1) and end (0, 0, 0), so a missing start z stays -1 whatever the offset. */
void fn_80010010(const UnkCameraMotion_80012510 *motion, float time, const Vector3 *offset);
/* Functions that create and reset camera mode entries (behaviour from their bodies; names and
 * argument meanings unknown, parameter types inferred). fn_8026F464 allocates a 0x18-byte record
 * (constructor fn_8000ED58) that holds a copy of mode, arg1 at 0x8, arg2 at 0xC, fn_8000BAB4's
 * result for arg2 and arg3 at 0x10 and arg4 at 0x14, passes it to fn_802701A4 of the object that
 * fn_8000D0F0 returns for the mode's word at 0xA0 and returns the shared pointer that holds it.
 * Precondition: mode must hold a live CameraMode pointer (fn_8026F464 loads mode's pointer and
 * reads its word at 0xA0 without a null check).
 * fn_8026F444 resets entry: fn_801CF6E4 swaps it with an empty shared pointer (fn_801CF72C) and
 * destroys that one. */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest>
fn_8026F464(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1, int arg2,
            const UnkCameraParams_8000B31C *arg3, int arg4);
void fn_8026F444(boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> &entry);
/* Returns whether a's word at 0x8 is at least b's, compared as signed (0x8000EC28; its caller at
 * USA (GUPE8P) 0x802701E8 passes two requests' pointers; neither may be null). */
bool fn_8000EC28(const SonicteamUSA::System::Camera::CameraRequest *a,
                 const SonicteamUSA::System::Camera::CameraRequest *b);
/* Resets mode: calls the shared pointer's reset (its out-of-line copy at 0x801C9298), which swaps
 * it with an empty shared pointer and destroys that one (behaviour from its body; the reference
 * spelling is inferred, as for fn_8026F444). */
void fn_8026F684(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> &mode);
/* Passes the record, its start point and end to fn_8000A5D4 (behaviour from its body; the
 * reference is inferred: fn_8000A49C passes the returned sum without copying it). */
void fn_8000A4E0(UnkCameraModePoints_8000AA70 *points, const Vector3 &end);
/* Builds the rotation about axis by the negated float at 0x18 of the record (behaviour from its
 * body, which passes them to fn_800498A0). */
void fn_8000A2D4(const UnkCameraModePoints_8000AA70 *points, Matrix34 *matrix, const Vector3 *axis);
/* Stores the pair that fn_8000F41C computes for angle in the pair at 0x1C of the record
 * (behaviour from its body). */
void fn_8000A3F0(UnkCameraModePoints_8000AA70 *points, float angle);
/* Returns two floats computed from angle (0x8000F41C; meaning unknown). */
Vector2 fn_8000F41C(float angle);
/* Returns the matrix that looks from the record's start point to its end point, with the up
 * vector of fn_8000A7B8 (behaviour from its body). */
Matrix34 fn_8000A67C(const UnkCameraModePoints_8000AA70 *points);
/* Builds the matrix whose columns are the three vectors of fn_8000A800 and the start point
 * (behaviour from its body). */
void fn_8000A6C4(Matrix34 *matrix, const UnkCameraModePoints_8000AA70 *points);
/* Computes the record's side, up and viewing directions from its up vector at 0x24 and the
 * direction from the start point to the end point, rolled about the viewing direction by the
 * float at 0x18 when that is not near zero; each output pointer may be null (behaviour from its
 * body). The directions are defined only when the record's points differ and the up vector is not
 * parallel to the viewing direction: the normalizer turns vectors shorter than 1e-6 into zero. */
void fn_8000A800(const UnkCameraModePoints_8000AA70 *points, Vector3 *side, Vector3 *up,
                 Vector3 *forward);
}

inline void SonicteamUSA::System::Camera::CameraMode::SetPoints(const Vector3 &start,
                                                                const Vector3 &end) {
    fn_8000A5D4(&m_points, &start, &end);
}

inline void SonicteamUSA::System::Camera::CameraMode::SetViewAngle(float angle) {
    fn_8000A3F0(&m_points, angle);
}
inline void SonicteamUSA::System::Camera::CameraMode::SetAngles(const UnkRotation3 &angles) {
    fn_8000A304(this, &angles);
}

inline void SonicteamUSA::System::Camera::CameraMode::SetViewAngles(const Vector2 &angles) {
    fn_8000D968(&m_points, angles);
}

#endif
