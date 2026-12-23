/* GunBuilding (class name from RTTI; the gadget's descriptor is "GUN_BUILDING"): a building with a
 * probe and a target at (60, 55, 0) in its own frame. Each hit subtracts the attack parameter's
 * field_0x50 from a health of 10, at most once every 0.05. When the health runs out, the building
 * breaks: it shows a break effect, switches its model to entry 1, creates an object of kind 8 and
 * removes its probe.
 * The state of its tag in UnkManager_800CB69C is 1 while it stands and 0 once it is broken
 * (behaviour inferred). File name inferred from the class. Method names marked "(name inferred)" in
 * the header are not original. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/GunBuilding.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *GunBuilding::s_name = "GunBuilding";

GunBuilding::GunBuilding(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CB88(0x93, 4, "GunBuilding");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "GUNBUILDING.BIN");
    m_model->fn_80162A68(0, 0);
    m_model->fn_80161F08("GunBuilding", boost::weak_ptr<CharInfo>(m_charInfo));
    ReadOwner(owner);

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0x12C00);
    Fn8040Matrix34 matrix;
    fn_8015CEA0(m_charInfo.get(), &matrix);
    Fn8040Vector3 position = matrix * Fn8040Vector3(60.0f, 55.0f, 0.0f);
    fn_800CCE38(m_target.get(), position);

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_probe = fn_800C7EA8(world, position, 10.0f, 0x200, 10, 0,
                          boost::weak_ptr<CharInfo>(m_charInfo), lbl_805E07A0);
    boost::weak_ptr<CharaColliAttack> attackWeak = fn_800C4374(world, m_probe);
    fn_800C423C(world, attackWeak, 1,
                AttackCallback(boost::bind(&GunBuilding::OnAttack, this, _1)));

    UpdateModelMatrix();
    m_state = 0;
    m_hitDelay = 0.0f;
    m_health = 10.0f;
    fn_801690D0(UnkManager_800CB69C::Instance(), m_tag, 1);
}

GunBuilding::~GunBuilding() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void GunBuilding::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->fn_80162FB0(dt);
    }

    m_hitDelay -= dt;
    if (m_hitDelay < 0.0f) {
        m_hitDelay = 0.0f;
    }

    switch (m_state) {
    case 0:
        break;

    case 1:
        ShowBreakEffect();
        m_model->fn_80161880();
        m_model->fn_80162804();
        m_model->fn_80162A68(1, 0);
        m_model->fn_80161FC8(1, boost::weak_ptr<CharInfo>(m_charInfo));
        fn_8034DE08(8, &m_charInfo->m_position, -2);
        m_state = 2;
        break;

    case 2:
        if (m_probe.get() != 0) {
            m_probe.reset();
        }
        break;
    }

    UpdateModelMatrix();
}

void GunBuilding::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model != 0) {
        m_model->fn_80162EF4();
        m_model->fn_8016108C();
    }
}

void GunBuilding::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    fn_800C9E60(owner, &m_tag);
}

void GunBuilding::UpdateModelMatrix() {
    if (m_model != 0) {
        Fn8040Matrix34 matrix(fn_8040B034(m_charInfo->m_position));
        fn_8040B848(&matrix, m_charInfo->m_rotation.y);
        m_model->fn_801633DC(&matrix);
    }
}

void GunBuilding::OnAttack(AttackCallbackParam &param) {
    if (m_hitDelay > 0.0f) {
        return;
    }

    m_health -= param.field_0x50;
    m_hitDelay = 0.05f;
    if (m_health <= 0.0f) {
        param.field_0x54 = 3;
        m_state = 1;
        m_target.reset();
        fn_801690D0(UnkManager_800CB69C::Instance(), m_tag, 0);
    } else {
        param.field_0x54 = 1;
    }
}

void GunBuilding::ShowBreakEffect() {
    if (m_model != 0) {
        UnkCrashEntry_802086C0 *entry = m_model->fn_8015F7BC(2);

        if (entry != 0) {
            UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
            UnkEffectParams_8015F0B8 effect(m_charInfo, 0);

            effect.field_0x34 = 1.5f;
            effect.field_0x44 =
                static_cast<RpClump *>(resources->GetData(RESOURCE_STAGE_GADGET, entry->fileName));
            effect.field_0x54 = 1;
            effect.field_0x4C = 150;
            fn_8015D93C(&effect);
        }
    }
}

extern "C" void fn_8032ADBC(void) {
    fn_8006B474("GUNBUILDING.BIN", 1);
}

extern "C" void fn_8032ADB8(void) {}

void GunBuilding::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunBuilding(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

GadgetTypeInfo lbl_8055D0CC = {
    "GUN_BUILDING", fn_8032ADBC, fn_8032ADB8, GunBuilding::Create, 0, 0, 0x89B, 1, 0, 10, 0,
};
