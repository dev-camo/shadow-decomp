/* Weapon::Item (class name from RTTI, with no bases): stage pickup item wrapping an
 * UnkWeaponModel_800631FC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponItem.h"
#include "Game/UnkWeaponModel_800631FC.h"

namespace Weapon {

Item::Item(const UnkWeaponModelDesc_8006465C *desc) {
    m_model = new UnkWeaponModel_800631FC(boost::weak_ptr<CharInfo>(), desc);
    field_0xC = -1;
}

Item::Item(int resourceKey, const UnkWeaponModelDesc_8006465C *desc) {
    m_model = new UnkWeaponModel_800631FC(resourceKey, desc);
    field_0xC = -1;
}

Item::~Item() {
    delete m_model;
}

void Item::fn_8005F274(const Vector3 *position, const UnkRotation3 *rotation) {
    if (m_model != 0) {
        fn_800632E8(m_model, position, rotation);
        fn_800632A0(m_model, 0.0f);
    }
}

void Item::fn_8005F0F4(Vector3 *outPosition, UnkRotation3 *outRotation, const Vector3 *inPosition,
                       const UnkRotation3 *inRotation) {
    if (m_model != 0) {
        Matrix34 matrix;
        matrix = Matrix34::Translation(*inPosition);
        matrix = fn_8040FFBC(matrix, inRotation, 2);
        matrix *= *fn_80063234(m_model, 1) * fn_80063234(m_model, 0)->Inverse();
        Vector3 forward;
        forward = matrix.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
        Vector3 up;
        up = matrix.TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
        *outRotation = fn_8040F364(forward, up);
        *outPosition = fn_8040FB08(&matrix);
    } else {
        *outPosition = *inPosition;
        *outRotation = *inRotation;
    }
}

void Item::Update(float dt) {
    if (m_model != 0) {
        fn_800632A0(m_model, dt);
    }
}

void Item::fn_8005F09C() {
    if (m_model != 0) {
        fn_800631D0(m_model);
    }
}

} // namespace Weapon
