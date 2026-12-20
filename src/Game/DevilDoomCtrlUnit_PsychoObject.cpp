/* The psycho objects of the DEVIL_DOOM boss and the control unit that creates and throws them
 * (class names DevilDoomCtrlUnit_PsychoObject and DevilDoomCtrlUnit_PsychoObjectControl from
 * RTTI). File name inferred from the classes. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/AngleConversion.h"
#include "Game/BossCtrlUnit.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/DevilDoomCtrlUnit.h"
#include "Game/DevilDoomVarParam.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerManage.h"
#include "Game/SetClumpWorld.h"
#include "Game/SharedConstants.h"
#include "Game/Target.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_80038198.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* A kind of psycho object (placeholder name; the member names are inferred from their uses). The
 * category selects the size in s_categoryAngles and how the object breaks; the resource numbers
 * are those of resource key 0x16, and -1 means none. */
struct UnkPsychoObjectKind_8055C9C0 {
    /* 0x00 */ s32 m_category;
    /* The models, cloned and drawn together; the first -1 ends the list. */
    /* 0x04 */ s32 m_models[2];
    /* The model of the crash effect. */
    /* 0x0C */ s32 m_crashModel;
    /* The collision data of the probe. */
    /* 0x10 */ s32 m_collision;
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ float m_health;
    /* Passed to fn_8016F0CC with index 1 when the object breaks. */
    /* 0x1C */ s32 m_score;
    /* The item that the player gets when the object breaks. */
    /* 0x20 */ s32 m_item;
    /* 0x24 */ s32 field_0x24;
    /* 0x28 */ s32 m_breakEffect;
    /* 0x2C */ s32 m_breakSound;
};
CHECK_SIZEOF(UnkPsychoObjectKind_8055C9C0, 0x30);

/* The number of kinds of each category: kind 0 is the only kind of category 0, and the kinds of
 * the other categories follow in order (name inferred). */
static const int s_kindCounts[4] = {1, 8, 3, 2};

/* The number of objects of categories 1 to 3 for each value of DevilDoomVarParam::field_0x1B0
 * (name inferred); the first column, for category 0, is not read. */
static int s_objectCounts[4][4] = {
    {0, 5, 10, 20},
    {0, 5, 10, 10},
    {0, 5, 15, 5},
    {0, 5, 10, 5},
};

/* The angle that an object of each category takes on its list, in degrees (name inferred). */
static float s_categoryAngles[4] = {5.0f, 5.0f, 10.0f, 40.0f};

static UnkPsychoObjectKind_8055C9C0 s_kinds[14] = {
    {0, {0x16, 0x18}, -1, 0x15, 0x17, 1.0f, 0, 0x14, -1, -1, -1},
    {1, {0x32, -1}, 0x33, 0x31, -1, 1.0f, 500, 0, -1, 0x47, -1},
    {1, {0x35, -1}, 0x36, 0x34, -1, 1.0f, 500, 0, -1, 0x47, -1},
    {1, {0x38, -1}, 0x39, 0x37, -1, 1.0f, 500, 0, -1, 0x47, -1},
    {1, {0x1A, -1}, 0x1B, 0x19, -1, 1.0f, 500, 0, -1, 0x17, 0x813A},
    {1, {0x23, -1}, 0x24, 0x22, -1, 1.0f, 500, 0, -1, 0x44, 0x813B},
    {1, {0x29, -1}, 0x2A, 0x28, -1, 1.0f, 500, 0, -1, 0x3B, 0x8138},
    {1, {0x3B, -1}, 0x3C, 0x3A, -1, 1.0f, 500, 0, -1, 0x4A, 0x813C},
    {1, {0x3E, -1}, 0x3F, 0x3D, -1, 1.0f, 500, 0, -1, 0x1A, 0x813B},
    {2, {0x20, -1}, 0x21, 0x1F, -1, 6.0f, 1000, 0, -1, 0x41, 0x8138},
    {2, {0x26, -1}, 0x27, 0x25, -1, 6.0f, 1000, 0, -1, 0x2C, 0x8139},
    {2, {0x2C, -1}, 0x2D, 0x2B, -1, 6.0f, 1000, 0, -1, 0x3E, 0x8138},
    {3, {0x1D, -1}, 0x1E, 0x1C, -1, 12.0f, 2000, 0, -1, 0x2F, 0x8138},
    {3, {0x2F, -1}, 0x30, 0x2E, -1, 12.0f, 2000, 0, -1, 0x33, 0x8138},
};

