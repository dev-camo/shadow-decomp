/* Path-control wrapper; original class and filename unknown. */
#include "Game/Unk801A6844.h"
#include "Game/UnkResource_80012700.h"

namespace {
/* Matching workaround: the constructor and the unit vector both load this zero.
 * Defining it after the uses keeps it first in .sdata2, before 1.0f. With literals alone the
 * order reverses. Revisit with the original vector initialization. */
extern const float zero;
} // namespace

Unk801A6844::Unk801A6844() : field_0x58(zero) {}

Unk801A6844::~Unk801A6844() {
    fn_801A6648();
}

SonicteamUSA::System::UnkPathPoints_80016AAC *Unk801A6844::fn_801A6790(int index) const {
    /* Requires an index from 0 to 8. The original does not check it. */
    signed char resourceIndices[9] = {2, 3, 4, 5, 6, 7, 8, 9, 10};
    return static_cast<SonicteamUSA::System::UnkPathPoints_80016AAC *>(
        UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_ENEMY_PATH,
                                                         resourceIndices[index]));
}

/* Matching workaround: common subexpression elimination introduces a temporary for the two
 * reads of zero in the unit vector. This swaps f0 and f1 in five instructions. Revisit if the
 * original vector initialization is recovered. */
#pragma opt_common_subs off
void Unk801A6844::fn_801A6688(const Fn8040Vector3 *position, const UnkRotation3 &rotation,
                              int resourceIndex, bool selectLocalRecord, int reversed) {
    fn_801A6648();
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    SonicteamUSA::System::UnkPathPoints_80016AAC *resource = fn_801A6790(resourceIndex);
    pathManager->fn_8001DB08(resource, position, rotation, 2, &m_path,
                             selectLocalRecord
                                 ? UnkBss_80570B50(lbl_805E07A0, Fn8040Vector3(1.0f, zero, zero))
                                 : lbl_80570B50);
    m_path.fn_80018304();
    field_0x58 = m_path.fn_800183D8();
    if (reversed == 0) {
        field_0x5C = 0;
    } else {
        field_0x5C = 1;
    }
    fn_8040CE60(&field_0x60);
}
#pragma opt_common_subs reset

void Unk801A6844::fn_801A6648() {
    if (fn_800ABDCC(&m_path)) {
        UnkPathManager_8001B494::Instance()->fn_8001E2DC(&m_path);
    }
}

bool Unk801A6844::fn_801A6588(float distance, Fn8040Vector3 *position, UnkRotation3 *rotation) {
    bool result = false;
    if (fn_800ABDCC(&m_path)) {
        if (field_0x5C == 0) {
            m_path.fn_80018304();
        } else {
            m_path.fn_800181BC();
        }
        result = UnkPathManager_8001B494::Instance()->fn_8001C91C(&m_path, field_0x5C, position,
                                                                  distance, rotation, 1);
        if (rotation != 0) {
            Fn8040Matrix34 matrix;
            fn_8040B6F8(&matrix);
            fn_8001E070(&matrix, rotation, 1);
            fn_800494F8(rotation, &matrix);
        }
    }
    return result;
}

namespace {
const float zero = 0.0f;
} // namespace
