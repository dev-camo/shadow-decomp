#ifndef GAME_UNKENEMYBASEAIRECORDS_H
#define GAME_UNKENEMYBASEAIRECORDS_H

/* Matching workaround: this header stands for the include list that the original's enemy files have
 * ahead of the AI states of EnemyBaseAI.h, and has a placeholder for one .bss record behind them.
 *
 * An accessor with a static object that has a destructor puts a 12-byte record, which registers the
 * destructor, into the .bss of every file that sees the accessor's body. A singleton's accessor
 * belongs to a template (Singleton.h) and does so only where a function calls it, also an unused
 * inline one. The object stands behind the file's own statics, or in .sbss when it has 8 bytes or
 * less. The linker keeps these copies only in files whose code addresses the section through its
 * start, here EggPawnAI.cpp and GunRobotAI.cpp (fn_8019D4D8) and BkWingLarge.cpp (its static
 * initializer).
 *
 * GunRobotAI.cpp has the record of Caution's accessor, the seventh state of EnemyBaseAI.h, at 0x6C,
 * so three records stand before the states. With the objects of three accessors the sections of all
 * three files get their original sizes: the enemy manager's (0x64 bytes), which Enemy's destructor
 * calls, that of the attack list's node pool (0x10) and the sound manager's (0x1C). The resource
 * manager's (0x18) would fit in place of the last one, but the files of five bosses have the
 * records of the node pool and the sound manager ahead of their own statics, too
 * (UnkSoundManagerUser.h). No code of the enemy files needs CharaColliAttack.h or
 * UnkSoundManagerUser.h at this place, so including them here is inferred.
 *
 * BkWingLarge.cpp has 18 records before its first own static (at 0xD8), one more than these three,
 * the twelve states of EnemyBaseAI.h and the two of FlyerCommonAI.h give. The object that belongs
 * to it is in .sbss, as the states' are. Nothing in the DOL reads or writes this record, so the
 * class is not known; it may be a state that no enemy uses. Revisit when it or the header behind
 * UnkSoundManagerUser.h is identified. */

#include "Game/Enemy.h"
#include "Game/CharaColliAttack.h"
#include "Game/UnkSoundManagerUser.h"

#include "Game/EnemyBaseAI.h"
#include "Game/TEnemyAIState.h"
#include "layout_check.h"

/* The size and alignment of a destructor record. */
typedef void *UnkEnemyAIRecord[3];
CHECK_SIZEOF(UnkEnemyAIRecord, 0xC);

static UnkEnemyAIRecord s_unkRecordBehindBaseAI;

#endif
