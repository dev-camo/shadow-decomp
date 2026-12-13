#ifndef GAME_TBLOCKMANAGE_H
#define GAME_TBLOCKMANAGE_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* TBlockManage (class name from RTTI; derives from Task at 0x0 and HandleUser at 0x28). The objects
 * whose addresses lbl_8051CE88 holds are of this class: in Japan (GUPJ8P) and PAL (GUPP8P),
 * TStageInitalizeTask::fn_80176FE8 reads the word at 0x40 and the bytes at 0x978 and 0x979 of
 * lbl_8051CE88[0], where USA (GUPE8P) reads the same members of the TBlockManage that it gets by
 * casting the HandleUser of handle slot 0 (fn_80021C80, fn_80045A98). Only the members below are
 * mapped; the size is unknown. */
class TBlockManage : public Task, public HandleUser {
  public:
    /* The list that fn_8003A154 builds for a position (class name from the type names in this
     * unit's boost::checked_deleter and sp_counted_base_impl data): the indices of the blocks
     * whose bounds contain the position. fn_8003A154 allocates 0x34 bytes for it; the member
     * names are inferred from the bodies. */
    class forBlockCheck {
      public:
        /* 0x00 */ s32 m_count;
        /* 0x04 */ s16 m_blocks[24];
    };

    /* 0x030 */ u8 field_0x30[0x40 - 0x30];
    /* WarpHole's ManagerTask stores 2 here and waits for it to be 0 (meaning unknown). */
    /* 0x040 */ s32 field_0x40;
    /* 0x044 */ u8 field_0x44[0x588 - 0x44];
    /* 0x588 */ void *field_0x588[0xA8];
    /* The indices of the parts that the segment queries visit, ended by -1 (read by the queries in
     * Game/fn_8001E858.cpp). */
    /* 0x828 */ s16 field_0x828[0xA8];
    /* WarpHole's ManagerTask also waits for it to be 0 (meaning unknown). */
    /* 0x978 */ u8 field_0x978;
    /* Cleared by fn_8003A52C; TStageInitalizeTask waits for it to be non-zero. */
    /* 0x979 */ u8 field_0x979;
};
CHECK_OFFSETOF(TBlockManage, field_0x40, 0x40);
CHECK_OFFSETOF(TBlockManage, field_0x828, 0x828);
CHECK_OFFSETOF(TBlockManage, field_0x978, 0x978);
CHECK_OFFSETOF(TBlockManage, field_0x979, 0x979);
CHECK_SIZEOF(TBlockManage::forBlockCheck, 0x34);

/* Four block managers in .data (placeholder name; other functions index it). WarpHole's
 * ManagerTask reads only the first. */
extern TBlockManage *lbl_8051CE88[4];

extern "C" {
/* Returns a new list of the blocks whose bounds contain position, or an empty pointer when the
 * manager does not exist or no block contains it. */
boost::shared_ptr<TBlockManage::forBlockCheck> fn_8003A154(const Fn8040Vector3 *position);
/* Returns true when fn_8003A4C0 is true for one of the list's blocks, and false when the manager
 * does not exist or the list has expired. Whether the original takes the weak pointer by
 * value or by const reference is not known; the code is the same. */
bool fn_80039EDC(boost::weak_ptr<TBlockManage::forBlockCheck> list);

/* Stores 1 in the byte at 0x38 and 0 in the byte at 0x979 of object (behaviour inferred from its
 * body; the original name is unknown). */
void fn_8003A52C(TBlockManage *object);

/* Returns whether a 16-bit value at 0x48 + 2 * index is non-zero: with mode 1 in the 0x150-byte
 * record of object that the word at 0x44 selects, with mode 0 in either of the first two records;
 * other modes return false (behaviour from its body; the original name is unknown, and the
 * parameter names and types are inferred). */
bool fn_8003AA30(TBlockManage *object, int index, int mode);

/* Stores value in the word at 0x2E8 + 4 * index of object (behaviour inferred from its body; the
 * original name is unknown, and the parameter types and the void result are inferred). The
 * BlockChange gadget passes its "BLOCK" values as index and 1 or 2 as value. */
void fn_8003AAB0(TBlockManage *object, int index, int value);

/* The handle of slot index in the table at lbl_80571484 (behaviour from its body: it copies the
 * slot's two halfwords). */
UnkHandle_80039ED4 fn_80021C80(int index);
/* The HandleUser that handle refers to (signature inferred from the callers). */
HandleUser *fn_80045A98(const UnkHandle_80039ED4 &handle);
}

#endif
