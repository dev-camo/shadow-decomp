#ifndef GAME_UNKBULLETMODEL_8005930C_H
#define GAME_UNKBULLETMODEL_8005930C_H

#include "layout_check.h"

struct RpClump;
struct RwFrame;
namespace Weapon {
namespace Bullet {
class BulletPosition;
} // namespace Bullet
} // namespace Weapon

/* RenderWare clump/frame wrapper used by bullets (placeholder name; original class name unknown).
 * Clones the clump returned by UnkResourceManager_800122D4::GetData(resourceKey, resourceIndex),
 * caches its root frame, registers the clump in the world chosen by fn_80169350(fn_80169364), and
 * removes and destroys the clump on destruction.
 *
 * Unchecked contract: UnkResourceManager_800122D4::Instance() must be non-null during
 * construction; when GetData returns a non-null clump, RpClumpClone must return a non-null clump
 * whose world index is in range for the land manager's 15-entry world table. */
class UnkBulletModel_8005930C {
  public:
    UnkBulletModel_8005930C(int resourceKey, int resourceIndex);
    ~UnkBulletModel_8005930C();

    /* Updates m_frame->modelling from motion's position, Y rotation, and X rotation (name
     * inferred). Does nothing when m_frame is null. */
    void UpdateTransform(const Weapon::Bullet::BulletPosition &motion);

  private:
    /* 0x00 */ RpClump *m_clump;
    /* 0x04 */ RwFrame *m_frame;
};
CHECK_SIZEOF(UnkBulletModel_8005930C, 0x8);

#endif
