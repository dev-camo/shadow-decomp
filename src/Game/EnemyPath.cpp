/* EnemyPath, the path of a flying enemy. The name of the file is that of the class. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/EnemyPath.h"
#include "Game/ResourceManager.h"

namespace {
/* Matching workaround: the constructor and the unit vector both load this zero. Defining it after
 * the uses keeps it first in .sdata2, before 1.0f. With literals alone the order reverses. Revisit
 * with the original vector initialization. */
extern const float zero;
} // namespace

EnemyPath::EnemyPath() : m_length(zero) {}

EnemyPath::~EnemyPath() {
    Unload();
}

SonicteamUSA::System::PathPointList *EnemyPath::GetPointList(int index) const {
    signed char fileIndices[9] = {2, 3, 4, 5, 6, 7, 8, 9, 10};
    return static_cast<SonicteamUSA::System::PathPointList *>(
        ResourceManager::Instance()->GetData(RESOURCE_ENEMY_PATH, fileIndices[index]));
}

/* Matching workaround: common subexpression elimination introduces a temporary for the two reads of
 * zero in the unit vector. This swaps f0 and f1 in five instructions. Revisit if the original
 * vector initialization is recovered. */
#pragma opt_common_subs off
void EnemyPath::Load(const Vector3 *position, const Angle3 &rotation, int index, bool mirrored,
                     int reversed) {
    Unload();
    PathManager *pathManager = PathManager::Instance();
    SonicteamUSA::System::PathPointList *points = GetPointList(index);
    pathManager->LoadTransformedPath(points, position, rotation, ROTATE_ORDER_ZXY, &m_path,
                                     mirrored ? Plane(g_zeroVector, Vector3(1.0f, zero, zero))
                                              : g_zeroPlane);
    m_path.MoveToStart();
    m_length = m_path.GetLength();
    if (reversed == 0) {
        m_direction = PATH_DIRECTION_FORWARD;
    } else {
        m_direction = PATH_DIRECTION_BACKWARD;
    }
    field_0x60.Clear();
}
#pragma opt_common_subs reset

void EnemyPath::Unload() {
    if (m_path.IsValid()) {
        PathManager::Instance()->RemovePath(&m_path);
    }
}

bool EnemyPath::GetPose(float distance, Vector3 *position, Angle3 *rotation) {
    bool finished = false;
    if (m_path.IsValid()) {
        if (m_direction == PATH_DIRECTION_FORWARD) {
            m_path.MoveToStart();
        } else {
            m_path.MoveToEnd();
        }
        finished = PathManager::Instance()->AdvanceAlongPath(&m_path, distance, m_direction,
                                                             position, rotation, true);
        if (rotation != 0) {
            Matrix34 matrix;
            matrix.SetIdentity();
            RotateMatrix(&matrix, rotation, ROTATE_ORDER_YXZ);
            GetRotZXY(rotation, &matrix);
        }
    }
    return finished;
}

namespace {
const float zero = 0.0f;
} // namespace
