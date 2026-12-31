/* The control units of the HEAVY_DOG_0410 boss other than its mode units (class names from RTTI):
 * HeavyDog0410CtrlUnit_Move, HeavyDog0410CtrlUnit_Mine and HeavyDog0410CtrlUnit_Dust. File name
 * inferred from the classes. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonBomb.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Boss/HeavyDog/HeavyDog0410CtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDogCtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/System/RpAtomicMCC.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Math/Geometry.h"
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
    m_phase = PHASE_POST_MODE;
}

HeavyDog0410CtrlUnit_Move::~HeavyDog0410CtrlUnit_Move() {}

/* While HeavyDogVarParam::m_moveStopped is zero, moves the boss for the step arg (behaviour from
 * the body; the meanings of the values are inferred): the acceleration m_acceleration becomes
 * (m_destination - position) * m_params.moveSpring - m_velocity * m_params.moveDrag, the velocity
 * m_velocity gains the acceleration times arg, the position of the boss gains the velocity times
 * arg, and m_travelDistance grows by the length of the velocity times arg. While m_moveStopped is
 * not zero, m_velocity and m_acceleration are set to the zero vector instead. Either way
 * m_destinationDistance gets the distance of the boss from m_destination, and the result is false.
 */
bool HeavyDog0410CtrlUnit_Move::Update(float arg) {
    if (!m_heavyDog0410Param->m_moveStopped) {
        Vector3 difference(m_heavyDog0410Param->m_destination -
                           m_heavyDog0410Param->m_charInfo->m_position);
        m_heavyDog0410Param->m_acceleration = difference * m_heavyDog0410Param->m_params.moveSpring;
        m_heavyDog0410Param->m_acceleration -=
            m_heavyDog0410Param->m_velocity * m_heavyDog0410Param->m_params.moveDrag;
        m_heavyDog0410Param->m_velocity += m_heavyDog0410Param->m_acceleration * arg;
        m_heavyDog0410Param->m_charInfo->m_position += m_heavyDog0410Param->m_velocity * arg;
        m_heavyDog0410Param->m_travelDistance += (m_heavyDog0410Param->m_velocity * arg).Length();
    } else {
        m_heavyDog0410Param->m_velocity = g_zeroVector;
        m_heavyDog0410Param->m_acceleration = g_zeroVector;
    }

    m_heavyDog0410Param->m_destinationDistance =
        (m_heavyDog0410Param->m_destination - m_heavyDog0410Param->m_charInfo->m_position).Length();
    return false;
}

/* Clones the mine's two models (BOMB.DFF and BOMBLIGHT.DFF; a model whose file is missing is not
 * cloned), puts each clone in the world of the land manager that its model asks for
 * (GetClumpWorldParm), and moves the clone's frame to position when the clone has one. It then
 * creates the mine's own character info and a collision sphere of radius 0.25 at position with that
 * character info as its owner. When there is one, it sets its m_wantsHitInfo and asks for its
 * attack object; when that object still exists, OnDamage becomes its damage callback. Last it
 * creates the Target (behaviour from the body; the meanings of the numbers passed to the factories
 * are unknown). */
HeavyDog0410CtrlUnit_Mine::HeavyDog0410CtrlUnit_Mine(HeavyDog0410VarParam *param,
                                                     const Vector3 *position,
                                                     const Vector3 *velocity,
                                                     const Vector3 *destination)
    : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
    m_position = *position;
    m_destination = *destination;
    m_velocity = *velocity;
    m_state = STATE_ACTIVE;
    m_time = 0.0f;

    //! @bug Matching builds leave m_clumps[i] uninitialised when its model is missing (read
    //! by the loop below, Update, and the destructor), and leave m_frames[i] uninitialised when
    //! m_clumps[i] is null (read by Update). Initialise both arrays in portable builds.
#ifndef SHADOW_MATCHING
    m_clumps[0] = 0;
    m_clumps[1] = 0;
    m_frames[0] = 0;
    m_frames[1] = 0;
