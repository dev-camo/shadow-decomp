#ifndef GAME_WEAPON_BULLET_BULLETMANAGERTASK_H
#define GAME_WEAPON_BULLET_BULLETMANAGERTASK_H

#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace Weapon {
namespace Bullet {

class BulletBase;

/* The bullets of the stage. Every bullet enters itself in the constructors of BulletBase and takes
 * itself out in the destructor. The class name is inferred from BulletManagerTask, the method names
 * from the code. */
class BulletManager {
  public:
    BulletManager();
    ~BulletManager();

    void Add(BulletBase *bullet);
    void Remove(BulletBase *bullet);
    /* Deletes all bullets. */
    void Clear();

    class Impl;
    /* 0x00 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(Weapon::Bullet::BulletManager, 0x4);

/* Weapon::Bullet::BulletManagerTask (class name from RTTI, task name "BulletManager"): updates the
 * bullets every frame. Its destructor deletes those that are left. */
class BulletManagerTask : public Task {
  public:
    BulletManagerTask(Task *parent);
    virtual ~BulletManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(Weapon::Bullet::BulletManagerTask, 0x28);

/* Creates the task under parent (name inferred). */
Task *CreateBulletManagerTask(Task *parent);

} // namespace Bullet
} // namespace Weapon

/* The one bullet manager (typedef name inferred). */
typedef Sonicteam::System::Singleton<
    Weapon::Bullet::BulletManager, Sonicteam::System::CreateStatic<Weapon::Bullet::BulletManager> >
    BulletManagerSingleton;

#endif
