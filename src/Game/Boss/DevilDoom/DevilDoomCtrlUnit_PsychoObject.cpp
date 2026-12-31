/* The psycho objects of the DEVIL_DOOM boss and the control unit that creates and throws them
 * (class names DevilDoomCtrlUnit_PsychoObject and DevilDoomCtrlUnit_PsychoObjectControl from
 * RTTI). File name inferred from the classes. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Math/AngleConversion.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Boss/DevilDoom/DevilDoomCtrlUnit.h"
#include "Game/Boss/DevilDoom/DevilDoomVarParam.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerManage.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Common/Target.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Math/Random.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* A kind of psycho object (struct and member names inferred from their uses). The category selects
 * the size in s_categoryAngles and how the object breaks. The files are those of DevilDoomFile, and
 * -1 means none. */
struct DevilDoomPsychoObjectKind {
    /* Object category (enumerator names inferred from the models, angles, health, and dark-gauge
     * values in s_kinds). An enum type: one unsigned byte in the PS2 release (SLUS-21261: lbu at
     * 0x62ED20), four bytes on GameCube. */
    enum Category {
        CATEGORY_BALLOON = 0,
        CATEGORY_SMALL = 1,
        CATEGORY_MEDIUM = 2,
        CATEGORY_LARGE = 3
    };

    /* 0x00 */ Category m_category;
    /* The models, cloned and drawn together; the first -1 ends the list. */
    /* 0x04 */ s32 m_models[2];
    /* The model of the crash effect. */
    /* 0x0C */ s32 m_crashModel;
    /* The collision data of the collision object. */
    /* 0x10 */ s32 m_collision;
    /* The UV animation of the second model, which only the balloon has. Nothing reads it. */
    /* 0x14 */ s32 m_uvAnimation;
    /* 0x18 */ float m_health;
    /* Added to the dark gauge when the object breaks. */
    /* 0x1C */ s32 m_darkGauge;
    /* The number of rings that the player gets when the object breaks. */
    /* 0x20 */ s32 m_ringCount;
    /* 0x24 */ s32 field_0x24;
    /* 0x28 */ s32 m_breakEffect;
    /* 0x2C */ s32 m_breakSound;
};
CHECK_SIZEOF(DevilDoomPsychoObjectKind, 0x30);

/* The number of kinds of each category: kind 0 is the only kind of category 0, and the kinds of
 * the other categories follow in order (name inferred). */
static const int s_kindCounts[4] = {1, 8, 3, 2};

/* The number of objects of categories 1 to 3 for each value of DevilDoomVarParam::m_healthQuarter
 * (name inferred); the first column, for category 0, is not read. */
static int s_objectCounts[4][4] = {
    {0, 5, 10, 20},
    {0, 5, 10, 10},
    {0, 5, 15, 5},
    {0, 5, 10, 5},
};

/* The angle that an object of each category takes on its list, in degrees (name inferred). */
static float s_categoryAngles[4] = {5.0f, 5.0f, 10.0f, 40.0f};

/* The kinds (name inferred). Laid out by hand: the models, the files of the crash and of the
 * collision object, then the other values of a kind. */
