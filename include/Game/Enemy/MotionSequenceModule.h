#ifndef GAME_ENEMY_MOTIONSEQUENCEMODULE_H
#define GAME_ENEMY_MOTIONSEQUENCEMODULE_H

#include "Game/Motion/MotionSequence.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct _stMtnPlayWork;

/* MotionSequenceModule (class name from RTTI, with no bases): plays the sequences of a
 * MotionSequenceTable on a motion control. Its owner calls two functions in every frame:
 * CheckMotionEnd looks whether the current motion has ended, and Update goes on to the next entry
 * or sequence. EnemyMotionSequenceModule derives from the class (its RTTI base list at 0x8053ACD0),
 * and its destructor at 0x8018EAA4 has this destructor expanded inline.
 *
 * The members declared without a body are defined at 0x800C9178-0x800C9690 (USA; see
 * MotionSequenceModule.cpp); the kept copies of the inline SelectSequence, SelectDefaultSequence
 * and IsLoopFinished are there too. The virtual functions are inline, so the vtable and the type
 * record are emitted by each file that needs them (the kept ones are in Vine.cpp's data, and so is
 * the constructor's only copy, behind Vine::SetupSequences). The names of the members are inferred
 * from what they do. */
class MotionSequenceModule {
  public:
    /* The original keeps this constructor as a call (USA (GUPE8P) 0x8014F058 and 0x8014F0E8): it
     * calls another inline function, Clear. The PS2 release (SLUS-21261) has the two apart: Clear
     * is at 0x327750, and Vine::SetupSequences calls it and then sets m_firstUpdate itself. */
    MotionSequenceModule() {
        Clear();
        m_firstUpdate = true;
    }
    virtual ~MotionSequenceModule() {}
    /* Whether the loop of the current entry ends now (0x800C954C). Update asks in every frame while
     * an entry loops. Here a loop goes on until another sequence is selected. */
    virtual bool IsLoopFinished() {
        return false;
    }
    /* Selects the sequence that follows one with NEXT_SEQUENCE_DEFAULT (0x800C9528). */
    virtual bool SelectDefaultSequence() {
        return SelectSequence(m_defaultSequence);
    }

    /* Moves the sequence on by dt. When the current motion has ended, or its loop has, starts the
     * next entry or, after the last one, what MotionSequence::next says. The new motion is blended
     * from the last one over the entry's blendFrames, except in the first Update. motionBase is the
     * id of the first motion of the object's file. */
    void Update(_stMtnPlayWork *motion, unsigned int motionBase, float dt);
    /* Sets m_motionEnded: whether the motion has reached the end that it plays to, with no blend
     * under way. An entry that loops then counts the round in m_loopCount; any other is over, and
     * with the last one the sequence is finished. Does nothing when motion is null. */
    void CheckMotionEnd(_stMtnPlayWork *motion);
    /* Makes sequence the current one, for the next Update to start, and returns true. Without a
     * sequence or its entries it returns false and keeps the current one. Either way the index and
     * the times begin again. */
    bool SetSequence(const MotionSequence *sequence);
    /* The PS2 release (SLUS-21261) has these two as functions of their own (0x3C4A40 and 0x3C4A30),
     * which EnemyMotionSequenceModule::Initialize calls. */
    void SetTable(const MotionSequenceTable *table) {
        m_table = table;
    }
    void SetDefaultSequence(s32 index) {
        m_defaultSequence = index;
    }
    /* Selects the sequence index of the table with SetSequence and returns its result. Without a
     * table, or with an index past its end, it returns false and changes nothing; a negative index
     * is not rejected. Inline: Vine.cpp and EnemyStatusCommon::SetMotion (0x8017B61C) expand it
     * with a call to SetSequence, while the kept copy at 0x800C9484 (USA) has SetSequence expanded
     * in it. The weak copy of SelectDefaultSequence that Vine.cpp's object has expands it too (0x60
     * bytes), where the kept copy (0x24 bytes) calls it. */
    bool SelectSequence(int index) {
        bool selected = false;
        if (m_table && index < m_table->count) {
            m_sequenceIndex = index;
            selected = SetSequence(&m_table->sequences[index]);
        }
        return selected;
    }

    /* Whether the last entry of the sequence has ended. Matching workaround: an inferred inline
     * member (name inferred), of which no copy is known. Vine::IsSequenceFinished, 9 instructions
     * long, stays a call in the file that defines it (USA (GUPE8P) 0x8014F204, for example), which
     * the compiler does only to a function that contains a call that could be expanded as well.
     * Revisit when a release with a copy turns up. */
    bool IsFinished() const {
        return m_finished;
    }

    /* Resets every member but m_firstUpdate: no table, no sequence, no motion (name inferred). The
     * game expands it everywhere; the PS2 release (SLUS-21261) has a copy (0x327750). */
    void Clear() {
        m_table = 0;
        m_sequence = 0;
        m_previousSequence = 0;
        m_next = NEXT_SEQUENCE_DEFAULT;
        m_motion = -1;
        m_sequenceChanged = false;
        m_loop = false;
        m_finished = false;
        m_motionEnded = false;
        m_entryFinished = false;
        m_loopFinished = false;
        m_sequenceIndex = 0;
        m_defaultSequence = 0;
        m_entryCount = 0;
        m_entryIndex = 0;
        m_loopCount = 0;
        m_sequenceTime = 0.0f;
        m_entryTime = 0.0f;
    }

    /* 0x04 */ const MotionSequenceTable *m_table;
    /* 0x08 */ const MotionSequence *m_sequence;
    /* 0x0C */ const MotionSequence *m_previousSequence; /* nothing reads it */
    /* 0x10 */ s32 m_next;             /* MotionSequence::next of the current sequence */
    /* 0x14 */ s32 m_motion;           /* the motion number of the current entry, or -1 */
    /* 0x18 */ bool m_sequenceChanged; /* the next Update starts m_sequence */
    /* 0x19 */ bool m_loop;            /* the current entry loops */
    /* 0x1A */ bool m_finished;        /* the last entry of the sequence has ended */
    /* 0x1B */ bool m_motionEnded;     /* set again on every round of a loop */
    /* 0x1C */ bool m_entryFinished;   /* the next Update goes on to the next entry */
    /* 0x1D */ bool m_firstUpdate;     /* until the end of the first Update */
    /* 0x1E */ bool m_loopFinished;    /* what IsLoopFinished returned in the last Update */
    /* 0x20 */ s32 m_sequenceIndex;
    /* 0x24 */ s32 m_defaultSequence; /* an index */
    /* 0x28 */ s32 m_entryCount;      /* nothing reads it */
    /* 0x2C */ s32 m_entryIndex;
    /* 0x30 */ s32 m_loopCount;      /* the rounds of the current entry */
    /* 0x34 */ float m_sequenceTime; /* since the sequence was selected; nothing reads it */
    /* 0x38 */ float m_entryTime;    /* since the entry started; nothing reads it */
};
CHECK_SIZEOF(MotionSequenceModule, 0x3C);

#endif
