#ifndef GAME_EGGMECAMODECTRLUNIT_H
#define GAME_EGGMECAMODECTRLUNIT_H

#include "Game/BossCtrlUnit.h"
#include "Game/CharInfo.h"
#include "Game/CsdOneShot.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/PlayerManage.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_80074470.h"
#include "Game/AudioManager.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/SharedConstants.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include "Game/EggMecaCtrlUnit.h"
#include "Game/EggMecaVarParam.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_801F8040.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_804157E8_motion_range.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80109D64.h"
#include <cmath>
#include <dolphin/types.h>
#include "layout_check.h"

/* The mode units of the Egg Mecha bosses (class names and bases from RTTI): the units that
 * EggMecaModeCtrlUnit::CreateUnit (EggMecaModeCtrlUnit.cpp) creates for the mode in
 * BossVarParam::field_0xC. Their Update bodies request the next mode by storing its number in
 * BossVarParam::field_0x14, which BossModeCtrlUnit::Update moves to field_0xC and passes to
 * CreateUnit (see BossVarParam). All their methods are inline; the linker keeps the copies and
 * vtables of that file. The motions are numbered from the base id at BossVarParam::field_0x44.
 * The meanings of the modes are unknown beyond the class names, and the behaviour descriptions
 * below are inferred. */