// clang-format off
static DevilDoomPsychoObjectKind s_kinds[14] = {
    {DevilDoomPsychoObjectKind::CATEGORY_BALLOON,
     {DevilDoomFile::BALLOON00_DFF, DevilDoomFile::BALLOON01_DFF},
     -1, DevilDoomFile::BALLOON_CCL,
     DevilDoomFile::BALLOON01_UVA, 1.0f, 0, 0x14, -1, -1, -1},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710RUBBLESMA_DFF, -1},
     DevilDoomFile::CT0710RUBBLESMA_BRK_DFF, DevilDoomFile::CT0710RUBBLESMA_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710RUBBLESM, -1},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710RUBBLESMB_DFF, -1},
     DevilDoomFile::CT0710RUBBLESMB_BRK_DFF, DevilDoomFile::CT0710RUBBLESMB_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710RUBBLESM, -1},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710RUBBLESMC_DFF, -1},
     DevilDoomFile::CT0710RUBBLESMC_BRK_DFF, DevilDoomFile::CT0710RUBBLESMC_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710RUBBLESM, -1},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710ADTOWER_DFF, -1},
     DevilDoomFile::CT0710ADTOWER_BRK_DFF, DevilDoomFile::CT0710ADTOWER_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710ADTOWER, SE_ZH058_BRKOBJECT3},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710BLOCK_DFF, -1},
     DevilDoomFile::CT0710BLOCK_BRK_DFF, DevilDoomFile::CT0710BLOCK_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710BLOCK, SE_ZH059_BRKOBJECT4},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710CONCPILLARLG_DFF, -1},
     DevilDoomFile::CT0710CONCPILLARLG_BRK_DFF, DevilDoomFile::CT0710CONCPILLARLG_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710CONCPILLARLG, SE_ZH056_BRKOBJECT1},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710SIGNPARK_DFF, -1},
     DevilDoomFile::CT0710SIGNPARK_BRK_DFF, DevilDoomFile::CT0710SIGNPARK_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710SIGNPARK, SE_ZH060_BRKOBJECT5},
    {DevilDoomPsychoObjectKind::CATEGORY_SMALL,
     {DevilDoomFile::CT0710TRAFFICSIGNAL_DFF, -1},
     DevilDoomFile::CT0710TRAFFICSIGNAL_BRK_DFF, DevilDoomFile::CT0710TRAFFICSIGNAL_CCL,
     -1, 1.0f, 500, 0, -1, DEVIL_DOOM_EFFECT_CT0710TRAFFICSIGNAL, SE_ZH059_BRKOBJECT4},
    {DevilDoomPsychoObjectKind::CATEGORY_MEDIUM,
     {DevilDoomFile::CT0710BLDGSML_DFF, -1},
     DevilDoomFile::CT0710BLDGSML_BRK_DFF, DevilDoomFile::CT0710BLDGSML_CCL,
     -1, 6.0f, 1000, 0, -1, DEVIL_DOOM_EFFECT_CT0710BLDGSML, SE_ZH056_BRKOBJECT1},
    {DevilDoomPsychoObjectKind::CATEGORY_MEDIUM,
     {DevilDoomFile::CT0710CAR_DFF, -1},
     DevilDoomFile::CT0710CAR_BRK_DFF, DevilDoomFile::CT0710CAR_CCL,
     -1, 6.0f, 1000, 0, -1, DEVIL_DOOM_EFFECT_CT0710CAR, SE_ZH057_BRKOBJECT2},
    {DevilDoomPsychoObjectKind::CATEGORY_MEDIUM,
     {DevilDoomFile::CT0710CONCWALLLG_DFF, -1},
     DevilDoomFile::CT0710CONCWALLLG_BRK_DFF, DevilDoomFile::CT0710CONCWALLLG_CCL,
     -1, 6.0f, 1000, 0, -1, DEVIL_DOOM_EFFECT_CT0710CONCWALLLG, SE_ZH056_BRKOBJECT1},
    {DevilDoomPsychoObjectKind::CATEGORY_LARGE,
     {DevilDoomFile::CT0710BLDGLRG_DFF, -1},
     DevilDoomFile::CT0710BLDGLRG_BRK_DFF, DevilDoomFile::CT0710BLDGLRG_CCL,
     -1, 12.0f, 2000, 0, -1, DEVIL_DOOM_EFFECT_CT0710BLDGLRG, SE_ZH056_BRKOBJECT1},
    {DevilDoomPsychoObjectKind::CATEGORY_LARGE,
     {DevilDoomFile::CT0710ROADBLOCK_DFF, -1},
     DevilDoomFile::CT0710ROADBLOCK_BRK_DFF, DevilDoomFile::CT0710ROADBLOCK_CCL,
     -1, 12.0f, 2000, 0, -1, DEVIL_DOOM_EFFECT_CT0710ROADBLOCK, SE_ZH056_BRKOBJECT1},
};
// clang-format on

/* Matching workaround: expand the product at all four call sites. An inline
 * function grows the stack frame. Revisit if the original random index API is found. */
