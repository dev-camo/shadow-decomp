/* BreakRoad (class name from RTTI; the gadget's descriptor is "FALL_HIWAY"): a road section whose
 * model sets up one entry per road type. When the state of its tag in UnkManager_800CB69C reads 1,
 * it starts the motion of that entry, creates a target object and plays sound 0x7154. An accepted
 * attack starts the motion without the target and the sound. Half a second later it calls the
 * model's fn_80161880, and once the motion's work flag 3 is set it finishes (behaviour inferred).
 * File name inferred from the class. Method names marked "(name inferred)" in the header are not
 * original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BreakRoad.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *BreakRoad::s_name = "BreakRoad";

BreakRoad::BreakRoad(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;
    /* Assumes the owner holds a valid 4-byte parameter block; otherwise fn_800C9DBC flags the
     * owner, skips the copy and m_roadType stays unset. */
    fn_800C9DBC(owner, &m_roadType, sizeof(m_roadType));
    m_charInfo = fn_8015CB88(0x94, 4, "BreakRoad");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "BREAKROAD.BIN");

    m_modelType = m_roadType;
    m_model->fn_80162A68(m_modelType + 2, 0);
    m_model->fn_80161FC8(m_modelType, boost::weak_ptr<CharInfo>(m_charInfo));
    boost::weak_ptr<CharaColliAttack> attackWeak = m_model->fn_80161428(m_modelType);
    if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
        attack->fn_80096B64(1, AttackCallback(boost::bind(&BreakRoad::OnAttack, this, _1)));
    }

    ReadOwner(m_owner);
    UpdateModelMatrix();
    m_state = 0;
    m_timer = 0.0f;
}

BreakRoad::~BreakRoad() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void BreakRoad::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->fn_80162FB0(dt);
    }

    switch (m_state) {
    case 0:
        if (fn_8016904C(UnkManager_800CB69C::Instance(), m_tag) == 1) {
            m_model->fn_80162804();
            m_model->fn_80162A68(m_modelType, 0);
            m_model->fn_80160C28(m_modelType);
            m_model->fn_80160B18(m_modelType);
            m_state = 1;
        }
        break;

    case 1: {
        m_target = fn_80166AF4();
        UnkWeakHolder_800CC6C8 weakTarget;
        weakTarget.ptr = m_target;
        m_model->fn_8015FA78(fn_80169D00, &weakTarget);
        m_target->fn_80167448(-1);
        m_state = 2;
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x7154, 0, 0);
        break;
    }

    case 2:
        m_timer += dt;
        if (m_timer >= 0.5f) {
            m_model->fn_80161880();
            m_state = 3;
        }
        break;

    case 3: {
        boost::weak_ptr<_stMtnPlayWork> motion = m_model->fn_801602B4(m_modelType);

        if (!motion.expired()) {
            /* The locked pointer is released before the call, as in the original. */
            _stMtnPlayWork *work = motion.lock().get();

            if (stMtnControlWorkFlag(work, 0, 3, 1)) {
                fn_8015A794(this);
                m_flags |= 1;
                return;
            }
        }
        break;
    }
    }

    UpdateModelMatrix();
}

void BreakRoad::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model != 0) {
        m_model->fn_80162EF4();

        /* A new road type sets the model up for it and writes the type back to the owner. */
        if (m_roadType != m_modelType) {
            m_model->fn_80161880();
            m_model->fn_801604FC();
            m_model->fn_80162804();

            m_modelType = m_roadType;
            m_model->fn_80162A68(m_modelType + 2, 0);
            m_model->fn_80161FC8(m_modelType, boost::weak_ptr<CharInfo>(m_charInfo));
            boost::weak_ptr<CharaColliAttack> attackWeak = m_model->fn_80161428(m_modelType);
            if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
                attack->fn_80096B64(1, AttackCallback(boost::bind(&BreakRoad::OnAttack, this, _1)));
            }

            m_roadType = m_modelType;
            fn_800C9D68(owner, &m_roadType, sizeof(m_roadType));
        }

        m_model->fn_8016108C();
    }
}

void BreakRoad::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    fn_800C9DBC(owner, &m_roadType, sizeof(m_roadType));
    fn_800C9E60(owner, &m_tag);
}

void BreakRoad::UpdateModelMatrix() {
    if (m_model != 0) {
        Fn8040Matrix34 matrix(fn_8040B034(m_charInfo->m_position));
        fn_8040B848(&matrix, m_charInfo->m_rotation.y);
        m_model->fn_801633DC(&matrix);
    }
}

void BreakRoad::OnAttack(AttackCallbackParam &param) {
    /* An attack whose field_0x40 lacks bit 0x10 gets result 5. Any other hit, also one whose attack
     * object is gone, gets result 3 and starts the break. */
    if (boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock()) {
        if ((attack->field_0x40 & 0x10) == 0) {
            param.field_0x54 = 5;
            return;
        }
    }

    param.field_0x54 = 3;
    m_model->fn_80160B18(m_modelType);
    m_state = 2;
}

extern "C" void fn_80329F2C(void) {
    fn_8006B474("BREAKROAD.BIN", 1);
}

extern "C" void fn_80329F28(void) {}

void BreakRoad::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BreakRoad(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

static GadgetParamInfo lbl_8055D008[] = {
    {1, "Road Type", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_8055D058 = {
    "FALL_HIWAY", fn_80329F2C, fn_80329F28, BreakRoad::Create, 0, 0, 0x89A, 1, 0, 10, lbl_8055D008,
};
