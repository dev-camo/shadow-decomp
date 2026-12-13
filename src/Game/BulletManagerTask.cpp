/* Weapon::Bullet::BulletManagerTask and bullet list manager (USA (GUPE8P) 0x80058A04..0x800590F8;
 * file name inferred from the RTTI class name). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * Residual (NonMatching): all 32 functions (1,780 B code) and all 112 B data match 100% in all
 * three regions, but std::list<Weapon::Bullet::BulletBase *>::remove is emitted at the end of the
 * translation unit instead of immediately after UnkBulletList_80058C60::Remove because MSL <list>
 * currently defines list<T *, Allocator>::remove out of class without inline (and declares
 * __list_imp<void *>::remove without remove_if). */
#include <list>

#include "Game/BulletBase.h"
#include "Game/BulletManagerTask.h"
#include "Game/CharInfo.h"

namespace Weapon {
namespace Bullet {

/* Owns the active BulletBase pointer list (placeholder name; original type name unknown). */
struct UnkBulletList_80058C60 {
    UnkBulletList_80058C60();
    ~UnkBulletList_80058C60();
    void Add(BulletBase *bullet);
    void Remove(BulletBase *bullet);
    void Clear();
    void Update(float dt);

    /* 0x00 */ std::list<BulletBase *> m_bullets;
};
CHECK_SIZEOF(Weapon::Bullet::UnkBulletList_80058C60, 0xC);

UnkBulletList_80058C60::UnkBulletList_80058C60() {}

/* Matching workaround: auto_inline around this destructor keeps boost::checked_delete out of line
 * and emits this destructor at its definition (same as WeaponLockonMark.cpp / GiHPGaugeEnemy.cpp).
 * Revisit if a destructor called from checked_delete turns out to be inlined in the original. */
#pragma auto_inline on
UnkBulletList_80058C60::~UnkBulletList_80058C60() {}
#pragma auto_inline reset

void UnkBulletList_80058C60::Add(BulletBase *bullet) {
    m_bullets.push_back(bullet);
}

void UnkBulletList_80058C60::Remove(BulletBase *bullet) {
    m_bullets.remove(bullet);
}

/* Deletes every bullet in the list; ~BulletBase removes each bullet from m_bullets. */
void UnkBulletList_80058C60::Clear() {
    while (m_bullets.size() != 0) {
        delete m_bullets.front();
    }
}

/* Updates every active bullet. Uses the owner's time-step float at CharInfo::field_0x60 when
 * the owner has not expired (requires field_0x60 non-null), otherwise dt. Post-increments the
 * iterator before Update because bullets may delete themselves during Update. */
void UnkBulletList_80058C60::Update(float dt) {
    for (std::list<BulletBase *>::iterator it = m_bullets.begin(); it != m_bullets.end();) {
        BulletBase *bullet = *it++;
        float step = dt;
        if (!bullet->m_owner.expired()) {
            step = *bullet->m_owner.lock()->field_0x60;
        }
        bullet->Update(step);
    }
}

} // namespace Bullet
} // namespace Weapon

UnkManager_800522A8::UnkManager_800522A8() : m_impl(new Weapon::Bullet::UnkBulletList_80058C60()) {}

UnkManager_800522A8::~UnkManager_800522A8() {}

extern "C" void fn_80058B80(UnkManager_800522A8 *manager, Weapon::Bullet::BulletBase *bullet) {
    manager->m_impl->Add(bullet);
}

extern "C" void fn_80058B5C(UnkManager_800522A8 *manager, Weapon::Bullet::BulletBase *bullet) {
    manager->m_impl->Remove(bullet);
}

extern "C" void fn_80058B38(UnkManager_800522A8 *manager) {
    manager->m_impl->Clear();
}

namespace Weapon {
namespace Bullet {

BulletManagerTask::BulletManagerTask(Task *parent) : Task(parent) {
    m_name = "BulletManager";
    UnkManagerSingleton_800522A8::Instance();
}

BulletManagerTask::~BulletManagerTask() {
    UnkManagerSingleton_800522A8::Instance()->m_impl->Clear();
}

void BulletManagerTask::Update(float dt) {
    UnkManagerSingleton_800522A8::Instance()->m_impl->Update(dt);
}

} // namespace Bullet
} // namespace Weapon

extern "C" Task *fn_80058A04(Task *parent) {
    return new Weapon::Bullet::BulletManagerTask(parent);
}