//! @bug RandomFloat can return 1.0f: it rounds a 32-bit fraction to float, and the top values round
//! up to one. The index is then count, which in the control's Update picks the first kind of the
//! next category (past the last kind for category 3) or walks past the end of the list that it
//! shuffles.
#ifdef SHADOW_MATCHING
#define RANDOM_INDEX(count) ((int)((count) * RandomFloat()))
#else
/* Builds without SHADOW_MATCHING cap the index at count - 1. */
static int RandomIndex(int count) {
    int index = (int)(count * RandomFloat());
    if (index >= count) {
        index = count - 1;
    }
    return index;
}
#define RANDOM_INDEX(count) RandomIndex(count)
#endif

DevilDoomCtrlUnit_PsychoObjectControl::DevilDoomCtrlUnit_PsychoObjectControl(
    DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_devilDoomParam->m_psychoHasThrowable = 0;
    m_devilDoomParam->m_psychoThrowRequest = 0;
    m_devilDoomParam->m_psychoSelectRequest = 0;
    m_created = 0;
}

/* Sets the state of every object still on the lists to STATE_FALL. */
DevilDoomCtrlUnit_PsychoObjectControl::~DevilDoomCtrlUnit_PsychoObjectControl() {
    for (int i = 0; i < 2; i++) {
        DevilDoomPsychoObjectLink *first = m_devilDoomParam->m_psychoObjects[i];
        if (first) {
            for (DevilDoomPsychoObjectLink *link = first; link; link = link->m_next) {
                link->m_state = DevilDoomPsychoObjectLink::STATE_FALL;
            }
        }
    }
}

/* ATK_PSYCHO_PREPARE sets m_attackPhase to ATTACK_PHASE_PSYCHO for this attack. While it remains
 * there, request SE_ZH054_COLLAPSE_LP. On the first update, create the objects, shuffle them into
 * two alternating lists and request effect 0x34. A positive m_remainingTimeRatio adds category 0
 * objects. The other counts come from s_objectCounts.
 *
 * Finish when neither list contains a category 2 or 3 object. Otherwise, if m_psychoSelectRequest
 * is set, send the first such object in alternating list order to STATE_WINDUP. Then, if
 * m_psychoThrowRequest is set, advance all objects in STATE_WINDUP to STATE_THROW. */
