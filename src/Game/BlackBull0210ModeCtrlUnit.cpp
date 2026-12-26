/* BlackBull0210ModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_BULL_0210
 * boss, and the units it creates for each mode, BlackBull0210ModeCtrlUnit_WAIT to _MOVETEST (see
 * BlackBull0210ModeCtrlUnit.h). File name inferred from the classes. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/BlackBull0210ModeCtrlUnit.h"
#include "Game/BlackBull0210CtrlUnit.h"
#include "Game/BlackBullCtrlUnit.h"
#include "Game/BossCtrlUnit.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/MotionUtility.h"
#include "Game/SharedConstants.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074470.h"
#include "Game/SetControl.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include "Game/MotionRange.h"
#include "Game/UnkManager_80109D64.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;

Vector3 lbl_80583CC8[8] = {
    Vector3(0.0f, 0.0f, 680.0f),    Vector3(680.0f, 0.0f, 680.0f),  Vector3(680.0f, 0.0f, 0.0f),
    Vector3(680.0f, 0.0f, -680.0f), Vector3(0.0f, 0.0f, -680.0f),   Vector3(-680.0f, 0.0f, -680.0f),
    Vector3(-680.0f, 0.0f, 0.0f),   Vector3(-680.0f, 0.0f, 680.0f),
};

BlackBull0210ModeCtrlUnit_MOVETEST::~BlackBull0210ModeCtrlUnit_MOVETEST() {}

bool BlackBull0210ModeCtrlUnit_MOVETEST::Update(float arg) {
    m_blackBull0210Param->field_0xFC = m_blackBull0210Param->field_0x138;
    m_blackBull0210Param->field_0xFC.y = m_blackBull0210Param->field_0x108.y;
    m_blackBull0210Param->field_0x14 = 2; /* mode 2: WAIT */
    return false;
}

BlackBull0210ModeCtrlUnit_START::~BlackBull0210ModeCtrlUnit_START() {
    m_blackBull0210Param->field_0x18 = 0;
    m_blackBull0210Param->field_0x171 = 1;
    m_blackBull0210Param->field_0x1A = 1;
}

/* Vibrates the pad once when the variables' field_0x184 is set, and requests WAIT when the
 * motion ends. */
