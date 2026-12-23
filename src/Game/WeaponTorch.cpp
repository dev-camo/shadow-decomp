/* The Torch0300 weapon (USA (GUPE8P) 0x8023DCE4..0x8023F150): Torch, a burning stick whose tip
 * carries a flame effect and an attack collision, and TorchItem, its pickup, which carries the same
 * flame. Class names from RTTI (@unnamed@WeaponTorch_cpp@::Torch and ::TorchItem); the file name
 * follows from them. Member and method names are inferred from the code. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/DebugDisp.h"
#include "Game/EffLocusMultiVtx.h"
#include "Game/EffectElement.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/Task.h"
#include "Game/UnkResourceKey.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponStickBase.h"
#include "Game/fn_8006_resource_list.h"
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

/* The radius of the flame's attack collision (name inferred).
 * Matching workaround: the original sets this float with a start-up function in .ctors (a constant
 * initialiser would be emitted as initialised .sdata data instead). UnkStartupFloat_800E2570 stands
 * in for the original initialiser expression, as in BulletRing.cpp. Revisit when the original
 * initialiser is found. */
static const float s_flameRadius = UnkStartupFloat_800E2570(10.0f).value;

namespace {

/* The weapon type of Torch0300. */
const int kTorchType = 0x26;

/* The flame effect of the torch and its item. */
const int kFlameEffect = 0x19;

/* Torch (class name from RTTI): a stick weapon whose tip (model frame 1) burns. The flame effect
 * follows the tip, and a capsule collision between the tip's last two positions attacks what the
 * flame touches. While attacking, it keeps a 2-point Test::EffLocusMultiVtx trail like
 * Weapon::Stick. */
class Torch : public Weapon::WeaponStickBase {
  public:
    Torch(const boost::weak_ptr<CharInfo> &owner, int type, int resourceKey,
          const UnkWeaponModelDesc_8006465C *desc, float arg2);
    virtual ~Torch();
    virtual void fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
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
    void OnAttack(AttackCallbackParam &param);
    void OnAttackEnd(AttackCallbackParam &param);

    /* 0x3C */ Fn8040Vector3 m_points[2]; /* the trail's points: model frames 0 and 1 */
    /* 0x54 */ Test::EffLocusMultiVtx *m_trail;
    /* 0x58 */ Fn8040Vector3 m_flamePosition;
    /* 0x64 */ boost::weak_ptr<EffectElement> m_flame;
    /* 0x6C */ bool m_hidden;
    /* 0x70 */ Fn8040Vector3 m_tip;
    /* 0x7C */ Fn8040Vector3 m_lastTip;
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

    /* 0x10 */ Fn8040Vector3 m_flamePosition;
    /* 0x1C */ boost::weak_ptr<EffectElement> m_flame;
};
CHECK_OFFSETOF(TorchItem, m_flamePosition, 0x10);
CHECK_SIZEOF(TorchItem, 0x24);

Torch::Torch(const boost::weak_ptr<CharInfo> &owner, int type, int resourceKey,
             const UnkWeaponModelDesc_8006465C *desc, float arg2)
    : WeaponStickBase(owner, type, arg2) {
    m_hidden = false;
    field_0x1C = new UnkWeaponModel_800631FC(m_owner, resourceKey, desc);
    //! @bug m_flamePosition is unset here (Fn8040Vector3's default constructor leaves it), yet
    //! StartEffect passes it to fn_80168C48, which places the new flame there through fn_80425E4C
    //! (USA (GUPE8P) 0x80168D0C). UpdateLine later moves the flame to the stick's end.
#ifndef SHADOW_MATCHING
    m_flamePosition = Fn8040Vector3(0.0f, 0.0f, 0.0f);
#endif
    StartEffect();
    SetupCollision();
    m_trail = 0;
}

Torch::~Torch() {
    if (m_trail != 0) {
        m_trail->fn_802DE9DC();
        m_trail = 0;
    }
    ResetCollision();
    StopEffect();
    delete field_0x1C;
}

void Torch::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void Torch::Update(float dt) {
    WeaponStickBase::Update(dt);
    fn_800632A0(field_0x1C, dt);
    UpdateLine();
}

void Torch::fn_8005CF64() {
    if (field_0x1C != 0) {
        fn_80063130(field_0x1C);
    }
    if (m_trail != 0) {
        m_trail->fn_802DE9BC();
    }
    if (!m_flame.expired()) {
        m_flame.lock()->ClearFlags(Effect::System::ELEMENT_FLAG_8);
    }
    m_hidden = false;
}

void Torch::fn_8005CF38() {
    if (field_0x1C != 0) {
        fn_80063154(field_0x1C);
    }
    if (m_trail != 0) {
        m_trail->fn_802DE9CC();
    }
    if (!m_flame.expired()) {
        m_flame.lock()->SetFlags(Effect::System::ELEMENT_FLAG_8);
    }
    m_hidden = true;
}

void Torch::StartAttack() {
    if (m_trail == 0 && !m_hidden) {
        UnkDebugColor_802E0E84 color(0x80, 0x20, 0x0);
        m_trail = new Test::EffLocusMultiVtx(10, 2, m_points, 0, color);
        UpdateLine();
    }
    WeaponStickBase::StartAttack();
}

void Torch::EndAttack() {
    if (m_trail != 0) {
        m_trail->fn_802DE9DC();
        m_trail = 0;
    }
    WeaponStickBase::EndAttack();
}

/* Sets the stick's line from model frames 0 and 1, moves the trail (forgetting it once
 * fn_8004EAC0 reports it gone), and moves the flame and its collision to the tip (frame 1). */
void Torch::UpdateLine() {
    Fn8040Vector3 start = fn_8040FB08(fn_80063234(field_0x1C, 0));
    Fn8040Vector3 end = fn_8040FB08(fn_80063234(field_0x1C, 1));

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
            fn_80425E4C(flame.get(), m_flamePosition);
        }
    }
}

