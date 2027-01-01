#ifndef GAME_SYSTEM_BLOCKMANAGE_H
#define GAME_SYSTEM_BLOCKMANAGE_H

#include "Game/System/HandleUser.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <rw/rwcore.h>
#include "layout_check.h"

/* Defined in LandManager.h. */
struct BlockPart;

/* A block of a stage's land and the box in which it is loaded (the names of the record and its
 * members are inferred). The PS2 release (SLUS-21261) reads min and max at the same offsets
 * (0x45D8C4 and 0x45D8CC), while its Vector3 takes 16 bytes, so the file has plain floats here. */
struct BlockRecord {
    /* 0x00 */ s32 block;
    /* 0x04 */ RwV3d min;
    /* 0x10 */ RwV3d max;
    /* 0x1C */ u32 field_0x1C; /* nothing reads it */
};
CHECK_SIZEOF(BlockRecord, 0x20);

/* The table of a stage's blocks, the .BDT file in the stage's data archive (the names of the record
 * and its members are inferred). */
struct BlockFile {
    /* 0x00 */ char
        name[0x40]; /* such as "stg8900"; the names of the blocks' files begin with it */
    /* 0x40 */ s32 count;
    /* 0x44 */ BlockRecord records[1];
};
CHECK_OFFSETOF(BlockFile, records, 0x44);

/* TBlockManage (class name from RTTI) keeps the blocks loaded whose boxes contain a position. The
 * position is the camera's, or one that SetPosition has set. The names of its functions, except
 * Update, and of its members are inferred. */
class TBlockManage : public Task, public HandleUser {
  public:
    /* The number of blocks that the manager has room for. SetBlockFile limits the number of records
     * to it; nothing checks the numbers of the blocks. */
    enum { BLOCK_MAX = 0xA8 };
    /* The number of blocks that a forBlockCheck has room for. The North American Xbox release says
     * that this number has to be made bigger when a position is in too many blocks (0x12CD0). */
    enum { MAX_COLLISIONCHECK_BLOCK = 24 };

    /* A request for a block (names inferred). It is an enumeration: the PS2 release (SLUS-21261)
     * stores it in one byte (0x45E120). */
    enum Request {
        REQUEST_NONE,   /* the block's box decides */
        REQUEST_INSIDE, /* the block counts as one that contains the position */
        REQUEST_OUTSIDE /* it does not */
    };

    /* What IsInside looks at (names inferred). An enumeration: the PS2 release reads the argument
     * as one byte (0x45E070). */
    enum InsideQuery {
        INSIDE_ANY_ROW,    /* both rows of m_inside */
        INSIDE_CURRENT_ROW /* the current one */
    };

    /* The blocks whose boxes contain a position (class name from the type names of its
     * boost::shared_ptr; member names inferred). */
    class forBlockCheck {
      public:
        /* 0x00 */ s32 m_count;
        /* 0x04 */ s16 m_blocks[MAX_COLLISIONCHECK_BLOCK];
    };

    /* Stores the manager in slot, which has to be 0 to 3, and loads the table at path. */
    TBlockManage(Task *parent, int slot, const char *path, const Vector3 *position);
    virtual ~TBlockManage();
    virtual void Update(float dt);

    /* Unloads the table, then loads the one at path and returns whether that worked. With a null
     * path it returns true without loading one. */
    bool Load(const char *path);
    /* Takes file, whose memory Unload frees, as the table: swaps its words to the CPU's byte order
     * and loads the textures that the blocks share, "<name>/<name>_texCM.one". Returns false when
     * file is null. */
    bool SetBlockFile(BlockFile *file);
    /* Frees the table and everything that the LandManager has loaded and clears the members from
     * m_currentRow on, except m_loading. */
    void Unload();
    /* Sets the request for block, which counts for the next update. */
    void RequestBlock(int block, Request request);
    /* Whether block contains the position, in the current row or in either of the two. block is
     * s32, unlike the int of the functions around it: for an int UpdateParts, which expands this
     * function, would convert the index once more than the original does. */
    bool IsInside(s32 block, InsideQuery query);
    /* Finds the blocks that contain the position. When they are others than before, or after
     * ForceUpdate, they go into the other row, which is the current one then. */
    void UpdateInside();
    /* Has the LandManager load the blocks of both rows and free those that are in neither. A block
     * that the position has left therefore stays loaded until the blocks change once more. */
    void UpdateParts();
    /* Whether position, or the camera when position is null, is in the box from min (included) to
     * max (excluded). */
    bool IsInsideBox(const RwV3d *min, const RwV3d *max, const Vector3 *position) const;
    /* Returns the loaded or loading part of block, or null. */
    BlockPart *GetPart(int block);
    /* Sets the position that decides which blocks are loaded. The manager keeps the pointer; null
     * stands for the camera. */
    void SetPosition(const Vector3 *position);
    /* Makes the next update switch the rows even when the blocks stay the same. */
    void ForceUpdate();
    /* Whether the part of block is loaded, or still loading. */
    bool IsLoaded(int block);
    bool IsLoading(int block);
    /* Whether the manager still counts as loading: a block of the current row is loading, or the
     * wait of m_waitFrames is not over. Matching workaround: an inferred inline member (name
     * inferred). In StageAction::GoalAction::Update the PS2 release (SLUS-21261) makes a bool of
     * the result before it tests it (0x4CFA88), as for the result of a function. Revisit when a
     * release with a copy turns up. */
    bool IsLoading() const {
        return m_loading | (m_waitFrames != 0);
    }
    /* Stores in *blocks a new array (AllocateMemory) of the blocks whose boxes contain position, in
     * increasing order, and returns their number; stores null and returns 0 when there are none.
     * Requires a table. Const, and with it IsInsideBox: the original reads m_file once in front of
     * the loop that calls IsInsideBox (USA (GUPE8P) 0x8003A3B8), which the compiler does only when
     * it reads the member through a pointer to const. */
    s32 FindBlocks(s16 **blocks, const Vector3 *position) const;