bool BlackBull0210ModeCtrlUnit_START::Update(float arg) {
    if (m_blackBull0210Param->field_0x184) {
        fn_8034DF48(12, -2);
        m_blackBull0210Param->field_0x184 = 0;
    }
    if (stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->field_0x14 = 2; /* mode 2: WAIT */
        m_blackBull0210Param->field_0x172 = 1;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE::~BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE() {
    m_blackBull0210Param->field_0x170 = 1;
    m_blackBull0210Param->field_0x171 = 1;
}

/* When the variables' field_0x184 is set, fires a fireball (kind 1) straight down from the
 * translation of model frame 5030 at the speed in m_params.field_0x5C. Requests WAIT when the
 * motion ends. */
bool BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE::Update(float arg) {
    if (m_blackBull0210Param->field_0x184) {
        Vector3 translation;
        MotionMatrixGetTranslation(
            &translation, &stMtnGetNodeTransform(m_blackBull0210Param->field_0x3C, 5030)->matrix);
        Vector3 position;
        MotionVectorToVector3(&position, &translation);
        Vector3 velocity(0.0f, -1.0f, 0.0f);
        velocity *= m_blackBull0210Param->m_params.field_0x5C;
        m_blackBull0210Param->AddCtrlUnit(
            new BlackBullCtrlUnit_FireBall(m_blackBull0210Param, &position, &velocity, 1));
        m_blackBull0210Param->field_0x184 = 0;
    }
    if (stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->field_0x14 = 2; /* mode 2: WAIT */
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ATK_WAVERING::~BlackBull0210ModeCtrlUnit_ATK_WAVERING() {
    m_blackBull0210Param->field_0x170 = 1;
    m_blackBull0210Param->field_0x171 = 1;
}

/* When the variables' field_0x184 is set, fires a fireball (kind 2) from the translation of model
 * frame 5030 towards a point 80 units below the boss's position, at the speed in
 * m_params.field_0x5C, and restarts the motion (blending over m_params.field_0x54 frames) until
 * m_params.field_0x50 fireballs are out. Requests WAIT when the motion ends. */
bool BlackBull0210ModeCtrlUnit_ATK_WAVERING::Update(float arg) {
    if (m_blackBull0210Param->field_0x184) {
        Vector3 translation;
        MotionMatrixGetTranslation(
            &translation, &stMtnGetNodeTransform(m_blackBull0210Param->field_0x3C, 5030)->matrix);
        Vector3 position;
        MotionVectorToVector3(&position, &translation);
        Vector3 velocity(m_blackBull0210Param->m_charInfo->m_position);
        velocity.y -= 80.0f;
        velocity -= position;
        velocity.Normalize();
        velocity *= m_blackBull0210Param->m_params.field_0x5C;
        m_blackBull0210Param->AddCtrlUnit(
            new BlackBullCtrlUnit_FireBall(m_blackBull0210Param, &position, &velocity, 2));
        field_0x10++;
        m_blackBull0210Param->field_0x184 = 0;
        if (field_0x10 < m_blackBull0210Param->m_params.field_0x50) {
            MotionRange range;
            stMtnGetRange(m_blackBull0210Param->field_0x3C, 0, &range);
            stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS,
                                        -1, -1);
            stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0,
                                   m_blackBull0210Param->m_params.field_0x54);
            stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                     m_blackBull0210Param->field_0x44 + 4);
            stMtnRequestCurrentFrame(m_blackBull0210Param->field_0x3C, 0,
                                     range.currentFrame -
                                         m_blackBull0210Param->m_params.field_0x54);
            return false;
        }
    }
    if (stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->field_0x14 = 2; /* mode 2: WAIT */
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ATK_BREATH::~BlackBull0210ModeCtrlUnit_ATK_BREATH() {}

/* When the variables' field_0x184 is set, fires a fireball (kind 0) from the translation of model
 * frame 5030 along its z axis (the negated third column of its matrix), at the speed in
 * m_params.field_0x5C. Requests WAIT when the motion ends. */
bool BlackBull0210ModeCtrlUnit_ATK_BREATH::Update(float arg) {
    if (m_blackBull0210Param->field_0x184) {
        MotionTransform *transform = stMtnGetNodeTransform(m_blackBull0210Param->field_0x3C, 5030);
        Vector3 translation;
        MotionMatrixGetTranslation(&translation, &transform->matrix);
        Vector3 position;
        MotionVectorToVector3(&position, &translation);
        Vector3 velocity(transform->matrix.values[0][2], transform->matrix.values[1][2],
                         transform->matrix.values[2][2]);
        velocity = -velocity;
        velocity.Normalize();
        velocity *= m_blackBull0210Param->m_params.field_0x5C;
        m_blackBull0210Param->AddCtrlUnit(
            new BlackBullCtrlUnit_FireBall(m_blackBull0210Param, &position, &velocity, 0));
        m_blackBull0210Param->field_0x184 = 0;
    }
    if (stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->field_0x14 = 2; /* mode 2: WAIT */
    }
    return false;
}

BlackBull0210ModeCtrlUnit_DEATH::~BlackBull0210ModeCtrlUnit_DEATH() {
    boost::shared_ptr<EffectElement> effect = field_0x10.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* When the variables' field_0x184 is set, creates the effect of the variables' launch info at the
 * boss's position on the ground. Once the motion is within 60 frames of its end, calls
 * fn_80175EEC once. */
bool BlackBull0210ModeCtrlUnit_DEATH::Update(float arg) {
    if (m_blackBull0210Param->field_0x184) {
        field_0x10 = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_blackBull0210Param->field_0x6C), 0);
        boost::shared_ptr<EffectElement> effect = field_0x10.lock();
        if (effect) {
            Vector3 position(m_blackBull0210Param->m_charInfo->m_position);
            position.y = 0.0f;
            effect->SetBasePosition(position);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        m_blackBull0210Param->field_0x184 = 0;
    }
    if (field_0x18 == 0) {
        MotionRange range;
        stMtnGetRange(m_blackBull0210Param->field_0x3C, 0, &range);
        if (range.currentFrame > range.endFrame - 60.0f) {
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Goal, false);
            field_0x18 = 1;
        }
    }
    return false;
}

BlackBull0210ModeCtrlUnit_BELOW_HALF::~BlackBull0210ModeCtrlUnit_BELOW_HALF() {
    m_blackBull0210Param->field_0x18 = 0;
    m_blackBull0210Param->field_0x171 = 1;
    m_blackBull0210Param->field_0x1A = 1;
    UnkManager_80109D64::Instance()->Enable();
    UnkManager_80109D64::Instance()->EntryMessage(166, 2, 0, 0);
    UnkManager_80109D64::Instance()->Disable();
}

/* Blends from motion 1 into motion 5 when motion 1 ends, and requests ESCAPE when motion 5
 * ends. */
bool BlackBull0210ModeCtrlUnit_BELOW_HALF::Update(float arg) {
    u16 motionId = m_blackBull0210Param->field_0x44 + 1;
    u16 current = stMtnGetMotionId(m_blackBull0210Param->field_0x3C, 0);
    if (motionId == current) {
        if (stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS,
                                        -1, -1);
            stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 20.0f);
            stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                     m_blackBull0210Param->field_0x44 + 5);
        }
    } else {
        motionId = m_blackBull0210Param->field_0x44 + 5;
        current = stMtnGetMotionId(m_blackBull0210Param->field_0x3C, 0);
        if (motionId == current && stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 6,
                                                        ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackBull0210Param->field_0x14 = 4; /* mode 4: ESCAPE */
        }
    }
    return false;
}

