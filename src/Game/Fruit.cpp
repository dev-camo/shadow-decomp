/* The Fruit gadget (class described in Game/Fruit.h). File name inferred from the descriptor and
 * the namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callbacks it hands to the attack objects are boost::function objects built with
 * boost::bind(&FruitTask::method, this, _1); their manager, invoker and copy functions come from
 * the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Fruit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace Fruit {

FruitTask::FruitTask(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FRUIT, CharInfo::CATEGORY_GADGET, "Fruit");
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xD3);
    m_model->CreateModel(0, 0);

    if (m_model->EnableCollisionSetting(0, m_charInfo)) {
        boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(0);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->m_attackEnabled = true;
            attack->m_strength = 1;
            attack->m_damage = 1.0f;
            attack->m_hitBeforeCallback =
                AttackCallback(boost::bind(&FruitTask::OnHitBefore, this, _1));
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&FruitTask::OnDamage, this, _1));
        }
    }

    ReadOwner(owner);
    UpdateModelMatrix(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

FruitTask::~FruitTask() {}

void FruitTask::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_RESET:
        m_state = STATE_WAITING;

        if (m_model.get() != 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
        }

        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayExternal(-1);
        }
        break;
    case STATE_HIT:
        StartBreakEffect();

        if (m_particleCtrl.get() != 0) {
            m_particleCtrl.reset();
        }

        if (SetupPart2000()) {
            m_state = STATE_PART_2000;
        } else {
            if (m_owner != 0) {
                m_owner->Deactivate();
            }
            Finish();
        }
        break;
    case STATE_PART_2000:
        /* The STATE_HIT case sets this state once part 2000 is set up, and the gadget has nothing
         * more to do in it than the model update above.
         * Matching workaround: the state is listed as an empty case. With it the switch has the
         * original's shape, a compare with 2 first, then with 0, and an unreachable branch to the
         * end after the default branch (USA (GUPE8P) 0x80105B6C-0x80105B84); without it the
         * switch compares with 1 first and UpdateBody is 77 words instead of 75. STATE_WAITING
         * needs nothing here either and has no case; adding one gives the same instructions.
         * Revisit if the original's handling of these states is found. */
        break;
    }
}

void FruitTask::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix(&m_charInfo->m_position, &m_charInfo->m_rotation);

    if (m_model.get() != 0) {
        m_model->DrawDebug();
    }
}

void FruitTask::ReadOwner(SetAdapter *owner) {
    if (m_charInfo.get() != 0) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
    }

    m_state = STATE_RESET;
}

void FruitTask::UpdateModelMatrix(const Vector3 *position, const UnkRotation3 *rotation) {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(*position);
        matrix.RotateY(rotation->y);
        matrix.RotateX(rotation->x);
        matrix.RotateZ(rotation->z);
        m_model->SetMatrix(&matrix);
    }
}

void FruitTask::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & ATTACK_KIND_JUMP) != 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                AddScore(attacker, SCORE_FRUIT);
            }

            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_HIT;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void FruitTask::OnHitBefore(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        m_state = STATE_HIT;
    }
}

void FruitTask::StartBreakEffect() {
    if (m_model.get() != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1000);

        if (partInfo != 0) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);

            parameters.speed = 1.3f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_COMMON_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 1;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
            AudioManager::Instance()->Play(0x1022, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
    }
}

bool FruitTask::SetupPart2000() {
    if (m_model->HasModel(2000)) {
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model->CreateModel(2000, 0);

        if (m_model->EnableCollisionSetting(2000, m_charInfo)) {
            boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(2000);

            if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
                attack->m_attackEnabled = false;
                attack->m_damageEnabled = true;
                attack->m_damageCallback =
                    AttackCallback(boost::bind(&FruitTask::OnDamage, this, _1));
            }
        }

        UpdateModelMatrix(&m_charInfo->m_position, &m_charInfo->m_rotation);
        return true;
    }

    return false;
}

} // namespace Fruit

extern "C" void fn_80105368(void) {
    RequestResourceByIndex(0xD3, REQUEST_BIN);
}

extern "C" void fn_80105364(void) {}

void Fruit::FruitTask::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new FruitTask(parent, owner);
}

GadgetTypeInfo lbl_805260A4 = {
    "Fruit", fn_80105368, fn_80105364, Fruit::FruitTask::Create, 0, 0, 0x22, 1, 0, 10, 0,
};
