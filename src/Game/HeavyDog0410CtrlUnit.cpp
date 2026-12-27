/* The control units of the HEAVY_DOG_0410 boss other than its mode units (class names from RTTI):
 * HeavyDog0410CtrlUnit_Move, HeavyDog0410CtrlUnit_Mine and HeavyDog0410CtrlUnit_Dust. File name
 * inferred from the classes. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossCtrlUnit.h"
#include "Game/CharaColliAttack.h"
#include "Game/CommonBomb.h"
#include "Game/EffectManagerPJS.h"
#include "Game/HeavyDog0410CtrlUnit.h"
#include "Game/HeavyDogCtrlUnit.h"
#include "Game/HeavyDogVarParam.h"
#include "Game/SetClumpWorld.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/RpAtomicMCC.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

HeavyDog0410CtrlUnit_Move::HeavyDog0410CtrlUnit_Move(HeavyDog0410VarParam *param)
    : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
    field_0x4 = 2;
}

HeavyDog0410CtrlUnit_Move::~HeavyDog0410CtrlUnit_Move() {}

/* While HeavyDogVarParam::field_0x114 is zero, moves the boss for the step arg (behaviour from
 * the body; the meanings of the values are inferred): the acceleration field_0x128 becomes
 * (field_0xF8 - position) * m_params.field_0x0 - field_0x11C * m_params.field_0x4, the velocity
 * field_0x11C gains the acceleration times arg, the position of the boss gains the velocity times
 * arg, and field_0x118 grows by the length of the velocity times arg. While field_0x114 is not
 * zero, field_0x11C and field_0x128 are set to the zero vector instead. Either way field_0x108
 * gets the distance of the boss from field_0xF8, and the result is false. */
bool HeavyDog0410CtrlUnit_Move::Update(float arg) {
    if (!m_heavyDog0410Param->field_0x114) {
        Vector3 difference(m_heavyDog0410Param->field_0xF8 -
                           m_heavyDog0410Param->m_charInfo->m_position);
        m_heavyDog0410Param->field_0x128 = difference * m_heavyDog0410Param->m_params.field_0x0;
        m_heavyDog0410Param->field_0x128 -=
            m_heavyDog0410Param->field_0x11C * m_heavyDog0410Param->m_params.field_0x4;
        m_heavyDog0410Param->field_0x11C += m_heavyDog0410Param->field_0x128 * arg;
        m_heavyDog0410Param->m_charInfo->m_position += m_heavyDog0410Param->field_0x11C * arg;
        m_heavyDog0410Param->field_0x118 += (m_heavyDog0410Param->field_0x11C * arg).Length();
    } else {
        m_heavyDog0410Param->field_0x11C = g_zeroVector;
        m_heavyDog0410Param->field_0x128 = g_zeroVector;
    }

    m_heavyDog0410Param->field_0x108 =
        (m_heavyDog0410Param->field_0xF8 - m_heavyDog0410Param->m_charInfo->m_position).Length();
    return false;
}

/* Clones the mine's two models (resources 8 and 9 of resource key RESOURCE_BOSS; a model whose
 * resource is missing is not cloned), puts each clone in the world of the land manager that its
 * model asks for (GetClumpWorldParm), and moves the clone's frame to position when the clone has
 * one. It then creates the mine's own character info and a probe sphere of radius 0.25 at position
 * with that character info as its owner. When there is a probe, it sets the probe's byte at 0x2C
 * and asks for the probe's attack object; when that object still exists, its second callback
 * becomes the binding of OnDamage. Last it creates the Target (behaviour from the body; the
 * meanings of the numbers passed to the factories are unknown). */
HeavyDog0410CtrlUnit_Mine::HeavyDog0410CtrlUnit_Mine(HeavyDog0410VarParam *param,
                                                     const Vector3 *position,
                                                     const Vector3 *velocity,
                                                     const Vector3 *destination)
    : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
    m_position = *position;
    m_destination = *destination;
    m_velocity = *velocity;
    m_state = 0;
    m_time = 0.0f;

    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, 8));
    if (source != 0) {
        m_clumps[0] = RpClumpClone(source);
    }
    source = static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, 9));
    if (source != 0) {
        m_clumps[1] = RpClumpClone(source);
    }

    for (int i = 0; i < 2; i++) {
        if (m_clumps[i] != 0) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[i]));
            RpWorld *world = LandManager::Instance()->GetWorld(index);
            SetClumpWorld(world, m_clumps[i]);

            m_frames[i] = static_cast<RwFrame *>(m_clumps[i]->object.parent);
            if (m_frames[i] != 0) {
                RwV3d *translation = &m_frames[i]->modelling.pos;
                translation->x = m_position.x;
                translation->y = m_position.y;
                translation->z = m_position.z;
                RwFrameUpdateObjects(m_frames[i]);
            }
        }
    }

    m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(CharInfo::ID_HEAVY_DOG));

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_probe = manager->CreateSphere(m_position, 0.25f, 0x80, CULLING_GROUP_BOSS, 0, m_charInfo,
                                    g_zeroVector);
    if (m_probe) {
        m_probe->SetField0x2C(1);

        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_probe));
        boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_defense = 1;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = GetDamageCallback();
        }
    }

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0x2C00);
}

/* Takes each clone out of its world and destroys it, and releases the Target, the probe and the
 * character info, in that order. */
HeavyDog0410CtrlUnit_Mine::~HeavyDog0410CtrlUnit_Mine() {
    for (int i = 0; i < 2; i++) {
        if (m_clumps[i] != 0) {
            RpWorld *world = RpClumpGetWorld(m_clumps[i]);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clumps[i]);
            }
            RpClumpDestroy(m_clumps[i]);
            m_clumps[i] = 0;
            m_frames[i] = 0;
        }
    }

    m_target.reset();
    m_probe.reset();
    m_charInfo.reset();
}