class EggMecaModeCtrlUnit_WAIT : public EggMecaCtrlUnit {
  public:
    /* Blends to motion 13 and restarts the wait timer field_0xC at m_params.field_0x18. */
    EggMecaModeCtrlUnit_WAIT(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param), field_0xC(0.0f) {
        m_eggMecaParam->field_0x1B4 = 1;
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 13);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B5 = 0;
        m_eggMecaParam->field_0x18 = 0;
        m_eggMecaParam->field_0x249 = 0;
        m_eggMecaParam->field_0x200 = 0;
        field_0xC = m_eggMecaParam->m_params.field_0x18;
        m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0x0;
    }
    virtual ~EggMecaModeCtrlUnit_WAIT() {}

    /* Does nothing while the player passes fn_800B77A0. Otherwise counts field_0xC down to zero
     * and then picks the next mode by stage (lbl_8057D6A0's record field_0x0): stage 310 in
     * fn_802A9B60, stage 511 in fn_802A9800, and stage 411 here. In stage 411, while the player
     * is at or above m_params.field_0x118, the boss moves (mode 5) at a distance field_0x1F0 of
     * m_params.field_0x34 or more and otherwise returns to mode 2 unless it is already there.
     * Below that height, once field_0xC is zero, it drops bombs (mode 11, ATK_BOMB) closer
     * than m_params.field_0x30, shoots (mode 9) at m_params.field_0x34 or more when field_0x248
     * is set, and otherwise moves (mode 5) at half health or more or jumps (mode 13, ATK_JUMP)
     * below. */
    virtual bool Update(float arg) {
        boost::weak_ptr<CharInfo> player =
            fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
        boost::shared_ptr<CharInfo> playerInfo = player.lock();
        if (playerInfo && fn_800B77A0(playerInfo)) {
            return false;
        }
        field_0xC -= lbl_8057D6A0.field_0xC.field_0x14;
        if (field_0xC < 0.0f) {
            field_0xC = 0.0f;
        }
        switch (lbl_8057D6A0.field_0xA8.field_0x0) {
        case 310:
            fn_802A9B60();
            break;
        case 411: {
            EggMecaVarParam *param = m_eggMecaParam;
            if (param->m_params.field_0x118 <= param->field_0x1CC.y) {
                if (param->field_0x1F0 >= param->m_params.field_0x34) {
                    param->field_0x14 = 5;
                } else if (param->field_0xC != 2) {
                    param->field_0x14 = 2;
                }
            } else if (param->field_0x24 >= 0.5f * param->field_0x8) {
                if (0.0f == field_0xC) {
                    if (param->field_0x1F0 < param->m_params.field_0x30) {
                        param->field_0x14 = 11;
                    } else if (param->field_0x1F0 >= param->m_params.field_0x34) {
                        if (param->field_0x248) {
                            param->field_0x14 = 9;
                        }
                    } else {
                        param->field_0x14 = 5;
                    }
                }
            } else if (0.0f == field_0xC) {
                if (param->field_0x1F0 < param->m_params.field_0x30) {
                    param->field_0x14 = 11;
                } else if (param->field_0x1F0 >= param->m_params.field_0x34) {
                    if (param->field_0x248) {
                        param->field_0x14 = 9;
                    }
                } else {
                    param->field_0x14 = 13;
                }
            }
            break;
        }
        case 511:
            fn_802A9800();
            break;
        }
        return false;
    }

    /* Stage 511 (behaviour from the body). field_0x244 counts down to zero; at zero, unless the
     * boss faces field_0x1F4 within half of m_params.field_0xA8 degrees,
     * UnkManager_80109D64::EntryMessage is asked for entry 0xD8 and field_0x244 restarts at
     * m_params.field_0xAC. Once field_0xC is zero and the boss faces field_0x1F4 within half of
     * m_params.field_0xA4 degrees, it fires the laser (mode 12) at half health or more when
     * fn_802A9938 reports a clear line, and below half health dashes (mode 6) when closer than
     * m_params.field_0x30 or without a clear line and fires otherwise. Returns false; WAIT's Update
     * ignores the result (bool return type inferred from the zero it leaves in r3). */
    bool fn_802A9800() {
        EggMecaVarParam *param = m_eggMecaParam;
        if (0.0f == param->field_0x244) {
            if (!fn_802A9AF0()) {
                UnkManager_80109D64::Instance()->EntryMessage(0xD8, 0, 0, 0);
                m_eggMecaParam->field_0x244 = m_eggMecaParam->m_params.field_0xAC;
            }
        } else {
            param->field_0x244 -= lbl_8057D6A0.field_0xC.field_0x14;
            if (m_eggMecaParam->field_0x244 < 0.0f) {
                m_eggMecaParam->field_0x244 = 0.0f;
            }
        }
        if (0.0f == field_0xC && fn_802A9A80()) {
            param = m_eggMecaParam;
            if (param->field_0x24 >= 0.5f * param->field_0x8) {
                if (fn_802A9938()) {
                    m_eggMecaParam->field_0x14 = 12;
                }
            } else if (param->field_0x1F0 < param->m_params.field_0x30 || !fn_802A9938()) {
                m_eggMecaParam->field_0x14 = 6;
            } else {
                m_eggMecaParam->field_0x14 = 12;
            }
        }
        return false;
    }

    /* Whether the segment from the midpoint of motion nodes 32 and 31 to field_0x1CC meets
     * nothing, or meets it less than 10 units from field_0x1CC (the squared distance is below
     * 100; behaviour from the body). */
    bool fn_802A9938() {
        RwMatrix matrix;
        MotionTransform *transform = fn_80415E70(m_eggMecaParam->field_0x3C, 32);
        fn_80016390(&matrix, &transform->matrix);
        Vector3 midpoint(fn_800169F8(&matrix.pos));
        transform = fn_80415E70(m_eggMecaParam->field_0x3C, 31);
        fn_80016390(&matrix, &transform->matrix);
        midpoint += fn_800169F8(&matrix.pos);
        midpoint *= 0.5f;
        Sonicteam::System::Geometry::Line segment(midpoint, m_eggMecaParam->field_0x1CC);
        SonicteamUSA::System::Collision::CollisionResult *hit =
            ProbeWorldSingleton::Instance()->fn_80021E24(&segment, 1, 0, 0, 0);
        if (hit == 0) {
            return true;
        }
        bool clear = false;
        if (hit->GetHit() != 0) {
            Vector3 hitPosition(hit->GetHit()->GetPoint());
            clear = Vector3(hitPosition - m_eggMecaParam->field_0x1CC).LengthSquared() < 100.0f;
        }
        delete hit;
        return clear;
    }

    /* Whether the boss faces field_0x1F4 within half of m_params.field_0xA4 degrees. */
    bool fn_802A9A80() {
        return fn_8000A980(fn_8040E99C(m_eggMecaParam->field_0x1F4 -
                                       m_eggMecaParam->m_charInfo->m_rotation.y)) <
               0.5f * m_eggMecaParam->m_params.field_0xA4 * (lbl_805FAD38 / 180.0f);
    }

    /* Whether the boss faces field_0x1F4 within half of m_params.field_0xA8 degrees. */
    bool fn_802A9AF0() {
        return fn_8000A980(fn_8040E99C(m_eggMecaParam->field_0x1F4 -
                                       m_eggMecaParam->m_charInfo->m_rotation.y)) <
               0.5f * m_eggMecaParam->m_params.field_0xA8 * (lbl_805FAD38 / 180.0f);
    }

    /* Stage 310 (behaviour from the body): once field_0xC is zero, dashes (mode 6, keeping the
     * start position in field_0x210) when closer than m_params.field_0x30 and facing
     * field_0x1F4 within pi/8, shoots (mode 9) at m_params.field_0x34 or more when field_0x248
     * is set, and otherwise moves (mode 5) at half health or more or attacks with mode 10
     * below. Returns false; WAIT's Update ignores the result (bool return type inferred from
     * the zero it leaves in r3). */
    bool fn_802A9B60() {
        if (m_eggMecaParam->field_0x24 >= 0.5f * m_eggMecaParam->field_0x8) {
            if (0.0f == field_0xC) {
                if (m_eggMecaParam->field_0x1F0 < m_eggMecaParam->m_params.field_0x30 &&
                    fn_8000A980(fn_8040E99C(m_eggMecaParam->field_0x1F4 -
                                            m_eggMecaParam->m_charInfo->m_rotation.y)) <
                        0.125f * lbl_805FAD38) {
                    m_eggMecaParam->field_0x14 = 6;
                    m_eggMecaParam->field_0x210 = m_eggMecaParam->m_charInfo->m_position;
                } else if (m_eggMecaParam->field_0x1F0 >= m_eggMecaParam->m_params.field_0x34) {
                    if (m_eggMecaParam->field_0x248) {
                        m_eggMecaParam->field_0x14 = 9;
                    }
                } else {
                    m_eggMecaParam->field_0x14 = 5;
                }
            }
        } else if (0.0f == field_0xC) {
            if (m_eggMecaParam->field_0x1F0 < m_eggMecaParam->m_params.field_0x30 &&
                fn_8000A980(fn_8040E99C(m_eggMecaParam->field_0x1F4 -
                                        m_eggMecaParam->m_charInfo->m_rotation.y)) <
                    0.125f * lbl_805FAD38) {
                m_eggMecaParam->field_0x14 = 6;
                m_eggMecaParam->field_0x210 = m_eggMecaParam->m_charInfo->m_position;
            } else if (m_eggMecaParam->field_0x1F0 >= m_eggMecaParam->m_params.field_0x34) {
                if (m_eggMecaParam->field_0x248) {
                    m_eggMecaParam->field_0x14 = 9;
                }
            } else {
                m_eggMecaParam->field_0x14 = 10;
            }
        }
        return false;
    }

    /* 0x0C */ float field_0xC;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_WAIT, 0x20);