bool DevilDoomCtrlUnit_PsychoObjectControl::Update(float arg) {
    if (m_devilDoomParam->m_attackPhase != DevilDoomVarParam::ATTACK_PHASE_PSYCHO) {
        return true;
    }

    AudioManager::Instance()->Play(SE_ZH054_COLLAPSE_LP, 0, this, SE_OPTION_RENEW, 0, 3);

    if (!m_created) {
        DevilDoomPsychoObjectLink *objects = 0;

        int firstKind = 0;
        int total = 0;

        if (m_devilDoomParam->m_remainingTimeRatio > 0.0f) {
            int count = (int)(m_devilDoomParam->m_params.psychoRingObjectCount *
                              m_devilDoomParam->m_remainingTimeRatio) +
                        1;
            total += count;
            for (; count != 0; count--) {
                m_devilDoomParam->AddCtrlUnit(
                    new DevilDoomCtrlUnit_PsychoObject(m_devilDoomParam, &objects, firstKind));
            }
        }

        firstKind += s_kindCounts[0];
        int count = s_objectCounts[m_devilDoomParam->m_healthQuarter][1];
        total += count;
        for (; count != 0; count--) {
            m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_PsychoObject(
                m_devilDoomParam, &objects, firstKind + RANDOM_INDEX(s_kindCounts[1])));
        }

        firstKind += s_kindCounts[1];
        count = s_objectCounts[m_devilDoomParam->m_healthQuarter][2];
        total += count;
        for (; count != 0; count--) {
            m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_PsychoObject(
                m_devilDoomParam, &objects, firstKind + RANDOM_INDEX(s_kindCounts[2])));
        }

        firstKind += s_kindCounts[2];
        count = s_objectCounts[m_devilDoomParam->m_healthQuarter][3];
        total += count;
        for (; count != 0; count--) {
            m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_PsychoObject(
                m_devilDoomParam, &objects, firstKind + RANDOM_INDEX(s_kindCounts[3])));
        }

        int remaining = total;
        int list = 0;
        while (remaining != 0) {
            int index = RANDOM_INDEX(remaining);
            DevilDoomPsychoObjectLink *link = objects;
            for (int i = 0; link; i++) {
                if (i == index) {
                    break;
                }
                link = link->m_next;
            }

            if (link->m_next) {
                link->m_next->m_previous = link->m_previous;
            }
            if (link->m_previous) {
                link->m_previous->m_next = link->m_next;
            }
            if (link == objects) {
                objects = link->m_next;
            }

            if (!m_devilDoomParam->m_psychoObjects[list]) {
                m_devilDoomParam->m_psychoObjects[list] = link;
                link->m_previous = 0;
                link->m_next = 0;
            } else {
                DevilDoomPsychoObjectLink *last = m_devilDoomParam->m_psychoObjects[list];
                while (last->m_next) {
                    last = last->m_next;
                }
                last->m_next = link;
                link->m_previous = last;
                link->m_next = 0;
            }
            list = 1 - list;
            remaining--;
        }

        boost::weak_ptr<EffectElement> effectWeak(Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
            DEVIL_DOOM_EFFECT_BUILDING_ATTACK));
        boost::shared_ptr<EffectElement> effect(effectWeak.lock());
        if (effect) {
            Vector3 position(m_devilDoomParam->m_charInfo->m_position);
            position.y = 0.5f * (m_devilDoomParam->m_params.psychoSpawnMaxY +
                                 m_devilDoomParam->m_params.psychoSpawnMinY);
            effect->SetBasePosition(position);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        m_created = 1;
    }

    if (!m_devilDoomParam->m_psychoObjects[0] && !m_devilDoomParam->m_psychoObjects[1]) {
        return true;
    }

    ArrangeObjects();
    if (!m_devilDoomParam->m_psychoHasThrowable) {
        return true;
    }

    int sent = 0;
    if (m_devilDoomParam->m_psychoSelectRequest) {
        DevilDoomPsychoObjectLink *links[2];
        links[0] = m_devilDoomParam->m_psychoObjects[0];
        links[1] = m_devilDoomParam->m_psychoObjects[1];
        while (links[0] || links[1]) {
            for (int i = 0; i < 2; i++) {
                if (links[i]) {
                    if (s_kinds[links[i]->m_kind].m_category >=
                        DevilDoomPsychoObjectKind::CATEGORY_MEDIUM) {
                        sent++;
                        links[i]->m_state = DevilDoomPsychoObjectLink::STATE_WINDUP;
                        if (sent >= 1) {
                            break;
                        }
                    }
                    links[i] = links[i]->m_next;
                }
            }
            if (sent >= 1) {
                break;
            }
        }
        m_devilDoomParam->m_psychoSelectRequest = 0;
    }

    if (m_devilDoomParam->m_psychoThrowRequest) {
        for (int i = 0; i < 2; i++) {
            for (DevilDoomPsychoObjectLink *link = m_devilDoomParam->m_psychoObjects[i]; link;
                 link = link->m_next) {
                if (link->m_state == DevilDoomPsychoObjectLink::STATE_WINDUP) {
                    link->m_state = DevilDoomPsychoObjectLink::STATE_THROW;
                }
            }
        }
        m_devilDoomParam->m_psychoThrowRequest = 0;
    }
    return false;
}

/* Gives each object of a list the angle of the one before it plus half the angles of both kinds
 * (the first object half its own), going one way on the first list and the other way on the second,
 * and sets m_psychoHasThrowable when an object of category 2 or 3 is on a list. */
void DevilDoomCtrlUnit_PsychoObjectControl::ArrangeObjects() {
    DevilDoomPsychoObjectLink *link;
    DevilDoomPsychoObjectLink *previous;
    float direction;

    m_devilDoomParam->m_psychoHasThrowable = 0;
    for (int i = 0; i < 2; i++) {
        previous = 0;
        link = m_devilDoomParam->m_psychoObjects[i];
        direction = i != 0 ? -1.0f : 1.0f;

        while (link) {
            float step;
            if (!previous) {
                link->m_angle = 0.0f;
                step = 0.5f * DegreesToRadians(s_categoryAngles[s_kinds[link->m_kind].m_category]);
            } else {
                link->m_angle = previous->m_angle;
                step = DegreesToRadians(s_categoryAngles[s_kinds[link->m_kind].m_category]);
                step += DegreesToRadians(s_categoryAngles[s_kinds[previous->m_kind].m_category]);
                step *= 0.5f;
            }
            link->m_angle += direction * step;
            if (s_kinds[link->m_kind].m_category >= DevilDoomPsychoObjectKind::CATEGORY_MEDIUM) {
                m_devilDoomParam->m_psychoHasThrowable = 1;
            }
            previous = link;
            link = link->m_next;
        }
    }
}