/* Adds arg to m_time and runs the state (behaviour from the body; what the states stand for is
 * inferred from it):
 * - 0: becomes state 2 and clears m_time once m_time is above HeavyDog0410VarParam::field_0x1E8.
 * - 1: releases the Target when there is one and continues as state 2; the state stays 1 until that
 *   changes it.
 * - 2: becomes state 3 and clears m_time once m_time is above field_0x1EC. Until then the colour
 *   for the models gets alpha 0 while the number of whole tenths in m_time is even, and sound
 *   0x7D38 is passed to AudioManager::Play at the mine's position in the update where that number
 *   turns even.
 * - 3: requests a CommonBomb at the mine's position (fn_801DD0BC with 0, 1 and 1.0), releases the
 *   Target and the probe when they exist and becomes state 4. This change does not clear m_time.
 * - 4: the colour gets alpha 0. Once m_time is above field_0x1F0 the function returns true at once,
 *   without the steps below; until then the mine does not move. The colour, white with alpha 255
 *   unless the state changed it, is then passed to SetClumpRenderColor for each model that exists.
 *   Unless the state was 4 at the start of the call, the mine then moves: the acceleration is
 *   (m_destination - m_position) * field_0x1F4 - m_velocity * field_0x1F8, m_velocity gains the
 *   acceleration times arg and m_position gains m_velocity times arg. The update that leaves state
 *   3 still moves the mine. Last each frame that exists, the Target when there is one and the probe
 *   when there is one are moved to m_position, and the result is false. */
bool HeavyDog0410CtrlUnit_Mine::Update(float arg) {
    m_time += arg;

    bool stopped = false;
    RwRGBA color = {255, 255, 255, 255};

    switch (m_state) {
    case 0:
        if (m_time > m_heavyDog0410Param->field_0x1E8) {
            m_state = 2;
            m_time = 0.0f;
        }
        break;
    case 1:
        if (m_target) {
            m_target.reset();
        }
        /* fallthrough */
    case 2:
        if (m_time > m_heavyDog0410Param->field_0x1EC) {
            m_state = 3;
            m_time = 0.0f;
        } else if (static_cast<int>(m_time / 0.1f) % 2 == 0) {
            if (static_cast<int>((m_time - arg) / 0.1f) % 2 != 0) {
                AudioManager::Instance()->Play(0x7D38, &m_position, 0, SE_OPTION_POSITION);
            }
            color.alpha = 0;
        }
        break;
    case 3:
        fn_801DD0BC(&m_position, 0, 1, 1.0f);
        if (m_target) {
            m_target.reset();
        }
        if (m_probe) {
            m_probe.reset();
        }
        m_state = 4;
        break;
    case 4:
        color.alpha = 0;
        if (m_time > m_heavyDog0410Param->field_0x1F0) {
            return true;
        }
        stopped = true;
        break;
    }

    /* One counter for both loops, as the original's register use shows: with a counter declared
     * in each for statement the second loop's counter takes the first one's register. */
    int i;
    for (i = 0; i < 2; i++) {
        if (m_clumps[i] != 0) {
            SetClumpRenderColor(m_clumps[i], &color);
        }
    }

    if (!stopped) {
        Vector3 difference(m_destination - m_position);
        Vector3 acceleration(difference * m_heavyDog0410Param->field_0x1F4);
        acceleration -= m_velocity * m_heavyDog0410Param->field_0x1F8;
        m_velocity += acceleration * arg;
        m_position += m_velocity * arg;
    }

    for (i = 0; i < 2; i++) {
        if (m_frames[i] != 0) {
            RwV3d *translation = &m_frames[i]->modelling.pos;
            translation->x = m_position.x;
            translation->y = m_position.y;
            translation->z = m_position.z;
            RwFrameUpdateObjects(m_frames[i]);
        }
    }

    if (m_target) {
        fn_800CCE38(m_target.get(), m_position);
    }
    if (m_probe) {
        m_probe->SetPosition(m_position);
    }
    return false;
}

/* The damage callback of m_probe's attack object. Every attack gets ATTACK_RESULT_DAMAGED. A homing
 * attack turns state 0 into state 1 and every other state into state 3; any other attack leads to
 * state 3 unless it is a body blow, a jump or a dash. m_time is cleared in every case (behaviour
 * from the body). The attack object is used without a check that it still exists. */
void HeavyDog0410CtrlUnit_Mine::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    boost::shared_ptr<CharaColliAttack> attack(param.m_attacker.lock());
    u32 kindFlags = attack->m_kindFlags;
    if (kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        if (m_state == 0) {
            m_state = 1;
        } else {
            m_state = 3;
        }
    } else if ((kindFlags & (ATTACK_KIND_BODY | ATTACK_KIND_JUMP | ATTACK_KIND_DASH)) == 0) {
        m_state = 3;
    }
    m_time = 0.0f;
}

HeavyDog0410CtrlUnit_Dust::HeavyDog0410CtrlUnit_Dust(HeavyDog0410VarParam *param)
    : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
    field_0x4 = 3;
    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_heavyDog0410Param->field_0x6C), 0x16);

    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->SetTranslationSource(&m_heavyDog0410Param->m_charInfo->m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

HeavyDog0410CtrlUnit_Dust::~HeavyDog0410CtrlUnit_Dust() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool HeavyDog0410CtrlUnit_Dust::Update(float arg) {
    AudioManager::Instance()->Play(0x7D3C, &m_heavyDog0410Param->m_charInfo->m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    return false;
}