class EggMecaModeCtrlUnit_EDIT : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_EDIT(EggMecaVarParam *param) : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 13);
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
    }
    virtual ~EggMecaModeCtrlUnit_EDIT() {}
    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_EDIT, 0x1C);

/* Waits after a hit: returns to mode 2 (WAIT) once the boss has been hit field_0x24 times, its
 * field_0x1FC passes m_params.field_0x2C, or field_0xC passes m_params.field_0x18. */
class EggMecaModeCtrlUnit_GET_COMBO : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_GET_COMBO(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        m_eggMecaParam->field_0x1B4 = 1;
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 13);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        field_0xC = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_GET_COMBO() {}
    virtual bool Update(float arg) {
        if (m_eggMecaParam->field_0x1FC > m_eggMecaParam->m_params.field_0x2C) {
            m_eggMecaParam->field_0x18 = 1;
            m_eggMecaParam->field_0x200 = 0;
            m_eggMecaParam->field_0x14 = 2;
            return false;
        }
        if (m_eggMecaParam->field_0x200 >= m_eggMecaParam->m_params.field_0x24) {
            m_eggMecaParam->field_0x18 = 1;
            m_eggMecaParam->field_0x200 = 0;
            m_eggMecaParam->field_0x14 = 2;
            return false;
        }
        field_0xC += arg;
        if (field_0xC > m_eggMecaParam->m_params.field_0x18) {
            m_eggMecaParam->field_0x18 = 1;
            m_eggMecaParam->field_0x200 = 0;
            m_eggMecaParam->field_0x14 = 2;
        }
        return false;
    }

    /* 0x0C */ float field_0xC;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_GET_COMBO, 0x20);

class EggMecaModeCtrlUnit_GET_ATK : public EggMecaCtrlUnit {
  public:
    /* Plays the hit motion 5 from its start, blending into it unless it is already playing,
     * marks the boss as hit (BossVarParam::field_0x18) and counts the hit in field_0x200. */
    EggMecaModeCtrlUnit_GET_ATK(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        u16 motionId = m_eggMecaParam->field_0x44 + 5;
        u16 current = fn_80415CDC(m_eggMecaParam->field_0x3C, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_PARA, -1, -1);
            fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 5);
            stMtnRequestBlendRatio(m_eggMecaParam->field_0x3C, 0, 0.0f);
            fn_80415F98(m_eggMecaParam->field_0x3C, 0, 30, 0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_eggMecaParam->field_0x3C, 0, 0.0f);
        }
        m_eggMecaParam->field_0x18 = 1;
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
        m_eggMecaParam->field_0x200++;
#ifndef SHADOW_MATCHING
        //! @bug The original never initializes field_0xC, yet the first Update adds to it
        //! because the boss is now marked as hit (the load at USA (GUPE8P) 0x802A9F94). Builds
        //! without SHADOW_MATCHING start the count at zero.
        field_0xC = 0.0f;
