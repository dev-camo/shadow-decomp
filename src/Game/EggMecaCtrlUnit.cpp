/* The control units of the Egg Mecha bosses (class names from RTTI). File name inferred from the
 * classes. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/AngleConversion.h"
#include "Game/BossCtrlUnit.h"
#include "Game/CameraModeFixLookChar.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/EggMecaCtrlUnit.h"
#include "Game/EggMecaVarParam.h"
#include "Game/EnemyDispCommon.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_80038198.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_801F8040.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_8040CBF8.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/MotionCallbackContainer.h"
#include "Game/Player.h"
#include "Game/PlayerManage.h"
#include "Game/SetClumpWorld.h"
#include "Game/SharedConstants.h"
#include "Game/UnkBossCharaColliImpl_8017956C.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/WrapAngle.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cmath>
#include <string>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using PJSCamera::CameraModeFixLookChar;
using PJSCamera::ExternalCameraRequest;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResultList;

EggMecaCtrlUnit_GetStatus::EggMecaCtrlUnit_GetStatus(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 0;

    boost::weak_ptr<CharInfo> player = fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_eggMecaParam->field_0x1D8 = m_eggMecaParam->field_0x1CC = playerInfo->m_position;
    }
    //! @bug field_0x1CC and field_0x1D8 are set only when the player locks, but Update reads them
    //! every frame. Each boss constructs this unit once.
#ifndef SHADOW_MATCHING
    else {
        m_eggMecaParam->field_0x1D8 = m_eggMecaParam->field_0x1CC = Fn8040Vector3(0.0f, 0.0f, 0.0f);
    }
#endif
}

EggMecaCtrlUnit_GetStatus::~EggMecaCtrlUnit_GetStatus() {}

bool EggMecaCtrlUnit_GetStatus::Update(float arg) {
    m_eggMecaParam->field_0x1D8 = m_eggMecaParam->field_0x1CC;

    boost::weak_ptr<CharInfo> player = fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_eggMecaParam->field_0x1E4 = playerInfo->m_position;
        if (!m_eggMecaParam->field_0x1B6) {
            m_eggMecaParam->field_0x1CC = playerInfo->m_position;
        }
        if (fn_800B7AD0(playerInfo)) {
            m_eggMecaParam->field_0x1F8 = 1;
        } else {
            m_eggMecaParam->field_0x1F8 = 0;
        }
    }

    Fn8040Vector3 offset(m_eggMecaParam->field_0x1CC - m_eggMecaParam->field_0x1D8);
    if (fn_8040CF50(offset) > m_eggMecaParam->m_params.field_0x28 * arg) {
        offset = fn_8040CEE8(offset) * m_eggMecaParam->m_params.field_0x28 * arg;
        m_eggMecaParam->field_0x1CC = m_eggMecaParam->field_0x1D8 + offset;
    }

    offset = m_eggMecaParam->field_0x1CC - m_eggMecaParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_eggMecaParam->field_0x1F0 = fn_8040CF50(offset);
    m_eggMecaParam->field_0x1F4 = fn_80016260(-offset.x, -offset.z);
    return false;
}

/* Binds fn_802A6388 to the second callback of the first probe's attack object and fn_802A634C to
 * the first callback of the second probe's, whose UnkSlot20 also gets 0x40004 and -1. The attack
 * objects are not checked for null, and the variables must have at least the probes used. */
EggMecaCtrlUnit_AttackCallback::EggMecaCtrlUnit_AttackCallback(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 0;

    UnkPtrList_80028B30<CharaColliBase>::Iterator it;
    boost::weak_ptr<CharaColliAttack> attackWeak;
    boost::shared_ptr<CharaColliAttack> attack;
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    int index;
    for (it = m_eggMecaParam->field_0x54->m_probes.Begin(), index = 0;
         it != m_eggMecaParam->field_0x54->m_probes.End(); it++, index++) {
        attackWeak = fn_800C42D0(world, *it);
        attack = attackWeak.lock();
        switch (index) {
        case 0:
            attack->field_0x1C =
                AttackCallback(boost::bind(&EggMecaCtrlUnit_AttackCallback::fn_802A6388, this, _1));
            break;
        case 1:
            (*it)->UnkSlot20(0x40004, -1);
            attack->field_0x10 =
                AttackCallback(boost::bind(&EggMecaCtrlUnit_AttackCallback::fn_802A634C, this, _1));
            break;
        }
    }
}

EggMecaCtrlUnit_AttackCallback::~EggMecaCtrlUnit_AttackCallback() {}

bool EggMecaCtrlUnit_AttackCallback::Update(float arg) {
    return false;
}

/* While the variables' field_0x19 is set the hit is refused (result 5). Otherwise the hit is
 * accepted (result 1): a damage effect unit and effect 0x225 at the hit position are created, the
 * health in field_0x24 drops by the attack's damage (field_0x50) but not below 0, field_0x1FC
 * gains the damage, and the damage times m_params.field_0x20 is added to the first entry of the
 * manager's field_0x70C. The requested mode (field_0x14) becomes 0x10 when the health is used up,
 * 0xF when it falls below half of field_0x8, and 4 when the attack object of field_0x0 has bit 3
 * of field_0x40 (behaviour from the body; meanings inferred). That attack object is not checked
 * for null. */
void EggMecaCtrlUnit_AttackCallback::fn_802A6388(AttackCallbackParam &param) {
    if (m_eggMecaParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;

    m_eggMecaParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_eggMecaParam));
    Fn8040Vector3 effectVector(lbl_805E07A0);
    fn_801A1F54(&param.field_0x18, &effectVector, 0x225);

    float previousHealth = m_eggMecaParam->field_0x24;
    m_eggMecaParam->field_0x24 = previousHealth - param.field_0x50;
    if (m_eggMecaParam->field_0x24 < 0.0f) {
        m_eggMecaParam->field_0x24 = 0.0f;
    }
    float health = m_eggMecaParam->field_0x24;
    m_eggMecaParam->field_0x1FC += param.field_0x50;
    fn_8016F0CC(&UnkManager_80079808::Instance()->field_0x70C, 0,
                (float)m_eggMecaParam->m_params.field_0x20 * param.field_0x50);

    boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();
    if (health <= 0.0f) {
        m_eggMecaParam->field_0x14 = 0x10;
        return;
    }
    if (previousHealth / m_eggMecaParam->field_0x8 >= 0.5f &&
        health / m_eggMecaParam->field_0x8 < 0.5f) {
        m_eggMecaParam->field_0x14 = 0xF;
        return;
    }
    if (attack->field_0x40 & 8) {
        m_eggMecaParam->field_0x14 = 4;
        return;
    }
}

/* Copies the attack's field_0x24 to field_0x34 and sets its damage to 1. */
void EggMecaCtrlUnit_AttackCallback::fn_802A634C(AttackCallbackParam &param) {
    param.field_0x34 = param.field_0x24;
    param.field_0x50 = 1.0f;
}

EggMecaCtrlUnit_Move::EggMecaCtrlUnit_Move(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 2;
}

EggMecaCtrlUnit_Move::~EggMecaCtrlUnit_Move() {}

