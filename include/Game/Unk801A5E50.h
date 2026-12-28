#ifndef GAME_UNK801A5E50_H
#define GAME_UNK801A5E50_H

#include "Game/EnemyReferer.h"
#include "Game/FlagHistory.h"
#include "Game/CharaColliManager.h"
#include "Game/Geometry.h"
#include "layout_check.h"

class Enemy;

/* Original class name unknown. The Enemy pointer is borrowed. */
class Unk801A5E50 : public EnemyReferer {
  public:
    Unk801A5E50();
    void fn_801A5DF0(Enemy *enemy);
    void fn_801A5EA8(const Vector3 &position);
    bool fn_801A5758() const;
    const Vector3 &fn_801A5CB4() const;

    /* 0x04 */ UnkSphere_80021C04 m_sphere;
    /* 0x14 */ Vector3 field_0x14;
    /* 0x20 */ FlagHistory field_0x20;
};
CHECK_OFFSETOF(Unk801A5E50, m_enemy, 0x0);
CHECK_SIZEOF(Unk801A5E50, 0x24);

#endif
