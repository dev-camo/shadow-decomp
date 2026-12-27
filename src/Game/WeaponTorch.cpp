/* The Torch0300 weapon (USA (GUPE8P) 0x8023DCE4..0x8023F150): Torch, a burning stick whose tip
 * carries a flame effect and an attack collision, and TorchItem, its pickup, which carries the same
 * flame. Class names from RTTI (@unnamed@WeaponTorch_cpp@::Torch and ::TorchItem); the file name
 * follows from them. Member and method names are inferred from the code. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/ColorARGB.h"
#include "Game/EffLocusMultiVtx.h"
#include "Game/EffectElement.h"
#include "Game/GadgetStageData.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Task.h"
#include "Game/ResourceKey.h"
#include "Game/WeaponModel.h"
#include "Game/CharaColliManager.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponStickBase.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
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

/* The weapon kind of Torch0300. */
const int kTorchKind = 0x26;

/* The flame effect of the torch and its item. */
const int kFlameEffect = 0x19;

/* Torch (class name from RTTI): a stick weapon whose tip (model frame 1) burns. The flame effect
 * follows the tip, and a capsule collision between the tip's last two positions attacks what the
 * flame touches. While attacking, it keeps a 2-point Test::EffLocusMultiVtx trail like
 * Weapon::Stick. */
class Torch : public Weapon::WeaponStickBase {
  public:
    Torch(const boost::weak_ptr<CharInfo> &owner, int kind, int resourceKey,
          const UnkWeaponModelDesc_8006465C *desc, float damage);
    virtual ~Torch();
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    /* Shows the model, the trail and the flame and clears m_hidden. */
    virtual void fn_8005CF64();
    /* Hides the model, the trail and the flame and sets m_hidden. */
    virtual void fn_8005CF38();
    /* Creates the trail when there is none and the torch is shown, then starts the base attack. */
    virtual void StartAttack();
    /* Releases the trail and ends the base attack. */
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
CHECK_OFFSETOF(Torch, m_points, 0x3C);
CHECK_OFFSETOF(Torch, m_colli, 0x88);
CHECK_SIZEOF(Torch, 0x90);

/* TorchItem (class name from RTTI): the torch's pickup, with the flame on its model frame 2. */
class TorchItem : public Weapon::Item {
  public:
    TorchItem(int resourceKey, const UnkWeaponModelDesc_8006465C *desc);
    virtual ~TorchItem();
    virtual void Update(float dt);

    void UpdateEffect();
    void StartEffect();
    void StopEffect();

    /* 0x10 */ Vector3 m_flamePosition;
    /* 0x1C */ boost::weak_ptr<EffectElement> m_flame;
};
CHECK_OFFSETOF(TorchItem, m_flamePosition, 0x10);
CHECK_SIZEOF(TorchItem, 0x24);

Torch::Torch(const boost::weak_ptr<CharInfo> &owner, int kind, int resourceKey,
             const UnkWeaponModelDesc_8006465C *desc, float damage)
    : WeaponStickBase(owner, kind, damage) {
    m_hidden = false;
    field_0x1C = new WeaponModel(m_owner, resourceKey, desc);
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
    if (m_trail != 0) {
        m_trail->DetachPoints();
        m_trail = 0;
    }
    ResetCollision();
    StopEffect();
    delete field_0x1C;
}

void Torch::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void Torch::Update(float dt) {
    WeaponStickBase::Update(dt);
    field_0x1C->fn_800632A0(dt);
    UpdateLine();
}

void Torch::fn_8005CF64() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063130();
    }
    if (m_trail != 0) {
        m_trail->Show();
    }
    if (!m_flame.expired()) {
        m_flame.lock()->ClearFlags(Effect::System::ELEMENT_HIDDEN);
    }
    m_hidden = false;
}

void Torch::fn_8005CF38() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063154();
    }
    if (m_trail != 0) {
        m_trail->Hide();
    }
    if (!m_flame.expired()) {
        m_flame.lock()->SetFlags(Effect::System::ELEMENT_HIDDEN);
    }
    m_hidden = true;
}

void Torch::StartAttack() {
    if (m_trail == 0 && !m_hidden) {
        ColorARGB color(0x80, 0x20, 0x0);
        m_trail = new Test::EffLocusMultiVtx(10, 2, m_points, 0, color);
        UpdateLine();
    }
    WeaponStickBase::StartAttack();
}

void Torch::EndAttack() {
    if (m_trail != 0) {
        m_trail->DetachPoints();
        m_trail = 0;
    }
    WeaponStickBase::EndAttack();
}

/* Sets the stick's line from model frames 0 and 1, moves the trail (forgetting it once
 * fn_8004EAC0 reports it gone), and moves the flame and its collision to the tip (frame 1). */
