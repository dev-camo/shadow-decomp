#ifndef GAME_COMMON_CHARINFOTABLE_H
#define GAME_COMMON_CHARINFOTABLE_H

#include "Game/Common/CharInfo.h"
#include "Game/System/Singleton.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* An entry of CharInfoTable (all names inferred): a character info, which it does not keep alive,
 * and the neighbours of the entry in its list. */
struct CharInfoNode {
    CharInfoNode();
    ~CharInfoNode();
    /* Whether the entry has no character info or one that no longer exists. */
    bool IsFree() const;
    /* Reset the weak pointer and leave the links alone. The PS2 release (SLUS-21261) calls
     * weak_ptr::reset directly from Remove at 0x2C8B38. */
    inline void Clear();

    /* 0x00 */ boost::weak_ptr<CharInfo> charInfo;
    /* 0x08 */ CharInfoNode *next; /* 0 in the last entry */
    /* 0x0C */ CharInfoNode *prev;
};
CHECK_SIZEOF(CharInfoNode, 0x10);

/* The result of CharInfoTable::FindFreeNode (all names inferred). */
struct CharInfoFreeNode {
    /* 0x0 */ CharInfoNode *node; /* 0 when no entry is free */
    /* 0x4 */ int index;
};
CHECK_SIZEOF(CharInfoFreeNode, 0x8);

/* The table of the character infos that other objects look up by their id (all names inferred). It
 * has room for 256 of them, which also stand in a list for each category. The Tornado, Monster and
 * BK_TANK gadgets and the controllers of the BK_TANK, EGG_BALLOON and ESCAPE_PLANE objects put
 * their character infos in and take them out at their end. The four functions that game code calls
 * are members in the North American Xbox release (Add 0x52240, Remove 0x523B0, ClearFound 0x52450
 * and Find 0x52470 take the table in ecx). */
class CharInfoTable {
  public:
    /* Empties the entries and the lists. */
    CharInfoTable();
    ~CharInfoTable();
    /* Puts charInfo into a free entry and at the end of the list of its category, and stores the
     * index of the entry in its m_nodeIndex. False when no entry is free. */
    bool Add(boost::shared_ptr<CharInfo> charInfo);
    /* Takes charInfo, which must be in the table, out of its entry and its list. */
    void Remove(boost::shared_ptr<CharInfo> charInfo);
    /* Drops the character infos that the last call of Find found. */
    void ClearFound();
    /* The first free one of count entries. */
    CharInfoFreeNode FindFreeNode(CharInfoNode *nodes, int count);
    /* The list of the character infos with this id, or 0 when there is none. The next call uses the
     * same entries again. */
    CharInfoNode *Find(CharInfo::Id id);

    /* 0x0000 */ CharInfoNode m_nodes[256];
    /* The heads of the lists, by CharInfo::Category. In a head, next is the first entry of the list
     * and prev the last one, or the head itself while the list is empty. */
    /* 0x1000 */ CharInfoNode m_categoryLists[8];
    /* The entries of the list that Find returns. */
    /* 0x1080 */ CharInfoNode m_foundNodes[256];
};
CHECK_SIZEOF(CharInfoTable, 0x2080);

/* The table accessor (alias and template use inferred). In USA (GUPE8P) its 27 instructions at
 * 0x800DDF20 match the character command manager accessor at 0x8009978C apart from addresses. Both
 * construct a function-local static on first use, register its destructor and cache its address.
 * Tornado holds the first copy, with the guard at 0x805EE839 and the pointer at 0x805EE83C. */
typedef Sonicteam::System::Singleton<CharInfoTable, Sonicteam::System::CreateStatic<CharInfoTable> >
    CharInfoTableSingleton;

#endif
