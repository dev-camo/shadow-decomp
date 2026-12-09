#ifndef GAME_CRASHINFOCTRL_H
#define GAME_CRASHINFOCTRL_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkResource_80012700;
struct UnkResourceRecord_80208848;

/* One 0x48-byte entry of the resource's table at 0x28 (placeholder name): the CrashInfoCtrl
 * constructor selects the entry whose id equals its id. Only the members that the
 * CrashInfoCtrl functions read are mapped (member names inferred); the strings may be null. */
struct UnkCrashRecord_802087F4 {
    /* 0x00 */ u8 field_0x0[0x4];
    /* 0x04 */ s32 id;
    /* 0x08 */ const char *field_0x8;
    /* 0x0C */ const char *field_0xC;
    /* 0x10 */ const char *field_0x10;
    /* 0x14 */ const char *field_0x14;
    /* 0x18 */ const char *crashEntryName; /* the name fn_802086C0 searches for */
    /* 0x1C */ const char *recordName;     /* the name fn_80208618 searches for */
    /* 0x20 */ float field_0x20;           /* fn_802085FC's result (1.0 without a record) */
    /* 0x24 */ u8 field_0x24[0x48 - 0x24];
};
CHECK_SIZEOF(UnkCrashRecord_802087F4, 0x48);

/* One 0x40-byte entry of the table that CrashInfoCtrl::fn_802086C0 searches (placeholder name;
 * the table is the pair of words at 0x0 and 0x4 of the resource). Only the members that
 * SuperComputer reads are mapped. */
struct UnkCrashEntry_802086C0 {
    /* 0x00 */ const char *name;     /* compared with the record's 0x18 string (name inferred) */
    /* 0x04 */ const char *fileName; /* SuperComputer loads it with fn_80012700 (name inferred) */
    /* 0x08 */ u8 field_0x8[0x18 - 0x8];
    /* 0x18 */ Fn8040Vector3 field_0x18; /* SuperComputer adds it to a position */
    /* 0x24 */ u8 field_0x24[0x40 - 0x24];
};
CHECK_SIZEOF(UnkCrashEntry_802086C0, 0x40);

/* The qualified class name comes from its shared-owner RTTI. Namespace placement is inferred. */
namespace GadgetBuilder {
class CrashInfoCtrl {
  public:
    /* Keeps resource and selects its last crash record whose id equals id; selects none when
     * resource is null, its record count is zero or negative, or no record has that id. A
     * positive count needs the record table valid for that many entries. resource is borrowed:
     * it must outlive the object, and the selected record, the strings the accessors return and
     * the entries the searches return all point into its storage. */
    CrashInfoCtrl(UnkResource_80012700 *resource, int id);
    /* Matching workaround: empty, but declared. checked_delete<CrashInfoCtrl> (USA 0x80208B5C)
     * tests the pointer before calling operator delete and stays out of line, as the compiler
     * does when the class has a destructor; with the implicit destructor it inlines a bare
     * operator delete call into checked_deleter<CrashInfoCtrl>::operator() (measured). Revisit
     * if the class turns out to have members or a base with a destructor. */
    ~CrashInfoCtrl() {}
    /* Nullable strings at +0xC and +0x8 of the selected record; constness is inferred. */
    const char *fn_802087BC() const;
    const char *fn_802087D8() const;
    /* The first table entry whose name equals the string at 0x18 of the selected record, or null
     * (behaviour inferred from its body); null without a resource, a selected record or that
     * string, or when the count is zero or negative. Otherwise a positive count needs the table
     * valid for that many entries, and every entry it compares needs a valid NUL-terminated name,
     * as does the record's string (strcmp). Not const: the body reloads both members after each
     * strcmp, which the compiler does here only when `this` is not const (measured). */
    const UnkCrashEntry_802086C0 *fn_802086C0();
    /* The nullable string at +0x10 of the selected record; constness is inferred. */
    const char *fn_802087A0() const;
    /* The first entry of the resource's table at 0x30 whose name equals the string at 0x1C of
     * the selected record, or null (behaviour inferred from its body, which searches as
     * fn_802086C0 does, with the same null cases and table and name requirements; not const for
     * the same reason). */
    const UnkResourceRecord_80208848 *fn_80208618();
    /* The nullable string at +0x14 of the selected record; constness is inferred. */
    const char *fn_80208784() const;
    /* The float at +0x20 of the selected record, or 1.0 when there is none (behaviour inferred
     * from its body; constness inferred). */
    float fn_802085FC() const;
    /* The nullable string at +0x1C of the selected record (the one fn_80208618 searches for);
     * constness is inferred. */
    const char *fn_80208768() const;

    /* 0x00 */ UnkResource_80012700 *field_0x0;
    /* 0x04 */ const UnkCrashRecord_802087F4 *field_0x4;
};
CHECK_SIZEOF(CrashInfoCtrl, 0x8);

/* Original free/static spelling is unknown; namespace placement is inferred. */
boost::shared_ptr<CrashInfoCtrl> fn_80208978(UnkResource_80012700 *resource, int id);
bool fn_80208BB8(UnkResource_80012700 *resource, int id);
} // namespace GadgetBuilder

#endif