#endif

    RpClump *source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, HeavyDog0410File::BOMB_DFF));
    if (source) {
        m_clumps[0] = RpClumpClone(source);
    }
    source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, HeavyDog0410File::BOMBLIGHT_DFF));
    if (source) {
        m_clumps[1] = RpClumpClone(source);
    }

    for (int i = 0; i < 2; i++) {
        if (m_clumps[i]) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[i]));
            RpWorld *world = LandManager::Instance()->GetWorld(index);
            SetClumpWorld(world, m_clumps[i]);

            m_frames[i] = static_cast<RwFrame *>(m_clumps[i]->object.parent);
            if (m_frames[i]) {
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
    m_colli = manager->CreateSphere(m_position, 0.25f, 0x80, CULLING_GROUP_BOSS, 0, m_charInfo,
                                    g_zeroVector);
    if (m_colli) {
        m_colli->SetWantsHitInfo(true);

        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
        boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_defense = ATTACK_LEVEL_1;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = GetDamageCallback();
        }
    }

    m_target =
        Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                       Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt);
}

/* Takes each clone out of its world and destroys it, and releases the Target, the collision object
 * and the character info, in that order. */
HeavyDog0410CtrlUnit_Mine::~HeavyDog0410CtrlUnit_Mine() {
    for (int i = 0; i < 2; i++) {
        if (m_clumps[i]) {
            RpWorld *world = RpClumpGetWorld(m_clumps[i]);
            if (world) {
                RpWorldRemoveClump(world, m_clumps[i]);
            }
            RpClumpDestroy(m_clumps[i]);
            m_clumps[i] = 0;
            m_frames[i] = 0;
        }
    }

    m_target.reset();
    m_colli.reset();
    m_charInfo.reset();
}

/* Adds arg to m_time and runs the state (behaviour from the body; what the states stand for is
 * inferred from it):
 * - STATE_ACTIVE: becomes STATE_BLINK and clears m_time once m_time is above
 *   HeavyDog0410VarParam::m_mineLifetime.
 * - STATE_HIT_BLINK: releases the Target when there is one and falls through into STATE_BLINK; the
 *   state stays STATE_HIT_BLINK until the blink duration expires or OnDamage changes it.
 * - STATE_BLINK: becomes STATE_EXPLODE and clears m_time once m_time is above m_mineBlinkDuration.
 *   Until then the colour for the models gets alpha 0 while the number of whole tenths in m_time is
 *   even, and SE_ZD056_COUNTDOWN is passed to AudioManager::Play at the mine's position in the
 *   update where that number turns even.
 * - STATE_EXPLODE: creates a CommonBomb at the mine's position (with 0, 1 and 1.0), releases the
 *   Target and the collision object when they exist and becomes STATE_WAIT_REMOVE. This change does
 *   not clear m_time.
 * - STATE_WAIT_REMOVE: the colour gets alpha 0. Once m_time is above m_mineRemoveDelay the function
 *   returns true at once, without the steps below; until then the mine does not move. The colour,
 *   white with alpha 255 unless the state changed it, is then passed to SetClumpRenderColor for
 *   each model that exists. Unless the state was STATE_WAIT_REMOVE at the start of the call, the
 *   mine then moves: the acceleration is (m_destination - m_position) * m_mineSpring - m_velocity *
 *   m_mineDrag, m_velocity gains the acceleration times arg and m_position gains m_velocity times
 *   arg. The update that leaves STATE_EXPLODE still moves the mine. Last each frame that exists,
 *   the Target when there is one and the collision object when there is one are moved to
 *   m_position, and the result is false. */
