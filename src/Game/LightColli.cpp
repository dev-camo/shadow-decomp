/* The LIGHT_COLI gadget, its master task and the object they share (classes described in
 * Game/LightColli.h). File name inferred from the gadget class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The gadget's command handler is a boost::function object built with
 * boost::bind(&LightColli::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers, and the list, set and map functions from the library headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered.
 *
 * boost/bind.hpp comes before LightColli.h because the original's copy of bind (USA (GUPE8P)
 * 0x801F00A8) stands before those of the map functions (0x801F0188): this compiler writes such
 * copies at the end of the file in the order of the templates' definitions. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "boost/bind.hpp"
#include "Game/GadgetStageData.h"
#include "Game/LightColli.h"
#include "Game/CharCommandUnit.h"
#include "Game/ColorARGB.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/Singleton.h"
#include "Game/CLIGHT.h"
#include "Game/TaskManager.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionResultList.h"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The colour that UpdateDebug hands to the probe. */
static ColorARGB s_debugColor(0xE0, 0xC0, 0xFF, 0xFF);

const char *LightColli::s_name = "LightColli";

LightColli::LightColli(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SPRING, CharInfo::CATEGORY_GADGET, "LightColli");
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&LightColli::OnCommand, this, _1));

    CreateCollision();
    CopyFromOwner(m_owner);
    UnkLightColliManager_801EEA70::Instance()->m_colliders.push_back(this);
    m_effect.reset();
}

LightColli::~LightColli() {
    UnkLightColliManager_801EEA70::Instance()->m_colliders.remove(this);

    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->RequestStop();
        }

        m_effect.reset();
    }
}

/* An AREA gadget (and type 3) forgets its characters first. Then, for each hit of the probe whose
 * collision object and owning character info both still exist, when the character info is a player
 * (CATEGORY_PLAYER and ID_PLAYER):
 * - AREA and type 3: adds the character to the set and gives it a default light entry;
 * - SWITCH_ON: takes the character out of every SWITCH_ON gadget, then does the same as AREA;
 * - SWITCH_OFF: takes the character out of every SWITCH_ON gadget. */
void LightColli::UpdateBody(float) {
    CollisionResultList *hits = m_charCollision->m_probe->GetHits();
    CollisionResultIterator iterator;
    boost::weak_ptr<CharaColliBase> target;
    boost::weak_ptr<CharInfo> ownerRef;
    UnkLightColliManager_801EEA70 *manager = UnkLightColliManager_801EEA70::Instance();

    if (m_params.type == TYPE_AREA || m_params.type == TYPE_3) {
        m_inside.clear();
    }

    for (iterator = hits->Begin(); iterator != hits->End(); iterator++) {
        target = (*iterator)->GetTarget();

        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            ownerRef = CharaColliManagerSingleton::Instance()->GetOwner(collider);

            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                if (charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER &&
                    charInfo->GetId() == CharInfo::ID_PLAYER) {
                    switch (m_params.type) {
                    case TYPE_AREA:
                    case TYPE_3:
                        m_inside.insert(charInfo);
                        manager->SetDefaultLight(charInfo, -1);
                        break;
                    case TYPE_SWITCH_ON:
                        manager->LeaveSwitches(charInfo);
                        m_inside.insert(charInfo);
                        manager->SetDefaultLight(charInfo, -1);
                        break;
                    case TYPE_SWITCH_OFF:
                        manager->LeaveSwitches(charInfo);
                        break;
                    }
                }
            }
        }
    }
}

void LightColli::ResetFromOwner(SetAdapter *owner) {
    s32 shape = m_params.shape;

    CopyFromOwner(owner);

    if (m_charCollision.get() != 0) {
        if (shape != m_params.shape) {
            CreateCollision();
        }

        m_charCollision->m_probe->SetSize(m_params.scaleX, m_params.scaleY, m_params.scaleZ, -2);
    }
}

void LightColli::UpdateDebug(float) {
    if (m_charCollision.get() != 0) {
        m_charCollision->m_probe->SetDebugColor(s_debugColor);
        m_charCollision->DrawDebug();
    }
}