/* Unless field_0x1B5 is set, turns the boss towards the angle field_0x1F4 at the rate
 * field_0x1C8 (degrees per unit time, kept in radians in field_0x1C4 with the sign of the
 * turn), reaching it exactly when it is within one step; with field_0x1B5 set the rate is cleared.
 * field_0x1B0 then gets the remaining turn, brought to a magnitude of at most pi (behaviour from
 * the body; meanings inferred). */
bool EggMecaCtrlUnit_Move::Update(float arg) {
    if (!m_eggMecaParam->field_0x1B5) {
        float turn = m_eggMecaParam->field_0x1F4 - m_eggMecaParam->m_charInfo->m_rotation.y;
        while (fn_8000A980(turn) > lbl_805FAD38) {
            turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
        }
        m_eggMecaParam->field_0x1C4 = m_eggMecaParam->field_0x1C8 * (lbl_805FAD38 / 180.0f);
        if (fn_8000A980(turn) < m_eggMecaParam->field_0x1C4 * arg) {
            m_eggMecaParam->m_charInfo->m_rotation.y += turn;
            m_eggMecaParam->field_0x1C4 = 0.0f;
        } else {
            if (turn < 0.0f) {
                m_eggMecaParam->field_0x1C4 = -m_eggMecaParam->field_0x1C4;
            }
            m_eggMecaParam->m_charInfo->m_rotation.y += m_eggMecaParam->field_0x1C4 * arg;
        }
    } else {
        m_eggMecaParam->field_0x1C4 = 0.0f;
    }

    m_eggMecaParam->field_0x1B0 =
        m_eggMecaParam->field_0x1F4 - m_eggMecaParam->m_charInfo->m_rotation.y;
    while (fn_8000A980(m_eggMecaParam->field_0x1B0) > lbl_805FAD38) {
        m_eggMecaParam->field_0x1B0 +=
            m_eggMecaParam->field_0x1B0 > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
    }
    return false;
}

EggMecaCtrlUnit_FixLookCharCamera::EggMecaCtrlUnit_FixLookCharCamera(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param) {
    field_0x8 = m_eggMecaParam->m_params.field_0xF8;
    field_0xC = m_eggMecaParam->m_params.field_0xFC;
    field_0x18.y = m_eggMecaParam->m_params.field_0x100;
    field_0x18.z = m_eggMecaParam->m_params.field_0x104;
}

/* The override of BossCtrlUnit_FixLookCharCamera::fn_80291514, by stage (lbl_8057D6A0's record
 * field_0x0; behaviour from the body, meanings inferred). d is the horizontal distance of
 * field_0x1CC from the origin.
 * Stages 310 and 511 change the camera only while the camera request is live and its mode is a
 * CameraModeFixLookChar.
 * - 310: while d is above 250, field_0x8 becomes m_params.field_0xF8 plus 60 at d of 350 or more,
 *   and plus 60 * (d - 250) / 100 below, and is copied to the camera mode's field_0xAC.
 * - 411: returns false when field_0x1CC.y is at least m_params.field_0x118 and field_0x1CC lies
 *   within the horizontal radius m_params.field_0x11C of the origin; the camera mode is looked
 *   up but not changed.
 * - 511: field_0xC becomes m_params.field_0xFC at d of 250 or more or while the health is below
 *   half. Otherwise (health at half or above) it is m_params.field_0xFC plus 12 at d of 225 or
 *   less, and plus 12 * (1 - (d - 225) / 25) in between. It is copied to the camera mode's
 *   field_0xB0.
 * Every other stage, and every other case, returns true. */
bool EggMecaCtrlUnit_FixLookCharCamera::fn_80291514() {
    s32 stage = lbl_8057D6A0.field_0xA8.field_0x0;
    if (stage == 310) {
        Fn8040Vector3 horizontal(m_eggMecaParam->field_0x1CC);
        horizontal.y = 0.0f;
        float distance = fn_8040CF50(horizontal);
        if (250.0f < distance) {
            boost::weak_ptr<ExternalCameraRequest> request = GetCameraRequest();
            if (!request.expired()) {
                boost::shared_ptr<ExternalCameraRequest> locked = request.lock();
                boost::shared_ptr<CameraMode> mode = locked->GetCameraMode();
                if (CameraModeFixLookChar *fixLook =
                        dynamic_cast<CameraModeFixLookChar *>(mode.get())) {
                    if (350.0f <= distance) {
                        field_0x8 = 60.0f + m_eggMecaParam->m_params.field_0xF8;
                        fixLook->field_0xAC = field_0x8;
                    } else if (250.0f < distance) {
                        field_0x8 = 60.0f * ((distance - 250.0f) / 100.0f) +
                                    m_eggMecaParam->m_params.field_0xF8;
                        fixLook->field_0xAC = field_0x8;
                    }
                }
            }
        }
    } else if (stage == 411) {
        boost::weak_ptr<ExternalCameraRequest> request = GetCameraRequest();
        if (!request.expired()) {
            boost::shared_ptr<ExternalCameraRequest> locked = request.lock();
            boost::shared_ptr<CameraMode> mode = locked->GetCameraMode();
            dynamic_cast<CameraModeFixLookChar *>(mode.get());
        }
        float distanceSquared = m_eggMecaParam->field_0x1CC.x * m_eggMecaParam->field_0x1CC.x +
                                m_eggMecaParam->field_0x1CC.z * m_eggMecaParam->field_0x1CC.z;
        if (m_eggMecaParam->m_params.field_0x118 <= m_eggMecaParam->field_0x1CC.y &&
            m_eggMecaParam->m_params.field_0x11C * m_eggMecaParam->m_params.field_0x11C >
                distanceSquared) {
            return false;
        }
        return true;
    } else if (stage == 511) {
        Fn8040Vector3 horizontal(m_eggMecaParam->field_0x1CC);
        horizontal.y = 0.0f;
        float distance = fn_8040CF50(horizontal);
        boost::weak_ptr<ExternalCameraRequest> request = GetCameraRequest();
        if (!request.expired()) {
            boost::shared_ptr<ExternalCameraRequest> locked = request.lock();
            boost::shared_ptr<CameraMode> mode = locked->GetCameraMode();
            if (CameraModeFixLookChar *fixLook =
                    dynamic_cast<CameraModeFixLookChar *>(mode.get())) {
                if (distance >= 250.0f ||
                    m_eggMecaParam->field_0x24 < 0.5f * m_eggMecaParam->field_0x8) {
                    field_0xC = m_eggMecaParam->m_params.field_0xFC;
                    fixLook->field_0xB0 = field_0xC;
                } else if (distance <= 225.0f) {
                    field_0xC = 12.0f + m_eggMecaParam->m_params.field_0xFC;
                    fixLook->field_0xB0 = field_0xC;
                } else {
                    field_0xC = 12.0f * (1.0f - (distance - 225.0f) / 25.0f) +
                                m_eggMecaParam->m_params.field_0xFC;
                    fixLook->field_0xB0 = field_0xC;
                }
            }
        }
    }
    return true;
}

/* Event 0x5001 plays sound 0x7C2E at the boss for payload value 0x2E and sound 0x7C3E for 0x3E;
 * event 0x5000 keeps the payload in the variables (behaviour from the body). */
void EggMecaCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case 0x5001:
        switch (*static_cast<s32 *>(payload)) {
        case 0x2E:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7C2E,
                        &m_eggMecaParam->m_charInfo->m_position, 0, 1);
            return;
        case 0x3E:
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x7C3E, 0, 0);
            return;
        }
        break;
    case 0x5000:
        m_eggMecaParam->field_0x21C = static_cast<UnkMotionEventPayload_802A5A20 *>(payload);
        break;
    }
}

EggMecaCtrlUnit_DispCanopy::EggMecaCtrlUnit_DispCanopy(EggMecaVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 3;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_BOSS, resourceIndex));
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        fn_800389F8(m_clump, 8);
    }
}

EggMecaCtrlUnit_DispCanopy::~EggMecaCtrlUnit_DispCanopy() {
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

bool EggMecaCtrlUnit_DispCanopy::Update(float arg) {
    if (m_eggMecaParam->field_0x3C == 0 || m_frame == 0 || m_clump == 0) {
        return false;
    }
    fn_80016390(&m_frame->modelling, &fn_80415E70(m_eggMecaParam->field_0x3C, 30)->matrix);
    fn_8048722C(m_frame);
    return false;
}

EggMecaCtrlUnit_DispEggman::EggMecaCtrlUnit_DispEggman(EggMecaVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 3;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_BOSS, resourceIndex));
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        fn_800389F8(m_clump, 8);
    }
}

EggMecaCtrlUnit_DispEggman::~EggMecaCtrlUnit_DispEggman() {
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

bool EggMecaCtrlUnit_DispEggman::Update(float arg) {
    if (m_eggMecaParam->field_0x3C == 0 || m_frame == 0 || m_clump == 0) {
        return false;
    }
    fn_80016390(&m_frame->modelling, &fn_80415E70(m_eggMecaParam->field_0x3C, 30)->matrix);
    fn_8048722C(m_frame);
    return false;
}

EggMecaCtrlUnit_DispEye::EggMecaCtrlUnit_DispEye(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 2;
    if (m_eggMecaParam->field_0x3C != 0) {
        m_callback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&EggMecaCtrlUnit_DispEye::fn_802A4D44, this, _1));
        fn_80415808(m_eggMecaParam->field_0x3C, 30, fn_80335844, &m_callback);
    }
}

EggMecaCtrlUnit_DispEye::~EggMecaCtrlUnit_DispEye() {
    boost::shared_ptr<EffectElement> effect;
    effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool EggMecaCtrlUnit_DispEye::Update(float arg) {
    return false;
}

/* Places the eye effect at the node's matrix, creating it first when it does not exist (behaviour
 * from the body). */
void EggMecaCtrlUnit_DispEye::fn_802A4D44(_stMtnCallbackParam &param) {
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, param.matrix);

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        fn_80425E68(effect.get(), matrix);
    } else {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0x1A);
        boost::shared_ptr<EffectElement> created = m_effect.lock();
        if (created) {
            fn_80425E68(created.get(), matrix);
            created->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
    }
}

EggMecaCtrlUnit_IronBall::EggMecaCtrlUnit_IronBall(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_started(0) {
    field_0x4 = 3;
    m_stageParameters = 0;
    m_parameters = 0;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here, and Update and the destructor test it as well. In stage 411 the
    //! same holds for m_stageClump when resource 15 is missing, and Update tests m_stageFrame,
    //! which stays unset whenever the stage clone is missing or fails.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
    m_stageClump = 0;
    m_stageFrame = 0;
#endif
    //! @bug Update copies the boss variables' field_0x228 into m_previousPosition before the idle
    //! state first sets it. Each boss constructs this unit once.
#ifndef SHADOW_MATCHING
    m_eggMecaParam->field_0x228 = Fn8040Vector3(0.0f, 0.0f, 0.0f);
#endif

    RpClump *source =
        static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_BOSS, 9));
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        m_parameters = new Unk801A35ACParameters;
        if (m_parameters != 0) {
            m_parameters->field_0x24 = 8;
            fn_80038198(m_clump, m_parameters);
        }
    }

    if (lbl_8057D6A0.field_0xA8.field_0x0 == 411) {
        source = static_cast<RpClump *>(
            UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_BOSS, 15));
        UnkRegistry_8010A458::Instance()->fn_801EB660(std::string("IronBall"), source);
        if (source != 0) {
            m_stageClump = fn_80457090(source);
        }
        if (m_stageClump != 0) {
            int index = fn_80169350(fn_80169364(m_stageClump));
            RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
            SetClumpWorld(world, m_stageClump);
            m_stageFrame = static_cast<RwFrame *>(m_stageClump->object.parent);
            m_stageParameters = new Unk801A35ACParameters;
            if (m_stageParameters != 0) {
                m_stageParameters->field_0x24 = 8;
                fn_80038198(m_stageClump, m_stageParameters);
            }
        }
    } else {
        m_stageClump = 0;
        m_stageFrame = 0;
        m_stageParameters = 0;
    }
    m_time = m_eggMecaParam->m_params.field_0x7C;
    field_0x61 = 1;
}

EggMecaCtrlUnit_IronBall::~EggMecaCtrlUnit_IronBall() {
    UnkRegistry_8010A458::Instance()->fn_801EB550(std::string("IronBall"));
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
    if (m_stageClump != 0) {
        RpWorld *world = fn_8046256C(m_stageClump);
        if (world != 0) {
            fn_804623EC(world, m_stageClump);
        }
        fn_80457468(m_stageClump);
        m_stageClump = 0;
        m_stageFrame = 0;
    }

    boost::shared_ptr<EffectElement> effect(m_effect0.lock());
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        effect.reset();
    }
    effect = m_effect1.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
    if (m_parameters != 0) {
        delete m_parameters;
    }
    if (m_stageParameters != 0) {
        delete m_stageParameters;
    }
}

/* The sweep filter of Update: accepts colliders whose owner's character info has field_0x5C 1 or
 * 2, or 4 when slot 10 of the collider gives none of the bits 0x40004 (behaviour from the body). */
static bool fn_802A4780(const UnkProbeFilterRecord *record) {
    if (record->target != 0) {
        CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(record->target);
        if (colli != 0) {
            boost::shared_ptr<CharInfo> owner = fn_800586EC(colli).lock();
            if (owner != 0 && ((u32)(owner->field_0x5C - 1) <= 1 ||
                               (owner->field_0x5C == 4 && !(colli->UnkSlot10(0) & 0x40004)))) {
                return true;
            }
        }
    }
    return false;
}