/* Plays voice 169 (at or below half health) or 168 when the hit count reached the limit in
 * m_params.field_0x24 and no dizzy unit runs, then clears the variables' field_0x18; does nothing
 * when it is clear. */
BlackBull0210ModeCtrlUnit_GET_ATK::~BlackBull0210ModeCtrlUnit_GET_ATK() {
    if (m_blackBull0210Param->field_0x18) {
        if (!m_blackBull0210Param->field_0x124 &&
            m_blackBull0210Param->field_0x17C >= m_blackBull0210Param->m_params.field_0x24) {
            if (m_blackBull0210Param->field_0x24 / m_blackBull0210Param->field_0x8 <= 0.5f) {
                UnkManager_80109D64::Instance()->EntryMessage(169, 2, 0, 0);
            } else {
                UnkManager_80109D64::Instance()->EntryMessage(168, 2, 0, 0);
            }
        }
        m_blackBull0210Param->field_0x18 = 0;
    }
}

/* While the variables' field_0x18 is set, counts the time and, once it passes m_params.field_0x1C
 * with the timer field_0x174 within m_params.field_0x74, clears field_0x18 and plays the voice of
 * the destructor. When the motion ends, requests DIZZY once the hit count reached
 * m_params.field_0x24, GET_COMBO before; near its end it slows the motion down. */
bool BlackBull0210ModeCtrlUnit_GET_ATK::Update(float arg) {
    if (m_blackBull0210Param->field_0x18) {
        m_time += g_gameState.frameTime.play.time;
        if (m_time > m_blackBull0210Param->m_params.field_0x1C &&
            m_blackBull0210Param->field_0x174 <= m_blackBull0210Param->m_params.field_0x74) {
            m_blackBull0210Param->field_0x18 = 0;
            if (!m_blackBull0210Param->field_0x124 &&
                m_blackBull0210Param->field_0x17C >= m_blackBull0210Param->m_params.field_0x24) {
                if (m_blackBull0210Param->field_0x24 / m_blackBull0210Param->field_0x8 <= 0.5f) {
                    UnkManager_80109D64::Instance()->EntryMessage(169, 2, 0, 0);
                } else {
                    UnkManager_80109D64::Instance()->EntryMessage(168, 2, 0, 0);
                }
            }
        }
    }
    if (stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        stMtnAbortBlend(m_blackBull0210Param->field_0x3C, 0);
        if (m_blackBull0210Param->field_0x17C >= m_blackBull0210Param->m_params.field_0x24) {
            m_blackBull0210Param->field_0x14 = 5; /* mode 5: DIZZY */
        } else {
            m_blackBull0210Param->field_0x14 = 6; /* mode 6: GET_COMBO */
        }
    } else {
        MotionRange range;
        stMtnGetRange(m_blackBull0210Param->field_0x3C, 0, &range);
        if (range.currentFrame > range.endFrame - 4.0f) {
            stMtnRequestNodeBlendRatio(m_blackBull0210Param->field_0x3C, 0, 5010, 0.0f,
                                       (range.endFrame - range.currentFrame) / 4.0f);
        }
    }
    return false;
}

BlackBull0210ModeCtrlUnit_GET_COMBO::~BlackBull0210ModeCtrlUnit_GET_COMBO() {}

/* Requests ESCAPE (with the variables' field_0x18 set and the hit count cleared) once the timer
 * field_0x174 passes m_params.field_0x74 or the hit count reaches m_params.field_0x24, or (clearing
 * only the hit count) when field_0x169 is set. */
