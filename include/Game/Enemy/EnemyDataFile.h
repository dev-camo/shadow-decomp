#ifndef GAME_ENEMY_ENEMYDATAFILE_H
#define GAME_ENEMY_ENEMYDATAFILE_H

#include "Game/Enemy/EnemyKind.h"

/* The four columns of g_enemyFileNames, in the order of EnemyParamCommon's queries.
 * The source filename, type and symbol names are inferred. */
enum EnemyFileType {
    ENEMY_FILE_ARCHIVE, /* .one */
    ENEMY_FILE_MODEL,   /* .DFF */
    ENEMY_FILE_BONE,    /* .BON */
    ENEMY_FILE_MOTION   /* .MTP */
};

extern const char *const g_enemyFileNames[15][4];

/* Matching workaround: the four queries call Enemy::GetKind before reading the table.
 * Passing the kind to this inferred inline function keeps those calls. Direct indexing
 * inlines GetKind in all four. Revisit if a copy of the file lookup turns up. */
inline const char *GetEnemyFileName(EnemyKind kind, EnemyFileType type) {
    return g_enemyFileNames[kind][type];
}

/* Index of the .CCL in the enemy's archive, or -1 when there is none. */
int GetEnemyCollisionDataIndex(EnemyKind kind);

#endif