DevilDoomCtrlUnit_PsychoObject::DevilDoomCtrlUnit_PsychoObject(DevilDoomVarParam *param,
                                                               DevilDoomPsychoObjectLink **list,
                                                               int kind)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_link.m_kind = kind;
    m_link.m_state = DevilDoomPsychoObjectLink::STATE_SPAWN;
    m_passChecked = 0;

    m_height =
        (m_devilDoomParam->m_params.psychoOrbitMaxY - m_devilDoomParam->m_params.psychoOrbitMinY) *
            RandomFloat() +
        m_devilDoomParam->m_params.psychoOrbitMinY;
    m_radius = (m_devilDoomParam->m_params.psychoOrbitMaxRadius -
                m_devilDoomParam->m_params.psychoOrbitMinRadius) *
                   RandomFloat() +
               m_devilDoomParam->m_params.psychoOrbitMinRadius;
    m_health = s_kinds[m_link.m_kind].m_health;

    m_rotation.x = RandomFloat() * DegreesToRadians(360.0f);
    m_rotation.y = RandomFloat() * DegreesToRadians(360.0f);
    m_rotation.z = RandomFloat() * DegreesToRadians(360.0f);
    m_spin.x = RandomFloat() * DegreesToRadians(360.0f);
    m_spin.y = RandomFloat() * DegreesToRadians(360.0f);
    m_spin.z = RandomFloat() * DegreesToRadians(360.0f);
    m_spin = m_spin.Normalized() * DegreesToRadians(m_devilDoomParam->m_params.psychoSpinSpeed);
    m_spinAcceleration = g_zeroVector;

    m_bobPeriod = m_devilDoomParam->m_params.psychoBobPeriod;
    m_bobHeight = m_devilDoomParam->m_params.psychoBobHeight;
    m_time = 0.0f;
    m_bobPhase = m_bobPeriod * RandomFloat();

    m_delay = 0.0f;
    if (s_kinds[m_link.m_kind].m_category == DevilDoomPsychoObjectKind::CATEGORY_BALLOON) {
        m_delay = m_devilDoomParam->m_params.psychoRingFallDelay;
    }

    if (!*list) {
        *list = &m_link;
        m_link.m_previous = 0;
        m_link.m_next = 0;
    } else {
        DevilDoomPsychoObjectLink *last = *list;
        while (last->m_next) {
            last = last->m_next;
        }
        last->m_next = &m_link;
        m_link.m_previous = last;
        m_link.m_next = 0;
    }

    //! @bug m_alpha is read here before its first write, below, so the parameters start
    //! with whatever the allocation held (USA (GUPE8P) 0x80323F04, Japan (GUPJ8P) 0x803244B4,
    //! PAL (GUPP8P) 0x8032555C).
    /* Matching workaround: the original copies the unset m_alpha. Builds without
     * SHADOW_MATCHING clear it first, which gives the parameters the alpha the object starts
     * with. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    m_alpha = 0.0f;
#endif
    m_materialParam = new MaterialParam;
    if (m_materialParam) {
        m_materialParam->lightNum = 4;
        m_materialParam->SetAlpha(m_alpha);
    }
    m_alpha = 0.0f;
    m_alphaSpeed = 1.0f;

    for (int i = 0; i < 2; i++) {
        m_clumps[i] = 0;
        m_frames[i] = 0;
        if (s_kinds[m_link.m_kind].m_models[i] == -1) {
            break;
        }

        RpClump *source = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_BOSS, s_kinds[m_link.m_kind].m_models[i]));
        if (source) {
            m_clumps[i] = RpClumpClone(source);
        }
        if (m_clumps[i]) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[i]));
            RpWorld *world = LandManager::Instance()->GetWorld(index);
            SetClumpWorld(world, m_clumps[i]);
            m_frames[i] = static_cast<RwFrame *>(m_clumps[i]->object.parent);
            if (m_materialParam) {
                SetClumpMaterialParam(m_clumps[i], m_materialParam);
            }
        }
    }

    m_target = Target::Create(Target::Status::Weapon);
}

/* Takes the object off its list, destroys its models and parameters, stops its effect and releases
 * the collision object and the Target. */
