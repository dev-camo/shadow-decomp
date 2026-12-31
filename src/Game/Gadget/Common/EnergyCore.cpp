/* EnergyCore::SetEnergyCoreTask and EnergyCore::EnergyCoreTask (class names from RTTI; the gadget's
 * descriptor is "ENERGY_CORE"): an energy core placed as a gadget and one created at run time. Both
 * own an EnergyCore::EnergyCore (named after the class in the bound callback's RTTI string), which
 * holds a collision sphere of radius 10 around its character info and an effect
 * (COMMON_EFFECT_ECORE_HERO or COMMON_EFFECT_ECORE_DARK by type). The first player in the collision
 * object is sent the command for ITEM_HERO_GAUGE or ITEM_DARK_GAUGE (by type), and the core marks
 * itself touched; its owner then ends, the placed one after playing COMMON_EFFECT_ECORE_HERO_GET or
 * COMMON_EFFECT_ECORE_DARK_GET (by type) at its position (behaviour inferred). File name inferred
 * from the namespace. Method names marked "(name inferred)" are not original. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * The collision callback is a boost::function object built with
 * boost::bind(&EnergyCore::OnCollision, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Common/EnergyCore.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace EnergyCore {

const char *SetEnergyCoreTask::s_name = "EnergyCore::SetEnergyCoreTask";
const char *EnergyCoreTask::s_name = "EnergyCore::EnergyCoreTask";

/* The effect ids and the items of the two core types. */
static const s32 s_effectIds[TYPE_COUNT] = {COMMON_EFFECT_ECORE_HERO, COMMON_EFFECT_ECORE_DARK};
static const ItemKind s_itemKinds[TYPE_COUNT] = {ITEM_HERO_GAUGE, ITEM_DARK_GAUGE};

/* EnergyCore::EnergyCore (class name from the bound callback's RTTI string): the state that both
 * energy core tasks own. Member and method names are inferred. */
class EnergyCore {
  public:
    /* The bits of m_flags (name inferred). */
    enum Flag {
        FLAG_TOUCHED = 0 /* set once a hit has led to an item request */
    };

    EnergyCore();
    ~EnergyCore();

    /* Updates m_charCollision (name inferred). */
    void Update(float dt);
    /* Places the character info and the effect (name inferred). The vectors are not const: the
     * original copies the rotation component by component, each load after the previous store,
     * which a const source would let the compiler reorder. */
    void SetTransform(Vector3 *position, Angle3 *rotation);
    /* Stores the type and starts the type's effect at the character info (name inferred). */
    void SetType(int type);
    /* Calls m_charCollision's DrawDebug (name inferred). */
    void DrawDebug();
    /* Ends the effect (name inferred). */
    void StopEffect();
    /* The collision callback of m_charCollision: sends the first player the command for the type's
     * item (ForEachPlayerHit, GiveItem) and sets FLAG_TOUCHED once that is done (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    /* Whether a hit has led to an item request (name inferred). */
    bool IsTouched() const {
        return m_flags.Test(FLAG_TOUCHED);
    }

    /* 0x00 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x18 */ s32 m_type;       /* Type */
    /* 0x1C */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF(EnergyCore, 0x20);

/* What GiveItem needs (name inferred). */
struct HitContext {
    HitContext() : m_type(TYPE_HERO), m_given(false) {}

    /* 0x0 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x8 */ s32 m_type;   /* Type */
    /* 0xC */ bool m_given; /* set by GiveItem */
};
CHECK_SIZEOF(HitContext, 0x10);

/* Sends the first player in the collision object a Player::GetItemCommand for the item of the
 * core's type and sets m_given (name inferred). */
static void GiveItem(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (context && !context->m_given) {
        SendGetItemCommand(hit, s_itemKinds[context->m_type], g_gaugeMax, false);
        context->m_given = true;
    }
}

EnergyCore::EnergyCore() {
    m_type = TYPE_HERO;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ENERGY_CORE, CharInfo::CATEGORY_GADGET, "EnergyCore");

    boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, 10.0f, 0, CULLING_GROUP_TRIGGER, 0, g_zeroVector);
    m_charCollision = CreateGadgetCharCollision(colli);

    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&EnergyCore::OnCollision, this, _1));
}

