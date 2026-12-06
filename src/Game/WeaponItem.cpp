/* Weapon::Item (class name from RTTI, with no bases): stage pickup item wrapping an
 * UnkWeaponModel_800631FC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponItem.h"
#include "Game/UnkWeaponModel_800631FC.h"

namespace {

/* Matching workaround: fn_8001E044 is declared in Game/fn_8040_vector_types.h with pointer
 * parameters, so C++03 cannot pass the temporary returned by fn_8040BEF8 directly without binding
 * a named const reference local; that local spills its address to r31 across fn_80063234(m_model,
 * 1) (+4 bytes) and swaps the two temporary stack slots (r1+0x68 and r1+0x98). Wrapping the call
 * in an inline const-reference helper lets MWCC inline it to bl fn_8001E044 with the original
 * stack order and register allocation. Revisit when fn_8001E044 takes const references or
 * Fn8040Matrix34 defines operator* in Game/fn_8040_vector_types.h. */
inline Fn8040Matrix34 MultiplyMatrix(const Fn8040Matrix34 &left, const Fn8040Matrix34 &right) {
    return fn_8001E044(&left, &right);
}

} // namespace

namespace Weapon {

Item::Item(const UnkWeaponModelDesc_8006465C *desc) {
    m_model = new UnkWeaponModel_800631FC(boost::weak_ptr<CharInfo>(), desc);
    field_0xC = -1;
}

Item::Item(int kind, const UnkWeaponModelDesc_8006465C *desc) {
    m_model = new UnkWeaponModel_800631FC(kind, desc);
    field_0xC = -1;
}

Item::~Item() {
    delete m_model;
}

void Item::fn_8005F274(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    if (m_model != 0) {
        fn_800632E8(m_model, position, rotation);
        fn_800632A0(m_model, 0.0f);
    }
}

void Item::fn_8005F0F4(Fn8040Vector3 *outPosition, UnkRotation3 *outRotation,
                       const Fn8040Vector3 *inPosition, const UnkRotation3 *inRotation) {
    if (m_model != 0) {
        Fn8040Matrix34 matrix;
        matrix = fn_8040B034(*inPosition);
        matrix = fn_8040FFBC(&matrix, inRotation, 2);
        const Fn8040Matrix34 &rel =
            MultiplyMatrix(*fn_80063234(m_model, 1), fn_8040BEF8(fn_80063234(m_model, 0)));
        fn_8040BAC4(&matrix, &rel);
        Fn8040Vector3 forward;
        forward = fn_8040B618(matrix, Fn8040Vector3(0.0f, 0.0f, -1.0f));
        Fn8040Vector3 up;
        up = fn_8040B618(matrix, Fn8040Vector3(0.0f, 1.0f, 0.0f));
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