    /* The four functions that follow use the managers in the slots. That they are static members is
     * inferred. */
    /* Returns the blocks of slot 0's manager that contain position, or an empty pointer when there
     * is no manager or no block. */
    static boost::shared_ptr<forBlockCheck> CreateBlockCheck(const Vector3 *position);
    /* Whether one of check's blocks is still loading; false when check has expired or slot 0 has no
     * manager. The North American Xbox release passes check by value (0x12DF0). */
    static bool IsCheckLoading(boost::weak_ptr<forBlockCheck> check);
    /* Sets the handles of all slots to zero. */
    static void ClearHandles();
    /* The handle of the manager in slot. The function is inline: its only copy (USA (GUPE8P)
     * 0x80021C80) stands in CollisionManager.cpp among those of other inline functions. */
    static Handle GetSlotHandle(int slot) {
        return s_handles[slot];
    }

    static const char *s_name;
    /* The managers by slot, or null, and their handles. The game creates one only for slot 0. */
    static TBlockManage *s_instances[4];
    static Handle s_handles[4];

    /* 0x030 */ s32 m_slot;
    /* 0x034 */ BlockFile *m_file;
    /* 0x038 */ bool m_forceUpdate; /* set by ForceUpdate for one update */
    /* 0x03C */ const Vector3 *m_position;
    /* The number of updates for which the manager still counts as loading. A warp hole and the end
     * of an event store 2 here. IsLoading tests this and m_loading together, with a bitwise or: the
     * PS2 and the North American Xbox release have it as well (0x2F9728 and 0x16F80A in
     * TStageInitalizeTask's test, for example). */
    /* 0x040 */ s32 m_waitFrames;
    /* The row of m_inside that UpdateInside wrote last. */
    /* 0x044 */ s32 m_currentRow;
    /* Two rows with a flag for each block that contains the position. */
    /* 0x048 */ s16 m_inside[2][BLOCK_MAX];
    /* 0x2E8 */ Request m_requests[BLOCK_MAX]; /* by block; cleared after each update */
    /* 0x588 */ BlockPart *m_parts[BLOCK_MAX]; /* by block */
    /* The blocks that are loaded, ended by -1; the collision queries go through them. */
    /* 0x828 */ s16 m_loadedBlocks[BLOCK_MAX];
    /* 0x978 */ bool m_loading; /* whether a block of the current row is still loading */
    /* Set once every block of the current row was loaded; ForceUpdate and Unload clear it. */
    /* 0x979 */ bool m_loaded;
};
CHECK_OFFSETOF(TBlockManage, m_slot, 0x30);
CHECK_OFFSETOF(TBlockManage, m_waitFrames, 0x40);
CHECK_OFFSETOF(TBlockManage, m_requests, 0x2E8);
CHECK_OFFSETOF_GC(TBlockManage, m_loadedBlocks, 0x828);
CHECK_OFFSETOF_GC(TBlockManage, m_loading, 0x978);
CHECK_OFFSETOF_GC(TBlockManage, m_loaded, 0x979);
CHECK_SIZEOF_GC(TBlockManage, 0x980);
CHECK_SIZEOF_PS2(TBlockManage, 0x788);
CHECK_SIZEOF(TBlockManage::forBlockCheck, 0x34);

#endif