#endif
    }
    virtual ~EggMecaModeCtrlUnit_GET_ATK() {
        m_eggMecaParam->field_0x18 = 0;
    }

    /* While the boss is marked as hit, clears the mark once field_0xC passes m_params.field_0x1C
     * and field_0x1FC is at most m_params.field_0x2C. When the motion ends, requests mode 3
     * (GET_COMBO); within its last 4 frames it hands over to node 0x1392 over a quarter of the
     * frames left. */
    virtual bool Update(float arg) {
        if (m_eggMecaParam->field_0x18) {
            field_0xC += lbl_8057D6A0.field_0xC.field_0xC;
            if (field_0xC > m_eggMecaParam->m_params.field_0x1C &&
                m_eggMecaParam->field_0x1FC <= m_eggMecaParam->m_params.field_0x2C) {
                m_eggMecaParam->field_0x18 = 0;
            }
        }
        if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            stMtnAbortBlend(m_eggMecaParam->field_0x3C, 0);
            m_eggMecaParam->field_0x14 = 3;
        } else {
            MotionRange range;
            fn_80415D40(m_eggMecaParam->field_0x3C, 0, &range);
            if (range.currentFrame > range.endFrame - 4.0f) {
                fn_80415F98(m_eggMecaParam->field_0x3C, 0, 0x1392, 0.0f,
                            (range.endFrame - range.currentFrame) / 4.0f);
            }
        }
        return false;
    }

    /* 0x0C */ float field_0xC;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_GET_ATK, 0x20);

class EggMecaModeCtrlUnit_MOVE : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_MOVE(EggMecaVarParam *param) : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 15);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 0;
        m_eggMecaParam->field_0x1B5 = 0;
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_MOVE() {}
    virtual bool Update(float arg) {
        fn_802AA140();
        return false;
    }

    /* In stage 411 with the player at or above m_params.field_0x118, returns to mode 2 closer
     * than m_params.field_0x30. Otherwise dashes (mode 6, keeping the start position in
     * field_0x210) closer than m_params.field_0x30, and shoots (mode 9) at m_params.field_0x34
     * or more when field_0x248 is set (behaviour from the body). */
    void fn_802AA140() {
        if (lbl_8057D6A0.field_0xA8.field_0x0 == 411 &&
            m_eggMecaParam->m_params.field_0x118 <= m_eggMecaParam->field_0x1CC.y) {
            if (m_eggMecaParam->field_0x1F0 < m_eggMecaParam->m_params.field_0x30) {
                m_eggMecaParam->field_0x14 = 2;
            }
        } else {
            EggMecaVarParam *param = m_eggMecaParam;
            if (param->field_0x1F0 < param->m_params.field_0x30) {
                param->field_0x14 = 6;
                m_eggMecaParam->field_0x210 = m_eggMecaParam->m_charInfo->m_position;
                return;
            }
            if (param->field_0x1F0 >= param->m_params.field_0x34 && param->field_0x248) {
                param->field_0x14 = 9;
            }
        }
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_MOVE, 0x1C);

class EggMecaModeCtrlUnit_DASH : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_DASH(EggMecaVarParam *param) : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 19);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 0;
        m_eggMecaParam->field_0x1B5 = 0;
        m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0x4;
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_DASH() {}

    /* Drives the boss along its heading at m_params.field_0x54 (fn_804103E8 with
     * m_params.field_0x58), checks for the end of the dash and plays sound 0x7C2F. */
    virtual bool Update(float arg) {
        Vector3 velocity(lbl_805E07A0);
        fn_801F8040(&velocity.x, &velocity.z, m_eggMecaParam->m_charInfo->m_rotation.y,
                    -m_eggMecaParam->m_params.field_0x54);
        m_eggMecaParam->m_charInfo->field_0x18.y = 0.0f;
        fn_804103E8(&m_eggMecaParam->m_charInfo->m_position,
                    &m_eggMecaParam->m_charInfo->field_0x18, &velocity,
                    m_eggMecaParam->m_params.field_0x58, lbl_8057D6A0.field_0xC.field_0x14);
        fn_802AA344();
        AudioManager::Instance()->Play(0x7C2F, &m_eggMecaParam->m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
        return false;
    }

    /* Ends the dash with mode 13 when field_0x1CC is within m_params.field_0x44 plus
     * m_params.field_0x48 and the boss faces field_0x1F4 within half of m_params.field_0x50
     * degrees, or when the boss has run m_params.field_0x30 less that sum from field_0x210
     * (behaviour from the body). */
    void fn_802AA344() {
        EggMecaVarParam *param = m_eggMecaParam;
        float reach = param->m_params.field_0x44 + param->m_params.field_0x48;
        float turn = fn_8000A980(fn_8040E99C(param->field_0x1F4 - param->m_charInfo->m_rotation.y));
        if ((m_eggMecaParam->field_0x1CC - m_eggMecaParam->m_charInfo->m_position)
                    .LengthSquared() <= reach * reach &&
            turn <= 0.5f * m_eggMecaParam->m_params.field_0x50 * (lbl_805FAD38 / 180.0f)) {
            m_eggMecaParam->field_0x14 = 13;
            return;
        }
        param = m_eggMecaParam;
        float limit = param->m_params.field_0x30 - reach;
        if ((param->field_0x210 - param->m_charInfo->m_position).LengthSquared() >= limit * limit) {
            m_eggMecaParam->field_0x14 = 13;
        }
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_DASH, 0x1C);

/* The hammer attack: motion 1, then motion 2, then mode 2. */
class EggMecaModeCtrlUnit_ATK_HAMMER : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_HAMMER(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 1);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
    }
    virtual ~EggMecaModeCtrlUnit_ATK_HAMMER() {}
    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            u16 current = fn_80415CDC(m_eggMecaParam->field_0x3C, 0);
            if (current == (u16)(m_eggMecaParam->field_0x44 + 1)) {
                fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 2);
            } else if (current == (u16)(m_eggMecaParam->field_0x44 + 2)) {
                m_eggMecaParam->field_0x14 = 2;
            }
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_HAMMER, 0x1C);

