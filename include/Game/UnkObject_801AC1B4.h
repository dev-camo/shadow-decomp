#ifndef GAME_UNKOBJECT_801AC1B4_H
#define GAME_UNKOBJECT_801AC1B4_H

#include <dolphin/types.h>
#include <map>
#include "Game/StageId.h"
#include "Game/UnkString_8004F888.h"
#include "layout_check.h"

class UnkObject_800BB74C;

/* The three words that follow the string in a node of SavedataAnalyzer::StoryCheck's tree
 * (placeholder name; meanings unknown). The copy of the string and value pair (0x801AC810 in the
 * USA release) copies the string and then these three words. */
struct UnkValue_801AC810 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkValue_801AC810, 0xC);

/* The 0x100-byte member at 0x50 of folderStoryRoute. The class name comes from the original's
 * type strings for the shared pointer that AdvReal::SelectMode keeps to one (the checked deleter
 * and counted implementation of SavedataAnalyzer::StoryCheck). Defined in
 * Game/UnkObject_801AC1B4.cpp (USA (GUPE8P)
 * 0x801ABDB8..0x801AC8E4). The destructor is implicit: folderStoryRoute's file holds its
 * out-of-line copy, which destroys the tree at 0x4 and, in each 0x24-byte node, the string at
 * 0xC. */
namespace SavedataAnalyzer {

class StoryCheck {
  public:
    /* Constructs the empty tree and stores value at 0x0 (folderStoryRoute passes 0; Initialize
     * passes UnkObject_800BB74C::Instance()). */
    StoryCheck(UnkObject_800BB74C *value);

    /* Rebuilds field_0x4 and field_0x14 from field_0x0 (or UnkObject_800BB74C::Instance() when
     * field_0x0 is null). Returns false when no save object is available, true otherwise (the bool
     * return type is inferred from the 0/1 results in r3; all known callers ignore the return
     * value). Unchecked: in the route at field_0x0.field_0x30 of the save object, the entries
     * field_0x4[0] up to and including field_0x4[count] (where count is the route's field_0x0) must
     * be stages. For a cleared mission that no stage follows (Stage::End), the number of the next
     * stage is read from the bytes before the table of the stages. */
    bool fn_801ABDB8();

    /* The word of stage in field_0x14; stage is not checked. The original's parameter is the
     * enumeration too: the PS2 release (SLUS-21261) narrows it to a byte before it indexes the
     * words (0x45CB20). */
    s32 fn_801AC1A4(Stage::Id stage);

  private:
    /* Reconstruction safeguards: the object owns its tree and the native copy contract is
     * unknown, so copying and assignment are declared private and left undefined. */
    StoryCheck(const StoryCheck &);
    StoryCheck &operator=(const StoryCheck &);

    /* 0x00 */ UnkObject_800BB74C *field_0x0;
    /* Each node of the map holds the string and the three words. The search orders the strings with
     * std::less<std::string> (USA (GUPE8P) 0x801AC308). */
    /* 0x04 */ std::map<std::string, UnkValue_801AC810> field_0x4;
    /* One word for each stage (behaviour from fn_801ABDB8): bit 0 when the stage's save record
     * counts a goal (UnkRecord_801E5684::field_0x0), bit 1 when the route has passed the stage, bit
     * 2 when it is the one that the route has reached. That there is one for each stage is inferred
     * from the size. */
    /* 0x14 */ s32 field_0x14[Stage::Count];
};

} // namespace SavedataAnalyzer

CHECK_SIZEOF(SavedataAnalyzer::StoryCheck, 0x100);

#endif
