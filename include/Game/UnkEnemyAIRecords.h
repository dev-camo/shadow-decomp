#ifndef GAME_UNKENEMYAIRECORDS_H
#define GAME_UNKENEMYAIRECORDS_H

/* Matching workaround: placeholders for two .bss records of EggPawnAI.cpp and GunRobotAI.cpp,
 * together with the shared AI states that both use. UnkEnemyBaseAIRecords.h describes such records.
 *
 * The records of UnkEnemyBaseAIRecords.h end at 0xC0, and that of ReturnHome's accessor, the first
 * state of EnemyWalkerAI.h, is at 0xCC in both files, so one more stands between them. Another one
 * stands behind the states of EnemyWalkerAI.h: the files' own first record is at 0x114. The E3
 * 2005 prototype (G9SJ8P) has one behind Caution's, the last of these states, as well (0x8049FAEC
 * in the egg pawn's file). The objects are in .sbss again, and nothing reads or writes the records,
 * so the classes are not known; they may be states that no enemy uses. The prototype has four
 * states of EnemyWalkerAI that no other known build names: FallAppear, WarpHide, Hide and Run (type
 * names at 0x8042A808, 0x8042A7E4, 0x8042A7C4 and 0x8042A7A4). Revisit when they are
 * identified. */

#include "Game/UnkEnemyBaseAIRecords.h"
#include "layout_check.h"

/* The size and alignment of a destructor record. */
typedef void *UnkEnemyAIRecord[3];
CHECK_SIZEOF(UnkEnemyAIRecord, 0xC);

static UnkEnemyAIRecord s_unkRecordBeforeWalkerAI;

#include "Game/EnemyWalkerAI.h"

static UnkEnemyAIRecord s_unkRecordBehindWalkerAI;

#endif
