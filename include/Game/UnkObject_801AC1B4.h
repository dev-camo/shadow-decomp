#ifndef GAME_UNKOBJECT_801AC1B4_H
#define GAME_UNKOBJECT_801AC1B4_H

#include <dolphin/types.h>
#include <map>
#include "Game/UnkString_8004F888.h"
#include "layout_check.h"

class UnkObject_800BB74C;

/* The three words that follow the string in a node of UnkObject_801AC1B4's tree (placeholder
 * name; meanings unknown). The copy of the string and value pair (0x801AC810 in the USA release)
 * copies the string and then these three words. */
struct UnkValue_801AC810 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkValue_801AC810, 0xC);

/* The 0x100-byte member at 0x50 of folderStoryRoute (placeholder name after its constructor; the
 * original class is unknown). Its functions are between 0x801ABDB8 and 0x801AC1F0 in the USA
 * release, in a file that has no source yet; only what folderStoryRoute uses is declared. The
 * destructor is implicit: folderStoryRoute's file holds its out-of-line copy, which destroys the
 * tree at 0x4 and, in each 0x24-byte node, the string at 0xC. */
class UnkObject_801AC1B4 {
  public:
    /* Constructs the empty tree and stores value at 0x0 (folderStoryRoute passes 0; fn_802C8338
     * passes fn_800BB74C()). */
    UnkObject_801AC1B4(UnkObject_800BB74C *value);

    /* folderStoryRoute calls it when it opens (behaviour not recovered; the void result is
     * inferred from that call, which ignores it). */
    void fn_801ABDB8();

  private:
    /* Reconstruction safeguards: the object owns its tree and the native copy contract is
     * unknown, so copying and assignment are declared private and left undefined. */
    UnkObject_801AC1B4(const UnkObject_801AC1B4 &);
    UnkObject_801AC1B4 &operator=(const UnkObject_801AC1B4 &);

    /* 0x00 */ UnkObject_800BB74C *field_0x0;
    /* A tree of 0x10 bytes whose nodes hold a string and three words. That it is a std::map from
     * the string to the three words, with the default comparison, is inferred from the node's
     * layout and copy; no code that orders the keys is recovered. */
    /* 0x04 */ std::map<UnkString_8004F888, UnkValue_801AC810> field_0x4;
    /* fn_801AC1A4 returns the word at an index (0x3B words fill the object; the count is inferred
     * from the size). */
    /* 0x14 */ s32 field_0x14[0x3B];
};
CHECK_SIZEOF(UnkObject_801AC1B4, 0x100);

#endif