/* A random index below count, the truncated product of count and fn_8040EE90. This helper belongs
 * to this source only: the original writes the expression at each of its four uses, and matching
 * builds expand the macro to exactly that expression. */
//! @bug fn_8040EE90 can return 1.0f: it rounds a 32-bit fraction to float, and the top values round
//! up to one. The index is then count, which in the control's Update picks the first kind of the
//! next category (past the last kind for category 3) or walks past the end of the list that it
//! shuffles.
#ifdef SHADOW_MATCHING
#define RANDOM_INDEX(count) ((int)((count) * fn_8040EE90()))
#else
/* Builds without SHADOW_MATCHING cap the index at count - 1. */
static int RandomIndex(int count) {
    int index = (int)(count * fn_8040EE90());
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
    field_0x4 = 2;
    m_devilDoomParam->field_0x196 = 0;
    m_devilDoomParam->field_0x198 = 0;
    m_devilDoomParam->field_0x197 = 0;
    m_created = 0;
}

/* Sets the state of every object still on the lists to 5. */
DevilDoomCtrlUnit_PsychoObjectControl::~DevilDoomCtrlUnit_PsychoObjectControl() {
    for (int i = 0; i < 2; i++) {
        UnkPsychoObjectLink_80323BDC *first = m_devilDoomParam->m_psychoObjects[i];
        if (first != 0) {
            for (UnkPsychoObjectLink_80323BDC *link = first; link != 0; link = link->m_next) {
                link->m_state = 5;
            }
        }
    }
}

/* Does nothing but return true unless DevilDoomVarParam::field_0x19C is 1. Then it passes sound
 * 0x8136 to fn_801D53C4 for this unit. On the first such call it creates the objects: of
 * category 0, field_0x1B4 times the count m_params.field_0x3C (converted to an int) plus one when
 * field_0x1B4 is above 0; of categories 1 to 3, the counts of s_objectCounts for field_0x1B0, each
 * of a random kind of its category. It then moves them in a random order to the two lists in
 * turns and starts effect 0x34 at the boss's position, raised to the middle of
 * m_params.field_0x40 and field_0x44. With objects on the lists, it arranges them; when that
 * finds a large object (field_0x196) and field_0x197 is set, it sends the first object of
 * category 2 or 3 that it meets taking the lists in turns (state 2) and clears field_0x197; when
 * field_0x198 is set, it moves the sent objects on (state 3) and clears field_0x198. The result is
 * true without objects or without a large object, otherwise false.
 * Residual (99.30%, register-only): MWCC colours this in r31 and total in r29 instead of r30 and
 * r31, and keeps firstKind in one live range across all three category loops while the original
 * swaps firstKind and the s_kindCounts base between r29/r28 and r28/r29 after the first category. */
