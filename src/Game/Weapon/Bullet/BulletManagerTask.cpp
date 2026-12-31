/* The bullet manager and the task that updates it. File name inferred from the class
 * Weapon::Bullet::BulletManagerTask (RTTI). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include <list>

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Weapon/Bullet/BulletManagerTask.h"
#include "Game/Common/CharInfo.h"

namespace Weapon {
namespace Bullet {

/* What the manager consists of (class name inferred). */
class BulletManager::Impl {
  public:
    Impl();
    ~Impl();
    void Add(BulletBase *bullet);
    void Remove(BulletBase *bullet);
    void Clear();
    void Update(float dt);

    /* 0x00 */ std::list<BulletBase *> m_bullets;
};
CHECK_SIZEOF(BulletManager::Impl, 0xC);

BulletManager::Impl::Impl() {}

BulletManager::Impl::~Impl() {}

void BulletManager::Impl::Add(BulletBase *bullet) {
    m_bullets.push_back(bullet);
}

void BulletManager::Impl::Remove(BulletBase *bullet) {
    m_bullets.remove(bullet);
}

/* Deletes every bullet in the list; ~BulletBase removes each bullet from m_bullets. */
void BulletManager::Impl::Clear() {
    while (m_bullets.size() != 0) {
        delete m_bullets.front();
    }
}

/* Updates every active bullet. Uses the time of the owner's CharInfo::m_frameTime, which must not
 * be null, when the owner has not expired, otherwise dt. Post-increments the iterator before Update
 * because bullets may delete themselves during Update. */
void BulletManager::Impl::Update(float dt) {
    for (std::list<BulletBase *>::iterator it = m_bullets.begin(); it != m_bullets.end();) {
        BulletBase *bullet = *it++;
        float step = dt;
        if (!bullet->m_owner.expired()) {
            step = bullet->m_owner.lock()->GetFrameTime()->time;
        }
        bullet->Update(step);
    }
}

BulletManager::BulletManager() : m_impl(new Impl()) {}

BulletManager::~BulletManager() {}

void BulletManager::Add(BulletBase *bullet) {
    m_impl->Add(bullet);
}

void BulletManager::Remove(BulletBase *bullet) {
    m_impl->Remove(bullet);
}

void BulletManager::Clear() {
    m_impl->Clear();
}

BulletManagerTask::BulletManagerTask(Task *parent) : Task(parent) {
    m_name = "BulletManager";
    BulletManagerSingleton::Instance();
}

BulletManagerTask::~BulletManagerTask() {
    BulletManagerSingleton::Instance()->m_impl->Clear();
}

void BulletManagerTask::Update(float dt) {
    BulletManagerSingleton::Instance()->m_impl->Update(dt);
}

Task *CreateBulletManagerTask(Task *parent) {
    return new BulletManagerTask(parent);
}

} // namespace Bullet
} // namespace Weapon
