#ifndef GAME_STAGE_STATUS_BULLETCOUNT_H
#define GAME_STAGE_STATUS_BULLETCOUNT_H

#include "layout_check.h"

/* The bullets that a player has left (names inferred, see StageStatus.h). The stage status window
 * of the E3 2005 prototype (G9SJ8P) prints them as "Bullet:%3d", TGiCommandWindow with three digits
 * as well. */
class BulletCount {
  public:
    int Get() const;
    /* Adds amount, keeps the count between 0 and 999 and returns it. */
    int Add(int amount);
    void Set(int count);

    /* 0x0 */ int m_count;
};
CHECK_SIZEOF(BulletCount, 0x4);

#endif
