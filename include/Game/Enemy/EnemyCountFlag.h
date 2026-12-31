#ifndef GAME_ENEMY_ENEMYCOUNTFLAG_H
#define GAME_ENEMY_ENEMYCOUNTFLAG_H

/* What has happened to an enemy, for the counts of EnemyManager (names inferred). */
enum EnemyCountFlag {
    ENEMY_COUNT_DEAD = 1,
    ENEMY_COUNT_REVIVED = 2,
    ENEMY_COUNT_BY_PLAYER = 4 /* passed with ENEMY_COUNT_DEAD */
};

#endif
