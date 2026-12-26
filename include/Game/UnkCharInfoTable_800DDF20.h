#ifndef GAME_UNKCHARINFOTABLE_800DDF20_H
#define GAME_UNKCHARINFOTABLE_800DDF20_H

#include "Game/CharInfo.h"
#include "Game/Singleton.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* An entry of the list that fn_801DCB14 builds (behaviour inferred): a weak pointer to a
 * character info, followed by the links to the next and the previous entry (prev inferred:
 * fn_801DCB14 stores the preceding entry there). The name is a placeholder. */
struct UnkCharInfoNode_801DCB14 {
    UnkCharInfoNode_801DCB14();
    ~UnkCharInfoNode_801DCB14();
    bool fn_801DCAF4() const;
    void fn_801DCD6C();

    /* 0x00 */ boost::weak_ptr<CharInfo> charInfo;
    /* 0x08 */ UnkCharInfoNode_801DCB14 *next;
    /* 0x0C */ UnkCharInfoNode_801DCB14 *prev;
};
CHECK_SIZEOF(UnkCharInfoNode_801DCB14, 0x10);

/* Free slot search result returned in r3/r4 by fn_801DCC28 (behaviour inferred from its body). */
struct UnkCharInfoFreeSlot_801DCC28 {
    /* 0x0 */ UnkCharInfoNode_801DCB14 *node;
    /* 0x4 */ int index;
};
CHECK_SIZEOF(UnkCharInfoFreeSlot_801DCC28, 0x8);

/* The table of 256 character infos (behaviour inferred, class name a placeholder).
 * The constructor (0x801DCF3C) constructs the three arrays, clears the first two with memset and
 * stores the address of each of the eight entries at 0x1000 in its own prev link (next stays 0).
 * The destructor (0x801DCE64) destroys the arrays. The eight entries head lists keyed by the
 * character info's word at 0x5C (inferred from the indexing in fn_801DCD8C and fn_801DCCF4).
 * Tornado::Tornado sets this word to 4 through SetField0x5C. fn_801DCB14 builds its list in
 * the entries at 0x1080. */
class UnkCharInfoTable_800DDF20 {
  public:
    UnkCharInfoTable_800DDF20();
    ~UnkCharInfoTable_800DDF20();
    UnkCharInfoFreeSlot_801DCC28 fn_801DCC28(UnkCharInfoNode_801DCB14 *nodes, int count);

    /* 0x0000 */ UnkCharInfoNode_801DCB14 field_0x0[256];
    /* 0x1000 */ UnkCharInfoNode_801DCB14 field_0x1000[8];
    /* 0x1080 */ UnkCharInfoNode_801DCB14 field_0x1080[256];
};
CHECK_SIZEOF(UnkCharInfoTable_800DDF20, 0x2080);

/* The table accessor (alias and template use inferred). In USA (GUPE8P) its 27 instructions at
 * 0x800DDF20 match the character command manager accessor at 0x8009978C apart from addresses.
 * Both construct a function-local static on first use, register its destructor and cache its
 * address. Tornado holds the first copy, with the guard at 0x805EE839 and the pointer at
 * 0x805EE83C. */
typedef Sonicteam::System::Singleton<UnkCharInfoTable_800DDF20,
                                     Sonicteam::System::CreateStatic<UnkCharInfoTable_800DDF20> >
    CharInfoTableSingleton;

extern "C" {
/* Returns the first entry of a list of the table's character infos whose word at 0x50 (the
 * constructor argument) equals value, or null when there is none (behaviour inferred). Requires
 * a non-null table and assumes every unexpired entry locks to a non-null CharInfo. */
UnkCharInfoNode_801DCB14 *fn_801DCB14(UnkCharInfoTable_800DDF20 *table, int value);
/* Adds charInfo to the table, and removes it again (behaviour inferred; the Tornado and Monster
 * gadgets add their character info when they are constructed and remove it when they are
 * destroyed). Both require a non-null table and a non-null charInfo. fn_801DCD8C requires
 * charInfo->field_0x5C in [0, 7], writes the index of the node to charInfo's m_nodeIndex, links the
 * node at the tail of field_0x1000[field_0x5C], and returns false when no expired slot exists in
 * field_0x0. fn_801DCCF4 requires charInfo's m_nodeIndex to index a linked node in field_0x0
 * (non-null prev) and charInfo->field_0x5C in [0, 7] when unlinking the tail. */
bool fn_801DCD8C(UnkCharInfoTable_800DDF20 *table, boost::shared_ptr<CharInfo> charInfo);
void fn_801DCCF4(UnkCharInfoTable_800DDF20 *table, boost::shared_ptr<CharInfo> charInfo);
/* Resets every weak pointer in field_0x1080 (behaviour from its body; requires non-null table). */
void fn_801DCCA8(UnkCharInfoTable_800DDF20 *table);
}

#endif
