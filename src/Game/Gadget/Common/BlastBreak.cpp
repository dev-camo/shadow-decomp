/* The BREAK_BLAST gadget (class described in BlastBreak.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The damage callback is a boost::function object built with boost::bind(&BlastBreak::OnDamage,
 * this, _1); its manager, invoker and copy functions come from the boost headers. */
#include "Game/Gadget/Common/BlastBreak.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *BlastBreak::s_name = "BlastBreak";

BlastBreak::BlastBreak(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_CONTAINER, CharInfo::CATEGORY_GADGET, "BlastBreak");
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "BLASTBREAK.BIN");
    m_model->CreateModel(0, 0);

    if (m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo))) {
        boost::weak_ptr<CharaColliAttack> attackRef = m_model->CreateAttack("col");

        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&BlastBreak::OnDamage, this, _1));
        }
    }

    ReadOwner(owner);
    UpdateModelMatrix();
}

BlastBreak::~BlastBreak() {}

void BlastBreak::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_RESET:
        m_state = STATE_WAITING;
        break;
    case STATE_WAITING:
        break;
    case STATE_HIT:
        Deactivate();
        Finish();
        break;
    }
}

void BlastBreak::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    m_model->DrawDebug();
}

void BlastBreak::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = STATE_RESET;
}

void BlastBreak::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

void BlastBreak::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST) == 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                AddScore(attacker, SCORE_BLAST_OBJ);
            }

            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_HIT;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void BlastBreak::Initialize() {
    RequestResource("BLASTBREAK.BIN", REQUEST_BIN);
}

void BlastBreak::Finalize() {}

void BlastBreak::Create(SetAdapter *owner) {
    new BlastBreak(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_blastBreakGadgetTypeInfo = {
    "BREAK_BLAST",
    BlastBreak::Initialize,
    BlastBreak::Finalize,
    BlastBreak::Create,
    0,
    0,
    0x1C,
    1,
    0,
    10,
    0,
};