bool EggMecaCtrlUnit_IronBall::Update(float arg) {
    if (m_eggMecaParam->field_0x3C == 0 || m_frame == 0 || m_clump == 0) {
        return false;
    }

    if (m_eggMecaParam->field_0x220 != -1) {
        if (m_eggMecaParam->field_0x220 != m_eggMecaParam->field_0x224) {
            m_eggMecaParam->field_0x224 = m_eggMecaParam->field_0x220;
            m_eggMecaParam->field_0x220 = -1;
            switch (m_eggMecaParam->field_0x224) {
            case 0:
                break;
            case 1: {
                Fn8040Vector3 target(m_eggMecaParam->field_0x1CC);
                Fn8040Vector3 offset(m_eggMecaParam->field_0x228 - m_eggMecaParam->field_0x1CC);
                offset.y = 0.0f;
                target += fn_8040CEE8(offset) * m_eggMecaParam->m_params.field_0x80;
                float apex = m_eggMecaParam->field_0x228.y + m_eggMecaParam->m_params.field_0x3C;
                target.y = 0.0f;
                if (fn_802A3490(&m_eggMecaParam->field_0x228, &target, &m_velocity, apex,
                                m_eggMecaParam->m_params.field_0x4C)) {
                    m_acceleration =
                        Fn8040Vector3(0.0f, -m_eggMecaParam->m_params.field_0x4C, 0.0f);
                    fn_804103E8(&m_eggMecaParam->field_0x228, &m_velocity, &m_acceleration, 0.0f,
                                lbl_8057D6A0.field_0xC.field_0x14);
                    m_effect0 = Effect::PJS::EffectManagerPJS::Instance()->Create(
                        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0x11);
                    boost::shared_ptr<EffectElement> effect = m_effect0.lock();
                    if (effect) {
                        fn_80425E4C(effect.get(), m_eggMecaParam->field_0x228);
                        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
                    }
                    m_effect1 = Effect::PJS::EffectManagerPJS::Instance()->Create(
                        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0xD);
                    effect = m_effect1.lock();
                    if (effect) {
                        Fn8040Matrix34 matrix;
                        MotionTransform *transform = fn_80415E70(m_eggMecaParam->field_0x3C, 24);
                        fn_80016370(&matrix, &transform->matrix);
                        fn_80425E68(effect.get(), matrix);
                        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
                    }
                } else {
                    m_eggMecaParam->field_0x224 = 0;
                }
                m_eggMecaParam->field_0x248 = 0;
                break;
            }
            }
        } else {
            m_eggMecaParam->field_0x220 = -1;
        }
    }
    m_previousPosition = m_eggMecaParam->field_0x228;

    if (m_eggMecaParam->field_0x24A) {
        if (!field_0x61 && m_stageClump != 0) {
            int index = fn_80169350(fn_80169364(m_stageClump));
            RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
            SetClumpWorld(world, m_stageClump);
        }
        if (m_stageParameters != 0) {
            m_stageParameters->field_0x28 = lbl_8057D6A0.field_0xC.field_0x14;
        }
    } else if (field_0x61 && m_stageClump != 0) {
        RpWorld *world = fn_8046256C(m_stageClump);
        if (world != 0) {
            fn_804623EC(world, m_stageClump);
        }
    }
    field_0x61 = m_eggMecaParam->field_0x24A;

    switch (m_eggMecaParam->field_0x224) {
    case 0: {
        MotionTransform *transform = fn_80415E70(m_eggMecaParam->field_0x3C, 24);
        RwMatrix *matrix = &m_frame->modelling;
        fn_80016390(matrix, &transform->matrix);
        fn_8048722C(m_frame);
        if (m_stageFrame != 0) {
            matrix = &m_stageFrame->modelling;
            fn_80016390(matrix, &transform->matrix);
            fn_8048722C(m_stageFrame);
        }
        m_eggMecaParam->field_0x228 = fn_800169F8(&matrix->pos);

        if (m_time < m_eggMecaParam->m_params.field_0x7C) {
            m_time += lbl_8057D6A0.field_0xC.field_0x14;
            if (m_time >= m_eggMecaParam->m_params.field_0x7C) {
                m_time = m_eggMecaParam->m_params.field_0x7C;
                int index = fn_80169350(fn_80169364(m_clump));
                RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
                SetClumpWorld(world, m_clump);
                m_eggMecaParam->field_0x248 = 1;
            }
            float scale = m_time / m_eggMecaParam->m_params.field_0x7C;
            if (m_parameters != 0) {
                m_parameters->SetAlpha(scale);
                m_parameters->SetColor(scale, scale, scale);
            }
            if (m_stageParameters != 0) {
                m_stageParameters->SetAlpha(scale);
                m_stageParameters->SetColor(scale, scale, scale);
            }
        }
        break;
    }
    case 1:
        fn_804103E8(&m_eggMecaParam->field_0x228, &m_velocity, &m_acceleration, 0.0f,
                    lbl_8057D6A0.field_0xC.field_0x14);
        if (m_eggMecaParam->field_0x228.y <= 0.0f) {
            m_eggMecaParam->field_0x228.y = 0.0f;
            m_eggMecaParam->m_ctrlUnits->PushBack(
                boost::shared_ptr<BossCtrlUnit>(new EggMecaCtrlUnit_ShockWave(m_eggMecaParam, 7)));
            m_eggMecaParam->field_0x224 = 2;
            m_time = m_eggMecaParam->m_params.field_0x7C;
            boost::shared_ptr<EffectElement> effect(m_effect0.lock());
            if (effect) {
                effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
                effect.reset();
            }
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7C35,
                        &m_eggMecaParam->m_charInfo->m_position, 0, 1);
        } else {
            boost::shared_ptr<EffectElement> effect(m_effect0.lock());
            if (effect) {
                fn_80425E4C(effect.get(), m_eggMecaParam->field_0x228);
            }
        }
        /* The node lookup's result is not used. */
        fn_80415E70(m_eggMecaParam->field_0x3C, 24);
        {
            RwV3d *translation = &m_frame->modelling.pos;
            translation->x = m_eggMecaParam->field_0x228.x;
            translation->y = m_eggMecaParam->field_0x228.y;
            translation->z = m_eggMecaParam->field_0x228.z;
            fn_8048722C(m_frame);
            if (m_stageFrame != 0) {
                translation = &m_stageFrame->modelling.pos;
                translation->x = m_eggMecaParam->field_0x228.x;
                translation->y = m_eggMecaParam->field_0x228.y;
                translation->z = m_eggMecaParam->field_0x228.z;
                fn_8048722C(m_stageFrame);
            }
        }
        break;
    case 2: {
        m_time -= lbl_8057D6A0.field_0xC.field_0x14;
        if (m_time < 0.0f) {
            m_time = 0.0f;
            m_eggMecaParam->field_0x224 = 0;
            RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(fn_80169350(10));
            SetClumpWorld(world, m_clump);
            m_eggMecaParam->field_0x248 = 0;
        }
        float scale = m_time / m_eggMecaParam->m_params.field_0x7C;
        if (m_parameters != 0) {
            m_parameters->SetAlpha(scale);
            m_parameters->SetColor(scale, scale, scale);
        }
        if (m_stageParameters != 0) {
            m_stageParameters->SetAlpha(scale);
            m_stageParameters->SetColor(scale, scale, scale);
        }
        break;
    }
    }

    if (!m_started) {
        m_previousPosition = m_eggMecaParam->field_0x228;
        m_started = 1;
    }

    float radius = m_eggMecaParam->field_0x249 ? m_eggMecaParam->m_params.field_0x60
                                               : m_eggMecaParam->m_params.field_0x5C;
    UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
    UnkSphere_80021C04 sphere(&m_previousPosition, radius);
    Fn8040Vector3 motion(m_eggMecaParam->field_0x228 - m_previousPosition);
    CollisionResultList *hits =
        fn_80021934(probeWorld, &sphere, &motion, 2, 6, 0, fn_802A4780, 0, false);
    if (hits != 0) {
        boost::shared_ptr<CharaColliAttack> attack(new CharaColliAttack);
        attack->fn_80054DD0(
            4, 1.0f, 1,
            AttackCallback(boost::bind(&EggMecaCtrlUnit_IronBall::fn_802A35DC, this, _1)),
            AttackCallback(boost::bind(&EggMecaCtrlUnit_IronBall::fn_802A35D8, this, _1)));
        fn_800C4190(WorldSingleton::Instance(), attack, hits, 0);
        delete hits;
    }
    return false;
}

