/* The Torch0300 weapon (USA (GUPE8P) 0x8023DCE4..0x8023F150): Torch, a burning stick whose tip
 * carries a flame effect and an attack collision, and TorchItem, its pickup, which carries the same
 * flame. Class names from RTTI (@unnamed@WeaponTorch_cpp@::Torch and ::TorchItem); the file name
 * follows from them. Member and method names are inferred from the code. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Effect/EffLocusMultiVtx.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Stage/StageEffectId.h"
#include "Game/Stage/StageGadgetFile.h"
#include "Game/System/Task.h"
#include "Game/Resource/ResourceKey.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* The radius of the flame's attack collision (name inferred). */
static const float s_flameRadius = MetersToUnits(1.0f);

namespace {

/* Torch (class name from RTTI): a stick weapon whose tip (model frame 1) burns. The flame effect
 * follows the tip, and a capsule collision between the tip's last two positions attacks what the
 * flame touches. While attacking, it keeps a 2-point Test::EffLocusMultiVtx trail like
 * Weapon::Stick. */
class Torch : public Weapon::WeaponStickBase {
  public:
    Torch(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind, float damage,
          int resourceKey, const WeaponModelDesc *desc);
    virtual ~Torch();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    /* Show or hide the model, the trail and the flame. */
    virtual void Show();
    virtual void Hide();
    /* StartAttack also creates the trail, unless the torch is hidden or has one already; EndAttack
     * releases it. */
    virtual void StartAttack();
    virtual void EndAttack();

    void UpdateLine();
    void UpdateEffect();
    void StartEffect();
    void StopEffect();
    void UpdateCollision();
    void SetupCollision();
    void ResetCollision();
    void OnHitBefore(AttackCallbackParam &param);
    void OnHitAfter(AttackCallbackParam &param);

    /* 0x3C */ Vector3 m_points[2]; /* the trail's points: model frames 0 and 1 */
    /* 0x54 */ Test::EffLocusMultiVtx *m_trail;
    /* 0x58 */ Vector3 m_flamePosition;
    /* 0x64 */ boost::weak_ptr<EffectElement> m_flame;
    /* 0x6C */ bool m_hidden;
    /* 0x70 */ Vector3 m_tip;
    /* 0x7C */ Vector3 m_lastTip;
    /* 0x88 */ boost::shared_ptr<CharaColliBase> m_colli;
};
CHECK_OFFSETOF_GC(Torch, m_points, 0x3C);
CHECK_OFFSETOF_GC(Torch, m_colli, 0x88);
CHECK_SIZEOF_GC(Torch, 0x90);
CHECK_SIZEOF_PS2(Torch, 0xD0);

/* TorchItem (class name from RTTI): the torch's pickup, with the flame on its model frame 2. */
class TorchItem : public Weapon::Item {
  public:
    TorchItem(int resourceKey, const WeaponModelDesc *desc);
    virtual ~TorchItem();
    virtual void Update(float dt);

    void UpdateEffect();
    void StartEffect();
    void StopEffect();

