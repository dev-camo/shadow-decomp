#ifndef GAME_WEAPON_BULLET_BULLETMODEL_H
#define GAME_WEAPON_BULLET_BULLETMODEL_H

#include "layout_check.h"

struct RpClump;
struct RwFrame;

namespace Weapon {
namespace Bullet {

class BulletPosition;

/* The model of a homing bullet (class name inferred from the file name, see BulletModel.cpp).
 * Clones the clump returned by ResourceManager::GetData(resourceKey, resourceIndex), caches its
 * root frame, puts the clump in the world that its model asks for (GetClumpWorldParm), and removes
 * and destroys the clump on destruction.
 *
 * Unchecked contract: ResourceManager::Instance() must be non-null during construction; when
 * GetData returns a non-null clump, RpClumpClone must return a non-null clump whose world index is
 * in range for the land manager's 15-entry world table. */
class BulletModel {
  public:
    BulletModel(int resourceKey, int resourceIndex);
    ~BulletModel();

    /* Updates m_frame->modelling from motion's position, Y rotation, and X rotation (name
     * inferred). Does nothing when m_frame is null. */
    void UpdateTransform(const BulletPosition &motion);

  private:
    /* 0x00 */ RpClump *m_clump;
    /* 0x04 */ RwFrame *m_frame;
};
CHECK_SIZEOF(Weapon::Bullet::BulletModel, 0x8);

} // namespace Bullet
} // namespace Weapon

#endif
