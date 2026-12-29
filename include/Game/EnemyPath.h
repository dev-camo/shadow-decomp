#ifndef GAME_ENEMYPATH_H
#define GAME_ENEMYPATH_H

#include "Game/PathCtrl.h"

/* The path that a flying enemy follows, one of the nine in "enemy/EnemyPath.one". The class has no
 * type information. Its name is inferred from that archive and fits the place of its file in the
 * link order, after EnemyParamCommon and before EnemyShield. The other names are inferred too. */
class EnemyPath {
  public:
    /* Leaves m_direction as it is: only Load sets it. */
    EnemyPath();
    /* Unloads the path. */
    ~EnemyPath();

    /* The points of the path with the number index, 0 to 8, which are in the files 2 to 10 of the
     * archive. The original does not check index. const is inferred: the function does not read the
     * object. */
    SonicteamUSA::System::PathPointList *GetPointList(int index) const;
    /* Loads the path with the number index in place of the current one. mirrored exchanges its left
     * and its right before it is moved to position and rotation. A path loaded with reversed runs
     * from its end to its start; the only caller passes 0. */
    void Load(const Vector3 *position, const Angle3 &rotation, int index, bool mirrored,
              int reversed);
    void Unload();
    /* Stores the place at distance from the beginning of the path in position and, when it is not
     * null, in rotation. Returns whether the path ends before that. Without a path it returns false
     * and stores nothing. */
    bool GetPose(float distance, Vector3 *position, Angle3 *rotation);

    /* 0x00 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x58 */ float m_length;
    /* 0x5C */ PathDirection m_direction;
    /* 0x60 */ Vector3 field_0x60; /* cleared by Load; nothing reads it */
};
CHECK_SIZEOF(EnemyPath, 0x6C);

#endif
