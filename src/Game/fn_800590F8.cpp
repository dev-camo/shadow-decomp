#include "Game/UnkBulletModel_8005930C.h"

#include "Game/BulletBase.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

UnkBulletModel_8005930C::UnkBulletModel_8005930C(int resourceKey, int resourceIndex) : m_frame(0) {
    m_clump = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(resourceKey, resourceIndex));
    if (m_clump != 0) {
        m_clump = RpClumpClone(m_clump);
        m_frame = RwFrameGetRoot(static_cast<RwFrame *>(m_clump->object.parent));
        int worldIndex = fn_80169350(fn_80169364(m_clump));
        SetClumpWorld(UnkManager_8003A840::Instance()->GetWorld(worldIndex), m_clump);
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
