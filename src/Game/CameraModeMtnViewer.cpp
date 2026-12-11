/* SonicteamUSA::System::Camera::CameraModeMtnViewer (class name from RTTI), USA (GUPE8P)
 * 0x80008D40-0x800092CC, the first file of .text. File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first), after the
 * in-class virtual functions UnkSlot0 and CameraMode's UnkSlot4 (0x80008D48). The out-of-line
 * copies of the other inline functions follow the function that first calls them: the vector's
 * three-float constructor (0x80008E1C) after UnkSlot2, and the vector's scaling operator,
 * assignment and copy constructor after UnkSlot1. */
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/Singleton.h"
/* Matching workaround: the headers DefaultDebugListener.h, fn_8040D608.h and fn_8040D640.h, in this
 * order, for the start of the file's .sbss (USA 0x805EDF80-0x805EDF8C). It begins with the static
 * pointers of the inline accessors fn_80049108, fn_80177D1C and fn_8034A1D4, in this order,
 * followed by the pointer of fn_80009208 (defined below) and the guard of the instance that it
 * constructs; the guards of the other three are in the files of their copies (0x805EE174,
 * 0x805EF331 and 0x805F0DA8). The compiler emits the function-local statics of an inline function
 * that is not a template in every file that defines it, in definition order, also when the file
 * does not call it, before those of the file's own functions, and those of a template's function
 * only where it is instantiated: the guard of CreateStatic's Create comes when fn_80009208 is
 * compiled (measured). The linker keeps the first copy. Declared without their bodies, the three
 * accessors leave the pointers out of this file's .sbss (measured); defined, each compiles to the
 * code of its copy (measured). That the original file included the headers of these classes in this
 * order is inferred from that .sbss; the accessors keep the C linkage of their placeholder symbols.
 * DefaultDebugListener's type info names Singleton<DefaultDebugListener,
 * CreateStatic<DefaultDebugListener>> as a base, but the static data member of Game/Singleton.h's
 * Singleton would come after the guard (measured), so fn_80049108 is written as a free function;
 * how the original declares that pointer is not established. Revisit when the original headers or
 * names are found. */
#include "Game/DefaultDebugListener.h"
#include "Game/fn_8040D608.h"
#include "Game/fn_8040D640.h"
#include "Game/fn_8040DB6C.h"
#include "Game/fn_8040_vector_types.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* A camera mode that moves its two points with the values of the first element of
 * UnkEntryArray_8040DC5C. It adds no members (Create allocates 0xAC bytes). The virtual functions
 * are declared in the order of its vtable (0x8051C40C). */
class CameraModeMtnViewer : public CameraMode {
  public:
    CameraModeMtnViewer(const UnkCameraModeParams_8000EBB0 *params, int arg1)
        : CameraMode(params, arg1) {}
    /* Creates a mode with new (0x80008D4C; name inferred). CameraFactory's constructor
     * (0x8000BD6C) registers it with the id -0x3FF and the name "MtnViewer". */
    static CameraMode *Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns -0x3FF. Defined in the class (inferred): the compiler emits, with the vtable, the
     * copies of the in-class virtual functions in slot order before the file's other functions,
     * which puts this one at 0x80008D40 before CameraMode's UnkSlot4; defined out of the class,
     * UnkSlot4's copy comes first and this function takes its place among the file's other
     * functions (measured). */
    virtual int UnkSlot0() {
        return -0x3FF;
    }
    /* 0x80008E2C. */
    virtual void UnkSlot1(UnkCameraModeEntry_801CCBF4 *entry, float arg1);
    /* 0x80008DA8. */
    virtual void UnkSlot2(UnkCameraModeEntry_801CCBF4 *entry);
    /* Does nothing (0x80008DA4). */
    virtual void UnkSlot3(UnkCameraModeEntry_801CCBF4 *entry);
    /* 0x80009274. */
    virtual ~CameraModeMtnViewer();
};
CHECK_SIZEOF(CameraModeMtnViewer, 0xAC);

CameraModeMtnViewer::~CameraModeMtnViewer() {}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* Returns the one UnkEntryArray_8040DC5C, which CreateStatic::Create constructs at the first call
 * (0x80009208); the name of the pointer is inferred. */
