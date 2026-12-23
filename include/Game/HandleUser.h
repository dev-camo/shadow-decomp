#ifndef GAME_HANDLEUSER_H
#define GAME_HANDLEUSER_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The handle a HandleUser holds (placeholder name): a serial and the index of a slot of
 * UnkHandleTable_80045E58 (member names inferred: registering a user copies the slot's handle after
 * incrementing the serial, and the slots are numbered 0 to 0xFFF). The default handle (0, -1) is
 * invalid.
 * Matching workaround: the empty inline destructor is inferred. Under the project's inline depth
 * of 1, a small function that contains a call that could be expanded as well is not expanded, and
 * the original calls HandleUser's destructor (USA (GUPE8P) 0x8003AD44) out of line at all six call
 * sites (0x8003AD0C, 0x80045FEC, 0x8004F418, 0x801D0344, 0x801D03B4 and 0x801E3FBC) although that
 * copy is a plain destructor. HandleUser's destructor implicitly calls the member's inline
 * destructor, which is such a call even though it expands to nothing. Revisit when the type and
 * its other members are recovered. */
struct UnkHandle_80039ED4 {
    UnkHandle_80039ED4() : m_serial(0), m_index(-1) {}
    UnkHandle_80039ED4(const UnkHandle_80039ED4 &other)
        : m_serial(other.m_serial), m_index(other.m_index) {}
    ~UnkHandle_80039ED4() {}

    /* The slot index (name inferred). Its one copy (USA (GUPE8P) 0x80045D7C) is called from the
     * handle table's Unregister, where the slot's Release is expanded. */
    s16 GetIndex() const {
        return m_index;
    }
    /* Makes the handle the default, invalid one. Matching workaround: an inferred inline function.
     * The node pool's constructor stores the two values directly and is called out of line, which
     * under the inline depth of 1 means that its body contains a call that could be expanded.
     * Revisit when the handle type's original members are known. */
    void Reset() {
        m_serial = 0;
        m_index = -1;
    }
    /* Compares the index, then the serial. Matching workaround: an inferred inline function.
     * UnkHandleSlot_80045ED8::Get, at USA (GUPE8P) 0x80045CCC, computes the comparison as a bool
     * value and then tests it, as it does for the result of an expanded inline function. Revisit
     * when the handle type's original members are known. */
    bool operator==(const UnkHandle_80039ED4 &other) const {
        return m_index == other.m_index && m_serial == other.m_serial;
    }

    /* 0x0 */ u16 m_serial;
    /* 0x2 */ s16 m_index;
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
/* Registers user in the handle table (UnkHandleTable_80045E58::Register) and returns its result:
 * false when no slot was free. The return type is inferred: the callers ignore it. */
bool fn_80045A64(HandleUser &user);
/* Frees the slot of user's handle in the handle table and resets the handle
 * (UnkHandleTable_80045E58::Unregister). The void return is inferred. */
void fn_800459CC(HandleUser &user);
/* The HandleUser that handle refers to, or null when the handle is invalid or its slot has been
 * given out again (UnkHandleTable_80045E58::Find; the parameter type is inferred from the
 * callers). */
HandleUser *fn_80045A98(const UnkHandle_80039ED4 &handle);
}

#endif
