#ifndef GAME_MOTION_MOTIONSEQUENCE_H
#define GAME_MOTION_MOTIONSEQUENCE_H

#include "layout_check.h"

/* The tables that a MotionSequenceModule plays, those of the enemies and of the vine. All names
 * here are inferred from the functions of that class, and "sequence" is the word in its name. */

/* The bits of MotionSequenceEntry::loopFlags. MOTION_LOOP plays the motion again and again until
 * another sequence is selected, MOTION_LOOP_IN_AIR until the enemy is no longer in the air. With
 * MOTION_LOOP_RANDOM, which no table has, a MOTION_LOOP ends at random after three or more
 * rounds. */
enum MotionLoop {
    MOTION_ONCE = 0x0,
    MOTION_LOOP = 0x1,
    MOTION_LOOP_IN_AIR = 0x2,
    MOTION_LOOP_RANDOM = 0x4
};

/* What follows the last motion of a sequence when MotionSequence::next is not the index of a
 * sequence. */
enum NextMotionSequence {
    NEXT_SEQUENCE_NONE = -1,   /* nothing: the last motion stays at its end */
    NEXT_SEQUENCE_SAME = -2,   /* the same sequence once more; no table has it */
    NEXT_SEQUENCE_DEFAULT = -3 /* the default one */
};

/* One motion of a sequence. */
struct MotionSequenceEntry {
    /* The number of the motion in the object's .MTP file, from 1. A number below 0 stands for the
     * first motion of the default sequence. */
    /* 0x00 */ short motion;
    /* 0x02 */ short startFrame;        /* -1: the motion's first frame */
    /* 0x04 */ short endFrame;          /* -1: its last one */
    /* 0x06 */ signed char blendFrames; /* for the blend from the last motion; 0: no blend */
    /* 0x07 */ signed char loopFlags;   /* MotionLoop */
};
CHECK_SIZEOF(MotionSequenceEntry, 0x8);

/* Motions that play one after the other. */
struct MotionSequence {
    /* 0x00 */ const MotionSequenceEntry *entries;
    /* 0x04 */ signed char count;
    /* 0x05 */ signed char next; /* an index, or a NextMotionSequence */
};
CHECK_SIZEOF(MotionSequence, 0x8);

struct MotionSequenceTable {
    /* 0x00 */ const MotionSequence *sequences;
    /* 0x04 */ signed char count;
};
CHECK_SIZEOF(MotionSequenceTable, 0x8);

#endif