bool DevilDoomCtrlUnit_PsychoObjectControl::Update(float arg) {
    if (m_devilDoomParam->field_0x19C != 1) {
        return true;
    }

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x8136, 0, this, 2, 0, 3);

    if (!m_created) {
        UnkPsychoObjectLink_80323BDC *objects = 0;
        int total = 0;

        if (m_devilDoomParam->field_0x1B4 > 0.0f) {
            int count =
                (int)(m_devilDoomParam->m_params.field_0x3C * m_devilDoomParam->field_0x1B4) + 1;
            total = count;
            for (; count != 0; count--) {
                m_devilDoomParam->AddCtrlUnit(
                    new DevilDoomCtrlUnit_PsychoObject(m_devilDoomParam, &objects, 0));
            }
        }

        int firstKind = s_kindCounts[0];
        int count = s_objectCounts[m_devilDoomParam->field_0x1B0][1];
        total += count;
        for (; count != 0; count--) {
            m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_PsychoObject(
                m_devilDoomParam, &objects, firstKind + RANDOM_INDEX(s_kindCounts[1])));
        }

        firstKind += s_kindCounts[1];
        count = s_objectCounts[m_devilDoomParam->field_0x1B0][2];
        total += count;
        for (; count != 0; count--) {
            m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_PsychoObject(
                m_devilDoomParam, &objects, firstKind + RANDOM_INDEX(s_kindCounts[2])));
        }

        firstKind += s_kindCounts[2];
        count = s_objectCounts[m_devilDoomParam->field_0x1B0][3];
        total += count;
        for (; count != 0; count--) {
            m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_PsychoObject(
                m_devilDoomParam, &objects, firstKind + RANDOM_INDEX(s_kindCounts[3])));
        }

        int list = 0;
        for (int remaining = total; remaining != 0; remaining--) {
            int index = RANDOM_INDEX(remaining);
            UnkPsychoObjectLink_80323BDC *link = objects;
            for (int i = 0; link != 0; i++) {
                if (i == index) {
                    break;
                }
                link = link->m_next;
            }

            if (link->m_next != 0) {
                link->m_next->m_previous = link->m_previous;
            }
            if (link->m_previous != 0) {
                link->m_previous->m_next = link->m_next;
            }
            if (link == objects) {
                objects = link->m_next;
            }

            UnkPsychoObjectLink_80323BDC *last = m_devilDoomParam->m_psychoObjects[list];
            if (last == 0) {
                m_devilDoomParam->m_psychoObjects[list] = link;
                link->m_previous = 0;
                link->m_next = 0;
            } else {
                while (last->m_next != 0) {
                    last = last->m_next;
                }
                last->m_next = link;
                link->m_previous = last;
                link->m_next = 0;
            }
            list = 1 - list;
        }

        boost::weak_ptr<EffectElement> effectWeak(Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C), 0x34));
        boost::shared_ptr<EffectElement> effect(effectWeak.lock());
        if (effect) {
            Fn8040Vector3 position(m_devilDoomParam->m_charInfo->m_position);
            position.y = 0.5f * (m_devilDoomParam->m_params.field_0x44 +
                                 m_devilDoomParam->m_params.field_0x40);
            fn_80425E4C(effect.get(), position);
            effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
        m_created = 1;
    }

    if (m_devilDoomParam->m_psychoObjects[0] == 0 && m_devilDoomParam->m_psychoObjects[1] == 0) {
        return true;
    }

    ArrangeObjects();
    if (!m_devilDoomParam->field_0x196) {
        return true;
    }

    int sent = 0;
    if (m_devilDoomParam->field_0x197) {
        UnkPsychoObjectLink_80323BDC *links[2];
        links[0] = m_devilDoomParam->m_psychoObjects[0];
        links[1] = m_devilDoomParam->m_psychoObjects[1];
        while (links[0] != 0 || links[1] != 0) {
            for (int i = 0; i < 2; i++) {
                if (links[i] != 0) {
                    if (s_kinds[links[i]->m_kind].m_category >= 2) {
                        sent++;
                        links[i]->m_state = 2;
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
        m_devilDoomParam->field_0x197 = 0;
    }

    if (m_devilDoomParam->field_0x198) {
        for (int i = 0; i < 2; i++) {
            for (UnkPsychoObjectLink_80323BDC *link = m_devilDoomParam->m_psychoObjects[i];
                 link != 0; link = link->m_next) {
                if (link->m_state == 2) {
                    link->m_state = 3;
                }
            }
        }
        m_devilDoomParam->field_0x198 = 0;
    }
    return false;
}

/* Gives each object of a list the angle of the one before it plus half the angles of both kinds
 * (the first object half its own), going one way on the first list and the other way on the
 * second, and sets field_0x196 when an object of category 2 or 3 is on a list. */
void DevilDoomCtrlUnit_PsychoObjectControl::ArrangeObjects() {
    UnkPsychoObjectLink_80323BDC *link;
    UnkPsychoObjectLink_80323BDC *previous;
    float direction;

    m_devilDoomParam->field_0x196 = 0;
    for (int i = 0; i < 2; i++) {
        previous = 0;
        link = m_devilDoomParam->m_psychoObjects[i];
        direction = i != 0 ? -1.0f : 1.0f;

        while (link != 0) {
            float step;
            if (previous == 0) {
                link->m_angle = 0.0f;
                step = 0.5f * DegreesToRadians(s_categoryAngles[s_kinds[link->m_kind].m_category]);
            } else {
                link->m_angle = previous->m_angle;
                float size = DegreesToRadians(s_categoryAngles[s_kinds[link->m_kind].m_category]);
                float previousSize =
                    DegreesToRadians(s_categoryAngles[s_kinds[previous->m_kind].m_category]);
                step = (size + previousSize) / 2.0f;
            }
            link->m_angle += direction * step;
            if (s_kinds[link->m_kind].m_category >= 2) {
                m_devilDoomParam->field_0x196 = 1;
            }
            previous = link;
            link = link->m_next;
        }
    }
}

DevilDoomCtrlUnit_PsychoObject::DevilDoomCtrlUnit_PsychoObject(DevilDoomVarParam *param,
                                                               UnkPsychoObjectLink_80323BDC **list,
                                                               int kind)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param), m_rotation(0.0f, 0.0f, 0.0f) {
    field_0x4 = 2;
    m_link.m_kind = kind;
    m_link.m_state = 0;
    m_passChecked = 0;

    m_height = (m_devilDoomParam->m_params.field_0x50 - m_devilDoomParam->m_params.field_0x4C) *
                   fn_8040EE90() +
               m_devilDoomParam->m_params.field_0x4C;
    m_radius = (m_devilDoomParam->m_params.field_0x58 - m_devilDoomParam->m_params.field_0x54) *
                   fn_8040EE90() +
               m_devilDoomParam->m_params.field_0x54;
    m_health = s_kinds[m_link.m_kind].m_health;

    m_rotation.x = fn_8040EE90() * DegreesToRadians(360.0f);
    m_rotation.y = fn_8040EE90() * DegreesToRadians(360.0f);
    m_rotation.z = fn_8040EE90() * DegreesToRadians(360.0f);
    m_spin.x = fn_8040EE90() * DegreesToRadians(360.0f);
    m_spin.y = fn_8040EE90() * DegreesToRadians(360.0f);
    m_spin.z = fn_8040EE90() * DegreesToRadians(360.0f);
    m_spin = fn_8040CEE8(m_spin) * DegreesToRadians(m_devilDoomParam->m_params.field_0x5C);
    m_spinAcceleration = lbl_805E07A0;

    m_bobPeriod = m_devilDoomParam->m_params.field_0x60;
    m_bobHeight = m_devilDoomParam->m_params.field_0x64;
    m_time = 0.0f;
    m_bobPhase = m_bobPeriod * fn_8040EE90();

    m_delay = 0.0f;
    if (s_kinds[m_link.m_kind].m_category == 0) {
        m_delay = m_devilDoomParam->m_params.field_0x80;
    }

    if (*list == 0) {
        *list = &m_link;
        m_link.m_previous = 0;
        m_link.m_next = 0;
    } else {
        UnkPsychoObjectLink_80323BDC *last = *list;
        while (last->m_next != 0) {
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
    m_parameters = new Unk801A35ACParameters;
    if (m_parameters != 0) {
        m_parameters->field_0x24 = 4;
        /* Residual (99.32%): MWCC loads m_alpha before reloading m_parameters after the byte write
         * to field_0x24; the original reloads m_parameters first. */
        m_parameters->field_0x0.alpha = m_alpha;
    }
    m_alpha = 0.0f;
    m_alphaSpeed = 1.0f;

    for (int i = 0; i < 2; i++) {
        m_clumps[i] = 0;
        m_frames[i] = 0;
        if (s_kinds[m_link.m_kind].m_models[i] == -1) {
            break;
        }

        RpClump *source = static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(
            0x16, s_kinds[m_link.m_kind].m_models[i]));
        if (source != 0) {
            m_clumps[i] = fn_80457090(source);
        }
        if (m_clumps[i] != 0) {
            int index = fn_80169350(fn_80169364(m_clumps[i]));
            RpWorld *world = fn_800593D0(fn_8003A840(), index);
            SetClumpWorld(world, m_clumps[i]);
            m_frames[i] = static_cast<RwFrame *>(m_clumps[i]->object.parent);
            if (m_parameters != 0) {
                fn_80038198(m_clumps[i], m_parameters);
            }
        }
    }

    m_target = fn_801E72DC(0x800);
}

/* Takes the object off its list, destroys its models and parameters, stops its effect and
 * releases the probe and the Target. */
DevilDoomCtrlUnit_PsychoObject::~DevilDoomCtrlUnit_PsychoObject() {
    if (m_link.m_previous != 0) {
        m_link.m_previous->m_next = m_link.m_next;
    }
    if (m_link.m_next != 0) {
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
        if (m_clumps[i] != 0) {
            RpWorld *world = fn_8046256C(m_clumps[i]);
            if (world != 0) {
                fn_804623EC(world, m_clumps[i]);
            }
            fn_80457468(m_clumps[i]);
            m_clumps[i] = 0;
            m_frames[i] = 0;
        }
    }

    if (m_parameters != 0) {
        delete m_parameters;
        m_parameters = 0;
    }

    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->SetTranslationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    if (m_probe) {
        m_probe.reset();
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
    case 0: {
        m_position = GetOrbitPosition();
        m_position.y =
            (m_devilDoomParam->m_params.field_0x44 - m_devilDoomParam->m_params.field_0x40) *
                fn_8040EE90() +
            m_devilDoomParam->m_params.field_0x40;

        void *collision = UnkResourceManager_800122D4::Instance()->GetData(
            0x16, s_kinds[m_link.m_kind].m_collision);
        if (collision != 0) {
            UnkWorld_80021B08 *world = WorldSingleton::Instance();
            m_probe = fn_800C86A8(world, collision, &m_position, &m_rotation, 0, 4, 0,
                                  boost::weak_ptr<CharInfo>(lbl_805EE698));
            if (m_probe) {
                m_probe->SetField0x2C(1);

                boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_probe));
                boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
                if (attack) {
                    attack->field_0x34 = 1.0f;
                    attack->field_0x38 = 4;
                    attack->field_0x40 = 0x40;
                    attack->field_0x54 = 0;
                    attack->field_0x10 = fn_80335FFC();
                    attack->field_0x3C = 4;
                    attack->field_0x55 = 1;
                    attack->field_0x1C = fn_80335A80();
                }
            }
        }

        m_velocity = lbl_805E07A0;
        m_velocity.y = m_devilDoomParam->m_params.field_0x48 * fn_8040EE90();
        m_link.m_state = 1;
        break;
    }
    case 1:
        FollowOrbit(arg);
        break;
    case 2:
        if (fn_8040CF50(m_spinAcceleration) < 0.0001) {
            m_spinAcceleration =
                fn_8040CEE8(m_spin) * DegreesToRadians(m_devilDoomParam->m_params.field_0x70);
        }
        AddVector(&m_spin, fn_80093230(&m_spinAcceleration, arg));
        m_velocity = lbl_805E07A0;
        break;
    case 3: {
        m_velocity = m_devilDoomParam->field_0x1D4 - m_position;
        m_velocity = fn_8040CEE8(m_velocity) * m_devilDoomParam->m_params.field_0x74;

        {
            boost::shared_ptr<CharaColliAttack> attack(
                fn_800C42D0(WorldSingleton::Instance(), m_probe).lock());
            if (attack) {
                attack->field_0x54 = 1;
            }
        }

        if (m_link.m_previous != 0) {
            m_link.m_previous->m_next = m_link.m_next;
        }
        if (m_link.m_next != 0) {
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
        m_link.m_state = 4;
        m_time = 0.0f;
        break;
    }
    case 4:
        if (!m_passChecked) {
            Fn8040Vector3 offset(m_devilDoomParam->field_0x1C8 - m_position);
            if (Dot(offset, m_velocity) < 0.0f) {
                float distance = s_kinds[m_link.m_kind].m_category == 3 ? 250.0f : 100.0f;
                if (fn_8040CF50(offset) < distance) {
                    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x8137, &m_position,
                                0, 1);
                }
                m_passChecked = 1;
            }
        }
        if (m_time > m_devilDoomParam->m_params.field_0x78) {
            return true;
        }
        break;
    case 5:
        m_delay -= arg;
        if (m_delay > 0.0f) {
            FollowOrbit(arg);
            break;
        }

        if (m_link.m_previous != 0) {
            m_link.m_previous->m_next = m_link.m_next;
        }
        if (m_link.m_next != 0) {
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
        if (m_position.y < m_devilDoomParam->m_params.field_0x44) {
            m_alphaSpeed = -1.0f;
        }
        if (m_alpha <= 0.0f) {
            return true;
        }
        break;
    case 6: {
        if (s_kinds[m_link.m_kind].m_crashModel != -1) {
            RpClump *clump =
                static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(
                    0x16, s_kinds[m_link.m_kind].m_crashModel));
            if (clump != 0) {
                UnkEffectParams_8015F0B8 effect(
                    boost::shared_ptr<CharInfo>(m_devilDoomParam->m_charInfo), 0);
                effect.field_0x4 = m_position;
                effect.field_0x10.x = m_rotation.x;
                effect.field_0x10.y = m_rotation.y;
                effect.field_0x10.z = m_rotation.z;
                effect.field_0x34 = 1.3f;
                effect.field_0x44 = clump;
                effect.field_0x4C = 150;
                fn_8015D93C(&effect);
            }
        }

        if (s_kinds[m_link.m_kind].m_category == 0) {
            fn_801D2B38(0, &m_position, &m_rotation, 0xA9, &lbl_8057D6A0.field_0xC.field_0x18);
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x813D, &m_position, 0, 1);
        } else if (s_kinds[m_link.m_kind].m_breakEffect != -1) {
            boost::weak_ptr<EffectElement> effectWeak(
                Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C),
                    s_kinds[m_link.m_kind].m_breakEffect));
            boost::shared_ptr<EffectElement> effect(effectWeak.lock());
            if (effect) {
                fn_80425E4C(effect.get(), m_position);
                effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
            }
            if (s_kinds[m_link.m_kind].m_breakSound != -1) {
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(),
                            s_kinds[m_link.m_kind].m_breakSound, &m_position, 0, 1);
            }
        }

        for (i = 0; i < 2; i++) {
            if (m_clumps[i] != 0) {
                RpWorld *world = fn_8046256C(m_clumps[i]);
                if (world != 0) {
                    fn_804623EC(world, m_clumps[i]);
                }
            }
        }
        return true;
    }
    }

    AddVector(&m_position, fn_80093230(&m_velocity, arg));
    m_rotation.x += arg * m_spin.x;
    m_rotation.y += arg * m_spin.y;
    m_rotation.z += arg * m_spin.z;

    Fn8040Matrix34 matrix;
    fn_8040C148(&matrix, &lbl_805E0720);
    fn_8040B59C(&matrix, m_position);
    fn_8040B80C(&matrix, m_rotation.z);
    fn_8040B848(&matrix, m_rotation.y);
    fn_8040B884(&matrix, m_rotation.x);

    for (i = 0; i < 2; i++) {
        if (m_frames[i] != 0) {
            RwMatrix *transform = &m_frames[i]->modelling;
            transform->right.x = matrix.values[0][0];
            transform->right.y = matrix.values[1][0];
            transform->right.z = matrix.values[2][0];
            transform->up.x = matrix.values[0][1];
            transform->up.y = matrix.values[1][1];
            transform->up.z = matrix.values[2][1];
            transform->at.x = matrix.values[0][2];
            transform->at.y = matrix.values[1][2];
            transform->at.z = matrix.values[2][2];
            transform->pos.x = matrix.values[0][3];
            transform->pos.y = matrix.values[1][3];
            transform->pos.z = matrix.values[2][3];
            transform->pad3 = 0;
            transform->pad2 = 0;
            transform->pad1 = 0;
            transform->flags = 0;
            fn_8047EBA0(transform);
            fn_8048722C(m_frames[i]);
        }
    }

    if (m_parameters != 0) {
        m_parameters->field_0x0.alpha = m_alpha;
    }
    if (m_probe) {
        m_probe->SetPosition(m_position);
        m_probe->SetRotation(m_rotation);
    }
    if (m_target) {
        fn_800CCE38(m_target.get(), m_position);
    }
    return false;
}