void LightColli::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    m_matrix.SetIdentity();
    m_matrix.Translate(m_charInfo->m_position);
    m_matrix.RotateY(m_charInfo->m_rotation.y);
    m_matrix.RotateX(m_charInfo->m_rotation.x);
    m_matrix.RotateZ(m_charInfo->m_rotation.z);
}

bool LightColli::IsFinished() {
    if (m_owner != 0) {
        if (m_owner->MustFinish()) {
            Finish();
            return true;
        }

        if (m_params.type == TYPE_SWITCH_ON && m_inside.size() != 0) {
            return false;
        }

        if (m_owner->IsOutOfRange()) {
            Finish();
            return true;
        }
    }

    return false;
}

void LightColli::OnCommand(CharCommand &command) {}

/* The LIGHT_COLI type's first hook: creates the master task when there is none (name inferred). */
void LightColli::Initialize() {
    if (UnkLightColliManager_801EEA70::Instance()->m_masterTask == 0) {
        UnkLightColliManager_801EEA70::Instance()->m_masterTask =
            new LightColliMasterTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager));
    }
}

/* The type's second hook: marks the master task finished when there is one (name inferred). */
void LightColli::Finalize() {
    if (UnkLightColliManager_801EEA70::Instance()->m_masterTask != 0) {
        UnkLightColliManager_801EEA70::Instance()->m_masterTask->Finish();
    }
}