UnkEntryArray_8040DC5C *fn_80009208(void) {
    static UnkEntryArray_8040DC5C *s_instance;

    if (s_instance == 0) {
        s_instance = Sonicteam::System::CreateStatic<UnkEntryArray_8040DC5C>::Create();
    }

    return s_instance;
}

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* Moves the two points with the values of element 0 of the array of the one UnkEntryArray_8040DC5C
 * (behaviour from the body; what the element's bits and floats stand for is not established).
 * Does nothing when there is no element or when bit 0x4000 or bit 0x8000 of its flags is set.
 * Otherwise, with "offset" for the start point minus the end point:
 * - builds a matrix from the identity with three rotations in this order: about the y axis by
 *   the offset's yaw plus 2 degrees times field_0x1C, about the x axis by 2 degrees times
 *   field_0x20, and about the y axis by minus the yaw; sets the start point to the end point
 *   plus the offset transformed by that matrix;
 * - adds to both points the vector (field_0x10, 0, field_0x14), transformed by the rotation
 *   about the y axis by the new offset's yaw and scaled by a 25th of the new offset's length;
 * - adds half that scale to the y of both points when bit 0x40 is set and subtracts it when bit
 *   0x80 is set;
 * - takes a factor of 1, plus 0.03 when bit 0x1000 is set, minus 0.03 when bit 0x2000 is set,
 *   and, when the offset is longer than 0.1 or the factor is above 1, sets the start point to
 *   the end point plus the offset times the factor.
 * It then passes both points to fn_8000A5D4.
 * Each bit test compares the masked flags with the mask, as the original does (rlwinm and
 * cmplwi at 0x80008E70); testing the masked flags alone gives 216 instructions instead of 222
 * (measured). */
void CameraModeMtnViewer::UnkSlot1(UnkCameraModeEntry_801CCBF4 *, float) {
    Fn8040DB6CEntry *element = fn_8040DB6C(fn_80009208()->m_entries, 0);

    if (element == NULL || (element->state.flags & 0x4000) == 0x4000 ||
        (element->state.flags & 0x8000) == 0x8000) {
        return;
    }

    Fn8040Vector3 offset;
    Fn8040Vector3 start(m_points.m_start);
    Fn8040Vector3 end(m_points.m_end);

    {
        float turnY = element->state.field_0x1C;
        float turnX = element->state.field_0x20;
        Fn8040Matrix34 matrix(lbl_805E0720);

        offset = start - end;

        UnkRotation3 angles(0.0f, 0.0f, 0.0f);
        fn_8003B9E8(&offset, &angles.x, &angles.y);
        fn_8040B848(&matrix, angles.y + DegreesToRadians(2.0f * turnY));
        fn_8040B884(&matrix, DegreesToRadians(2.0f * turnX));
        fn_8040B848(&matrix, -angles.y);
        start = matrix * offset + end;
    }

    float scale = fn_8040CF50(start - end) / 25.0f;

    {
        float moveX = element->state.field_0x10;
        float moveZ = element->state.field_0x14;
        Fn8040Matrix34 matrix(lbl_805E0720);

        offset = start - end;

        UnkRotation3 angles(0.0f, 0.0f, 0.0f);
        fn_8003B9E8(&offset, &angles.x, &angles.y);
        fn_8040B848(&matrix, angles.y);
        offset = Fn8040Vector3(moveX, 0.0f, moveZ);
        offset = matrix * offset;
        AddVector(&start, offset * scale);
        AddVector(&end, offset * scale);
    }

    if ((element->state.flags & 0x40) == 0x40) {
        start.y += 0.5f * scale;
        end.y += 0.5f * scale;
    }
    if ((element->state.flags & 0x80) == 0x80) {
        start.y -= 0.5f * scale;
        end.y -= 0.5f * scale;
    }

    float factor = 1.0f;

    if ((element->state.flags & 0x1000) == 0x1000) {
        factor += 0.03f;
    }
    if ((element->state.flags & 0x2000) == 0x2000) {
        factor -= 0.03f;
    }
    if (fn_8040CF50(start - end) > 0.1f || factor > 1.0f) {
        start = (start - end) * factor + end;
    }

    fn_8000A5D4(&m_points, &start, &end);
}

/* Clears field_0x18 and sets the points: the start to (0, 10, 20), then the end to the origin.
 * Each new point is constructed in the argument of SetPoints, where the original calls the
 * out-of-line copy of the vector's constructor (0x80008DD0, 0x80008DF4). */
void CameraModeMtnViewer::UnkSlot2(UnkCameraModeEntry_801CCBF4 *) {
    m_points.field_0x18 = 0.0f;

    SetPoints(Fn8040Vector3(0.0f, 10.0f, 20.0f), m_points.m_end);
    SetPoints(m_points.m_start, Fn8040Vector3(0.0f, 0.0f, 0.0f));
}

void CameraModeMtnViewer::UnkSlot3(UnkCameraModeEntry_801CCBF4 *) {}

CameraMode *CameraModeMtnViewer::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeMtnViewer(params, arg1);
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
