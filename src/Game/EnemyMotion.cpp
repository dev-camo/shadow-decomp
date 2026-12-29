#include "Game/EnemyMotion.h"
#include "Game/MotionUtility.h"

EnemyMotion::EnemyMotion()
    : m_control(0), m_boneId(0), m_firstMotionId(0), m_enabled(true), m_matrices(), m_callback() {}

EnemyMotion::~EnemyMotion() {
    if (m_control != 0) {
        stMtnDestroyPlayWork(m_control);
        m_control = 0;
    }
}

void EnemyMotion::Init(unsigned int boneId, unsigned int firstMotionId, int playerCount) {
    m_boneId = boneId;
    m_firstMotionId = firstMotionId;
    if (m_control == 0) {
        m_control = stMtnCreatePlayWork(boneId, playerCount);
        stMtnControlWorkFlag(m_control, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
    }
}

void EnemyMotion::DestroyPlayWork() {
    if (m_control != 0) {
        stMtnDestroyPlayWork(m_control);
        m_control = 0;
    }
}

void EnemyMotion::Update() {
    if (m_control != 0 && m_enabled) {
        stMtnUpdatePlayWork(m_control);
        for (MatrixMap::iterator it = m_matrices.begin(); it != m_matrices.end(); ++it) {
            MotionTransform *transform = stMtnGetNodeTransform(m_control, it->first);
            if (transform != 0) {
                MotionMatrixToMatrix34(&m_matrices[it->first], &transform->matrix);
            }
        }
        if (!m_callback.IsEmpty()) {
            unsigned short eventId = 0;
            void *payload = 0;
            _stMtnPlayWork *control = m_control;
            /* Passing null continues the event search started with m_control. */
            while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                control = 0;
                EnemyMotionEventArg event(eventId, payload);
                m_callback(event);
            }
        }
    }
}

void EnemyMotion::PlayMotion(unsigned short motionId, MotionBlendType type, float blendFrames) {
    if (blendFrames > 0.0f) {
        stMtnPrepareBlendWithTarget(m_control, type, -1, -1);
        stMtnRequestBlendFrame(m_control, 0, blendFrames);
    } else {
        stMtnAbortBlend(m_control, 0);
    }
    stMtnRequestSingleMotion(m_control,
                             static_cast<unsigned short>(motionId + m_firstMotionId - 1));
}

void EnemyMotion::SetSpeed(float speed) {
    stMtnRequestFrameSpeed(m_control, 0, speed);
    stMtnRequestBlendSpeed(m_control, 0, speed);
}

bool EnemyMotion::HasReachedMotionEnd() {
    return stMtnControlWorkFlag(m_control, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0;
}

Matrix34 *EnemyMotion::GetNodeMatrix(unsigned int nodeId) {
    MotionTransform *transform = stMtnGetNodeTransform(m_control, nodeId);
    if (transform == 0) {
        return 0;
    }
    if (m_matrices.find(nodeId) == m_matrices.end()) {
        MotionMatrixToMatrix34(&m_matrices[nodeId], &transform->matrix);
    }
    return &m_matrices[nodeId];
}

void EnemyMotion::GetPosition(Vector3 *vector) {
    stMtnGetPosition(m_control, vector);
}

void EnemyMotion::GetMovement(Vector3 *vector) {
    stMtnGetMovement(m_control, vector);
}

void EnemyMotion::SetPose(const Vector3 &position, const Angle3 &rotation) {
    Matrix34 matrix = MakeRotationMatrix(rotation);
    SetTranslation(&matrix, position);
    SetMatrix(matrix);
}

void EnemyMotion::SetMatrix(const Matrix34 &matrix) {
    Matrix34 converted;
    Matrix34ToMotionMatrix(&converted, &matrix);
    stMtnSetMatrix(m_control, &converted);
}

void EnemyMotion::Translate(const Vector3 *offset) {
    stMtnTranslate(m_control, offset);
}

void EnemyMotion::SetRotation(const Angle3 &rotation) {
    Matrix34 matrix = MakeRotationMatrix(rotation);
    Matrix34 converted;
    Matrix34ToMotionMatrix(&converted, &matrix);
    stMtnSetRotationMatrix(m_control, &converted);
}

void EnemyMotion::SetLoop(bool enabled) {
    stMtnControlWorkFlag(m_control, 0, ST_MTN_FLG_LOOP,
                         enabled ? ST_MTN_FLAG_CTRL_SET : ST_MTN_FLAG_CTRL_CLR);
}

void EnemyMotion::SetRootMotionDisabled(bool disabled) {
    stMtnControlWorkFlag(m_control, 0, ST_MTN_FLG_NOTMOVE,
                         disabled ? ST_MTN_FLAG_CTRL_SET : ST_MTN_FLAG_CTRL_CLR);
    stMtnControlWorkFlag(m_control, 1, ST_MTN_FLG_NOTMOVE,
                         disabled ? ST_MTN_FLAG_CTRL_SET : ST_MTN_FLAG_CTRL_CLR);
}

unsigned short EnemyMotion::GetMotionId() {
    return static_cast<unsigned short>(stMtnGetMotionId(m_control, 0) - m_firstMotionId + 1);
}

Matrix34 EnemyMotion::MakeRotationMatrix(const Angle3 &rotation) {
    Matrix34 matrix;
    matrix.SetIdentity();
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    return matrix;
}
