#ifndef GAME_UNKPACKLIST_801702E4_H
#define GAME_UNKPACKLIST_801702E4_H

#include "Game/fn_80410630_pack.h"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

/* An entry of UnkPackList_801702E4: the id of a pack that PackLoadEntry registered. The member is
 * declared int although PackLoadEntry returns unsigned int: ReleaseAll's zero test (USA 0x802DFBF0)
 * is cmpwi, and an unsigned member compiles to cmplwi there. The test gives the same result for
 * either type. */
struct UnkPackListEntry_801702E4 {
    /* Never written: Add copies its local entry with this word unset, so it holds whatever was
     * on the stack (no reader known). */
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ int id;
};
CHECK_SIZEOF(UnkPackListEntry_801702E4, 0x8);

/* A list of the ids of packs made from single entries (placeholder name; no RTTI). The only
 * instance is a function-local static of its Singleton accessor (USA 0x801702E4), which returns it.
 * Its .bss slot (USA 0x805801B8) is 0x10 bytes up to the next object; no known code reads or writes
 * the last word, and the instance's destructor (USA 0x80170350) destroys only the vector. */
class UnkPackList_801702E4 {
  public:
    /* Reserves room for 64 entries (USA) or 128 (Japan and PAL). */
    UnkPackList_801702E4();
    /* Destroys the list (defined out of line with the event scene code, USA 0x80170350). */
    ~UnkPackList_801702E4();

    /* Does nothing; fn_80173908 calls it on the instance and passes nothing else (name unknown,
     * kept as a placeholder; the empty parameter list and the void return are inferred). */
    void fn_802DFC78();
    /* Returns the text after the first "EBN" anywhere in name (strstr), or name itself when it
     * has none (name inferred). name must be a valid string. A member: its callers pass the
     * instance and the name, although it reads nothing of the instance. */
    const char *SkipEbn(const char *name);
    /* Registers entry with PackLoadEntry (release callback FreeMemory), appends the returned id and
     * returns it (name inferred; the caller at USA 0x801702C0 stores the result, and the int return
     * type is inferred from the entry's member). entry is passed on unchecked. When the list must
     * grow past the allocator's limit, or the allocation fails, the library prints its message and
     * calls abort. */
    int Add(PackEntry *entry);
    /* Passes every nonzero id to PackUnload and empties the list, erasing the first entry each
     * time (name inferred). The storage is kept. */
    void ReleaseAll();

    /* 0x0 */ std::vector<UnkPackListEntry_801702E4> m_entries;
};
CHECK_SIZEOF(UnkPackList_801702E4, 0xC);

#endif