void LightColli::Create(SetAdapter *owner) {
    new LightColli(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void LightColli::CreateCollision() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    switch (m_params.shape) {
    case SHAPE_BOX: {
        Vector3 halfExtents(m_params.scaleX, m_params.scaleY, m_params.scaleZ);
        boost::shared_ptr<CharaColliBase> probe =
            manager->CreateBox(m_charInfo, halfExtents, 0x40000, CULLING_GROUP_TRIGGER, 0,
                               g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);

        m_charCollision = CreateGadgetCharCollision(probe);
        break;
    }
    case SHAPE_SPHERE: {
        boost::shared_ptr<CharaColliBase> probe = manager->CreateSphere(
            m_charInfo, m_params.scaleX, 0x40000, CULLING_GROUP_TRIGGER, 0, g_zeroVector);

        m_charCollision = CreateGadgetCharCollision(probe);
        break;
    }
    case SHAPE_CYLINDER: {
        boost::shared_ptr<CharaColliBase> probe = manager->CreateCylinder(
            m_charInfo, m_params.scaleZ, m_params.scaleX, 0x40000, CULLING_GROUP_TRIGGER, 0,
            g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);

        m_charCollision = CreateGadgetCharCollision(probe);
        break;
    }
    }
}

namespace {

/* Parameter table indices into s_paramInfo (names from the descriptor labels). */
enum ParamIndex {
    PARAM_TYPE = 0,
    PARAM_SHAPE = 1,
    PARAM_LIGHT_FLAG = 2,
    PARAM_LIGHT_NUMBER = 3,
    PARAM_EFFECT_FLAG = 4,
    PARAM_EFFECT_NUMBER = 5,
    PARAM_SCALE_X = 6,
    PARAM_SCALE_Y = 7,
    PARAM_SCALE_Z = 8
};

} // namespace

/* The labels of the values of "Type", "Shape" and "LightNumber", the labels of "ScaleX",
 * "ScaleY" and "ScaleZ" for each shape, and the labels of the two flags. */
static const char *s_typeLabels[3] = {"AREA", "SWITCH_ON", "SWITCH_OFF"};
static const char *s_shapeLabels[LightColli::SHAPE_COUNT] = {"BOX", "SPHERE", "CYLINDER"};
static const char *s_lightLabels[16] = {
    "LightNo:PLAYER_0", "LightNo:PLAYER_1", "LightNo:PLAYER_2", "LightNo:PLAYER_3",
    "LightNo:OBJECT_0", "LightNo:OBJECT_1", "LightNo:OBJECT_2", "LightNo:OBJECT_3",
    "LightNo:ENEMY_0",  "LightNo:ENEMY_1",  "LightNo:ENEMY_2",  "LightNo:ENEMY_3",
    "LightNo:KAGE",     "LightNo:OTHER_0",  "LightNo:OTHER_1",  "LightNo:OTHER_2",
};
static const char *s_scaleXLabels[LightColli::SHAPE_COUNT] = {"Scale X", "Radius", "Radius"};
static const char *s_scaleYLabels[LightColli::SHAPE_COUNT] = {"Scale Y", "DoNotUse", "DoNotUse"};
static const char *s_scaleZLabels[LightColli::SHAPE_COUNT] = {"Scale Z", "DoNotUse", "Length"};
static const char *s_lightFlagLabels[2] = {"Light OFF", "Light ON"};
static const char *s_effectFlagLabels[2] = {"Effect OFF", "Effect ON"};

/* The label callback of every entry of the parameter table. The entries are shown in table
 * order, and the labels of the later ones follow the values last shown for the earlier ones:
 * "LightNumber" and "EffectNumber" read "DoNotUse" when their flag is off or the type is
 * SWITCH_OFF, and the scale labels follow the shape (behaviour inferred). The values index the
 * label tables without a range check; the table limits them to 0 through 2 for "Type" and
 * "Shape", 0 and 1 for the flags and 0 through 15 for "LightNumber". A stored shape outside 0
 * through 2 is reset to 0 at the start of every call. */
static s32 s_shape = LightColli::SHAPE_BOX;
static s32 s_type = LightColli::TYPE_AREA;
static s32 s_lightFlag = 0;
static s32 s_effectFlag = 0;

static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (s_shape < LightColli::SHAPE_BOX || LightColli::SHAPE_CYLINDER < s_shape) {
        s_shape = LightColli::SHAPE_BOX;
    }

    static const char *s_effectNumberLabel = "EffectNumber";
    static const char *s_unusedLabel = "DoNotUse";

    switch (cursor->m_index) {
    case PARAM_TYPE:
        s_type = cursor->m_value;
        return s_typeLabels[cursor->m_value];
    case PARAM_SHAPE:
        s_shape = cursor->m_value;
        return s_shapeLabels[s_shape];
    case PARAM_LIGHT_FLAG:
        s_lightFlag = cursor->m_value;
        return s_lightFlagLabels[cursor->m_value];
    case PARAM_LIGHT_NUMBER: {
        bool unused = s_lightFlag == 0 || s_type == LightColli::TYPE_SWITCH_OFF;

        if (unused) {
            return s_unusedLabel;
        }
        return s_lightLabels[cursor->m_value];
    }
    case PARAM_EFFECT_FLAG:
        s_effectFlag = cursor->m_value;
        return s_effectFlagLabels[cursor->m_value];
    case PARAM_EFFECT_NUMBER: {
        bool unused = s_effectFlag == 0 || s_type == LightColli::TYPE_SWITCH_OFF;

        if (unused) {
            return s_unusedLabel;
        }
        return s_effectNumberLabel;
    }
    case PARAM_SCALE_X:
        return s_scaleXLabels[s_shape];
    case PARAM_SCALE_Y:
        return s_scaleYLabels[s_shape];
    case PARAM_SCALE_Z:
        return s_scaleZLabels[s_shape];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Type", LightColli::TYPE_AREA, LightColli::TYPE_AREA,
     LightColli::TYPE_SWITCH_OFF, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "Shape", LightColli::SHAPE_BOX, LightColli::SHAPE_BOX,
     LightColli::SHAPE_CYLINDER, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "LightFlag", 1, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "LightNumber", 0, 0, 15, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "EffectFlag", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "EffectNumber", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ScaleX", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ScaleY", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ScaleZ", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_lightColliGadgetTypeInfo = {
    "LIGHT_COLI",
    LightColli::Initialize,
    LightColli::Finalize,
    LightColli::Create,
    0,
    0,
    0x62,
    1,
    0,
    10,
    s_paramInfo,
};

const char *LightColliMasterTask::s_name = "LightColliMasterTask";

UnkLightColliManager_801EEA70::UnkLightColliManager_801EEA70() {
    m_masterTask = 0;
}

LightColliMasterTask::~LightColliMasterTask() {
    UnkLightColliManager_801EEA70 *manager = UnkLightColliManager_801EEA70::Instance();

    std::map<boost::weak_ptr<CharInfo>, int>::iterator entry;

    for (entry = manager->m_currentLights.begin(); entry != manager->m_currentLights.end();
         entry++) {
        CLIGHT::Instance()->SetCurrentNumPlayer(0, manager->GetDefaultLight(entry->first));
    }

    UnkLightColliManager_801EEA70::Instance()->m_masterTask = 0;
    manager->m_effects.clear();
    manager->m_currentLights.clear();
    manager->m_defaultLights.clear();
    manager->m_colliders.clear();
}

/* First goes through the characters of every gadget and chooses, for each character:
 * - the gadget whose effect follows it, among those with "EffectFlag" set: the first one found,
 *   replaced by a later one that is not SWITCH_ON when the chosen one is SWITCH_ON;
 * - its light number, among the gadgets with "LightFlag" set: that of the first one found (the
 *   character's default light for type 3), replaced by the light number of a later gadget that
 *   is not SWITCH_ON when that number equals the character's current light (if it has one) or
 *   the chosen gadget is SWITCH_ON. A later gadget of type 3 gives its own light number.
 *
 * Then, for every character with a default light entry: sends a SetLightCommand with the chosen
 * light (the default light when no gadget chose one, or chose the default) when it differs from
 * the current light, and records it (also when the character no longer exists and no command
 * is sent); starts the chosen gadget's effect when that gadget has
 * none, pointing it at the gadget's matrix; and stops and forgets the character's effect when no
 * gadget is chosen. */
void LightColliMasterTask::Update(float) {
    UnkLightColliManager_801EEA70 *manager = UnkLightColliManager_801EEA70::Instance();
    std::list<LightColli *>::iterator it;
    std::map<boost::weak_ptr<CharInfo>, int> lights;
    std::map<boost::weak_ptr<CharInfo>, int> types;
    std::map<boost::weak_ptr<CharInfo>, LightColli *> effectSources;

    for (it = manager->m_colliders.begin(); it != manager->m_colliders.end(); it++) {
        std::set<boost::weak_ptr<CharInfo> >::iterator member;

        for (member = (*it)->m_inside.begin(); member != (*it)->m_inside.end(); member++) {
            if ((*it)->m_params.effectFlag != 0) {
                if (effectSources.count(*member) == 0) {
                    effectSources[*member] = *it;
                } else if ((*it)->m_params.type != LightColli::TYPE_SWITCH_ON) {
                    if (effectSources[*member]->m_params.type == LightColli::TYPE_SWITCH_ON) {
                        effectSources[*member] = *it;
                    }
                }
            }

            if ((*it)->m_params.lightFlag != 0) {
                if (lights.count(*member) == 0) {
                    if ((*it)->m_params.type == LightColli::TYPE_3) {
                        lights[*member] = manager->GetDefaultLight(*member);
                    } else {
                        lights[*member] = (*it)->m_params.lightNumber;
                    }

                    types[*member] = (*it)->m_params.type;
                } else if ((*it)->m_params.type != LightColli::TYPE_SWITCH_ON) {
                    if ((manager->m_currentLights.count(*member) != 0 &&
                         (*it)->m_params.lightNumber == manager->m_currentLights[*member]) ||
                        types[*member] == LightColli::TYPE_SWITCH_ON) {
                        lights[*member] = (*it)->m_params.lightNumber;
                        types[*member] = (*it)->m_params.type;
                    }
                }
            }
        }
    }

    std::map<boost::weak_ptr<CharInfo>, int>::iterator entry;

    for (entry = manager->m_defaultLights.begin(); entry != manager->m_defaultLights.end();
         entry++) {
        boost::weak_ptr<CharInfo> target(entry->first);
        int defaultLight = manager->GetDefaultLight(target);

        if (lights.count(target) == 0 || defaultLight == lights[target]) {
            if (manager->GetCurrentLight(target) != defaultLight) {
                if (!target.expired()) {
                    target.lock()->ReceiveCommand(new SetLightCommand(defaultLight));
                }

                manager->SetCurrentLight(target, defaultLight);
            }
        } else if (manager->GetCurrentLight(target) != lights[target]) {
            if (!target.expired()) {
                target.lock()->ReceiveCommand(new SetLightCommand(lights[target]));
            }

            manager->SetCurrentLight(target, lights[target]);
        }

        if (effectSources.count(target) != 0) {
            LightColli *source = effectSources[target];

            if (source->m_effect.expired()) {
                Vector3 direction(0.0f, 1.0f, 0.0f);

                source->m_effect = PlayStageEffect(&source->m_charInfo->m_position, &direction,
                                                   source->m_params.effectNumber);

                if (!source->m_effect.expired()) {
                    boost::shared_ptr<EffectElement> effect(source->m_effect.lock());

                    if (effect.get() != 0) {
                        manager->m_effects[target] = effect;
                        /* The effect borrows the gadget's matrix: SetMatrixSource keeps only its
                         * address. The gadget's destructor calls RequestStop on m_effect, which
                         * clears that address before m_matrix goes away. */
                        effect->SetMatrixSource(&source->m_matrix);
                    }
                }
            }
        } else if (!manager->m_effects[target].expired()) {
            boost::shared_ptr<EffectElement> effect(manager->m_effects[target].lock());

            if (effect.get() != 0) {
                effect->RequestStop();
            }

            manager->m_effects[target].reset();
        }
    }
}

void UnkLightColliManager_801EEA70::LeaveSwitches(boost::weak_ptr<CharInfo> character) {
    std::list<LightColli *>::iterator it;

    for (it = UnkLightColliManager_801EEA70::Instance()->m_colliders.begin();
         it != UnkLightColliManager_801EEA70::Instance()->m_colliders.end(); it++) {
        if ((*it)->m_params.type == LightColli::TYPE_SWITCH_ON) {
            std::set<boost::weak_ptr<CharInfo> >::iterator found = (*it)->m_inside.find(character);

            if (found != (*it)->m_inside.end()) {
                (*it)->m_inside.erase(found);
            }
        }
    }
}

void UnkLightColliManager_801EEA70::SetDefaultLight(boost::weak_ptr<CharInfo> character,
                                                    int light) {
    if (light == -1) {
        if (m_defaultLights.count(character) == 0) {
            m_defaultLights[character] = 0;
        }
    } else {
        m_defaultLights[character] = light;
    }
}

int UnkLightColliManager_801EEA70::GetDefaultLight(boost::weak_ptr<CharInfo> character) {
    if (m_defaultLights.count(character) == 0) {
        return 0;
    }

    return m_defaultLights[character];
}

void UnkLightColliManager_801EEA70::SetCurrentLight(boost::weak_ptr<CharInfo> character,
                                                    int light) {
    m_currentLights[character] = light;
}

int UnkLightColliManager_801EEA70::GetCurrentLight(boost::weak_ptr<CharInfo> character) {
    if (m_currentLights.count(character) == 0) {
        return -1;
    }

    return m_currentLights[character];
}

/* Matching workaround: stands for a function that the linker removed. The original file starts with
 * the copies of end(), the postfix increment, the iterator's assignment and begin() of a map from
 * characters to light numbers (USA (GUPE8P) 0x801ED780-0x801ED890), in front of GetCurrentLight,
 * which does not call them: a loop over such a map stood here, last in the file. The PS2 release
 * (SLUS-21261) has the same copies there (0x4A6380-0x4A6468), with the iterator's operator* or ->
 * among them (0x4A6410), so the loop used the entries. The function's name, the map it was for and
 * the body of the loop are unknown. Revisit if another build has it. */
void UnkDeadStripped_801ED780(std::map<boost::weak_ptr<CharInfo>, int> *lights) {
    std::map<boost::weak_ptr<CharInfo>, int>::iterator entry;

    for (entry = lights->begin(); entry != lights->end(); entry++) {
    }
}
