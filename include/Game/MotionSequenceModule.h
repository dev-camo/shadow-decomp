#ifndef GAME_MOTIONSEQUENCEMODULE_H
#define GAME_MOTIONSEQUENCEMODULE_H

#include "Game/UnkEnemyParaData_8017B8E4.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct _stMtnPlayWork;

/* MotionSequenceModule (class name from RTTI, with no bases): plays the motions of a sequence
 * table (an UnkEnemyParaData_8017B8E4) on a motion control. A group of the table lists the motions
 * to play one after the other; fn_800C9554 marks an entry whose motion has ended and fn_800C9178
 * then moves on to the next entry (behaviour inferred). EnemyMotionSequenceModule derives from it
 * (its RTTI base list at 0x8053ACD0), and its destructor at 0x8018EAA4 has this destructor
 * expanded inline.
 *
 * The members declared without a body are defined at 0x800C9178-0x800C9690 (USA; see
 * MotionSequenceModule.cpp); the kept copies of the inline fn_800C9484, fn_800C9528 and
 * fn_800C954C are there too. The virtual functions are inline, so the vtable and the type record
 * are emitted by each file that needs them (the kept ones are in the FIRE_VINE file's data, and so
 * is the constructor's only copy, behind Vine::SetupSequences). Member names are placeholders
 * unless a comment says otherwise. */
class MotionSequenceModule {
  public:
    /* The original keeps this constructor as a call (USA (GUPE8P) 0x8014F058 and 0x8014F0E8): it
     * calls another inline function, Clear. The PS2 release (SLUS-21261) has the two apart: Clear
     * is at 0x327750, and Vine::SetupSequences calls it and then sets field_0x1D itself. */
    MotionSequenceModule() {
        Clear();
        field_0x1D = 1;
    }
    virtual ~MotionSequenceModule() {}
    /* Returns false (0x800C954C); fn_800C9178 calls it while the group loops (purpose unknown). */
    virtual bool fn_800C954C() {
        return false;
    }
    /* Selects the group whose index is field_0x24 (0x800C9528). */
    virtual bool fn_800C9528() {
        return fn_800C9484(field_0x24);
    }

    /* Advances the sequence on motion by dt, moving on to the next entry when fn_800C9554 has
     * marked the current one. When it starts an entry, it passes the low 16 bits of motionBase - 1
     * plus the resolved motion number to stMtnRequestSingleMotion: the entry's motion number or,
     * when that is negative, that of the first entry of the table's group field_0x24 (behaviour
     * inferred). */
    void fn_800C9178(_stMtnPlayWork *motion, int motionBase, float dt);
    /* When motion is not null, records in field_0x1B whether stMtnControlWorkFlag(motion, 0, flag,
     * ST_MTN_FLAG_CTRL_READ) reports flag 3 set and flag 5 clear. When it does, a looping entry
     * counts the loop in field_0x30; otherwise m_finished is set when the entry is the group's
     * last, and the entry is marked (field_0x1C) for fn_800C9178 to advance; it does not advance
     * the entry itself (behaviour inferred). */
    void fn_800C9554(_stMtnPlayWork *motion);
    /* When group and its entries pointer are not null, makes group the current group and returns
     * true; a zero count is not rejected. Otherwise returns false. Either way it restarts the
     * entry state (no current motion, entry index 0) (behaviour inferred). */
    bool fn_800C961C(const UnkEnemyParaGroup_800C961C *group);
    /* Set m_data and field_0x24 (names inferred). The PS2 release (SLUS-21261) has them as
     * functions of their own (0x3C4A40 and 0x3C4A30), which EnemyMotionSequenceModule::fn_801A9214
     * calls. */
    void SetData(const UnkEnemyParaData_8017B8E4 *data) {
        m_data = data;
    }
    void SetField0x24(s32 value) {
        field_0x24 = value;
    }
    /* When the table is not null and index is below its group count (a signed compare; a negative
     * index is not rejected), records index in m_groupIndex, passes the table's group index to
     * fn_800C961C and returns its result; otherwise returns false and changes nothing (behaviour
     * inferred). Inline: Vine.cpp and EnemyStatusCommon::fn_8017B61C (0x8017B61C) expand it with
     * a call to fn_800C961C, while the kept copy at 0x800C9484 (USA) has fn_800C961C expanded in
     * it. The weak copy of fn_800C9528 that Vine.cpp's object has expands it too (0x60 bytes),
     * where the kept copy (0x24 bytes) calls it. */
    bool fn_800C9484(int index) {
        bool selected = false;
        if (m_data != 0 && index < m_data->count) {
            m_groupIndex = index;
            selected = fn_800C961C(&m_data->groups[index]);
        }
        return selected;
    }

    /* Whether the last entry of the group has ended. Matching workaround: an inferred inline member
     * (name inferred), of which no copy is known. Vine::IsSequenceFinished, 9 instructions long,
     * stays a call in the file that defines it (USA (GUPE8P) 0x8014F204, for example), which the
     * compiler does only to a function that contains a call that could be expanded as well. Revisit
     * when a release with a copy turns up. */
    bool IsFinished() const {
        return m_finished;
    }

    /* Resets every member but field_0x1D: no table, no group, no motion (name inferred). The game
     * expands it everywhere; the PS2 release (SLUS-21261) has a copy (0x327750). */
    void Clear() {
        m_data = 0;
        m_group = 0;
        m_previousGroup = 0;
        field_0x10 = -3;
        m_motion = -1;
        field_0x18 = 0;
        m_loop = 0;
        m_finished = false;
        field_0x1B = 0;
        field_0x1C = 0;
        field_0x1E = 0;
        m_groupIndex = 0;
        field_0x24 = 0;
        m_entryCount = 0;
        m_entryIndex = 0;
        field_0x30 = 0;
        field_0x34 = 0.0f;
        field_0x38 = 0.0f;
    }

    /* 0x04 */ const UnkEnemyParaData_8017B8E4 *m_data;
    /* 0x08 */ const UnkEnemyParaGroup_800C961C *m_group;
    /* 0x0C */ const UnkEnemyParaGroup_800C961C *m_previousGroup;
    /* The group's byte at 0x5; selects what follows the group's last entry (inferred). */
    /* 0x10 */ s32 field_0x10;
    /* 0x14 */ s32 m_motion; /* the current entry's motion number, or -1 */
    /* 0x18 */ u8 field_0x18;
    /* 0x19 */ u8 m_loop;       /* set while the current entry loops (inferred) */
    /* 0x1A */ bool m_finished; /* set once the last entry of the group has ended (inferred) */
    /* 0x1B */ u8 field_0x1B;
    /* 0x1C */ u8 field_0x1C;
    /* 0x1D */ u8 field_0x1D;
    /* 0x1E */ u8 field_0x1E;
    /* 0x20 */ s32 m_groupIndex;
    /* 0x24 */ s32 field_0x24;
    /* 0x28 */ s32 m_entryCount;
    /* 0x2C */ s32 m_entryIndex;
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
};
CHECK_SIZEOF(MotionSequenceModule, 0x3C);

#endif