/* The shooting attack: motions 10, 11 and 12 in turn, then mode 2. */
class EggMecaModeCtrlUnit_ATK_SHOOT : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_SHOOT(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 10);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 0;
        m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0xC;
        AudioManager::Instance()->Play(0x7C36, &m_eggMecaParam->m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }
    virtual ~EggMecaModeCtrlUnit_ATK_SHOOT() {}

    /* At the end of motion 10 starts motion 11, sets field_0x220, plays sound 0x7C37 and in stages
     * 310 and 411 asks UnkManager_80109D64::EntryMessage for entry 0xC0 or 0xCC; at the end of
     * motion 11 starts motion 12 and plays sound 0x7C38; at the end of any other motion requests
     * mode 2. */
    virtual bool Update(float arg) {
        u16 current = fn_80415CDC(m_eggMecaParam->field_0x3C, 0);
        if (current == (u16)(m_eggMecaParam->field_0x44 + 10)) {
            if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 11);
                stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
                m_eggMecaParam->field_0x220 = 1;
                AudioManager::Instance()->Play(0x7C37, &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_eggMecaParam->field_0x1B5 = 1;
                switch (lbl_8057D6A0.field_0xA8.field_0x0) {
                case 310:
                    UnkManager_80109D64::Instance()->EntryMessage(0xC0, 0, 0, 0);
                    break;
                case 411:
                    UnkManager_80109D64::Instance()->EntryMessage(0xCC, 0, 0, 0);
                    break;
                case 511:
                    break;
                }
            }
        } else if (current == (u16)(m_eggMecaParam->field_0x44 + 11)) {
            if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 12);
                stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
                m_eggMecaParam->field_0x1B5 = 0;
                m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0x0;
                AudioManager::Instance()->Play(0x7C38, &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        } else if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_eggMecaParam->field_0x14 = 2;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_SHOOT, 0x1C);

class EggMecaModeCtrlUnit_ATK_MOVE : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_MOVE(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 18);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 0;
        m_eggMecaParam->field_0x18 = 1;
        m_eggMecaParam->field_0x249 = 1;
        field_0xC = 0.0f;
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_ATK_MOVE() {}

    /* Requests mode 2 once field_0xC reaches m_params.field_0xB0. */
    virtual bool Update(float arg) {
        field_0xC += lbl_8057D6A0.field_0xC.field_0x14;
        if (field_0xC >= m_eggMecaParam->m_params.field_0xB0) {
            m_eggMecaParam->field_0x14 = 2;
        }
        return false;
    }

    /* 0x0C */ float field_0xC;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_MOVE, 0x20);