bool BlackBull0210ModeCtrlUnit_GET_COMBO::Update(float arg) {
    if (m_blackBull0210Param->field_0x174 > m_blackBull0210Param->m_params.field_0x74) {
        m_blackBull0210Param->field_0x18 = 1;
        m_blackBull0210Param->field_0x17C = 0;
        m_blackBull0210Param->field_0x14 = 4; /* mode 4: ESCAPE */
        return false;
    }
    if (m_blackBull0210Param->field_0x17C >= m_blackBull0210Param->m_params.field_0x24) {
        m_blackBull0210Param->field_0x18 = 1;
        m_blackBull0210Param->field_0x17C = 0;
        m_blackBull0210Param->field_0x14 = 4; /* mode 4: ESCAPE */
        return false;
    }
    if (m_blackBull0210Param->field_0x169) {
        m_blackBull0210Param->field_0x17C = 0;
        m_blackBull0210Param->field_0x14 = 4; /* mode 4: ESCAPE */
    }
    return false;
}

BlackBull0210ModeCtrlUnit_DIZZY::~BlackBull0210ModeCtrlUnit_DIZZY() {
    m_blackBull0210Param->field_0x171 = 1;
}

/* Requests ESCAPE (with the variables' field_0x18 set and the hit count cleared) once the dizzy
 * unit has finished (field_0x125). */
