/* Weapon::Item (class name from RTTI, with no bases): stage pickup item wrapping a
 * WeaponModel. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponItem.h"
#include "Game/WeaponModel.h"

namespace Weapon {

Item::Item(const UnkWeaponModelDesc_8006465C *desc) {
    m_model = new WeaponModel(boost::weak_ptr<CharInfo>(), desc);
    field_0xC = -1;
}

Item::Item(int resourceKey, const UnkWeaponModelDesc_8006465C *desc) {
    m_model = new WeaponModel(resourceKey, desc);
    field_0xC = -1;
}

Item::~Item() {
    delete m_model;
}

void Item::fn_8005F274(const Vector3 *position, const UnkRotation3 *rotation) {
    if (m_model != 0) {
        m_model->fn_800632E8(position, rotation);
        m_model->fn_800632A0(0.0f);
    }
}

void Item::fn_8005F0F4(Vector3 *outPosition, UnkRotation3 *outRotation, const Vector3 *inPosition,
                       const UnkRotation3 *inRotation) {
    if (m_model != 0) {
        Matrix34 matrix;
        matrix = Matrix34::Translation(*inPosition);
        matrix = GetRotatedMatrix(matrix, inRotation, ROTATE_ORDER_ZXY);
        matrix *= *m_model->GetFrameMatrix(1) * m_model->GetFrameMatrix(0)->Inverse();
        Vector3 forward;
        forward = matrix.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
        Vector3 up;
        up = matrix.TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
        *outRotation = ForwardUpToRotationZXY(forward, up);
        *outPosition = GetTranslation(&matrix);
    } else {
        *outPosition = *inPosition;
        *outRotation = *inRotation;
    }
}

void Item::Update(float dt) {
    if (m_model != 0) {
        m_model->fn_800632A0(dt);
    }
}

void Item::fn_8005F09C() {
    if (m_model != 0) {
        m_model->fn_800631D0();
    }
}

} // namespace Weapon