EnergyCore::~EnergyCore() {
    StopEffect();
}

void EnergyCore::Update(float dt) {
    m_charCollision->Update(dt);
}

void EnergyCore::SetTransform(Vector3 *position, Angle3 *rotation) {
    m_charInfo->m_position = *position;
    m_charInfo->m_rotation = *rotation;

    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->SetBasePosition(m_charInfo->m_position);
    }
}

void EnergyCore::SetType(int type) {
    m_type = type;
    m_effect = PlayCommonEffect(&m_charInfo->m_position, s_effectIds[m_type]);
}

void EnergyCore::DrawDebug() {
    m_charCollision->DrawDebug();
}

void EnergyCore::StopEffect() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->Deactivate();
    }

    m_effect.reset();
}

void EnergyCore::OnCollision(ColliDetectArgs &args) {
    HitContext context;

    context.m_charInfo = m_charInfo;
    context.m_type = m_type;
    ForEachPlayerHit(args, GiveItem, &context);

    if (context.m_given) {
        m_flags.Set(FLAG_TOUCHED);
    }
}

SetEnergyCoreTask::SetEnergyCoreTask(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_core(new EnergyCore), m_type(TYPE_HERO) {
    m_name = s_name;
    CopyFromOwner(owner);
    m_core->SetType(m_type);
    UpdateTransform();
}

SetEnergyCoreTask::~SetEnergyCoreTask() {
    m_core->StopEffect();
}

void SetEnergyCoreTask::UpdateBody(float dt) {
    m_core->Update(dt);

    if (m_core->IsTouched()) {
        if (m_type == TYPE_HERO) {
            PlayCommonEffect(&m_position, COMMON_EFFECT_ECORE_HERO_GET);
        } else {
            PlayCommonEffect(&m_position, COMMON_EFFECT_ECORE_DARK_GET);
        }

        Deactivate();
        Finish();
    }
}

void SetEnergyCoreTask::ResetFromOwner(SetAdapter *owner) {
    s32 type = m_type;

    CopyFromOwner(owner);

    if (m_type != type) {
        m_core->StopEffect();
        m_core->SetType(m_type);
    }

    UpdateTransform();
    m_core->DrawDebug();
}

void SetEnergyCoreTask::UpdateTransform() {
    m_core->SetTransform(&m_position, &m_rotation);
}

EnergyCoreTask::EnergyCoreTask(int type, Task *parent, Vector3 *position, Angle3 *rotation,
                               float range)
    : Task(parent), m_core(new EnergyCore) {
    m_name = s_name;
    m_position = *position;
    m_rotation = *rotation;
    m_rangeSquared = range * range;
    m_core->SetType(type);
    m_core->SetTransform(&m_position, &m_rotation);
}

EnergyCoreTask::~EnergyCoreTask() {
    m_core->StopEffect();
}

void EnergyCoreTask::Update(float dt) {
    m_core->Update(dt);

    if (m_core->IsTouched()) {
        Finish();
    } else if (GadgetUtility::IsFarFromCameras(&m_position, m_rangeSquared)) {
        Finish();
    }
}

void EnergyCoreTask::Create(Type type, Vector3 *position, Angle3 *rotation, float range) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new EnergyCoreTask(type, parent, position, rotation, range);
}

} // namespace EnergyCore

void EnergyCore::SetEnergyCoreTask::Initialize() {}

void EnergyCore::SetEnergyCoreTask::Finalize() {}

void EnergyCore::SetEnergyCoreTask::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetEnergyCoreTask(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", EnergyCore::TYPE_HERO, EnergyCore::TYPE_HERO, EnergyCore::TYPE_DARK,
     0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_energyCoreGadgetTypeInfo = {
    "ENERGY_CORE",
    EnergyCore::SetEnergyCoreTask::Initialize,
    EnergyCore::SetEnergyCoreTask::Finalize,
    EnergyCore::SetEnergyCoreTask::Create,
    0,
    0,
    0x33,
    1,
    0,
    10,
    s_paramInfo,
};