DevilDoomCtrlUnit_PsychoObject::~DevilDoomCtrlUnit_PsychoObject() {
    if (m_link.m_previous) {
        m_link.m_previous->m_next = m_link.m_next;
    }
    if (m_link.m_next) {
        m_link.m_next->m_previous = m_link.m_previous;
    }
    if (m_devilDoomParam->m_psychoObjects[0] == &m_link) {
        m_devilDoomParam->m_psychoObjects[0] = m_link.m_next;
    }
    if (m_devilDoomParam->m_psychoObjects[1] == &m_link) {
        m_devilDoomParam->m_psychoObjects[1] = m_link.m_next;
    }
    m_link.m_previous = 0;
    m_link.m_next = 0;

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

    if (m_materialParam) {
        delete m_materialParam;
        m_materialParam = 0;
    }

    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->SetTranslationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    if (m_colli) {
        m_colli.reset();
    }
    if (m_target) {
        m_target.reset();
    }
}

bool DevilDoomCtrlUnit_PsychoObject::Update(float arg) {
    int i;

    m_time += arg;
    m_alpha += arg * m_alphaSpeed;
    if (m_alpha > 1.0f) {
        m_alpha = 1.0f;
    } else if (m_alpha < 0.0f) {
        m_alpha = 0.0f;
    }

    switch (m_link.m_state) {
    case DevilDoomPsychoObjectLink::STATE_SPAWN: {
        m_position = GetOrbitPosition();
        m_position.y = (m_devilDoomParam->m_params.psychoSpawnMaxY -
                        m_devilDoomParam->m_params.psychoSpawnMinY) *
                           RandomFloat() +
                       m_devilDoomParam->m_params.psychoSpawnMinY;

        void *collision =
            ResourceManager::Instance()->GetData(RESOURCE_BOSS, s_kinds[m_link.m_kind].m_collision);
        if (collision) {
            CharaColliManager *manager = CharaColliManagerSingleton::Instance();
            m_colli = manager->Create(collision, m_position, m_rotation, ROTATE_ORDER_XYZ,
                                      CULLING_GROUP_BOSS, 0, g_noOwner);
            if (m_colli) {
                m_colli->SetWantsHitInfo(true);

                boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
                boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
                if (attack) {
                    attack->m_damage = 1.0f;
                    attack->m_strength = ATTACK_LEVEL_4;
                    attack->m_kindFlags = ATTACK_KIND_BULLET;
                    attack->m_attackEnabled = false;
                    attack->m_hitBeforeCallback = GetHitBeforeCallback();
                    attack->m_defense = ATTACK_LEVEL_4;
                    attack->m_damageEnabled = true;
                    attack->m_damageCallback = GetDamageCallback();
                }
            }
        }

        m_velocity = g_zeroVector;
        m_velocity.y = m_devilDoomParam->m_params.psychoSpawnMaxSpeedY * RandomFloat();
        m_link.m_state = DevilDoomPsychoObjectLink::STATE_ORBIT;
        break;
    }
    case DevilDoomPsychoObjectLink::STATE_ORBIT:
        FollowOrbit(arg);
        break;
    case DevilDoomPsychoObjectLink::STATE_WINDUP:
        if (m_spinAcceleration.Length() < 0.0001) {
            m_spinAcceleration = m_spin.Normalized() *
                                 DegreesToRadians(m_devilDoomParam->m_params.psychoThrowSpinAccel);
        }
        m_spin += arg * m_spinAcceleration;
        m_velocity = g_zeroVector;
        break;
    case DevilDoomPsychoObjectLink::STATE_THROW: {
        m_velocity = m_devilDoomParam->m_targetPosition - m_position;
        m_velocity = m_velocity.Normalized() * m_devilDoomParam->m_params.psychoThrowSpeed;

        {
            boost::shared_ptr<CharaColliAttack> attack(
                CharaColliManagerSingleton::Instance()->GetAttack(m_colli).lock());
            if (attack) {
                attack->m_attackEnabled = true;
            }
        }

        if (m_link.m_previous) {
            m_link.m_previous->m_next = m_link.m_next;
        }
        if (m_link.m_next) {
            m_link.m_next->m_previous = m_link.m_previous;
        }
        if (m_devilDoomParam->m_psychoObjects[0] == &m_link) {
            m_devilDoomParam->m_psychoObjects[0] = m_link.m_next;
        }
        if (m_devilDoomParam->m_psychoObjects[1] == &m_link) {
            m_devilDoomParam->m_psychoObjects[1] = m_link.m_next;
        }
        m_link.m_previous = 0;
        m_link.m_next = 0;
        m_link.m_state = DevilDoomPsychoObjectLink::STATE_FLYING;
        m_time = 0.0f;
        break;
    }
    case DevilDoomPsychoObjectLink::STATE_FLYING:
        if (!m_passChecked) {
            Vector3 offset(m_devilDoomParam->m_playerPosition - m_position);
            if (Dot(offset, m_velocity) < 0.0f) {
                float distance =
                    s_kinds[m_link.m_kind].m_category == DevilDoomPsychoObjectKind::CATEGORY_LARGE
                        ? 250.0f
                        : 100.0f;
                if (offset.Length() < distance) {
                    AudioManager::Instance()->Play(SE_ZH055_PASSING, &m_position, 0,
                                                   SE_OPTION_POSITION);
                }
                m_passChecked = 1;
            }
        }
        if (m_time > m_devilDoomParam->m_params.psychoThrowLifetime) {
            return true;
        }
        break;
    case DevilDoomPsychoObjectLink::STATE_FALL:
        m_delay -= arg;
        if (m_delay > 0.0f) {
            FollowOrbit(arg);
            break;
        }

        if (m_link.m_previous) {
            m_link.m_previous->m_next = m_link.m_next;
        }
        if (m_link.m_next) {
            m_link.m_next->m_previous = m_link.m_previous;
        }
        if (m_devilDoomParam->m_psychoObjects[0] == &m_link) {
            m_devilDoomParam->m_psychoObjects[0] = m_link.m_next;
        }
        if (m_devilDoomParam->m_psychoObjects[1] == &m_link) {
            m_devilDoomParam->m_psychoObjects[1] = m_link.m_next;
        }
        m_link.m_previous = 0;
        m_link.m_next = 0;

        Fall(arg);
        if (m_position.y < m_devilDoomParam->m_params.psychoSpawnMaxY) {
            m_alphaSpeed = -1.0f;
        }
        if (m_alpha <= 0.0f) {
            return true;
        }
        break;
    case DevilDoomPsychoObjectLink::STATE_BREAK: {
        if (s_kinds[m_link.m_kind].m_crashModel != -1) {
            RpClump *clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
                RESOURCE_BOSS, s_kinds[m_link.m_kind].m_crashModel));
            if (clump) {
                EffectCrash3DRParams effect(
                    boost::shared_ptr<CharInfo>(m_devilDoomParam->m_charInfo), 0);
                effect.position = m_position;
                effect.rotation.x = m_rotation.x;
                effect.rotation.y = m_rotation.y;
                effect.rotation.z = m_rotation.z;
                effect.speed = 1.3f;
                effect.clump = clump;
                effect.time = 150;
                SetEffectCrash3D_R(&effect);
            }
        }

        if (s_kinds[m_link.m_kind].m_category == DevilDoomPsychoObjectKind::CATEGORY_BALLOON) {
            LaunchEffectAtRotation(EFFECT_LAUNCHER_COMMON, &m_position, &m_rotation,
                                   COMMON_EFFECT_OBJ_CRASH, &g_gameState.frameTime.character.scale);
            AudioManager::Instance()->Play(SE_ZH061_BALLOON, &m_position, 0, SE_OPTION_POSITION);
        } else if (s_kinds[m_link.m_kind].m_breakEffect != -1) {
            boost::weak_ptr<EffectElement> effectWeak(
                Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
                    s_kinds[m_link.m_kind].m_breakEffect));
            boost::shared_ptr<EffectElement> effect(effectWeak.lock());
            if (effect) {
                effect->SetBasePosition(m_position);
                effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
            }
            if (s_kinds[m_link.m_kind].m_breakSound != -1) {
                AudioManager::Instance()->Play(s_kinds[m_link.m_kind].m_breakSound, &m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }

        for (i = 0; i < 2; i++) {
            if (m_clumps[i]) {
                RpWorld *world = RpClumpGetWorld(m_clumps[i]);
                if (world) {
                    RpWorldRemoveClump(world, m_clumps[i]);
                }
            }
        }
        return true;
    }
    }

    m_position += arg * m_velocity;
    m_rotation.x += arg * m_spin.x;
    m_rotation.y += arg * m_spin.y;
    m_rotation.z += arg * m_spin.z;

    Matrix34 matrix;
    matrix = g_identityMatrix;
    matrix.Translate(m_position);
    matrix.RotateZ(m_rotation.z);
    matrix.RotateY(m_rotation.y);
    matrix.RotateX(m_rotation.x);

    for (i = 0; i < 2; i++) {
        if (m_frames[i]) {
            RwMatrix *transform = &m_frames[i]->modelling;
            ToRwMatrix(transform, matrix);
            RwMatrixUpdate(transform);
            RwFrameUpdateObjects(m_frames[i]);
        }
    }

    if (m_materialParam) {
        m_materialParam->SetAlpha(m_alpha);
    }
    if (m_colli) {
        m_colli->SetPosition(m_position);
        m_colli->SetRotation(m_rotation);
    }
    if (m_target) {
        m_target->SetPosition(m_position);
    }
    return false;
}

