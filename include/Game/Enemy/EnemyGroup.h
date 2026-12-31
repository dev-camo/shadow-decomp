#ifndef GAME_ENEMY_ENEMYGROUP_H
#define GAME_ENEMY_ENEMYGROUP_H

/* EnemyDeadByPlayerCommand calls this value "Group". AddRecoveryScore selects the GUN,
 * Eggman and Black Arms scores in that order. The base parameter interface returns -1,
 * which is not a valid index into the manager's counters.
 *
 * The type and names are inferred. The PS2 release (SLUS-21261) reads signed bytes for
 * the group table (0x3C2B6C), the command (0x4A1F30) and the mission (0x4ABAB8). */
enum EnemyGroup {
    ENEMY_GROUP_NONE = -1,
    ENEMY_GROUP_GUN = 0,
    ENEMY_GROUP_EGG = 1,
    ENEMY_GROUP_BK = 2
};

#endif
