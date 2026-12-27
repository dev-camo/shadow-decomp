/* The model of a homing bullet. File name inferred from the alphabetical link order of the North
 * American Xbox release (see Game/Weapon.cpp), where the file stands between BulletMark.cpp and
 * BulletRing.cpp (0x27AD20). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BulletModel.h"

#include "Game/BulletBase.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/ResourceManager.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace Weapon {
namespace Bullet {

BulletModel::BulletModel(int resourceKey, int resourceIndex) : m_frame(0) {
    m_clump =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(resourceKey, resourceIndex));
    if (m_clump != 0) {
        m_clump = RpClumpClone(m_clump);
        m_frame = RwFrameGetRoot(static_cast<RwFrame *>(m_clump->object.parent));
        WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(m_clump));
        SetClumpWorld(LandManager::Instance()->GetWorld(worldIndex), m_clump);
    }
}

BulletModel::~BulletModel() {
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

void BulletModel::UpdateTransform(const BulletPosition &motion) {
    if (m_frame == 0) {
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
