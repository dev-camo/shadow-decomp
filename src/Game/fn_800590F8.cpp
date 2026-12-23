#include "Game/UnkBulletModel_8005930C.h"

#include "Game/BulletBase.h"
#include "Game/SetClumpWorld.h"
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

extern "C" RwMatrix fn_800591F0(const Matrix34 &matrix) {
    RwMatrix result;
    result.right.x = matrix.values[0][0];
    result.right.y = matrix.values[1][0];
    result.right.z = matrix.values[2][0];
    result.up.x = matrix.values[0][1];
    result.up.y = matrix.values[1][1];
    result.up.z = matrix.values[2][1];
    result.at.x = matrix.values[0][2];
    result.at.y = matrix.values[1][2];
    result.at.z = matrix.values[2][2];
    result.pos.x = matrix.values[0][3];
    result.pos.y = matrix.values[1][3];
    result.pos.z = matrix.values[2][3];
    result.flags = result.pad1 = result.pad2 = result.pad3 = 0;
    return result;
}

void UnkBulletModel_8005930C::UpdateTransform(const Weapon::Bullet::BulletPosition &motion) {
    RwFrame *frame = m_frame;
    if (frame == 0) {
        return;
    }

    Matrix34 matrix = Matrix34::Translation(motion.position);
    matrix.RotateY(motion.rotation.y);
    matrix.RotateX(motion.rotation.x);
    frame->modelling = fn_800591F0(matrix);
    /* Matching workaround: re-reading m_frame emits the original's lwz r3, 0x4(r30) (passing
     * frame emits mr r3, r31). */
    RwFrameUpdateObjects(m_frame);
}
