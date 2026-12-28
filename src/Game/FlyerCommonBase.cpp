/* FlyerCommonBase (class described in Game/FlyerCommonBase.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/FlyerCommonBase.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"

void FlyerCommonBase::fn_801A7FA0() {
    if (fn_80183ACC()) {
        if (!m_enemy->IsInBoundary(m_enemy->m_control->GetTargetPosition())) {
            m_enemy->m_status->fn_8017B710(0);
            m_enemy->m_status->fn_8017B718(1);
            return;
        }
    }
    m_enemy->m_status->fn_8017B710(1);
    m_enemy->m_status->fn_8017B718(0);
}

void FlyerCommonBase::fn_80193790(UnkFlyerSetData_801907A8 *setData) {
    if (fn_80183ACC()) {
        field_0x268.fn_801A6688(&m_enemy->GetHomePosition(), m_enemy->GetHomeRotation(),
                                setData->field_0x24, setData->pathMirror != 0, 0);
        field_0x2E0 = setData->moveSpeedRatio * m_enemy->m_parameter->fn_80181F04();
        field_0x2E4 = 0.0f;
        field_0x300.Clear();
        field_0x268.fn_801A6588(0.0f, &m_enemy->GetPosition(), &m_enemy->GetRotation());
        if (fn_80183AC4()) {
            field_0x2E8 = setData->attackStart * field_0x268.field_0x58;
            field_0x2EC = setData->attackEnd * field_0x268.field_0x58;
            if (field_0x2E0 > 0.1f) {
                float interval = setData->attackEnd - setData->attackStart;
                field_0x2F0 = interval * field_0x268.field_0x58 / field_0x2E0;
            } else {
                field_0x2F0 = 1.0f;
            }
        }
    } else {
        field_0x2D8 = setData->field_0x24;
        field_0x2DC = setData->floatWidth;
    }
    field_0x2F4 = 0;
}

bool FlyerCommonBase::fn_80193720() {
    if (fn_80183AC4() && field_0x2E8 <= field_0x2E4 && field_0x2E4 <= field_0x2EC) {
        return true;
    }
    return false;
}

RotateOrder *fn_80193714(Enemy *enemy) {
    return &enemy->m_charInfo->m_rotateOrder;
}

void FlyerCommonBase::fn_80193460(float dt) {
    float step = field_0x2E0 * dt;
    field_0x2E4 += step;
    Vector3 position;
    Angle3 rotation;
    switch (field_0x2F4) {
    case 0:
        if (!field_0x268.fn_801A6588(field_0x2E4, &position, &rotation)) {
            field_0x300 = position - m_enemy->GetPosition();
            if (field_0x300.LengthSquared() > step * step) {
                field_0x300 = field_0x300.Normalized() * step;
            }
            *fn_80181F0C(m_enemy) += field_0x300;
            if (!fn_80193720()) {
                if ((field_0x2F8 -= dt * field_0x2FC) > 0.0f) {
                    /* The original constructs both rotations, which zeroes them, before it copies
                     * into them. */
                    Angle3 from;
                    from = rotation;
                    Angle3 to;
                    to = m_enemy->GetRotation();
                    rotation = SlerpRotation(&from, &to, *fn_80193714(m_enemy), field_0x2F8);
                }
                m_enemy->GetRotation() = rotation;
            } else {
                field_0x2F8 = 1.0f;
                field_0x2FC = 1.0f;
            }
            if (field_0x2E4 > field_0x268.field_0x58) {
                field_0x2E4 -= field_0x268.field_0x58;
            }
            break;
        }
        field_0x300.Normalize();
        field_0x2F4 = 1;
        // fall through
    case 1:
        *fn_80181F0C(m_enemy) += field_0x300 * field_0x2E0 * dt;
        break;
    }
}

void FlyerCommonBase::fn_80193434(Vector3 *position) {
    field_0x268.fn_801A6588(field_0x2EC, position, NULL);
}
