#ifndef GAME_HANDLEUSER_H
#define GAME_HANDLEUSER_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The two halfwords a HandleUser holds (placeholder name): the default constructor stores 0 and
 * -1 in them, and fn_80045A64 copies a table slot's two halfwords into them.
 * Matching workaround: the empty inline destructor is inferred. Under the project's inline depth
 * of 1, an inline function whose body calls another inline function is not expanded, and the
 * original calls HandleUser's destructor (USA (GUPE8P) 0x8003AD44) out of line at all six call
 * sites (0x8003AD0C, 0x80045FEC, 0x8004F418, 0x801D0344, 0x801D03B4 and 0x801E3FBC) although that
 * copy is a plain destructor. HandleUser's destructor implicitly calls the member's inline
 * destructor, so it counts as calling an inline function even though that call expands to
 * nothing. Revisit when the type and its other members are recovered. */
struct UnkHandle_80039ED4 {
    UnkHandle_80039ED4() : field_0x0(0), field_0x2(-1) {}
    UnkHandle_80039ED4(const UnkHandle_80039ED4 &other)
        : field_0x0(other.field_0x0), field_0x2(other.field_0x2) {}
    ~UnkHandle_80039ED4() {}

    /* 0x0 */ u16 field_0x0;
    /* 0x2 */ s16 field_0x2;
};
CHECK_SIZEOF(UnkHandle_80039ED4, 0x4);

/* HandleUser (class name from RTTI). Its inline constructor (kept copy at 0x8003AE70) default
 * constructs the handle. Member names are placeholders.
 *
 * The destructor and fn_80039ED4 are inline (inferred). The original Game/CameraRender.cpp object
 * has HandleUser's type record between those of CameraMatrixChangeFor2D and RenderStop. The
 * compiler creates it there when HandleUser has no out-of-line virtual function (measured), and
 * the unit then also emits a weak HandleUser vtable; 0x8051CECC, 0x8003AD44 and 0x80039ED4 are
 * the copies of the vtable and the two bodies that the link kept. */
class HandleUser {
  public:
    HandleUser() {}
    virtual ~HandleUser() {}
    virtual UnkHandle_80039ED4 *fn_80039ED4() {
        return &field_0x4;
    }

    /* 0x04 */ UnkHandle_80039ED4 field_0x4;
};
CHECK_SIZEOF(HandleUser, 0x8);

extern "C" {
/* Looks for a free slot (one whose user pointer is null) in the table that fn_80045A00 returns,
 * trying at most 0x1001 slots from the table's cursor, which advances past each used slot and
 * wraps at 0x1000. In the free slot it increments the halfword at 0x0, copies it and the halfword
 * at 0x2 into user's handle and stores user; it returns 1 then, or 0 when no slot
 * was free (behaviour from its body and fn_80045D84's; the return type is inferred). */
int fn_80045A64(HandleUser &user);
/* Frees the slot of user's handle in the table that fn_80045A00 returns (fn_80045D0C) (behaviour
 * from its body; the return type is inferred). */
void fn_800459CC(HandleUser &user);
}

#endif
