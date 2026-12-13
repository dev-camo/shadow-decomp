#ifndef GAME_BULLETMANAGERTASK_H
#define GAME_BULLETMANAGERTASK_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace Weapon {
namespace Bullet {
class BulletBase;
struct UnkBulletList_80058C60;
} // namespace Bullet
} // namespace Weapon

/* Bullet list manager returned by fn_800522A8 (placeholder name; original class name unknown).
 * Owns the BulletBase pointer list through boost::scoped_ptr. */
struct UnkManager_800522A8 {
    UnkManager_800522A8();
    ~UnkManager_800522A8();

    /* 0x00 */ boost::scoped_ptr<Weapon::Bullet::UnkBulletList_80058C60> m_impl;
};
CHECK_SIZEOF(UnkManager_800522A8, 0x4);

namespace Weapon {
namespace Bullet {

/* Weapon::Bullet::BulletManagerTask (class name from RTTI, task name "BulletManager"): updates all
 * active BulletBase instances each frame and destroys any remaining bullets when the task is
 * destroyed. */
class BulletManagerTask : public Task {
  public:
    BulletManagerTask(Task *parent);
    virtual ~BulletManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(Weapon::Bullet::BulletManagerTask, 0x28);

} // namespace Bullet
} // namespace Weapon

extern "C" {
/* Allocates and constructs a Weapon::Bullet::BulletManagerTask under parent (USA (GUPE8P)
 * 0x80058A04). */
Task *fn_80058A04(Task *parent);
/* Registers bullet in manager's active bullet list (USA (GUPE8P) 0x80058B80; requires manager
 * non-null). */
void fn_80058B80(UnkManager_800522A8 *manager, Weapon::Bullet::BulletBase *bullet);
/* Removes bullet from manager's active bullet list (USA (GUPE8P) 0x80058B5C; requires manager
 * non-null). */
void fn_80058B5C(UnkManager_800522A8 *manager, Weapon::Bullet::BulletBase *bullet);
/* Clears all active bullets via UnkBulletList_80058C60::Clear on manager's implementation (USA
 * (GUPE8P) 0x80058B38; requires manager non-null). */
void fn_80058B38(UnkManager_800522A8 *manager);
}

#endif