/* The first callback of the probe's attack: stores the hit position relative to the boss in
 * param.field_0x34 and the attack's power in param.field_0x50, and breaks the object (state 6).
 * The attack must still exist: the lock's result is used without a check. */
void DevilDoomCtrlUnit_PsychoObject::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak(param.field_0x0);
    param.field_0x34 = param.field_0x18 - m_devilDoomParam->m_charInfo->m_position;
    param.field_0x50 = attackWeak.lock()->field_0x34;
    m_link.m_state = 6;
}

/* The third callback of the probe's attack: takes param.field_0x50 from the health, and when
 * none is left adds the kind's score, gives the player the kind's item when the player's
 * character can be locked, and breaks the object (state 6). */
void DevilDoomCtrlUnit_PsychoObject::fn_8023357C(AttackCallbackParam &param) {
    param.field_0x54 = 1;
    m_health -= param.field_0x50;
    if (m_health <= 0.0f) {
        fn_8016F0CC(&fn_80079808()->field_0x70C, 1, s_kinds[m_link.m_kind].m_score);

        boost::shared_ptr<CharInfo> character = fn_800A8B74(fn_80074194(), lbl_805EE588).lock();
        if (character) {
            character->fn_801DC980(
                new Player::GetItemCommand(0, s_kinds[m_link.m_kind].m_item, 1, 4));
        }
        m_link.m_state = 6;
    }
}

