/* Control units of the BLACK_BULL_0412 boss (class names from RTTI):
 * BlackBull0412CtrlUnit_MoveMotion and BlackBull0412CtrlUnit_FixLookCharCamera. File name
 * inferred from the classes. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BlackBull0412CtrlUnit.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_804157E8_motion_control.h"

BlackBull0412CtrlUnit_MoveMotion::BlackBull0412CtrlUnit_MoveMotion(BlackBull0412VarParam *param)
    : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
    field_0x4 = 2;
}

BlackBull0412CtrlUnit_MoveMotion::~BlackBull0412CtrlUnit_MoveMotion() {}

bool BlackBull0412CtrlUnit_MoveMotion::Update(float arg) {
    if (m_blackBull0412Param->field_0x120 != 0 || m_blackBull0412Param->field_0x121 != 0) {
        return false;
    }

    u32 targetOffset = 0;
    u32 current = fn_80415CDC(m_blackBull0412Param->field_0x3C, 0);

    float absAngle = fn_8000A980(m_blackBull0412Param->field_0x118);
    if (absAngle * (180.0f / lbl_805FAD38) > m_blackBull0412Param->field_0x88) {
        if (m_blackBull0412Param->field_0x118 <
            -m_blackBull0412Param->field_0xE0 * (lbl_805FAD38 / 180.0f)) {
            targetOffset = 15;
        } else if (m_blackBull0412Param->field_0x118 >
                   m_blackBull0412Param->field_0xE0 * (lbl_805FAD38 / 180.0f)) {
            targetOffset = 11;
        } else if (current != static_cast<u16>(m_blackBull0412Param->field_0x44 + 7) &&
                   current != static_cast<u16>(m_blackBull0412Param->field_0x44 + 8) &&
                   current != static_cast<u16>(m_blackBull0412Param->field_0x44 + 9) &&
                   current != static_cast<u16>(m_blackBull0412Param->field_0x44 + 5)) {
            targetOffset = 5;
        }
    } else if (stMtnControlWorkFlag(m_blackBull0412Param->field_0x3C, 0, 3, 1) != 0) {
        int roll = static_cast<int>(6.0f * fn_8040EE90());
        switch (roll) {
        case 0:
            targetOffset = 7;
            break;
        case 1:
            targetOffset = 8;
            break;
        case 2:
            targetOffset = 9;
            break;
        default:
            targetOffset = 5;
            break;
        }
    }

    if (targetOffset != 0 &&
        current != static_cast<u16>(m_blackBull0412Param->field_0x44 + targetOffset)) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->field_0x3C, 0, -1, -1);
        fn_80417568(m_blackBull0412Param->field_0x3C,
                    m_blackBull0412Param->field_0x44 + targetOffset);
        /* Matching workaround: a direct == with fn_80415CDC on either side lets MWCC call
         * fn_80415CDC before reading field_0x44 + 7 (141 vs 142 instructions, reusing r5 in the
         * else branch); the comma sequence point evaluates the 16-bit motion id first on the
         * fall-through path, matching the original order without an extra helper. Revisit if a
         * shared BossCtrlUnit motion-check helper is recovered. */
        u16 motionId;
        if (targetOffset == 7 || ((motionId = m_blackBull0412Param->field_0x44 + 7),
                                  motionId == fn_80415CDC(m_blackBull0412Param->field_0x3C, 0))) {
            stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 10.0f);
        } else {
            stMtnRequestBlendFrame(m_blackBull0412Param->field_0x3C, 0, 40.0f);
        }
    }

    return false;
}

BlackBull0412CtrlUnit_FixLookCharCamera::BlackBull0412CtrlUnit_FixLookCharCamera(
    BlackBull0412VarParam *param)
    : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param),
      field_0x40(0) {}

bool BlackBull0412CtrlUnit_FixLookCharCamera::fn_80291514() {
    if (m_blackBull0412Param->field_0x15C < m_blackBull0412Param->field_0xB0 &&
        m_blackBull0412Param->field_0x150.y < -30.0f) {
        field_0x40 = 0;
        return false;
    }

    switch (field_0x40) {
    case 0:
        if (m_blackBull0412Param->field_0x150.y < -30.0f) {
            field_0x8 = 80.0f;
            field_0xC = 20.0f;
            field_0x18 = lbl_805E07A0;
            field_0x18.y = -150.0f;
            field_0x40 = 2;
        } else {
            field_0x8 = 60.0f;
            field_0xC = 16.0f;
            field_0x18 = lbl_805E07A0;
            field_0x40 = 1;
        }
        break;
    case 1:
        if (m_blackBull0412Param->field_0x150.y < -30.0f) {
            field_0x40 = 0;
            return false;
        }
        break;
    case 2:
        if (m_blackBull0412Param->field_0x150.y >= -30.0f) {
            field_0x40 = 0;
            return false;
        }
        break;
    }

    return true;
}

BlackBull0412CtrlUnit_FixLookCharCamera::~BlackBull0412CtrlUnit_FixLookCharCamera() {}

bool BlackBull0412CtrlUnit_FixLookCharCamera::Update(float arg) {
    return BossCtrlUnit_FixLookCharCamera::Update(arg);
}
