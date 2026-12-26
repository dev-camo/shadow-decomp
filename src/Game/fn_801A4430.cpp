/* Animation control, matrix map and event callback; original class and filename unknown. */
#include "Game/fn_801A4430.h"
#include "Game/MotionUtility.h"

Unk801A4430::Unk801A4430()
    : m_control(0), m_boneId(0), m_firstMotionId(0), m_enabled(true), m_matrices(), m_callback() {}

Unk801A4430::~Unk801A4430() {
    if (m_control != 0) {
        stMtnDestroyPlayWork(m_control);
        m_control = 0;
    }
}

void Unk801A4430::fn_801A4B30(unsigned int boneId, unsigned int firstMotionId, int arg) {
    m_boneId = boneId;
    m_firstMotionId = firstMotionId;
    if (m_control == 0) {
        m_control = stMtnCreatePlayWork(boneId, arg);
        stMtnControlWorkFlag(m_control, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
    }
}

void Unk801A4430::fn_801A4AF0() {
    if (m_control != 0) {
        stMtnDestroyPlayWork(m_control);
        m_control = 0;
    }
}

void Unk801A4430::fn_801A4934() {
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
            while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                control = 0;
                EnemyMotionEventArg event(eventId, payload);
                m_callback(event);
            }
        }
    }
}

void Unk801A4430::fn_801A4898(unsigned short motionId, MotionBlendType type, float blendFrames) {
    if (blendFrames > 0.0f) {
        stMtnPrepareBlendWithTarget(m_control, type, -1, -1);
        stMtnRequestBlendFrame(m_control, 0, blendFrames);
    } else {
        stMtnAbortBlend(m_control, 0);
    }
    stMtnRequestSingleMotion(m_control,
                             static_cast<unsigned short>(motionId + m_firstMotionId - 1));
}

void Unk801A4430::fn_801A4848(float speed) {
    stMtnRequestFrameSpeed(m_control, 0, speed);
    stMtnRequestBlendSpeed(m_control, 0, speed);
}

bool Unk801A4430::fn_801A4810() {
    return stMtnControlWorkFlag(m_control, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0;
}

Matrix34 *Unk801A4430::fn_801A46E4(unsigned int nodeId) {
    MotionTransform *transform = stMtnGetNodeTransform(m_control, nodeId);
    if (transform == 0) {
        return 0;
    }
    if (m_matrices.find(nodeId) == m_matrices.end()) {
        MotionMatrixToMatrix34(&m_matrices[nodeId], &transform->matrix);
    }
    return &m_matrices[nodeId];
}

void Unk801A4430::fn_801A46C0(Vector3 *vector) {
    stMtnGetPosition(m_control, vector);
}

void Unk801A4430::fn_801A469C(Vector3 *vector) {
    stMtnGetMovement(m_control, vector);
}

void Unk801A4430::fn_801A4640(const Vector3 &position, const UnkRotation3 &rotation) {
    Matrix34 matrix = fn_801A4430(rotation);
    SetTranslation(&matrix, position);
    fn_801A4604(matrix);
}

void Unk801A4430::fn_801A4604(const Matrix34 &matrix) {
    Matrix34 converted;
    Matrix34ToMotionMatrix(&converted, &matrix);
    stMtnSetMatrix(m_control, &converted);
}

void Unk801A4430::fn_801A45E0(const Vector3 *offset) {
    stMtnTranslate(m_control, offset);
}

void Unk801A4430::fn_801A4584(const UnkRotation3 &rotation) {
    Matrix34 matrix = fn_801A4430(rotation);
    Matrix34 converted;
    Matrix34ToMotionMatrix(&converted, &matrix);
    stMtnSetRotationMatrix(m_control, &converted);
}

void Unk801A4430::fn_801A4548(bool enabled) {
    stMtnControlWorkFlag(m_control, 0, ST_MTN_FLG_LOOP,
                         enabled ? ST_MTN_FLAG_CTRL_SET : ST_MTN_FLAG_CTRL_CLR);
}

void Unk801A4430::fn_801A44DC(bool enabled) {
    stMtnControlWorkFlag(m_control, 0, ST_MTN_FLG_NOTMOVE,
                         enabled ? ST_MTN_FLAG_CTRL_SET : ST_MTN_FLAG_CTRL_CLR);
    stMtnControlWorkFlag(m_control, 1, ST_MTN_FLG_NOTMOVE,
                         enabled ? ST_MTN_FLAG_CTRL_SET : ST_MTN_FLAG_CTRL_CLR);
}

unsigned short Unk801A4430::fn_801A4494() {
    return static_cast<unsigned short>(stMtnGetMotionId(m_control, 0) - m_firstMotionId + 1);
}

Matrix34 Unk801A4430::fn_801A4430(const UnkRotation3 &rotation) {
    Matrix34 matrix;
    matrix.SetIdentity();
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    return matrix;
}
