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

/* One record of a block table (placeholder name; the original type name is unknown): the block
 * and the box it covers. fn_8003AB68 swaps each word of the record; the member names are
 * inferred from the bodies. */
struct UnkBlockRecord_8003AB68 {
    /* 0x00 */ s32 m_block;
    /* 0x04 */ Fn8040Vector3 m_min;
    /* 0x10 */ Fn8040Vector3 m_max;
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

/* A block's part as fn_800462C4 creates it (placeholder name). Only the members below are
 * mapped; the size is unknown. */
struct UnkBlockPart_8003A540 {
    /* fn_8003A6B4 treats 5 as loaded and 1 to 4 as still loading (meaning inferred from the
     * bodies). */
    /* 0x00 */ s32 m_state;
    /* 0x04 */ u8 field_0x4[0xB8 - 0x4];
    /* 0xB8 */ RpWorld *world;
};
CHECK_OFFSETOF(UnkBlockPart_8003A540, world, 0xB8);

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

    /* The list that fn_8003A154 builds for a position (class name from the type names in this
     * unit's boost::checked_deleter and sp_counted_base_impl data): the indices of the blocks
     * whose bounds contain the position. fn_8003A154 allocates 0x34 bytes for it; the member
     * names are inferred from the bodies. */
    class forBlockCheck {
      public:
        /* 0x00 */ s32 m_count;
        /* 0x04 */ s16 m_blocks[24];
    };

    TBlockManage(Task *parent, int slot, const char *path, const Fn8040Vector3 *position);
    virtual ~TBlockManage();
    virtual void Update(float dt);

    /* Unloads the table (fn_8003AB08), then loads path with the file manager's Load and passes the
     * file to fn_8003AB68; returns true without loading when path is null. */
    bool fn_8003AC4C(const char *path);
    /* Takes data as the table: swaps its words to the CPU's byte order, limits m_count to
     * BLOCK_MAX and has fn_8003A840's manager load "<name>/<name>_texCM.one". Returns false when
     * data is null. */
    bool fn_8003AB68(UnkBlockFile_8003AB68 *data);
    /* Frees the table, has fn_8003A840's manager free what it loaded (fn_80047310) and clears
     * the members from m_current up to, but not including, field_0x978, then field_0x979. */
    void fn_8003AB08();
    /* Requests a block for the next fn_8003A8AC: 1 counts it as inside, 2 as outside, anything
     * else leaves it to the box test. BlockChange passes its "BLOCK" values. */
    void fn_8003AAB0(int block, int request);
    /* Mode 0: whether the block is inside in either of the two field_0x48 rows; mode 1: in the
     * current row; other modes return false. */
    bool fn_8003AA30(int block, int mode);
    /* Rebuilds the inside flags from the requests and the box test against m_position; when they
     * differ from the current row (or field_0x38 is set) writes them to the other row and makes
     * it current. Clears the requests. Does nothing without a table. */
    void fn_8003A8AC();
    /* Creates the part of each block inside in either row, frees the loaded parts of the others,
     * lists the loaded parts in field_0x828 and sets field_0x978 while a block of the current
     * row is still loading, or field_0x979 once all of them are loaded. */
    void fn_8003A6B4();
    /* Whether position, or the vector fn_80010244 returns for index 0 when it is null, is inside
     * the box from min (included) to max (excluded). */
    bool fn_8003A550(const Fn8040Vector3 *min, const Fn8040Vector3 *max,
                     const Fn8040Vector3 *position);
    UnkBlockPart_8003A540 *fn_8003A540(int block);
    /* Sets the position that fn_8003A8AC tests; null makes it use fn_80010244's vector. */
    void fn_8003ACA8(const Fn8040Vector3 *position);
    /* Forces the next fn_8003A8AC to switch rows and clears field_0x979. */
    void fn_8003A52C();
    /* Whether the block's part exists and is loaded (state 5). */
    bool fn_8003A4FC(int block);
    /* Whether the block's part exists and is still loading (states 1 to 4). */
    bool fn_8003A4C0(int block);
    /* Stores in *blocks a new array (fn_80049B90) of the indices of the blocks whose boxes contain
     * position, in increasing order, and returns their number; stores null and returns 0 when
     * there are none. Requires a table. */
    s32 fn_8003A380(s16 **blocks, const Fn8040Vector3 *position);

    static const char *s_name;

    /* The index of this manager in lbl_8051CE88 and lbl_80571484. */
    /* 0x030 */ s32 m_slot;
    /* 0x034 */ UnkBlockFile_8003AB68 *m_data;
    /* Set by fn_8003A52C to make the next fn_8003A8AC switch rows (meaning inferred). */
    /* 0x038 */ bool field_0x38;
    /* The position that fn_8003A8AC tests; null means fn_80010244's vector. */
    /* 0x03C */ const Fn8040Vector3 *m_position;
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
boost::shared_ptr<TBlockManage::forBlockCheck> fn_8003A154(const Fn8040Vector3 *position);
/* Returns true when fn_8003A4C0 is true for one of the list's blocks, and false when the manager
 * does not exist or the list has expired. Whether the original takes the weak pointer by
 * value or by const reference is not known; the code is the same. */
bool fn_80039EDC(boost::weak_ptr<TBlockManage::forBlockCheck> list);
/* Clears lbl_80571484. */
void fn_8003AE90(void);

/* The handle of slot index in the table at lbl_80571484 (behaviour from its body: it copies the
 * slot's two halfwords). */
UnkHandle_80039ED4 fn_80021C80(int index);
/* The HandleUser that handle refers to (signature inferred from the callers). */
HandleUser *fn_80045A98(const UnkHandle_80039ED4 &handle);
}

#endif
