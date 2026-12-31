/* The model of a homing bullet. File name inferred from the alphabetical link order of the North
 * American Xbox release (see Weapon.cpp), where the file stands between BulletMark.cpp and
 * BulletRing.cpp (0x27AD20). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Weapon/Bullet/BulletModel.h"

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Math/Geometry.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace Weapon {
namespace Bullet {

BulletModel::BulletModel(int resourceKey, int resourceIndex) : m_frame(0) {
    m_clump =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(resourceKey, resourceIndex));
    if (m_clump) {
        m_clump = RpClumpClone(m_clump);
        m_frame = RwFrameGetRoot(static_cast<RwFrame *>(m_clump->object.parent));
        WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(m_clump));
        SetClumpWorld(LandManager::Instance()->GetWorld(worldIndex), m_clump);
    }
}

BulletModel::~BulletModel() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

void BulletModel::UpdateTransform(const BulletPosition &motion) {
    if (!m_frame) {
        return;
    }

    RwMatrix *modelling = &m_frame->modelling;
    Matrix34 matrix = Matrix34::Translation(motion.position);
    matrix.RotateY(motion.rotation.y);
    matrix.RotateX(motion.rotation.x);
    *modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(m_frame);
}

} // namespace Bullet
} // namespace Weapon