class EggMecaModeCtrlUnit_ATK_BOMB : public EggMecaCtrlUnit {
  public:
    /* Starts motion 1 and launches m_params.field_0xCC bombs around the boss at even angles from
     * its heading, at the speed m_params.field_0xDC below half health and 0 otherwise; plays
     * sound 0x7C3A and asks UnkManager_80109D64::EntryMessage for entry 0xCB. */
    EggMecaModeCtrlUnit_ATK_BOMB(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 1);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 0;
        m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0x0;
        if (m_eggMecaParam->m_params.field_0xCC > 0) {
            float speed;
            float step = 2.0f * lbl_805FAD38 / m_eggMecaParam->m_params.field_0xCC;
            if (m_eggMecaParam->field_0x24 < 0.5f * m_eggMecaParam->field_0x8) {
                speed = m_eggMecaParam->m_params.field_0xDC;
            } else {
                speed = 0.0f;
            }
            for (int i = 0; i < m_eggMecaParam->m_params.field_0xCC; i++) {
                m_eggMecaParam->m_ctrlUnits->PushBack(boost::shared_ptr<BossCtrlUnit>(
                    new EggMecaCtrlUnit_Bomb(m_eggMecaParam, m_eggMecaParam->m_charInfo->m_position,
                                             step * i + m_eggMecaParam->m_charInfo->m_rotation.y,
                                             speed)));
            }
        }
        AudioManager::Instance()->Play(0x7C3A, &m_eggMecaParam->m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
        UnkManager_80109D64::Instance()->EntryMessage(0xCB, 0, 0, 0);
    }
    virtual ~EggMecaModeCtrlUnit_ATK_BOMB() {}
    /* At the end of motion 1, start motion 2 and play sound 0x7C3B. At the end of any
     * other motion, request mode 2. */
    virtual bool Update(float arg) {
        u16 current = fn_80415CDC(m_eggMecaParam->field_0x3C, 0);
        EggMecaVarParam *param = m_eggMecaParam;

        /* Matching workaround: start with the boss-relative motion number and add the
         * base to the 16-bit ID. A single initializer changes the comparison registers.
         * Revisit if the original boss motion interface is recovered. */
        u16 openingMotion = 1;
        openingMotion += param->field_0x44;

        if (current == openingMotion) {
            if (stMtnControlWorkFlag(param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 2);
                stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
                AudioManager::Instance()->Play(0x7C3B, &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        } else if (stMtnControlWorkFlag(param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_eggMecaParam->field_0x14 = 2;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_BOMB, 0x1C);

/* The laser attack: motion 3, then motion 4 while both lasers fire. */
class EggMecaModeCtrlUnit_ATK_LASER : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_LASER(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 3);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
        m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0x10;
    }
    virtual ~EggMecaModeCtrlUnit_ATK_LASER() {}

    /* At the end of motion 3, start motion 4, ask both lasers to charge
     * (EggMecaVarParam::field_0x234) and play sound 0x7C3C. During other motions, play sound
     * 0x7C3D while the first laser fires and request mode 2 when both lasers are off. */
    virtual bool Update(float arg) {
        u16 current = fn_80415CDC(m_eggMecaParam->field_0x3C, 0);
        EggMecaVarParam *param = m_eggMecaParam;

        /* Matching workaround: add the motion base as in ATK_BOMB::Update above. */
        u16 openingMotion = 3;
        openingMotion += param->field_0x44;

        if (current == openingMotion) {
            if (stMtnControlWorkFlag(param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 4);
                stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
                m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0x14;
                m_eggMecaParam->field_0x234[1] = 1;
                m_eggMecaParam->field_0x234[0] = 1;
                AudioManager::Instance()->Play(0x7C3C, &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        } else if (param->field_0x23C[0] == 2) {
            AudioManager::Instance()->Play(0x7C3D, &param->m_charInfo->m_position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        } else if (param->field_0x23C[0] == 0 && param->field_0x23C[1] == 0) {
            param->field_0x14 = 2;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_LASER, 0x1C);

class EggMecaModeCtrlUnit_ATK_JUMP : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_JUMP(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 7);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
        // Case 411 has no break, so stage 411 requests message 0xD7 twice.
        switch (lbl_8057D6A0.field_0xA8.field_0x0) {
        case 310:
            UnkManager_80109D64::Instance()->EntryMessage(0xBF, 0, 0, 0);
            break;
        case 411:
            UnkManager_80109D64::Instance()->EntryMessage(0xD7, 0, 0, 0);
        case 511:
            UnkManager_80109D64::Instance()->EntryMessage(0xD7, 0, 0, 0);
            break;
        }
        AudioManager::Instance()->Play(0x7C33, &m_eggMecaParam->m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }
    virtual ~EggMecaModeCtrlUnit_ATK_JUMP() {}

    /* Motion 7 crouches; at its end the boss jumps (motion 8) towards the player under the
     * gravity m_params.field_0x4C. On landing it plays motion 9, sound 0x7C34 and a rumble; the
     * landing motion adds a shock wave when the motion event payload asks for one and ends
     * with mode 2. */
    virtual bool Update(float arg) {
        u16 current = fn_80415CDC(m_eggMecaParam->field_0x3C, 0);
        EggMecaVarParam *param = m_eggMecaParam;
        if (current == (u16)(param->field_0x44 + 7)) {
            if (stMtnControlWorkFlag(param->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                param = m_eggMecaParam;
                if (fn_802AB15C(&param->m_charInfo->field_0x18,
                                param->field_0x1F0 - param->m_params.field_0x48,
                                param->m_params.field_0x38, param->m_charInfo->m_rotation.y,
                                param->m_params.field_0x4C)) {
                    stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS,
                                                -1, -1);
                    fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 8);
                    stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
                    m_eggMecaParam->m_charInfo->field_0x24 =
                        Vector3(0.0f, -m_eggMecaParam->m_params.field_0x4C, 0.0f);
                    fn_804103E8(&m_eggMecaParam->m_charInfo->m_position,
                                &m_eggMecaParam->m_charInfo->field_0x18,
                                &m_eggMecaParam->m_charInfo->field_0x24, 0.0f,
                                lbl_8057D6A0.field_0xC.field_0x14);
                }
            }
        } else if (current == (u16)(param->field_0x44 + 8)) {
            fn_804103E8(&param->m_charInfo->m_position, &param->m_charInfo->field_0x18,
                        &param->m_charInfo->field_0x24, 0.0f, lbl_8057D6A0.field_0xC.field_0x14);
            if (m_eggMecaParam->m_charInfo->m_position.y <= 0.0f) {
                m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
                m_eggMecaParam->m_charInfo->field_0x18.y = 0.0f;
                stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 9);
                stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
                m_eggMecaParam->field_0x1B5 = 0;
                m_eggMecaParam->field_0x1C8 = m_eggMecaParam->m_params.field_0x8;
                AudioManager::Instance()->Play(0x7C34, &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                fn_8034DE08(8, &m_eggMecaParam->m_charInfo->m_position, -2);
            }
        } else {
            if (param->field_0x21C) {
                if (param->field_0x21C->field_0x0 == 1) {
                    m_eggMecaParam->m_ctrlUnits->PushBack(boost::shared_ptr<BossCtrlUnit>(
                        new EggMecaCtrlUnit_ShockWave(m_eggMecaParam, 1)));
                    AudioManager::Instance()->Play(0x7C35, &m_eggMecaParam->m_charInfo->m_position,
                                                   0, SE_OPTION_POSITION);
                }
                m_eggMecaParam->field_0x21C = 0;
            }
            if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_eggMecaParam->field_0x14 = 2;
            }
        }
        return false;
    }

    /* Sets velocity for a jump of the given height that covers distance along angle under
     * gravity: the upward speed reaches height, and the horizontal speed is distance over the
     * later time the jump returns to the ground. Returns false without a positive flight time
     * (behaviour from the body). */
    bool fn_802AB15C(Vector3 *velocity, float distance, float height, float angle, float gravity) {
        velocity->y = std::sqrt(2.0f * gravity * height);
        float root0;
        float root1;
        float time;
        if (fn_8003B7AC(&root0, &root1, 0.5f * -gravity, velocity->y, 0.0f)) {
            time = root0 > root1 ? root0 : root1;
        } else {
            return false;
        }
        if (time == 0.0f) {
            return false;
        }
        fn_801F8040(&velocity->x, &velocity->z, angle, -(distance / time));
        return true;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_JUMP, 0x1C);

class EggMecaModeCtrlUnit_START : public EggMecaCtrlUnit {
  public:
    /* Plays the opening motion 14 with camera motion 25, clears BossVarParam::field_0x1A, sets
     * field_0x24A and passes the boss's CSD file with "bchara" and "open" to fn_8035367C; the
     * destructor restores the three flags. */
    EggMecaModeCtrlUnit_START(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 14);
        m_eggMecaParam->field_0x18 = 1;
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
        m_eggMecaParam->AddCtrlUnit(
            new BossCtrlUnit_PlayCameraMotion(m_eggMecaParam, 25, 0.5f, 0.5f));
        m_eggMecaParam->field_0x1A = 0;
        m_eggMecaParam->field_0x24A = 1;
        fn_8035367C("CsdFiles/BChara_EBreaker", "bchara", "open");
    }
    virtual ~EggMecaModeCtrlUnit_START() {
        m_eggMecaParam->field_0x18 = 0;
        m_eggMecaParam->field_0x1A = 1;
        m_eggMecaParam->field_0x24A = 0;
    }

    /* Requests mode 2 at the end of the opening motion. */
    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_eggMecaParam->field_0x14 = 2;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_START, 0x1C);

/* The half-health event: the motion m_params.field_0x114 with camera motion
 * m_params.field_0x110, then motion 13, then mode 2. */
class EggMecaModeCtrlUnit_BELOW_HALF : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_BELOW_HALF(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 20.0f);
        fn_80417568(m_eggMecaParam->field_0x3C,
                    m_eggMecaParam->field_0x44 + m_eggMecaParam->m_params.field_0x114);
        m_eggMecaParam->field_0x18 = 1;
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
        m_eggMecaParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_eggMecaParam, m_eggMecaParam->m_params.field_0x110, 0.0f, 0.0f));
        m_eggMecaParam->field_0x1A = 0;
        m_eggMecaParam->field_0x24A = 1;
        m_eggMecaParam->field_0x24B = 1;
        switch (lbl_8057D6A0.field_0xA8.field_0x0) {
        case 310:
            UnkManager_80109D64::Instance()->EntryMessage(0xBD, 0, 0, 0);
            break;
        case 411:
            UnkManager_80109D64::Instance()->EntryMessage(0xC9, 0, 0, 0);
            break;
        case 511:
            UnkManager_80109D64::Instance()->EntryMessage(0xD5, 0, 0, 0);
            break;
        }
    }
    virtual ~EggMecaModeCtrlUnit_BELOW_HALF() {
        m_eggMecaParam->field_0x18 = 0;
        m_eggMecaParam->field_0x1A = 1;
        m_eggMecaParam->field_0x24A = 0;
        m_eggMecaParam->field_0x24B = 0;
    }

    /* At the end of the event motion starts motion 13 and puts the boss on the ground below
     * node 0xD48; at the end of motion 13 requests mode 2. */
    virtual bool Update(float arg) {
        u16 eventMotion = m_eggMecaParam->field_0x44 + m_eggMecaParam->m_params.field_0x114;
        if (eventMotion == fn_80415CDC(m_eggMecaParam->field_0x3C, 0)) {
            if (stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 13);
                RwMatrix matrix;
                MotionTransform *transform = fn_80415E70(m_eggMecaParam->field_0x3C, 0xD48);
                fn_80016390(&matrix, &transform->matrix);
                m_eggMecaParam->m_charInfo->m_position.x = matrix.pos.x;
                m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
                m_eggMecaParam->m_charInfo->m_position.z = matrix.pos.z;
            }
        } else {
            u16 landingMotion = m_eggMecaParam->field_0x44 + 13;
            if (landingMotion == fn_80415CDC(m_eggMecaParam->field_0x3C, 0) &&
                stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_eggMecaParam->field_0x14 = 2;
            }
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_BELOW_HALF, 0x1C);

/* The defeat: motion 6 with camera motion 24 and effect 0x228 at node 40. */
class EggMecaModeCtrlUnit_DEATH : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_DEATH(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_finished(false) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_eggMecaParam->field_0x3C, 0, 10.0f);
        fn_80417568(m_eggMecaParam->field_0x3C, m_eggMecaParam->field_0x44 + 6);
        m_eggMecaParam->field_0x18 = 1;
        m_eggMecaParam->field_0x1B4 = 1;
        m_eggMecaParam->field_0x1B5 = 1;
        m_eggMecaParam->AddCtrlUnit(
            new BossCtrlUnit_PlayCameraMotion(m_eggMecaParam, 24, 1.0f, 1.0f));
        m_eggMecaParam->field_0x1A = 0;
        m_eggMecaParam->field_0x24A = 1;
        m_eggMecaParam->field_0x24B = 1;
        switch (lbl_8057D6A0.field_0xA8.field_0x0) {
        case 310:
            UnkManager_80109D64::Instance()->EntryMessage(0xBE, 0, 0, 0);
            break;
        case 411:
            UnkManager_80109D64::Instance()->EntryMessage(0xCA, 0, 0, 0);
            break;
        case 511:
            UnkManager_80109D64::Instance()->EntryMessage(0xD6, 0, 0, 0);
            break;
        }
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<Effect::System::EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0x228);

        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());
        if (effect) {
            Matrix34 matrix;
            MotionTransform *transform = fn_80415E70(m_eggMecaParam->field_0x3C, 40);
            fn_80016370(&matrix, &transform->matrix);
            fn_80425E68(effect.get(), matrix);
            effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
    }
    virtual ~EggMecaModeCtrlUnit_DEATH() {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }

    /* When a motion event payload is pending (EggMecaVarParam::field_0x21C), calls
     * fn_8034DF48(8, -2) and clears it; once at the end of the motion, calls
     * fn_80175EEC(StageAction::Goal, false). */
    virtual bool Update(float arg) {
        if (m_eggMecaParam->field_0x21C) {
            fn_8034DF48(8, -2);
            m_eggMecaParam->field_0x21C = 0;
        }
        if (!m_finished &&
            stMtnControlWorkFlag(m_eggMecaParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Goal, false);
            m_finished = true;
        }
        return false;
    }

    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x14 */ bool m_finished; /* set by Update after it calls fn_80175EEC (name inferred) */
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_DEATH, 0x28);

#endif