/* The callback before a hit of the collision object's attack: stores the hit position relative to
 * the boss in param.m_direction and the attack's damage in param.m_damage, and breaks the object
 * (STATE_BREAK). The attack must still exist: the lock's result is used without a check. */
void DevilDoomCtrlUnit_PsychoObject::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak(param.m_attacker);
    param.m_direction = param.m_point - m_devilDoomParam->m_charInfo->m_position;
    param.m_damage = attackWeak.lock()->m_damage;
    m_link.m_state = DevilDoomPsychoObjectLink::STATE_BREAK;
}

/* The damage callback of the collision object's attack object: takes param.m_damage from the
 * health, and when none is left adds the kind's score, gives the player the kind's rings when the
 * player's character can be locked, and breaks the object (STATE_BREAK). */
void DevilDoomCtrlUnit_PsychoObject::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    m_health -= param.m_damage;
    if (m_health <= 0.0f) {
        StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::DARK,
                                              s_kinds[m_link.m_kind].m_darkGauge);

        boost::shared_ptr<CharInfo> character =
            PlayerManager::Instance()->GetPlayer(g_player1Id).lock();
        if (character) {
            character->ReceiveCommand(
                new Player::GetItemCommand(ITEM_RING, s_kinds[m_link.m_kind].m_ringCount, true, 4));
        }
        m_link.m_state = DevilDoomPsychoObjectLink::STATE_BREAK;
    }
}

Vector3 DevilDoomCtrlUnit_PsychoObject::GetOrbitPosition() {
    Vector3 position(0.0f, 0.0f, -m_radius);
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_devilDoomParam->m_charInfo->m_position);
    matrix.RotateY(m_devilDoomParam->m_facingYaw + m_link.m_angle);
    position = matrix.TransformPoint(position);
    position.y += m_height;
    position.y =
        m_bobHeight * std::sin(2.0f * (g_pi * ((m_time + m_bobPhase) / m_bobPeriod))) + position.y;
    return position;
}

void DevilDoomCtrlUnit_PsychoObject::FollowOrbit(float arg) {
    Vector3 offset(GetOrbitPosition() - m_position);
    Vector3 acceleration(offset * m_devilDoomParam->m_params.psychoOrbitSpring);
    acceleration -= m_velocity * m_devilDoomParam->m_params.psychoDrag;
    m_velocity += acceleration * arg;
}

void DevilDoomCtrlUnit_PsychoObject::Fall(float arg) {
    Vector3 acceleration = Vector3(0.0f, m_devilDoomParam->m_params.psychoFallGravity, 0.0f);
    acceleration -= m_velocity * m_devilDoomParam->m_params.psychoDrag;
    m_velocity += acceleration * arg;
}