Fn8040Vector3 DevilDoomCtrlUnit_PsychoObject::GetOrbitPosition() {
    Fn8040Vector3 position(0.0f, 0.0f, -m_radius);
    Fn8040Matrix34 matrix;

    fn_8040C148(&matrix, &lbl_805E0720);
    fn_8040B59C(&matrix, m_devilDoomParam->m_charInfo->m_position);
    fn_8040B848(&matrix, m_devilDoomParam->field_0x1EC + m_link.m_angle);
    position = matrix * position;
    position.y += m_height;
    position.y =
        m_bobHeight * std::sin(2.0f * (lbl_805FAD38 * ((m_time + m_bobPhase) / m_bobPeriod))) +
        position.y;
    return position;
}

void DevilDoomCtrlUnit_PsychoObject::FollowOrbit(float arg) {
    Fn8040Vector3 offset(GetOrbitPosition() - m_position);
    Fn8040Vector3 acceleration(offset * m_devilDoomParam->m_params.field_0x68);
    SubtractVector(&acceleration, m_velocity * m_devilDoomParam->m_params.field_0x6C);
    AddVector(&m_velocity, acceleration * arg);
}

void DevilDoomCtrlUnit_PsychoObject::Fall(float arg) {
    Fn8040Vector3 acceleration = Fn8040Vector3(0.0f, m_devilDoomParam->m_params.field_0x7C, 0.0f);
    SubtractVector(&acceleration, m_velocity * m_devilDoomParam->m_params.field_0x6C);
    AddVector(&m_velocity, acceleration * arg);
}