void EggMecaCtrlUnit_IronBall::fn_802A35DC(AttackCallbackParam &param) {
    param.field_0x34 = param.field_0x24;
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

void EggMecaCtrlUnit_IronBall::fn_802A35D8(AttackCallbackParam &param) {}

/* Sets velocity so that a ball thrown from start rises to the height apex and comes down on
 * target under gravity: the vertical part from apex, the horizontal part from the later root of
 * the height equation. Returns false when there is no positive flight time (behaviour from the
 * body). */
bool EggMecaCtrlUnit_IronBall::fn_802A3490(const Fn8040Vector3 *start, const Fn8040Vector3 *target,
                                           Fn8040Vector3 *velocity, float apex, float gravity) {
    velocity->y = std::sqrt(2.0f * gravity * (apex - start->y));
    float root0;
    float root1;
    if (fn_8003B7AC(&root0, &root1, 0.5f * -gravity, velocity->y, -(target->y - start->y))) {
        float time = root0 > root1 ? root0 : root1;
        if (time == 0.0f) {
            return false;
        }
        Fn8040Vector2 targetXZ(target->x, target->z);
        Fn8040Vector2 startXZ(start->x, start->z);
        Fn8040Vector2 distance = fn_8040CBF8(&startXZ, &targetXZ);
        float speed = fn_8040CCEC(&distance) / time;
        fn_801F8040(&velocity->x, &velocity->z,
                    fn_80016260(start->x - target->x, start->z - target->z), -speed);
        return true;
    }
    return false;
}

EggMecaCtrlUnit_Laser::EggMecaCtrlUnit_Laser(EggMecaVarParam *param, int index)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_pitch(0.0f), m_yaw(0.0f), m_roll(0.0f),
      m_started(0), m_index(index) {
    field_0x4 = 3;
    m_eggMecaParam->field_0x23C[m_index] = 0;
    m_eggMecaParam->field_0x234[m_index] = -1;
    //! @bug The original leaves m_end, m_length and m_width unset. When the charge starts,
    //! Update places the beam with the unset width and length before computing them, and the
    //! first fn_802A2830 copies the unset m_end into m_previousEnd.
#ifndef SHADOW_MATCHING
    m_end = Fn8040Vector3(0.0f, 0.0f, 0.0f);
    m_length = 0.0f;
    m_width = 0.0f;
#endif
}

EggMecaCtrlUnit_Laser::~EggMecaCtrlUnit_Laser() {
    fn_802A3210();
}

/* Stops both effects. */
void EggMecaCtrlUnit_Laser::fn_802A3210() {
    boost::shared_ptr<EffectElement> effect(m_beamEffect.lock());
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        effect.reset();
    }
    effect = m_hitEffect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* Moves m_origin to motion node 32 (index 0) or 31 of the boss. */
void EggMecaCtrlUnit_Laser::fn_802A31A4() {
    RwMatrix matrix;
    MotionTransform *transform = fn_80415E70(m_eggMecaParam->field_0x3C, m_index == 0 ? 32 : 31);
    fn_80016390(&matrix, &transform->matrix);
    m_origin = fn_800169F8(&matrix.pos);
}

/* Aims the beam at a point 5 below EggMecaVarParam::field_0x1CC and starts the sweep half of
 * m_sweep to one side: in yaw for index 0 (m_params.field_0x98 degrees), in pitch for the other
 * (m_params.field_0x9C degrees). */
void EggMecaCtrlUnit_Laser::fn_802A30B4() {
    fn_802A31A4();
    Fn8040Vector3 target(m_eggMecaParam->field_0x1CC);
    target.y -= 5.0f;
    Fn8040Vector3 direction(target - m_origin);
    m_roll = 0.0f;
    fn_8003B9E8(direction, &m_pitch, &m_yaw);
    if (m_index == 0) {
        m_sweep = DegreesToRadians(m_eggMecaParam->m_params.field_0x98);
        m_yaw -= 0.5f * m_sweep;
        return;
    }
    m_sweep = DegreesToRadians(m_eggMecaParam->m_params.field_0x9C);
    m_pitch += 0.5f * m_sweep;
}

/* The beam's direction: the aim plus the sweep so far. */
UnkRotation3 EggMecaCtrlUnit_Laser::fn_802A3070() {
    float pitch = m_pitch;
    float yaw = m_yaw;
    float roll = m_roll;
    if (m_index == 0) {
        yaw += m_sweepAngle;
    } else {
        pitch -= m_sweepAngle;
    }
    return UnkRotation3(pitch, yaw, roll);
}

/* Places the hit effect at the beam's end. */
void EggMecaCtrlUnit_Laser::fn_802A3018(boost::shared_ptr<EffectElement> effect) {
    if (effect) {
        fn_80425E4C(effect.get(), m_end);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
}

/* Casts the beam 1000 units along its direction from m_origin and ends it at the first hit that
 * fn_800F8E88 accepts, dropping the hits behind it. When attack is set the remaining hits and
 * the hits of a sphere moved between the beam's last two ends are attacked. */
void EggMecaCtrlUnit_Laser::fn_802A2830(bool attack) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    Fn8040Vector3 direction(0.0f, 0.0f, 1000.0f);
    UnkRotation3 rotation = fn_802A3070();
    direction = fn_8040D118(direction, rotation.x);
    direction = fn_8040D0AC(direction, rotation.y);
    Fn8040Vector3 end(m_origin + direction);
    Line segment(m_origin, end);
    bool blocked = false;
    m_previousEnd = m_end;
    m_end = end;

    CollisionResultList *hits = fn_80021FE4(world, &segment, 3, 6, 0, 0);
    if (hits != 0) {
        UnkProbeIterator_80027374 it;
        UnkProbeIterator_80027374 next;
        for (it = UnkProbeIterator_80027374(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
             it = next) {
            next = it;
            fn_80027374(&next, 0);
            if (blocked) {
                hits->fn_80026AAC(it);
            } else if ((*it)->fn_800F8E88()) {
                if ((*it)->hit != 0) {
                    m_end = *fn_8001E9BC((*it)->hit);
                }
                blocked = true;
            }
        }
        if (attack) {
            boost::shared_ptr<CharaColliAttack> beamAttack(new CharaColliAttack);
            beamAttack->fn_80054DD0(
                4, m_eggMecaParam->m_params.field_0xA0, 1,
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::fn_802A2114, this, _1)),
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::fn_802A2110, this, _1)));
            fn_800C4190(WorldSingleton::Instance(), beamAttack, hits, 0);
        }
        delete hits;
    }

    Fn8040Vector3 beam(m_origin - m_end);
    m_length = fn_8040CF50(beam) / m_eggMecaParam->m_params.field_0x94;
    if (!m_started) {
        m_previousEnd = m_end;
        m_started = 1;
        if (attack) {
            m_hitEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0x17);
            if (blocked) {
                boost::shared_ptr<EffectElement> effect(m_hitEffect.lock());
                fn_802A3018(effect);
            }
        }
    } else if (attack) {
        if (blocked) {
            boost::shared_ptr<EffectElement> effect(m_hitEffect.lock());
            fn_802A3018(effect);
        }
        UnkSphere_80021C04 sphere(&m_previousEnd, m_eggMecaParam->m_params.field_0x90);
        Fn8040Vector3 motion(m_previousEnd - m_end);
        CollisionResultList *sweepHits = fn_80021934(world, &sphere, &motion, 2, 6, 0, 0, 0, false);
        if (sweepHits != 0) {
            boost::shared_ptr<CharaColliAttack> sweepAttack(new CharaColliAttack);
            sweepAttack->fn_80054DD0(
                4, m_eggMecaParam->m_params.field_0xA0, 1,
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::fn_802A2114, this, _1)),
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::fn_802A2110, this, _1)));
            fn_800C4190(WorldSingleton::Instance(), sweepAttack, sweepHits, 0);
            delete sweepHits;
        }
    }
}

