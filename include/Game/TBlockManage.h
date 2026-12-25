#ifndef GAME_TBLOCKMANAGE_H
#define GAME_TBLOCKMANAGE_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
/* Defined in Game/fn_8003A840.h. */
struct UnkBlockPart_8003A540;

/* One record of a block table (placeholder name; the original type name is unknown): the block
 * and the box it covers. fn_8003AB68 swaps each word of the record; the member names are
 * inferred from the bodies. */
struct UnkBlockRecord_8003AB68 {
    /* 0x00 */ s32 m_block;
    /* 0x04 */ Vector3 m_min;
    /* 0x10 */ Vector3 m_max;
    /* Swapped with the record but not read by any recovered function. */
    /* 0x1C */ u32 field_0x1C;
};
CHECK_SIZEOF(UnkBlockRecord_8003AB68, 0x20);

/* A stage's block table file as the file manager's Load reads it (placeholder name). Its first
 * bytes are the name that fn_8003AB68 builds the texture file name from; m_count records follow the
 * header. */
struct UnkBlockFile_8003AB68 {
    /* 0x00 */ char m_name[0x40];
    /* 0x40 */ s32 m_count;
    /* 0x44 */ UnkBlockRecord_8003AB68 m_records[1];
};
CHECK_OFFSETOF(UnkBlockFile_8003AB68, m_records, 0x44);

/* TBlockManage (class name from RTTI; derives from Task at 0x0 and HandleUser at 0x28). The objects
 * whose addresses lbl_8051CE88 holds are of this class: in Japan (GUPJ8P) and PAL (GUPP8P),
 * TStageInitalizeTask::fn_80176FE8 reads the word at 0x40 and the bytes at 0x978 and 0x979 of
 * lbl_8051CE88[0], where USA (GUPE8P) reads the same members of the TBlockManage that it gets by
 * casting the HandleUser of handle slot 0 (fn_80021C80, fn_80045A98). The only creator seen
 * allocates 0x980 bytes. Method names other than Update are placeholders, and the member names
 * are inferred from the bodies. */
class TBlockManage : public Task, public HandleUser {
  public:
    /* The number of blocks a table can have: fn_8003AB68 limits m_count to it. */
    enum { BLOCK_MAX = 0xA8 };
    /* The number of blocks that a forBlockCheck has room for. The North American Xbox release says
     * that this number has to be made bigger when a position is in too many blocks (0x12CD0). */
    enum { MAX_COLLISIONCHECK_BLOCK = 24 };

    /* What fn_8003AA30 asks about a block (names inferred). An enumeration: the PS2 release
     * (SLUS-21261) reads the argument as one byte (0x45E070). */
    enum InsideQuery {
        /* Whether either of the two rows of field_0x48 marks the block as inside. */
        INSIDE_ANY_ROW,
        /* Whether the current row does. */
        INSIDE_CURRENT_ROW
    };

    /* The list that fn_8003A154 builds for a position (class name from the type names in this
     * unit's boost::checked_deleter and sp_counted_base_impl data): the indices of the blocks
     * whose bounds contain the position. fn_8003A154 allocates 0x34 bytes for it; the member
     * names are inferred from the bodies. */
    class forBlockCheck {
      public:
        /* 0x00 */ s32 m_count;
        /* 0x04 */ s16 m_blocks[MAX_COLLISIONCHECK_BLOCK];
    };

    TBlockManage(Task *parent, int slot, const char *path, const Vector3 *position);
    virtual ~TBlockManage();
    virtual void Update(float dt);

    /* Unloads the table (fn_8003AB08), then loads path with the file manager's Load and passes the
     * file to fn_8003AB68; returns true without loading when path is null. */
    bool fn_8003AC4C(const char *path);
    /* Takes data as the table: swaps its words to the CPU's byte order, limits m_count to BLOCK_MAX
     * and has UnkManager_8003A840 load "<name>/<name>_texCM.one". Returns false when data is
     * null. */
    bool fn_8003AB68(UnkBlockFile_8003AB68 *data);
    /* Frees the table, has UnkManager_8003A840 free what it loaded (FreeAll) and clears the members
     * from m_current up to, but not including, field_0x978, then field_0x979. */
    void fn_8003AB08();
    /* Requests a block for the next fn_8003A8AC: 1 counts it as inside, 2 as outside, anything
     * else leaves it to the box test. BlockChange passes its "BLOCK" values. */
    void fn_8003AAB0(int block, int request);
    /* Answers query for block; false for a value that is not an InsideQuery. block is s32, unlike
     * the int of the functions around it: for an int fn_8003A6B4, which expands this function,
     * would convert the index once more than the original does. */
    bool fn_8003AA30(s32 block, InsideQuery query);
    /* Rebuilds the inside flags from the requests and the box test against m_position; when they
     * differ from the current row (or field_0x38 is set) writes them to the other row and makes
     * it current. Clears the requests. Does nothing without a table. */
    void fn_8003A8AC();
    /* Creates the part of each block inside in either row, frees the loaded parts of the others,
     * lists the loaded parts in field_0x828 and sets field_0x978 while a block of the current
     * row is still loading, or field_0x979 once all of them are loaded. */
    void fn_8003A6B4();
    /* Whether position, or the camera (the start point of unit 0's view) when position is null, is
     * inside the box from min (included) to max (excluded). */
    bool fn_8003A550(const Vector3 *min, const Vector3 *max, const Vector3 *position) const;
    UnkBlockPart_8003A540 *fn_8003A540(int block);
    /* Sets the position that fn_8003A8AC tests; null makes it use the camera's. */
    void fn_8003ACA8(const Vector3 *position);
    /* Forces the next fn_8003A8AC to switch rows and clears field_0x979. */
    void fn_8003A52C();
    /* Whether the block's part exists and is loaded. */
    bool fn_8003A4FC(int block);
    /* Whether the block's part exists and is still loading. */
    bool fn_8003A4C0(int block);
    /* Stores in *blocks a new array (AllocateMemory) of the indices of the blocks whose boxes
     * contain position, in increasing order, and returns their number; stores null and returns 0
     * when there are none. Requires a table. Const, and with it fn_8003A550: the original reads
     * m_data once in front of the loop that calls fn_8003A550 (USA (GUPE8P) 0x8003A3B8), which the
     * compiler does only when it reads the member through a pointer to const. */
    s32 fn_8003A380(s16 **blocks, const Vector3 *position) const;

