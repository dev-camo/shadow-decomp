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

UnkBulletModel_8005930C::UnkBulletModel_8005930C(int resourceKey, int resourceIndex) : m_frame(0) {
    m_clump =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(resourceKey, resourceIndex));
    if (m_clump != 0) {
        m_clump = RpClumpClone(m_clump);
        m_frame = RwFrameGetRoot(static_cast<RwFrame *>(m_clump->object.parent));
        WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(m_clump));
        SetClumpWorld(LandManager::Instance()->GetWorld(worldIndex), m_clump);
    }
}

UnkBulletModel_8005930C::~UnkBulletModel_8005930C() {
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

void UnkBulletModel_8005930C::UpdateTransform(const Weapon::Bullet::BulletPosition &motion) {
    RwFrame *frame = m_frame;
    if (frame == 0) {
        return;
    }

    Matrix34 matrix = Matrix34::Translation(motion.position);
    matrix.RotateY(motion.rotation.y);
    matrix.RotateX(motion.rotation.x);
    frame->modelling = ToRwMatrix(matrix);
    /* Matching workaround: re-reading m_frame emits the original's lwz r3, 0x4(r30) (passing
     * frame emits mr r3, r31). */
    RwFrameUpdateObjects(m_frame);
}