bool HeavyDog0410CtrlUnit_Mine::Update(float arg) {
    m_time += arg;

    bool stopped = false;
    RwRGBA color = {255, 255, 255, 255};

    switch (m_state) {
    case STATE_ACTIVE:
        if (m_time > m_heavyDog0410Param->m_mineLifetime) {
            m_state = STATE_BLINK;
            m_time = 0.0f;
        }
        break;
    case STATE_HIT_BLINK:
        if (m_target) {
            m_target.reset();
        }
        /* fallthrough */
    case STATE_BLINK:
        if (m_time > m_heavyDog0410Param->m_mineBlinkDuration) {
            m_state = STATE_EXPLODE;
            m_time = 0.0f;
        } else if (static_cast<int>(m_time / 0.1f) % 2 == 0) {
            if (static_cast<int>((m_time - arg) / 0.1f) % 2 != 0) {
                AudioManager::Instance()->Play(SE_ZD056_COUNTDOWN, &m_position, 0,
                                               SE_OPTION_POSITION);
            }
            color.alpha = 0;
        }
        break;
    case STATE_EXPLODE:
        CreateCommonBomb(&m_position, COMMON_BOMB_SMALL, COMMON_BOMB_HIT_PLAYER, 1.0f);
        if (m_target) {
            m_target.reset();
        }
        if (m_colli) {
            m_colli.reset();
        }
        m_state = STATE_WAIT_REMOVE;
        break;
    case STATE_WAIT_REMOVE:
        color.alpha = 0;
        if (m_time > m_heavyDog0410Param->m_mineRemoveDelay) {
            return true;
        }
        stopped = true;
        break;
    }

    /* One counter for both loops, as the original's register use shows: with a counter declared
     * in each for statement the second loop's counter takes the first one's register. */
    int i;
    for (i = 0; i < 2; i++) {
        if (m_clumps[i]) {
            SetClumpRenderColor(m_clumps[i], &color);
        }
    }

    if (!stopped) {
        Vector3 difference(m_destination - m_position);
        Vector3 acceleration(difference * m_heavyDog0410Param->m_mineSpring);
        acceleration -= m_velocity * m_heavyDog0410Param->m_mineDrag;
        m_velocity += acceleration * arg;
        m_position += m_velocity * arg;
    }

    for (i = 0; i < 2; i++) {
        if (m_frames[i]) {
            RwV3d *translation = &m_frames[i]->modelling.pos;
            translation->x = m_position.x;
            translation->y = m_position.y;
            translation->z = m_position.z;
            RwFrameUpdateObjects(m_frames[i]);
        }
    }

    if (m_target) {
        m_target->SetPosition(m_position);
    }
    if (m_colli) {
        m_colli->SetPosition(m_position);
    }
    return false;
}

/* The damage callback of m_colli's attack object. Every attack gets ATTACK_RESULT_DAMAGED. A homing
 * attack turns STATE_ACTIVE into STATE_HIT_BLINK and every other state into STATE_EXPLODE; any
 * other attack leads to STATE_EXPLODE unless it is a body blow, a jump or a dash. m_time is cleared
 * in every case (behaviour from the body). The attack object is used without a check that it still
 * exists. */
void HeavyDog0410CtrlUnit_Mine::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    boost::shared_ptr<CharaColliAttack> attack(param.m_attacker.lock());
    u32 kindFlags = attack->m_kindFlags;
    if (kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        if (m_state == STATE_ACTIVE) {
            m_state = STATE_HIT_BLINK;
        } else {
            m_state = STATE_EXPLODE;
        }
    } else if ((kindFlags & (ATTACK_KIND_BODY | ATTACK_KIND_JUMP | ATTACK_KIND_DASH)) == 0) {
        m_state = STATE_EXPLODE;
    }
    m_time = 0.0f;
}

HeavyDog0410CtrlUnit_Dust::HeavyDog0410CtrlUnit_Dust(HeavyDog0410VarParam *param)
    : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_heavyDog0410Param->m_effectLaunchInfo),
        HEAVY_DOG_EFFECT_BSSMOKE);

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
    AudioManager::Instance()->Play(SE_ZD060_HDHOVERING_LP,
                                   &m_heavyDog0410Param->m_charInfo->m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    return false;
}
