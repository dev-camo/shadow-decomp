#ifndef GAME_SYSTEM_HANDLEUSER_H
#define GAME_SYSTEM_HANDLEUSER_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The handle that a HandleUser holds (name inferred from that class): a serial and the index of a
 * slot of HandleTable. Registering a user copies the slot's handle after incrementing the serial,
 * and the slots are numbered 0 to 0xFFF. The default handle (0, -1) is invalid.
 * Matching workaround: the empty inline destructor is inferred. Under the project's inline depth of
 * 1, a small function that contains a call that could be expanded as well is not expanded, and the
 * original calls HandleUser's destructor (USA (GUPE8P) 0x8003AD44) out of line at all six call
 * sites (0x8003AD0C, 0x80045FEC, 0x8004F418, 0x801D0344, 0x801D03B4 and 0x801E3FBC) although that
 * copy is a plain destructor. HandleUser's destructor implicitly calls the member's inline
 * destructor, which is such a call even though it expands to nothing. Revisit when the type and its
 * other members are recovered. */
struct Handle {
    Handle() : m_serial(0), m_index(-1) {}
    Handle(const Handle &other) : m_serial(other.m_serial), m_index(other.m_index) {}
    ~Handle() {}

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
     * HandleSlot::Get, at USA (GUPE8P) 0x80045CCC, computes the comparison as a bool value and then
     * tests it, as it does for the result of an expanded inline function. Revisit when the handle
     * type's original members are known. */
    bool operator==(const Handle &other) const {
        return m_index == other.m_index && m_serial == other.m_serial;
    }

    /* 0x0 */ u16 m_serial;
    /* 0x2 */ s16 m_index;
};
CHECK_SIZEOF(Handle, 0x4);

/* HandleUser (class name from RTTI). Its inline constructor (kept copy at 0x8003AE70) default
 * constructs the handle. The names of its members are inferred.
 *
 * The destructor and GetHandle are inline (inferred). The original CameraRender.cpp object has
 * HandleUser's type record between those of CameraMatrixChangeFor2D and RenderStop. The compiler
 * creates it there when HandleUser has no out-of-line virtual function (measured), and the unit
 * then also emits a weak HandleUser vtable; 0x8051CECC, 0x8003AD44 and 0x80039ED4 are the copies of
 * the vtable and the two bodies that the link kept. */
class HandleUser {
  public:
    HandleUser() {}
    virtual ~HandleUser() {}
    virtual Handle *GetHandle() {
        return &m_handle;
    }

    /* 0x04 */ Handle m_handle;
};
CHECK_SIZEOF(HandleUser, 0x8);

/* The next three functions reach HandleTable's only instance; their names are inferred. Registers
 * user in the table and returns the result of HandleTable::Register: false when no slot was free.
 * The return type is inferred: the callers ignore it. */
bool RegisterHandleUser(HandleUser &user);
/* Frees the slot of user's handle in the handle table and resets the handle
 * (HandleTable::Unregister). The void return is inferred. */
void UnregisterHandleUser(HandleUser &user);
/* The HandleUser that handle refers to, or null when the handle is invalid or its slot has been
 * given out again (HandleTable::Find; the parameter type is inferred from the callers). */
HandleUser *FindHandleUser(const Handle &handle);

#endif
