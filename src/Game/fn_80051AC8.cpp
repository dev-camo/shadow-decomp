/* Bullet factory dispatch table, UnkResult_80051B58(bool), and UnkParams_80051D10 constructors
 * (USA (GUPE8P) 0x80051AC8..0x80052240; original file name unknown). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/CharInfo.h"
/* Nothing here uses TargetManageTask.h. The file's .sbss is the instance pointer of its manager
 * class (USA (GUPE8P) 0x805EE200), so the original file includes the class
 * (see Game/Singleton.h). */
#include "Game/TargetManageTask.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/fn_8040_vector_types.h"

/* Bullet factory dispatch table indexed by bullet kind (USA (GUPE8P) 0x8051D720..0x8051D840). */
const UnkFactory_8051DDC8 *lbl_8051D720[72] = {
    0,
    &g_bulletGunFactory0,
    &g_bulletGunFactory1,
    &g_bulletGunFactory2,
    &g_bulletGunFactory3,
    &g_bulletGunFactory4,
    0,
    &g_bulletGunFactory5,
    &g_bulletGunFactory6,
    &g_bulletGunFactory7,
    &lbl_8051DEB0,
    &g_bulletGunFactory8,
    &g_bulletCannonFactory0,
    &g_bulletCannonFactory1,
    &g_bulletCannonFactory2,
    &g_bulletCannonFactory3,
    &g_bulletCannonFactory4,
    &g_bulletCannonFactory5,
    &lbl_8051DD14,
    &lbl_8051DD28,
    &lbl_8051DD3C,
    &lbl_8051DD50,
    &lbl_8051DD64,
    &lbl_8051DD78,
    &lbl_8054DB70,
    &g_bulletLaserFactory0,
    &g_bulletLaserFactory1,
    &g_bulletLaserFactory2,
    &g_bulletGunFactory9,
    &g_bulletGunFactory10,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    &g_bulletGunFactory11,
    &g_bulletGunFactory12,
    &g_bulletSatelliteLaserFactory0,
    &g_bulletSatelliteLaserFactory1,
    &lbl_8054DB70,
    &lbl_8054DB70,
    &g_bulletLaserFactory3,
    &g_bulletLaserFactory4,
    &g_bulletCannonFactory6,
    &g_bulletCannonFactory7,
    &g_bulletGunFactory13,
    0,
    0,
    0,
    0,
};

UnkParams_80051D10::UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner, int arg2,
                                       const Vector3 &position, const Vector3 &direction)
    : m_owner(owner), m_target(), field_0x10(position), field_0x1C(direction), field_0x34(arg2) {
    boost::shared_ptr<CharInfo> locked = m_owner.lock();
    if (locked.get() != 0) {
        field_0x28 = locked->m_velocity;
    } else {
        field_0x28.Clear();
    }
}

UnkParams_80051D10::UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner,
                                       const boost::shared_ptr<Weapon::LockonTarget> &target,
                                       int arg2, const Matrix34 *matrix, const Vector3 *arg4)
    : m_owner(owner), m_target(target), field_0x28(*arg4), field_0x34(arg2) {
    /* GetTranslation only reads the translation column of matrix. */
    field_0x10 = GetTranslation(const_cast<Matrix34 *>(matrix));
    field_0x1C = matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
}

extern "C" {

void fn_80051CC8(int kind) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->field_0x0 != 0) {
        entry->field_0x0();
    }
}

void fn_80051C80(int kind) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->field_0x4 != 0) {
        entry->field_0x4();
    }
}

void fn_80051C34(int kind, const UnkParams_80051D10 &params) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->create != 0) {
        entry->create(&params);
    }
}
}

UnkResult_80051B58::UnkResult_80051B58(bool hit)
    : field_0x0(lbl_805E07A0), field_0xC(lbl_805E07A0), field_0x18(lbl_805E07A0), field_0x24(),
      field_0x2C(0), field_0x30(0), field_0x34(hit), field_0x35(0) {
    //! @bug The original leaves this word unset. Homing::Update copies it even on a miss.
#ifndef SHADOW_MATCHING
    field_0x38 = 0;
#endif
}

extern "C" {

UnkResult_80051B58 fn_80051AF0(int kind, const UnkParams_80051D10 &params, float arg) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->field_0xC != 0) {
        return entry->field_0xC(params, arg);
    }
    return UnkResult_80051B58(false);
}

float fn_80051AC8(int kind) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0) {
        return entry->field_0x10;
    }
    return 0.0f;
}
}