    /* 0x10 */ Vector3 m_flamePosition;
    /* 0x1C */ boost::weak_ptr<EffectElement> m_flame;
};
CHECK_OFFSETOF(TorchItem, m_flamePosition, 0x10);
CHECK_SIZEOF_GC(TorchItem, 0x24);
CHECK_SIZEOF_PS2(TorchItem, 0x30);

Torch::Torch(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id kind, float damage,
             int resourceKey, const WeaponModelDesc *desc)
    : WeaponStickBase(owner, kind, damage) {
    m_hidden = false;
    m_model = new WeaponModel(m_owner, resourceKey, desc);
    //! @bug m_flamePosition is unset here (Vector3's default constructor leaves it), yet
    //! StartEffect passes it to PlayStageEffect, which places the new flame there through
    //! SetBasePosition (USA (GUPE8P) 0x80168D0C). UpdateLine later moves the flame to the stick's
    //! end.
#ifndef SHADOW_MATCHING
    m_flamePosition = Vector3(0.0f, 0.0f, 0.0f);
#endif
    StartEffect();
    SetupCollision();
    m_trail = 0;
}

Torch::~Torch() {
    if (m_trail) {
        m_trail->DetachPoints();
        m_trail = 0;
    }
    ResetCollision();
    StopEffect();
    delete m_model;
}

void Torch::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void Torch::Update(float dt) {
    WeaponStickBase::Update(dt);
    m_model->Update(dt);
    UpdateLine();
}

void Torch::Show() {
    if (m_model) {
        m_model->Show();
    }
    if (m_trail) {
        m_trail->Show();
    }
    if (!m_flame.expired()) {
        m_flame.lock()->Show();
    }
    m_hidden = false;
}

void Torch::Hide() {
    if (m_model) {
        m_model->Hide();
    }
    if (m_trail) {
        m_trail->Hide();
    }
    if (!m_flame.expired()) {
        m_flame.lock()->Hide();
    }
    m_hidden = true;
}

void Torch::StartAttack() {
    if (!m_trail && !m_hidden) {
        ColorARGB color(0x80, 0x20, 0x0);
        m_trail = new Test::EffLocusMultiVtx(10, 2, m_points, 0, color);
        UpdateLine();
    }
    WeaponStickBase::StartAttack();
}

void Torch::EndAttack() {
    if (m_trail) {
        m_trail->DetachPoints();
        m_trail = 0;
    }
    WeaponStickBase::EndAttack();
}

/* Sets the stick's line to the positions of the model's frames 0 and 1, which are the trail's
 * points too, and moves the flame and its collision to frame 1. A trail that has finished is
 * forgotten. */
void Torch::UpdateLine() {
    Vector3 start = GetTranslation(m_model->GetFrameMatrix(0));
    Vector3 end = GetTranslation(m_model->GetFrameMatrix(1));

    SetLine(start, end);

    if (m_trail) {
        if (!m_trail->IsAlive()) {
            m_trail = 0;
        } else {
            m_points[0] = start;
            m_points[1] = end;
        }
    }

    m_flamePosition = end;
    m_tip = end;
    UpdateEffect();
    UpdateCollision();
}

void Torch::UpdateEffect() {
    if (!m_flame.expired()) {
        boost::shared_ptr<EffectElement> flame(m_flame.lock());
        if (flame) {
            flame->SetBasePosition(m_flamePosition);
        }
    }
}

void Torch::StartEffect() {
    if (m_flame.expired()) {
        Vector3 direction(0.0f, 1.0f, 0.0f);
        m_flame = PlayStageEffect(m_flamePosition, direction, STAGE_EFFECT_BLUE_FIRE_MIDIUM);
    }
}

void Torch::StopEffect() {
    if (!m_flame.expired()) {
        boost::shared_ptr<EffectElement> flame(m_flame.lock());
        if (flame) {
            flame->RequestStop();
        }
        m_flame.reset();
    }
}

/* Stretches the flame's collision from the tip's last position to the present one. While the
 * collision is switched off it is switched on first, and starts at the tip. */
void Torch::UpdateCollision() {
    if (m_colli) {
        if (!m_colli->IsEnabled()) {
            m_lastTip = m_tip;
            m_colli->Enable(static_cast<u32>(-1));
        }

        Vector3 step = m_tip - m_lastTip;
        float halfLength = 0.5f * step.Length();
        Angle3 rotation = ZAxisToRotation(&step);
        m_colli->SetPosition((m_tip + m_lastTip) * 0.5f);
        m_colli->SetRotation(rotation);
        m_colli->SetSize(s_flameRadius, halfLength, halfLength, static_cast<u32>(-2));

        m_lastTip = m_tip;
    }
}

/* Creates the flame's collision, in place of an earlier one, and the attack object that belongs to
 * it. The collision is switched off (Disable) until the first UpdateCollision. */
void Torch::SetupCollision() {
    if (m_colli) {
        ResetCollision();
    }

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateCapsule(g_zeroVector, 0.0f, s_flameRadius, g_zeroRotation,
                                     ROTATE_ORDER_XYZ, 0x40000, CULLING_GROUP_PLAYER_ATTACK, 0,
                                     g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
    boost::weak_ptr<CharaColliAttack> attackRef = manager->CreateAttack(m_colli);

    boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());
    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_5, 0.0f, ATTACK_KIND_FIRE,
                          AttackCallback(boost::bind(&Torch::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&Torch::OnHitAfter, this, _1)));
        attack->m_owner = GetOwner();
    }
    m_colli->Disable(static_cast<u32>(-1));
}