void Torch::StartEffect() {
    if (m_flame.expired()) {
        Fn8040Vector3 direction(0.0f, 1.0f, 0.0f);
        m_flame = fn_80168C48(&m_flamePosition, &direction, kFlameEffect);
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

        Fn8040Vector3 step = m_tip - m_lastTip;
        float halfLength = 0.5f * fn_8040CF50(step);
        UnkRotation3 rotation = fn_8040F7F8(&step);
        m_colli->SetPosition((m_tip + m_lastTip) * 0.5f);
        m_colli->SetRotation(rotation);
        m_colli->SetSize(s_flameRadius, static_cast<u32>(-2), halfLength, halfLength);

        m_lastTip = m_tip;
    }
}

/* Creates the flame's collision (dropping any earlier one) and its attack object, which calls
 * OnAttack and OnAttackEnd and is owned by the torch's owner, then leaves the collision inactive
 * (UnkSlot2) until UpdateCollision activates it at the tip. fn_800C799C is assumed to return a
 * live collision: UnkSlot2 is called through it without a check. */
void Torch::SetupCollision() {
    if (m_colli.get() != 0) {
        ResetCollision();
    }

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_colli = fn_800C799C(world, lbl_805E07A0, lbl_805E07B8, 0, 0x40000, 3, 0,
                          boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0, &lbl_805E07B8, 0,
                          0.0f, s_flameRadius);
    boost::weak_ptr<CharaColliAttack> attackRef = fn_800C4374(world, m_colli);

    boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());
    if (attack.get() != 0) {
        attack->fn_80054DD0(5, 0.0f, 0x400, AttackCallback(boost::bind(&Torch::OnAttack, this, _1)),
                            AttackCallback(boost::bind(&Torch::OnAttackEnd, this, _1)));
        attack->m_owner = GetOwner();
    }
    m_colli->UnkSlot2(static_cast<u32>(-1));
}

void Torch::ResetCollision() {
    if (m_colli.get() != 0) {
        m_colli.reset();
    }
}

/* Sets the byte at 0x30 of param when the attacked character exists and its word at 0x5C is not
 * 4. */
void Torch::OnAttack(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack(param.field_0x8.lock());
    if (attack.get() != 0) {
        boost::shared_ptr<CharInfo> target(attack->m_owner.lock());
        if (target.get() != 0 && target->field_0x5C != 4) {
            param.field_0x30 = 1;
        }
    }
}

void Torch::OnAttackEnd(AttackCallbackParam &) {}

TorchItem::TorchItem(int resourceKey, const UnkWeaponModelDesc_8006465C *desc)
    : Item(resourceKey, desc) {
    //! @bug m_flamePosition stays unset until UpdateEffect, but Update calls StartEffect first, so
    //! the flame created on the first update is placed at the unset position (fn_80168C48 passes
    //! it to fn_80425E4C, USA (GUPE8P) 0x80168D0C) before UpdateEffect moves it to model frame 2.
#ifndef SHADOW_MATCHING
    m_flamePosition = Fn8040Vector3(0.0f, 0.0f, 0.0f);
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
        m_flamePosition = fn_8040FB08(fn_80063234(m_model, 2));
    }
    if (!m_flame.expired()) {
        fn_80425E4C(m_flame.lock().get(), m_flamePosition);
    }
}

void TorchItem::StartEffect() {
    if (m_flame.expired()) {
        Fn8040Vector3 direction(0.0f, 1.0f, 0.0f);
        m_flame = fn_80168C48(&m_flamePosition, &direction, kFlameEffect);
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
    fn_8006B50C(0x26, 0);
    fn_8005B760(kTorchType);
}

void Finalize() {
    printf("%s::Finalize\n", s_name);
}

Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Torch(owner, kTorchType, RESOURCE_STAGE_GADGET, &s_weaponModel, 1.0f);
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

/* The weapon description record for "Torch0300" (name inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * storing 1.0f and 5.0f in __sinit (as in WeaponStick.cpp). Revisit when the original
 * initializer is found. */
UnkWeaponDescription_8005B9D4 g_Torch0300Description = {
    Torch0300::s_name,
    Torch0300::Create,
    Torch0300::CreateItem,
    0,
    UnkStartupFloat_800E2570(1.0f).value,
    UnkStartupFloat_800E2570(5.0f).value,
    4,
    3,
    0x2001,
    0.0f,
    0.0f,
    0.0f,
};
