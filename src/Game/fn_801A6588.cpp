/* Path-control wrapper; original class and filename unknown. */
#include "Game/Unk801A6844.h"
#include "Game/ResourceManager.h"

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

SonicteamUSA::System::PathPointList *Unk801A6844::fn_801A6790(int index) const {
    /* Requires an index from 0 to 8. The original does not check it. */
    signed char resourceIndices[9] = {2, 3, 4, 5, 6, 7, 8, 9, 10};
    return static_cast<SonicteamUSA::System::PathPointList *>(
        ResourceManager::Instance()->GetData(RESOURCE_ENEMY_PATH, resourceIndices[index]));
}

/* Matching workaround: common subexpression elimination introduces a temporary for the two
 * reads of zero in the unit vector. This swaps f0 and f1 in five instructions. Revisit if the
 * original vector initialization is recovered. */
#pragma opt_common_subs off
void Unk801A6844::fn_801A6688(const Vector3 *position, const Angle3 &rotation, int resourceIndex,
                              bool selectLocalRecord, int reversed) {
    fn_801A6648();
    PathManager *pathManager = PathManager::Instance();
    SonicteamUSA::System::PathPointList *resource = fn_801A6790(resourceIndex);
    pathManager->LoadTransformedPath(
        resource, position, rotation, ROTATE_ORDER_ZXY, &m_path,
        selectLocalRecord ? Plane(g_zeroVector, Vector3(1.0f, zero, zero)) : g_zeroPlane);
    m_path.MoveToStart();
    field_0x58 = m_path.GetLength();
    if (reversed == 0) {
        field_0x5C = PATH_DIRECTION_FORWARD;
    } else {
        field_0x5C = PATH_DIRECTION_BACKWARD;
    }
    field_0x60.Clear();
}
#pragma opt_common_subs reset

void Unk801A6844::fn_801A6648() {
    if (m_path.IsValid()) {
        PathManager::Instance()->RemovePath(&m_path);
    }
}

bool Unk801A6844::fn_801A6588(float distance, Vector3 *position, Angle3 *rotation) {
    bool result = false;
    if (m_path.IsValid()) {
        if (field_0x5C == PATH_DIRECTION_FORWARD) {
            m_path.MoveToStart();
        } else {
            m_path.MoveToEnd();
        }
        result = PathManager::Instance()->AdvanceAlongPath(&m_path, distance, field_0x5C, position,
                                                           rotation, true);
        if (rotation != 0) {
            Matrix34 matrix;
            matrix.SetIdentity();
            RotateMatrix(&matrix, rotation, ROTATE_ORDER_YXZ);
            GetRotZXY(rotation, &matrix);
        }
    }
    return result;
}

namespace {
const float zero = 0.0f;
} // namespace