bool BlackBull0210ModeCtrlUnit_DIZZY::Update(float arg) {
    if (m_blackBull0210Param->field_0x125) {
        m_blackBull0210Param->field_0x18 = 1;
        m_blackBull0210Param->field_0x17C = 0;
        m_blackBull0210Param->field_0x124 = 0;
        m_blackBull0210Param->field_0x14 = 4; /* mode 4: ESCAPE */
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ESCAPE::~BlackBull0210ModeCtrlUnit_ESCAPE() {
    m_blackBull0210Param->field_0x171 = 1;
}

/* Clears the timers field_0x174 and field_0x178 and requests WAIT (with field_0x172 set) once the
 * distance to the point (field_0x114) is below m_params.field_0x8. */
bool BlackBull0210ModeCtrlUnit_ESCAPE::Update(float arg) {
    m_blackBull0210Param->field_0x174 = 0.0f;
    m_blackBull0210Param->field_0x178 = 0.0f;
    if (m_blackBull0210Param->field_0x114 < m_blackBull0210Param->m_params.field_0x8) {
        m_blackBull0210Param->field_0x14 = 2; /* mode 2: WAIT */
        m_blackBull0210Param->field_0x172 = 1;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_CHASE::~BlackBull0210ModeCtrlUnit_CHASE() {}

/* Requests WAIT (with field_0x172 set) once the distance to the point (field_0x114) is below
 * m_params.field_0x8. */
bool BlackBull0210ModeCtrlUnit_CHASE::Update(float arg) {
    if (m_blackBull0210Param->field_0x114 < m_blackBull0210Param->m_params.field_0x8) {
        m_blackBull0210Param->field_0x14 = 2; /* mode 2: WAIT */
        m_blackBull0210Param->field_0x172 = 1;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_EDIT::~BlackBull0210ModeCtrlUnit_EDIT() {}

bool BlackBull0210ModeCtrlUnit_EDIT::Update(float arg) {
    return false;
}

BlackBull0210ModeCtrlUnit_WAIT::~BlackBull0210ModeCtrlUnit_WAIT() {}

/* Chooses the next mode: ESCAPE when a timer passed its limit (field_0x174 above
 * m_params.field_0x74, or field_0x178 above 0); nothing more until field_0x169 is set;
 * ATK_CLOSERANGE when field_0x15C is below m_params.field_0x3C; CHASE when the turn to field_0x160
 * exceeds 90 degrees at or below half health or 45 degrees otherwise. Once the boss faces its
 * target within m_params.field_0x14 degrees (field_0x118), it starts event 2 * (point + 1), one
 * less when turning left, ending another one first (field_0x180 keeps the running event, -1 when
 * none), and when field_0x10 has run out it attacks: ATK_WAVERING at or below half health,
 * ATK_BREATH otherwise. */
bool BlackBull0210ModeCtrlUnit_WAIT::Update(float arg) {
    field_0x10 -= arg;
    if (field_0x10 < 0.0f) {
        field_0x10 = 0.0f;
    }

    float turn = m_blackBull0210Param->field_0x160 - m_blackBull0210Param->field_0x11C;
    while (std::fabs(turn) > lbl_805FAD38) {
        turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
    }

    if (m_blackBull0210Param->field_0x174 > m_blackBull0210Param->m_params.field_0x74 ||
        m_blackBull0210Param->field_0x178 > 0.0f) {
        m_blackBull0210Param->field_0x14 = 4; /* mode 4: ESCAPE */
        return false;
    }
    if (!m_blackBull0210Param->field_0x169) {
        return false;
    }
    if (m_blackBull0210Param->field_0x15C < m_blackBull0210Param->m_params.field_0x3C) {
        m_blackBull0210Param->field_0x14 = 13; /* mode 13: ATK_CLOSERANGE */
        return false;
    }
    if (m_blackBull0210Param->field_0x24 / m_blackBull0210Param->field_0x8 <= 0.5f) {
        if (std::fabs(turn) > 0.5f * lbl_805FAD38) {
            m_blackBull0210Param->field_0x14 = 3; /* mode 3: CHASE */
            return false;
        }
    } else {
        if (std::fabs(turn) > 0.25f * lbl_805FAD38) {
            m_blackBull0210Param->field_0x14 = 3; /* mode 3: CHASE */
            return false;
        }
    }
    float absAngle = std::fabs(m_blackBull0210Param->field_0x118);
    if (absAngle * (180.0f / lbl_805FAD38) > m_blackBull0210Param->m_params.field_0x14) {
        return false;
    }

    int event = (m_blackBull0210Param->field_0x18C + 1) * 2;
    if (turn < 0.0f) {
        event--;
    }
    if (m_blackBull0210Param->field_0x180 != -1 && m_blackBull0210Param->field_0x180 != event) {
        SetControl::Sleep(m_blackBull0210Param->field_0x180);
        m_blackBull0210Param->field_0x180 = -1;
    }
    if (m_blackBull0210Param->field_0x180 == -1) {
        SetControl::Wakeup(event);
        m_blackBull0210Param->field_0x180 = event;
    }

    if (field_0x10 > 0.0f) {
        return false;
    }
    if (m_blackBull0210Param->field_0x24 / m_blackBull0210Param->field_0x8 <= 0.5f) {
        m_blackBull0210Param->field_0x14 = 11; /* mode 11: ATK_WAVERING */
    } else {
        m_blackBull0210Param->field_0x14 = 10; /* mode 10: ATK_BREATH */
    }
    return false;
}

/* Modes 1, 3 to 11 and 13 to 15 select a unit; any other value, including 0, 2 and 12, gives
 * WAIT. */
BossCtrlUnit *BlackBull0210ModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    default:
        return new BlackBull0210ModeCtrlUnit_WAIT(m_blackBull0210Param);
    case 1:
        return new BlackBull0210ModeCtrlUnit_EDIT(m_blackBull0210Param);
    case 3:
        return new BlackBull0210ModeCtrlUnit_CHASE(m_blackBull0210Param);
    case 4:
        return new BlackBull0210ModeCtrlUnit_ESCAPE(m_blackBull0210Param);
    case 5:
        return new BlackBull0210ModeCtrlUnit_DIZZY(m_blackBull0210Param);
    case 6:
        return new BlackBull0210ModeCtrlUnit_GET_COMBO(m_blackBull0210Param);
    case 7:
        return new BlackBull0210ModeCtrlUnit_GET_ATK(m_blackBull0210Param);
    case 8:
        return new BlackBull0210ModeCtrlUnit_BELOW_HALF(m_blackBull0210Param);
    case 9:
        return new BlackBull0210ModeCtrlUnit_DEATH(m_blackBull0210Param);
    case 10:
        return new BlackBull0210ModeCtrlUnit_ATK_BREATH(m_blackBull0210Param);
    case 11:
        return new BlackBull0210ModeCtrlUnit_ATK_WAVERING(m_blackBull0210Param);
    case 13:
        return new BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE(m_blackBull0210Param);
    case 14:
        return new BlackBull0210ModeCtrlUnit_START(m_blackBull0210Param);
    case 15:
        return new BlackBull0210ModeCtrlUnit_MOVETEST(m_blackBull0210Param);
    }
}

BlackBull0210ModeCtrlUnit::~BlackBull0210ModeCtrlUnit() {}

bool BlackBull0210ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
