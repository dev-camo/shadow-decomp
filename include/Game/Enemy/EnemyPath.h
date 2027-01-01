#ifndef GAME_ENEMY_ENEMYPATH_H
#define GAME_ENEMY_ENEMYPATH_H

#include "Game/Path/PathCtrl.h"

/* The path that a flying enemy follows, one of the nine in "enemy/EnemyPath.one". The class has no
 * type information. Its name is inferred from that archive and fits the place of its file in the
 * link order, after EnemyParamCommon and before EnemyShield. The other names are inferred too. */
class EnemyPath {
  public:
    /* The nine paths in enemy/EnemyPath.one (type and enumerator names inferred). An enum with
     * values 0 to 8: the PS2 release (SLUS-21261) passes it as an unsigned byte in
     * FlyerCommonBase::ApplySetData (lbu at 0x422724) and masks it to 8 bits in GetPointList
     * (andi 0xff at 0x4245FC), while GameCube passes and indexes it as a 32-bit word without
     * masking. */
    enum PathId {
        PATH_0 = 0,
        PATH_1 = 1,
        PATH_2 = 2,
        PATH_3 = 3,
        PATH_4 = 4,
        PATH_5 = 5,
        PATH_6 = 6,
        PATH_7 = 7,
        PATH_8 = 8
    };

    /* Leaves m_direction as it is: only Load sets it. */
    EnemyPath();
    /* Unloads the path. */
    ~EnemyPath();

    /* The points of the path with the number index, 0 to 8 (the files of EnemyPathFile). The
     * original does not check index. const is inferred: the function does not read the object. */
    SonicteamUSA::System::PathPointList *GetPointList(PathId index) const;
    /* Loads the path with the number index in place of the current one. mirrored exchanges its left
     * and its right before it is moved to position and rotation. A path loaded with reversed runs
     * from its end to its start; the only caller passes 0. */
    void Load(const Vector3 *position, const Angle3 &rotation, PathId index, bool mirrored,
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
CHECK_SIZEOF_GC(EnemyPath, 0x6C);

#endif
