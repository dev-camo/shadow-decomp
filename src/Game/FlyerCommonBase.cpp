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
        const Fn8040Vector3 *position = m_enemy->m_control->fn_8017C3C8();
        if (!m_enemy->m_boundary.fn_801A68C0(*position)) {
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
        field_0x268.fn_801A6688(&m_enemy->field_0x48, *fn_80183EAC(m_enemy), setData->field_0x24,
                                setData->pathMirror != 0, 0);
        field_0x2E0 = setData->moveSpeedRatio * m_enemy->m_parameter->fn_80181F04();
        field_0x2E4 = 0.0f;
        fn_8040CE60(&field_0x300);
        field_0x268.fn_801A6588(0.0f, fn_8017C690(m_enemy), fn_8017C684(m_enemy));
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

/* Matching workaround: the unit inlines only functions declared inline or defined in their
 * class, so this function needs auto_inline to be expanded into fn_80193460 while its own copy
 * stays for the flyer AI code (called at 0x801819B4, 0x80183948 and 0x80183A00). The
 * original's fn_80193460 contains this body and builds its result as a byte (li 1 or li 0,
 * then clrlwi.) before it branches on it; a file-wide auto_inline gives the same code. Revisit
 * when the original's inline settings for this file are known. */
#pragma auto_inline on
bool FlyerCommonBase::fn_80193720() {
    if (fn_80183AC4() && field_0x2E8 <= field_0x2E4 && field_0x2E4 <= field_0x2EC) {
        return true;
    }
    return false;
}
#pragma auto_inline reset

s32 *fn_80193714(Enemy *enemy) {
    return &enemy->m_charInfo->field_0x30;
}

void FlyerCommonBase::fn_80193460(float dt) {
    float step = field_0x2E0 * dt;
    field_0x2E4 += step;
    Fn8040Vector3 position;
    UnkRotation3 rotation(0.0f, 0.0f, 0.0f);
    switch (field_0x2F4) {
    case 0:
        if (!field_0x268.fn_801A6588(field_0x2E4, &position, &rotation)) {
            field_0x300 = position - *fn_8017C690(m_enemy);
            if (fn_8040CF2C(field_0x300) > step * step) {
                field_0x300 = fn_8040CEE8(field_0x300) * step;
            }
            AddVector(fn_80181F0C(m_enemy), field_0x300);
            if (!fn_80193720()) {
                if ((field_0x2F8 -= dt * field_0x2FC) > 0.0f) {
                    /* The original stores zeros in both rotations before it copies into them. */
                    UnkRotation3 from(0.0f, 0.0f, 0.0f);
                    from = rotation;
                    UnkRotation3 to(0.0f, 0.0f, 0.0f);
                    to = *fn_8017C684(m_enemy);
                    rotation = fn_8040F16C(&from, &to, *fn_80193714(m_enemy), field_0x2F8);
                }
                *fn_8017C684(m_enemy) = rotation;
            } else {
                field_0x2F8 = 1.0f;
                field_0x2FC = 1.0f;
            }
            if (field_0x2E4 > field_0x268.field_0x58) {
                field_0x2E4 -= field_0x268.field_0x58;
            }
            break;
        }
        fn_8040CE74(&field_0x300);
        field_0x2F4 = 1;
        // fall through
    case 1:
        AddVector(fn_80181F0C(m_enemy), field_0x300 * field_0x2E0 * dt);
        break;
    }
}

void FlyerCommonBase::fn_80193434(Fn8040Vector3 *position) {
    field_0x268.fn_801A6588(field_0x2EC, position, NULL);
}