/* Places the beam effect at m_origin along the beam, m_width wide and m_length long. */
void EggMecaCtrlUnit_Laser::fn_802A2438() {
    boost::shared_ptr<EffectElement> effect(m_beamEffect.lock());
    if (effect) {
        UnkRotation3 rotation = fn_802A3070();
        fn_802A31A4();
        Fn8040Matrix34 matrix(fn_8040B034(m_origin));
        fn_8040B848(&matrix, rotation.y);
        fn_8040B884(&matrix, rotation.x);
        fn_8040B790(&matrix, Fn8040Vector3(m_width, m_width, m_length));
        fn_80425E68(effect.get(), matrix);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
}

bool EggMecaCtrlUnit_Laser::Update(float arg) {
    if (m_eggMecaParam->field_0x24B) {
        m_eggMecaParam->field_0x23C[m_index] = 0;
        m_eggMecaParam->field_0x234[m_index] = -1;
    }
    if (m_eggMecaParam->field_0x234[m_index] != -1) {
        if (m_eggMecaParam->field_0x234[m_index] != m_eggMecaParam->field_0x23C[m_index]) {
            m_eggMecaParam->field_0x23C[m_index] = m_eggMecaParam->field_0x234[m_index];
            m_eggMecaParam->field_0x234[m_index] = -1;
            switch (m_eggMecaParam->field_0x23C[m_index]) {
            case 0:
                break;
            case 1:
                m_beamEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0x14);
                fn_802A30B4();
                m_sweepAngle = 0.0f;
                fn_802A2438();
                m_fireTime = 0.0f;
                m_chargeTime = 0.0f;
                break;
            case 2:
                m_started = 0;
                break;
            }
        } else {
            m_eggMecaParam->field_0x234[m_index] = -1;
        }
    }

    switch (m_eggMecaParam->field_0x23C[m_index]) {
    case 1:
        m_chargeTime += lbl_8057D6A0.field_0xC.field_0x14;
        if (m_chargeTime >= m_eggMecaParam->m_params.field_0x84) {
            m_chargeTime = m_eggMecaParam->m_params.field_0x84;
            m_eggMecaParam->field_0x234[m_index] = 2;
        }
        fn_802A2830(false);
        if (m_eggMecaParam->m_params.field_0x84 != 0.0f) {
            m_width = m_chargeTime / m_eggMecaParam->m_params.field_0x84;
        } else {
            m_width = 1.0f;
        }
        fn_802A2438();
        break;
    case 2:
        m_fireTime += lbl_8057D6A0.field_0xC.field_0x14;
        if (m_fireTime >= m_eggMecaParam->m_params.field_0x88) {
            m_fireTime = m_eggMecaParam->m_params.field_0x88;
            m_eggMecaParam->field_0x234[m_index] = 0;
            fn_802A3210();
        }
        if (m_eggMecaParam->m_params.field_0x88 != 0.0f) {
            m_sweepAngle = m_fireTime * (m_sweep / m_eggMecaParam->m_params.field_0x88);
        }
        fn_802A2830(true);
        fn_802A2438();
        break;
    case 0:
        m_chargeTime = 0.0f;
        m_fireTime = 0.0f;
        fn_802A3210();
        break;
    }
    return false;
}

void EggMecaCtrlUnit_Laser::fn_802A2114(AttackCallbackParam &param) {
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

void EggMecaCtrlUnit_Laser::fn_802A2110(AttackCallbackParam &param) {}

EggMecaCtrlUnit_Bomb::EggMecaCtrlUnit_Bomb(EggMecaVarParam *param, Fn8040Vector3 center,
                                           float angle, float speed)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_center(center), m_angle(angle),
      m_speed(speed) {
    field_0x4 = 3;
    m_distance = m_eggMecaParam->m_params.field_0xC4;
    fn_802A13E4();
    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0x1D);
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        fn_80425E4C(effect.get(), m_position);
        fn_80425D94(effect.get(), Fn8040Vector3(0.0f, m_angle, 0.0f));
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
    m_time = 0.0f;
    m_velocity = m_eggMecaParam->m_params.field_0xD0;
    m_state = -1;
    m_request = 0;
}

EggMecaCtrlUnit_Bomb::~EggMecaCtrlUnit_Bomb() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        effect.reset();
    }
}

bool EggMecaCtrlUnit_Bomb::Update(float arg) {
    if (m_eggMecaParam->field_0x24B) {
        return true;
    }
    if (m_eggMecaParam->field_0x3C == 0) {
        return false;
    }
    if (m_request != -1) {
        if (m_request != m_state) {
            m_state = m_request;
            m_request = -1;
        } else {
            m_request = -1;
        }
    }
    m_previousPosition = m_position;

    switch (m_state) {
    case 0: {
        m_time += lbl_8057D6A0.field_0xC.field_0x14;
        if (m_time >= m_eggMecaParam->m_params.field_0xC0) {
            m_time = m_eggMecaParam->m_params.field_0xC0;
            m_request = 1;
        }
        boost::shared_ptr<EffectElement> effect(m_effect.lock());
        if (effect) {
            float scale = m_time / m_eggMecaParam->m_params.field_0xC0;
            Fn8040Matrix34 matrix(fn_8040B034(m_position));
            fn_8040B848(&matrix, m_angle);
            fn_8040B790(&matrix, Fn8040Vector3(scale, scale, scale));
            fn_80425E68(effect.get(), matrix);
        }
        break;
    }
    case 1: {
        fn_802A1288(&m_distance, &m_velocity, &m_eggMecaParam->m_params.field_0xD4,
                    m_eggMecaParam->m_params.field_0xD8, lbl_8057D6A0.field_0xC.field_0x14);
        if (m_eggMecaParam->m_params.field_0xC8 < m_distance) {
            m_request = 2;
        }
        m_angle += m_speed * lbl_8057D6A0.field_0xC.field_0x14;
        fn_802A13E4();
        boost::shared_ptr<EffectElement> effect(m_effect.lock());
        if (effect) {
            fn_80425E4C(effect.get(), m_position);
            fn_80425D94(effect.get(), Fn8040Vector3(0.0f, m_angle, 0.0f));
        }
        break;
    }
    case 2:
        return true;
    }

    float radius = m_eggMecaParam->m_params.field_0xE4;
    UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
    UnkSphere_80021C04 sphere(&m_previousPosition, radius);
    Fn8040Vector3 motion(m_position - m_previousPosition);
    CollisionResultList *hits = fn_80021934(probeWorld, &sphere, &motion, 2, 6, 0, 0, 0, false);
    if (hits != 0) {
        boost::shared_ptr<CharaColliAttack> attack(new CharaColliAttack);
        attack->fn_80054DD0(
            4, 1.0f, 1, AttackCallback(boost::bind(&EggMecaCtrlUnit_Bomb::fn_802A1380, this, _1)),
            AttackCallback(boost::bind(&EggMecaCtrlUnit_Bomb::fn_802A137C, this, _1)));
        fn_800C4190(WorldSingleton::Instance(), attack, hits, 0);
        delete hits;
    }
    return false;
}

