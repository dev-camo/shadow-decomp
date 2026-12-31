/* EnemyPath, the path of a flying enemy. The name of the file is that of the class. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/EnemyPath.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Resource/ResourceManager.h"

EnemyPath::EnemyPath() : m_length(0.0f) {}

EnemyPath::~EnemyPath() {
    Unload();
}

SonicteamUSA::System::PathPointList *EnemyPath::GetPointList(PathId index) const {
    signed char fileIndices[9] = {
        EnemyPathFile::ENEPATH01_EN_PTB,   EnemyPathFile::ENEPATH02_EN_PTB,
        EnemyPathFile::ENEPATH03_EN_PTB,   EnemyPathFile::ENEPATH04_EN_PTB,
        EnemyPathFile::ENEPATH05_EN_PTB,   EnemyPathFile::ENEPATH06_EN_PTB,
        EnemyPathFile::ENEPATH07_EN_PTB,   EnemyPathFile::ENEPATH08_EN_PTB,
        EnemyPathFile::ENEPATH09_CR_EN_PTB};
    return static_cast<SonicteamUSA::System::PathPointList *>(
        ResourceManager::Instance()->GetData(RESOURCE_ENEMY_PATH, fileIndices[index]));
}

void EnemyPath::Load(const Vector3 *position, const Angle3 &rotation, PathId index, bool mirrored,
                     int reversed) {
    Unload();
    PathManager *pathManager = PathManager::Instance();
    SonicteamUSA::System::PathPointList *points = GetPointList(index);
    pathManager->LoadTransformedPath(points, position, rotation, ROTATE_ORDER_ZXY, &m_path,
                                     mirrored ? Plane(g_zeroVector, Vector3(1.0f, 0.0f, 0.0f))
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
        if (rotation) {
            Matrix34 matrix;
            matrix.SetIdentity();
            RotateMatrix(&matrix, rotation, ROTATE_ORDER_YXZ);
            GetRotZXY(rotation, &matrix);
        }
    }
    return finished;
}