void Torch::UpdateLine() {
    Vector3 start = GetTranslation(field_0x1C->GetFrameMatrix(0));
    Vector3 end = GetTranslation(field_0x1C->GetFrameMatrix(1));

    SetLine(start, end);

    if (m_trail != 0) {
        if (!fn_8004EAC0(m_trail)) {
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
        if (flame.get() != 0) {
            flame->SetBasePosition(m_flamePosition);
        }
    }
}

void Torch::StartEffect() {
    if (m_flame.expired()) {
        Vector3 direction(0.0f, 1.0f, 0.0f);
        m_flame = PlayStageEffect(&m_flamePosition, &direction, kFlameEffect);
    }
}

void Torch::StopEffect() {
    if (!m_flame.expired()) {
        boost::shared_ptr<EffectElement> flame(m_flame.lock());
        if (flame.get() != 0) {
            flame->RequestStop();
        }
        m_flame.reset();
    }
}

/* Stretches the collision capsule from the tip's last position to its current one. When the
 * collision is inactive (byte 0x2A clear), it starts at the tip and is activated first. Requires
 * nothing when there is no collision. */
void Torch::UpdateCollision() {
    if (m_colli.get() != 0) {
        if (!m_colli->GetField0x2A()) {
            m_lastTip = m_tip;
            m_colli->UnkSlot1(static_cast<u32>(-1));
        }

        Vector3 step = m_tip - m_lastTip;
        float halfLength = 0.5f * step.Length();
        UnkRotation3 rotation = ZAxisToRotation(&step);
        m_colli->SetPosition((m_tip + m_lastTip) * 0.5f);
        m_colli->SetRotation(rotation);
        m_colli->SetSize(s_flameRadius, static_cast<u32>(-2), halfLength, halfLength);

        m_lastTip = m_tip;
    }
}

/* Creates the flame's collision (dropping any earlier one) and its attack object, which calls
 * OnHitBefore and OnHitAfter and is owned by the torch's owner, then leaves the collision inactive
 * (UnkSlot2) until UpdateCollision activates it at the tip. CreateCapsule is assumed to return a
 * live collision: UnkSlot2 is called through it without a check. */
void Torch::SetupCollision() {
    if (m_colli.get() != 0) {
        ResetCollision();
    }

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateCapsule(g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ, 0x40000,
                                     CULLING_GROUP_PLAYER_ATTACK, 0, g_noOwner, g_zeroVector,
                                     g_zeroRotation, ROTATE_ORDER_XYZ, 0.0f, s_flameRadius);
    boost::weak_ptr<CharaColliAttack> attackRef = manager->CreateAttack(m_colli);

    boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());
    if (attack.get() != 0) {
        attack->SetAttack(ATTACK_LEVEL_5, 0.0f, ATTACK_KIND_FIRE,
                          AttackCallback(boost::bind(&Torch::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&Torch::OnHitAfter, this, _1)));
        attack->m_owner = GetOwner();
    }
    m_colli->UnkSlot2(static_cast<u32>(-1));
}

void Torch::ResetCollision() {
    if (m_colli.get() != 0) {
        m_colli.reset();
    }
}

/* Sets the byte at 0x30 of param when the attacked character exists and is not a gadget (by its
 * category). */
void Torch::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack(param.m_defender.lock());
    if (attack.get() != 0) {
        boost::shared_ptr<CharInfo> target(attack->m_owner.lock());
        if (target.get() != 0 && target->GetCategory() != CharInfo::CATEGORY_GADGET) {
            param.m_isCancelled = true;
        }
    }
}

void Torch::OnHitAfter(AttackCallbackParam &) {}

TorchItem::TorchItem(int resourceKey, const UnkWeaponModelDesc_8006465C *desc)
    : Item(resourceKey, desc) {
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
    if (m_model != 0) {
        m_flamePosition = GetTranslation(m_model->GetFrameMatrix(2));
    }
    if (!m_flame.expired()) {
        m_flame.lock()->SetBasePosition(m_flamePosition);
    }
}

void TorchItem::StartEffect() {
    if (m_flame.expired()) {
        Vector3 direction(0.0f, 1.0f, 0.0f);
        m_flame = PlayStageEffect(&m_flamePosition, &direction, kFlameEffect);
    }
}

void TorchItem::StopEffect() {
    if (!m_flame.expired()) {
        boost::shared_ptr<EffectElement> flame(m_flame.lock());
        if (flame.get() != 0) {
            flame->RequestStop();
        }
        m_flame.reset();
    }
}

namespace Torch0300 {

const char *s_name = "Torch0300";

const UnkWeaponModelPart_8006465C s_weaponParts[1] = {
    {-1, 0x2328, 0x26, -1, 0, 0},
};
const int s_weaponNumbers[2] = {0x233C, 0x233D};
const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 1, s_weaponNumbers, 2};

const UnkWeaponModelPart_8006465C s_itemParts[1] = {
    {-1, 0x801, 0x26, -1, 0, 0},
};
const int s_itemNumbers[3] = {0x2328, 0x801, 0x233D};
const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 1, s_itemNumbers, 3};

void Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x26, REQUEST_FILE);
    fn_8005B760(kTorchKind);
}

void Finalize() {
    printf("%s::Finalize\n", s_name);
}

Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Torch(owner, kTorchKind, RESOURCE_STAGE_GADGET, &s_weaponModel, 1.0f);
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

/* The weapon description record for "Torch0300" (name inferred). */
UnkWeaponDescription_8005B9D4 g_Torch0300Description = {
    Torch0300::s_name,
    Torch0300::Create,
    Torch0300::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    4,
    3,
    0x2001,
    0.0f,
    0.0f,
    0.0f,
};