/* Puts m_position at m_distance from m_center and m_params.field_0xE0 above it, turned by
 * m_angle about the y axis. */
void EggMecaCtrlUnit_Bomb::fn_802A13E4() {
    m_position =
        m_center +
        fn_8040D0AC(Fn8040Vector3(0.0f, m_eggMecaParam->m_params.field_0xE0, m_distance), m_angle);
}

void EggMecaCtrlUnit_Bomb::fn_802A1380(AttackCallbackParam &param) {
    param.field_0x34 = fn_80016284(param.field_0x24);
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

void EggMecaCtrlUnit_Bomb::fn_802A137C(AttackCallbackParam &param) {}

/* The one-dimensional form of fn_804103E8: advances a position and a velocity by duration under
 * a constant acceleration and a drag coefficient. */
void EggMecaCtrlUnit_Bomb::fn_802A1288(float *position, float *velocity, const float *acceleration,
                                       float drag, float duration) {
    if (drag <= 0.0f) {
        *position = *position + *velocity * duration + duration * (*acceleration * duration) / 2.0f;
        *velocity = *velocity + *acceleration * duration;
    } else {
        float decay = 1.0f / static_cast<float>(std::pow(2.7182817f, drag * duration));
        float inverseDrag = 1.0f / drag;
        *position = *position + *acceleration * inverseDrag * duration +
                    (drag * *velocity - *acceleration) * inverseDrag * inverseDrag * (1.0f - decay);
        *velocity = *acceleration * inverseDrag + (*velocity - *acceleration * inverseDrag) * decay;
    }
}

EggMecaCtrlUnit_RollUpper::EggMecaCtrlUnit_RollUpper(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 2;
    m_angle = 0.0f;
    m_angularVelocity = 0.0f;
    if (m_eggMecaParam->field_0x3C != 0) {
        m_callback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&EggMecaCtrlUnit_RollUpper::fn_802A09D0, this, _1));
        fn_80415808(m_eggMecaParam->field_0x3C, 10, fn_80335844, &m_callback);
    }
}

EggMecaCtrlUnit_RollUpper::~EggMecaCtrlUnit_RollUpper() {
    boost::shared_ptr<EffectElement> effect;
    effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool EggMecaCtrlUnit_RollUpper::Update(float arg) {
    m_duration = arg;
    return false;
}

/*
 * The acceleration while the turn coasts down (name inferred).
 * Matching workaround: explicit_zero_data keeps this zero-initialised static in .sdata, where the
 * original has it (USA (GUPE8P) 0x805EB800); a plain definition is emitted in .sbss. Revisit if the
 * original declaration is found.
 */
#pragma explicit_zero_data on
static float noAcceleration = 0.0f;
#pragma explicit_zero_data reset

void EggMecaCtrlUnit_RollUpper::fn_802A09D0(_stMtnCallbackParam &param) {
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, param.matrix);
    if (m_eggMecaParam->field_0x249) {
        fn_802A08A0(&m_angle, &m_angularVelocity, &m_eggMecaParam->m_params.field_0xB4,
                    m_eggMecaParam->m_params.field_0xB8, m_duration);
    } else if (m_angularVelocity != 0.0f) {
        if (m_angularVelocity > m_eggMecaParam->m_params.field_0xBC) {
            fn_802A08A0(&m_angle, &m_angularVelocity, &noAcceleration,
                        m_eggMecaParam->m_params.field_0xB8, m_duration);
        } else {
            m_angle = fn_802A0828(0.0f, m_angle, m_angularVelocity * m_duration);
            if (m_angle == 0.0f) {
                m_angularVelocity = 0.0f;
            }
        }
    }
    fn_8040B848(&matrix, m_angle);
    fn_800163F4(param.matrix, &matrix);

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        fn_80425E68(effect.get(), matrix);
    } else {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), 0x1B);
        boost::shared_ptr<EffectElement> created = m_effect.lock();
        if (created) {
            fn_80425E68(created.get(), matrix);
            created->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
    }
}

/* fn_802A1288 for an angle: the same drag integration, passing the angle to fn_8040E99C (which
 * returns it wrapped to [-pi, pi]) after each step.
 * //! @bug Both branches discard the wrapped angle that fn_8040E99C returns, so the angle is never
 * wrapped. */
void EggMecaCtrlUnit_RollUpper::fn_802A08A0(float *angle, float *velocity,
                                            const float *acceleration, float drag, float duration) {
    if (drag <= 0.0f) {
        *angle = *angle + *velocity * duration + duration * (*acceleration * duration) / 2.0f;
        fn_8040E99C(*angle);
        *velocity = *velocity + *acceleration * duration;
    } else {
        float decay = 1.0f / static_cast<float>(std::pow(2.7182817f, drag * duration));
        float inverseDrag = 1.0f / drag;
        *angle = *angle + *acceleration * inverseDrag * duration +
                 (drag * *velocity - *acceleration) * inverseDrag * inverseDrag * (1.0f - decay);
        fn_8040E99C(*angle);
        *velocity = *acceleration * inverseDrag + (*velocity - *acceleration * inverseDrag) * decay;
    }
}

/* Returns target when current is within step of it (the difference wrapped to [-pi, pi]), and
 * otherwise current + step wrapped to [-pi, pi]. The step is added whichever side target is on. */
float EggMecaCtrlUnit_RollUpper::fn_802A0828(float target, float current, float step) {
    float difference = WrapAngle(target - current);
    if (difference <= step && difference >= -step) {
        return target;
    }
    return WrapAngle(current + step);
}

EggMecaCtrlUnit_ShockWave::EggMecaCtrlUnit_ShockWave(EggMecaVarParam *param, int effectIndex)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_time(0.0f), m_effectIndex(effectIndex) {
    field_0x4 = 2;

    Fn8040Vector3 position;
    boost::shared_ptr<EffectElement> effect(Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->field_0x6C), m_effectIndex));
    //! @bug position is set only when the effect starts; the probe, m_position and the
    //! vibration below read it uninitialized when it does not.
#ifndef SHADOW_MATCHING
    position = m_eggMecaParam->field_0x228;
    position.y = 0.0f;