    static const char *s_name;

    /* The index of this manager in lbl_8051CE88 and lbl_80571484. */
    /* 0x030 */ s32 m_slot;
    /* 0x034 */ UnkBlockFile_8003AB68 *m_data;
    /* Set by fn_8003A52C to make the next fn_8003A8AC switch rows (meaning inferred). */
    /* 0x038 */ bool field_0x38;
    /* The position that fn_8003A8AC tests; null means the camera's. */
    /* 0x03C */ const Vector3 *m_position;
    /* WarpHole's ManagerTask stores 2 here and waits for it to be 0; Update counts it down. */
    /* 0x040 */ s32 field_0x40;
    /* The row of field_0x48 that holds the current flags (0 or 1). */
    /* 0x044 */ s32 m_current;
    /* Two rows of inside flags by block; fn_8003A8AC writes the row that is not current. */
    /* 0x048 */ s16 field_0x48[2][BLOCK_MAX];
    /* The requests that fn_8003AAB0 stores, by block; cleared after each fn_8003A8AC. */
    /* 0x2E8 */ s32 field_0x2E8[BLOCK_MAX];
    /* 0x588 */ UnkBlockPart_8003A540 *field_0x588[BLOCK_MAX];
    /* The indices of the loaded parts, ended by -1 (read by the queries in
     * Game/fn_8001E858.cpp). */
    /* 0x828 */ s16 field_0x828[BLOCK_MAX];
    /* Set while a block of the current row is still loading; WarpHole's ManagerTask waits for it
     * to be 0. */
    /* 0x978 */ u8 field_0x978;
    /* Set once every block of the current row is loaded; cleared by fn_8003A52C and
     * fn_8003AB08. TStageInitalizeTask waits for it to be non-zero. */
    /* 0x979 */ u8 field_0x979;
    /* Not accessed by any recovered function. */
    /* 0x97A */ u8 field_0x97A[0x980 - 0x97A];
};
CHECK_OFFSETOF(TBlockManage, m_slot, 0x30);
CHECK_OFFSETOF(TBlockManage, field_0x40, 0x40);
CHECK_OFFSETOF(TBlockManage, field_0x2E8, 0x2E8);
CHECK_OFFSETOF(TBlockManage, field_0x828, 0x828);
CHECK_OFFSETOF(TBlockManage, field_0x978, 0x978);
CHECK_OFFSETOF(TBlockManage, field_0x979, 0x979);
CHECK_SIZEOF(TBlockManage, 0x980);
CHECK_SIZEOF(TBlockManage::forBlockCheck, 0x34);

/* Four block managers in .data (placeholder name): each constructor stores itself at its slot
 * and the destructor clears it. Other functions use only the first. */
extern TBlockManage *lbl_8051CE88[4];
/* The handles of the managers in lbl_8051CE88, by slot (placeholder name). */
extern UnkHandle_80039ED4 lbl_80571484[4];

extern "C" {
/* Returns a new list of the blocks whose bounds contain position, or an empty pointer when the
 * manager does not exist or no block contains it. */
boost::shared_ptr<TBlockManage::forBlockCheck> fn_8003A154(const Vector3 *position);
/* Returns true when fn_8003A4C0 is true for one of the list's blocks, and false when the manager
 * does not exist or the list has expired. Whether the original takes the weak pointer by
 * value or by const reference is not known; the code is the same. */
bool fn_80039EDC(boost::weak_ptr<TBlockManage::forBlockCheck> list);
/* Clears lbl_80571484. */
void fn_8003AE90(void);

/* The handle of slot index in the table at lbl_80571484 (behaviour from its body: it copies the
 * slot's two halfwords). */
UnkHandle_80039ED4 fn_80021C80(int index);
}

#endif