void Torch::ResetCollision() {
    if (m_colli) {
        m_colli.reset();
    }
}

/* Cancels the hit on a character that is not a gadget. */
void Torch::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack(param.m_defender.lock());
    if (attack) {
        boost::shared_ptr<CharInfo> target(attack->m_owner.lock());
        if (target && target->GetCategory() != CharInfo::CATEGORY_GADGET) {
            param.m_isCancelled = true;
        }
    }
}

void Torch::OnHitAfter(AttackCallbackParam &) {}

TorchItem::TorchItem(int resourceKey, const WeaponModelDesc *desc) : Item(resourceKey, desc) {
    //! @bug m_flamePosition stays unset until UpdateEffect, but Update calls StartEffect first, so
    //! the flame created on the first update is placed at the unset position (PlayStageEffect
    //! passes it to SetBasePosition, USA (GUPE8P) 0x80168D0C) before UpdateEffect moves it to
    //! model frame 2.
#ifndef SHADOW_MATCHING
    m_flamePosition = Vector3(0.0f, 0.0f, 0.0f);
#endif
}

TorchItem::~TorchItem() {
    StopEffect();
}

void TorchItem::Update(float dt) {
    Item::Update(dt);
    StartEffect();
    UpdateEffect();
}

/* Moves the flame to model frame 2 (when the model exists). */
void TorchItem::UpdateEffect() {
    if (m_model) {
        m_flamePosition = GetTranslation(m_model->GetFrameMatrix(2));
    }
    if (!m_flame.expired()) {
        m_flame.lock()->SetBasePosition(m_flamePosition);
    }
}

void TorchItem::StartEffect() {
    if (m_flame.expired()) {
        Vector3 direction(0.0f, 1.0f, 0.0f);
        m_flame = PlayStageEffect(m_flamePosition, direction, STAGE_EFFECT_BLUE_FIRE_MIDIUM);
    }
}

void TorchItem::StopEffect() {
    if (!m_flame.expired()) {
        boost::shared_ptr<EffectElement> flame(m_flame.lock());
        if (flame) {
            flame->RequestStop();
        }
        m_flame.reset();
    }
}

namespace Torch0300 {

const char *s_name = "Torch0300";

const WeaponModelPartDesc s_weaponParts[1] = {
    {-1, 0x2328, StageGadgetFile::STG0300_PR0300STICK_DFF, -1, 0, 0},
};
const int s_weaponNodeIds[2] = {0x233C, 0x233D};
const WeaponModelDesc s_weaponModel = {s_weaponParts, 1, s_weaponNodeIds, 2};

const WeaponModelPartDesc s_itemParts[1] = {
    {-1, 0x801, StageGadgetFile::STG0300_PR0300STICK_DFF, -1, 0, 0},
};
const int s_itemNodeIds[3] = {0x2328, 0x801, 0x233D};
const WeaponModelDesc s_itemModel = {s_itemParts, 1, s_itemNodeIds, 3};

void Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(StageGadgetFile::STG0300_PR0300STICK_DFF, REQUEST_FILE);
    Weapon::SetAvailable(Weapon::Kind::Torch0300);
}

void Finalize() {
    printf("%s::Finalize\n", s_name);
}

Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Torch(owner, Weapon::Kind::Torch0300, 1.0f, RESOURCE_STAGE_GADGET, &s_weaponModel);
}

Weapon::Item *CreateItem() {
    return new TorchItem(RESOURCE_STAGE_GADGET, &s_itemModel);
}

} // namespace Torch0300

} // namespace

/* The gadget type descriptor for "Torch0300" (name inferred). */
GadgetTypeInfo g_Torch0300GadgetTypeInfo = {
    Torch0300::s_name, Torch0300::Initialize, Torch0300::Finalize, 0, 0, 0x80, 0x102, 4, 0, 0, 0,
};

Weapon::Description g_Torch0300Description = {
    Torch0300::s_name,
    Torch0300::Create,
    Torch0300::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    4,
    3,
    SE_WV01_GETWEAPON2,
    0.0f,
    0.0f,
    0.0f,
};