#endif
    if (effect) {
        position = m_eggMecaParam->field_0x228;
        position.y = 0.0f;
        fn_80425E4C(effect.get(), position);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }

    fn_8000D664(UnkManager_80009548::Instance(), 0, m_eggMecaParam->m_params.field_0x70,
                m_eggMecaParam->m_params.field_0x74, m_eggMecaParam->m_params.field_0x78);
    m_probe = fn_800C7EA8(WorldSingleton::Instance(), position, m_eggMecaParam->m_params.field_0x5C,
                          0x40000, 6, 0, boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0);
    m_probe->SetField0x2C(1);
    m_position = position;
    m_half = effectIndex == 7;

    if (m_probe) {
        boost::weak_ptr<CharaColliAttack> attackWeak(
            fn_800C4374(WorldSingleton::Instance(), m_probe));
        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->field_0x54 = 1;
            attack->field_0x38 = 4;
            attack->field_0x34 = 4.0f;
            attack->field_0x40 = 0x200;
            attack->field_0x10 =
                AttackCallback(boost::bind(&EggMecaCtrlUnit_ShockWave::fn_8029FDCC, this, _1));
        }
    }

    fn_8034DE08(8, &position, -2);
}

EggMecaCtrlUnit_ShockWave::~EggMecaCtrlUnit_ShockWave() {}

bool EggMecaCtrlUnit_ShockWave::Update(float arg) {
    bool finished = false;
    m_time += arg;
    if (m_time >= m_eggMecaParam->m_params.field_0x6C) {
        m_time = m_eggMecaParam->m_params.field_0x6C;
        finished = true;
    }
    if (m_probe) {
        float scale = m_half ? 0.5f : 1.0f;
        float endRadius = m_eggMecaParam->m_params.field_0x64 * scale;
        float startRadius = m_eggMecaParam->m_params.field_0x5C;
        float radius = m_time * ((endRadius - startRadius) / m_eggMecaParam->m_params.field_0x6C) +
                       startRadius;
        Fn8040Vector3 position(m_position);
        float length = radius / std::cos(0.45f * lbl_805FAD38);
        position.y -= length * std::sin(0.45f * lbl_805FAD38);
        m_probe->SetPosition(position);
        m_probe->SetSize(length, -2, 0.0f, 0.0f);
    }
    return finished;
}

void EggMecaCtrlUnit_ShockWave::fn_8029FDCC(AttackCallbackParam &param) {}

EggMecaCtrlUnit_DispAura::EggMecaCtrlUnit_DispAura(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_clump(0), m_motion(0), m_parameters(0) {
    field_0x4 = 3;
    RpClump *source =
        static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_BOSS, 7));
    UnkRegistry_8010A458::Instance()->fn_801EB660(std::string("Aura"), source);
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        if (m_eggMecaParam->field_0x3C != 0) {
            m_motion = new Unk80015A7C(m_clump, m_eggMecaParam->field_0x3C);
        }
        m_parameters = new Unk801A35ACParameters;
        if (m_parameters != 0) {
            m_parameters->field_0x24 = 8;
            m_parameters->SetAlpha(m_eggMecaParam->field_0x38);
            fn_80038198(m_clump, m_parameters);
        }
    }
    m_visible = 1;
}

EggMecaCtrlUnit_DispAura::~EggMecaCtrlUnit_DispAura() {
    UnkRegistry_8010A458::Instance()->fn_801EB550(std::string("Aura"));
    if (m_motion != 0) {
        delete m_motion;
        m_motion = 0;
    }
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
    }
    if (m_parameters != 0) {
        delete m_parameters;
        m_parameters = 0;
    }
}

bool EggMecaCtrlUnit_DispAura::Update(float arg) {
    if (m_eggMecaParam->field_0x24A) {
        if (!m_visible && m_clump != 0) {
            int index = fn_80169350(fn_80169364(m_clump));
            RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
            SetClumpWorld(world, m_clump);
        }
        if (m_motion != 0) {
            m_motion->fn_80015980(&m_eggMecaParam->field_0x48);
        }
        if (m_parameters != 0) {
            m_parameters->SetAlpha(m_eggMecaParam->field_0x38);
            m_parameters->field_0x28 = lbl_8057D6A0.field_0xC.field_0x14;
        }
    } else if (m_visible && m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
    }
    m_visible = m_eggMecaParam->field_0x24A;
    return false;
}

EggMecaCtrlUnit_DispGuideCircle::~EggMecaCtrlUnit_DispGuideCircle() {}

bool EggMecaCtrlUnit_DispGuideCircle::Update(float arg) {
    return false;
}

//! @bug The virtual base is given m_eggMecaParam before it is set. The read never happens:
//! EggMecaCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit itself.
EggMecaCtrlUnit::EggMecaCtrlUnit(EggMecaVarParam *param)
    : BossCtrlUnit(m_eggMecaParam), m_eggMecaParam(param) {}

EggMecaCtrlUnit_AdjustCircleArea::EggMecaCtrlUnit_AdjustCircleArea(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    field_0x4 = 2;
}

EggMecaCtrlUnit::~EggMecaCtrlUnit() {}

EggMecaCtrlUnit_AdjustCircleArea::~EggMecaCtrlUnit_AdjustCircleArea() {}

bool EggMecaCtrlUnit_AdjustCircleArea::Update(float arg) {
    Fn8040Vector3 position(m_eggMecaParam->m_charInfo->m_position);
    position.y = 0.0f;
    switch (lbl_8057D6A0.field_0xA8.field_0x0) {
    case 310:
        if (position.x < -m_eggMecaParam->m_params.field_0xE8) {
            position.x = -m_eggMecaParam->m_params.field_0xE8;
        } else if (position.x > m_eggMecaParam->m_params.field_0xE8) {
            position.x = m_eggMecaParam->m_params.field_0xE8;
        }
        if (position.z < -m_eggMecaParam->m_params.field_0xE8) {
            position.z = -m_eggMecaParam->m_params.field_0xE8;
        } else if (position.z > m_eggMecaParam->m_params.field_0xE8) {
            position.z = m_eggMecaParam->m_params.field_0xE8;
        }
        m_eggMecaParam->m_charInfo->m_position.x = position.x;
        m_eggMecaParam->m_charInfo->m_position.z = position.z;
        break;
    case 411:
        if (fn_8040CF50(position) > m_eggMecaParam->m_params.field_0xEC) {
            position = fn_8040CEE8(position) * m_eggMecaParam->m_params.field_0xEC;
        }
        m_eggMecaParam->m_charInfo->m_position.x = position.x;
        m_eggMecaParam->m_charInfo->m_position.z = position.z;
        break;
    case 511:
        if (m_eggMecaParam->field_0x24 / m_eggMecaParam->field_0x8 < 0.5f &&
            m_eggMecaParam->field_0xC != 15) {
            float distance = fn_8040CF50(position);
            if (distance > m_eggMecaParam->m_params.field_0xF4) {
                position = fn_8040CEE8(position) * m_eggMecaParam->m_params.field_0xF4;
            } else if (distance != 0.0f && distance < m_eggMecaParam->m_params.field_0xF0) {
                position = fn_8040CEE8(position) * m_eggMecaParam->m_params.field_0xF0;
            }
            m_eggMecaParam->m_charInfo->m_position.x = position.x;
            m_eggMecaParam->m_charInfo->m_position.z = position.z;
        }
        break;
    }
    return false;
}
