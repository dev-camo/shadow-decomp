/* EggLastMech::SlotSwitch (EggLastMech.h), the three switches of the boss's slot machine. File
 * name inferred from the class name in RTTI. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The callback it hands to the collision object's attack object is a boost::function built with
 * boost::bind(&SlotSwitch::OnDamage, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Common/Target.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Math/Random.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/System/UpdateClumpUVAnim.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace EggLastMech {

/* How fast the reel wobbles while it settles (radians a second; name inferred). */
static const float s_wobbleSpeed = 200.0f * g_pi;

/* The model of the switch has a single part. */
static const EnemyModelPartDesc s_parts[1] = {{EggLastMechFile::EGGLBSWA_DFF, -1}};

/* The model of each switch's reel, by m_index. */
static const int s_modelFiles[3] = {EggLastMechFile::EGGLBSLOTPANELR_DFF,
                                    EggLastMechFile::EGGLBSLOTPANELM_DFF,
                                    EggLastMechFile::EGGLBSLOTPANELRL_DFF};

/* Matching workaround: an inferred inline helper (name inferred). In Update the matrix passed to
 * SetMatrix is computed before m_model is loaded (USA (GUPE8P) 0x8032F1D0-0x8032F1E4), while the
 * next statement loads m_model before its argument's call (0x8032F1EC). The compiler expands an
 * inline call in an argument before the statement's other loads; the same two calls written in
 * place come after the m_model load. EggLastMech::GetNodeMatrix has the same body but is an
 * ordinary function, called out of line at 0x80336CE4. Only Update uses the helper: with it in the
 * three effect launches their code differs from the PS2 release's (SLUS-21261; the functions at
 * 0x639120, 0x639260 and 0x639B90). Revisit when the original declaration of the node lookup is
 * known. */
inline Matrix34 *SlotSwitch::GetNodeMatrix() {
    return m_mech->GetMotionControl()->GetNodeMatrix(m_nodeId);
}

SlotSwitch::SlotSwitch(EggLastMech *mech, SlotId index)
    : m_mech(mech), m_index(index), m_nodeId(static_cast<NodeId>(NODE_SLOT_0 - m_index)) {
    m_reelPos = RandomRange(0.0f, 5.0f / 6.0f);
    m_hittable = true;
    m_state = STATE_START;

    ResourceManager *resources = ResourceManager::Instance();
    unsigned int boneId = resources->GetBoneId(RESOURCE_BOSS, EggLastMechFile::EGGLBSWA_BON);
    unsigned int motionId = resources->GetMotionId(RESOURCE_BOSS, EggLastMechFile::EGGLASTMECH_MTP);
    m_model = EnemyRender::Create(RESOURCE_BOSS, EnemyModelDesc(s_parts, 1), boneId, motionId);
    m_model->SetAlpha(1.0f);
    m_reelClump = static_cast<RpClump *>(resources->GetData(RESOURCE_BOSS, s_modelFiles[m_index]));

    m_target = Target::Create(Target::Status::Homing);
    m_target->SetFacingLimit(std::cos(ToRadians(80.0f)));
    m_target->SetFlags(Target::Status::Enabled);

    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        g_zeroVector, 6.0f, 0, CULLING_GROUP_BOSS, 0, g_noOwner, Vector3(0.0f, 0.0f, 0.0f));
    if (m_colli) {
        boost::weak_ptr<CharaColliAttack> attackWeak =
            CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->SetDamageCallback(ATTACK_LEVEL_1,
                                      AttackCallback(boost::bind(&SlotSwitch::OnDamage, this, _1)));
        }
    }

    m_effect = LaunchEffectFollowingMatrix(
        EFFECT_LAUNCHER_BOSS, m_mech->GetMotionControl()->GetNodeMatrix(m_nodeId),
        EGG_LAST_MECH_EFFECT_SWLIGHT_ON, &m_mech->GetFrameTime()->scale);
}

SlotSwitch::~SlotSwitch() {
    if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
        m_effect.reset();
    }
}

void SlotSwitch::Update() {
    SlotMark previous = static_cast<SlotMark>(static_cast<int>(m_reelPos / (1.0f / 6.0f)));
    m_reelPos += (1.0f + (0.03f * m_index + 0.03f)) * m_mech->GetDeltaTime();
    if (m_reelPos > 5.0f / 6.0f) {
        m_reelPos -= 5.0f / 6.0f;
    }
    SlotMark current = static_cast<SlotMark>(static_cast<int>(m_reelPos / (1.0f / 6.0f)));

    switch (m_state) {
    case STATE_START:
        m_state = STATE_TURN;
        break;
    case STATE_TURN:
        break;
    case STATE_STOP:
        if (current != previous && current == m_targetMark) {
            m_mech->GetEffectController()->PlaySound2D(SE_ZF050_SLOTSTEP);
            m_settleTimer = 0.2f;
            m_state = STATE_SETTLE;
        }
        break;
    case STATE_SETTLE:
        if ((m_settleTimer -= m_mech->GetDeltaTime()) < 0.0f) {
            m_settleTimer = 0.0f;
            m_state = STATE_DONE;
        }
        m_reelPos = (1.0f / 6.0f) * m_targetMark;
        m_reelPos +=
            (m_settleTimer / 0.2f) * ((1.0f / 120.0f) * std::sin(s_wobbleSpeed * m_settleTimer));
        if (m_reelPos > 5.0f / 6.0f) {
            m_reelPos -= 5.0f / 6.0f;
        }
        break;
    case STATE_DONE:
        m_reelPos = (1.0f / 6.0f) * m_targetMark;
        break;
    }

    UpdateClumpUVAnim(m_reelClump, 0.0f, m_reelPos);
    m_model->SetMatrix(*GetNodeMatrix());
    m_model->UpdateMotion(m_mech->GetDeltaTime());
    m_model->UpdateModel();

    Matrix34 *matrix = m_model->GetNodeMatrix(0x4B0);
    Vector3 position(GetTranslation(matrix));
    Vector3 up(matrix->TransformDirection(Vector3(0.0f, 1.0f, 0.0f)));
    Vector3 forward(matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f)));
    Angle3 rotation = ForwardUpToRotationZXY(forward, up);
    m_colli->SetPosition(position);
    m_colli->SetRotation(rotation);
    if (m_target->IsEnabled()) {
        m_target->SetPosition(position);
        m_target->SetDirection(forward);
    }
}

void SlotSwitch::StopAt(SlotMark mark) {
    m_hittable = false;
    m_targetMark = mark;
    m_target->ClearFlags(Target::Status::Enabled);
    m_colli->Disable(-1);
    m_state = STATE_STOP;

    if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
        m_effect.reset();
        m_effect = LaunchEffectFollowingMatrix(
            EFFECT_LAUNCHER_BOSS, m_mech->GetMotionControl()->GetNodeMatrix(m_nodeId),
            EGG_LAST_MECH_EFFECT_SWLIGHT_OFF, &m_mech->GetFrameTime()->scale);
    }
}

void SlotSwitch::Reset() {
    m_hittable = true;

    if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
        m_effect.reset();
        m_effect = LaunchEffectFollowingMatrix(
            EFFECT_LAUNCHER_BOSS, m_mech->GetMotionControl()->GetNodeMatrix(m_nodeId),
            EGG_LAST_MECH_EFFECT_SWLIGHT_ON, &m_mech->GetFrameTime()->scale);
    }

    m_target->SetFlags(Target::Status::Enabled);
    m_colli->Enable(-1);
    m_state = STATE_START;
}

void SlotSwitch::OnDamage(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();
    if ((attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) == 0) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }

    param.m_result = ATTACK_RESULT_DAMAGED;
    m_model->PlayMotion(EggLastMechMotion::EGGLBSWA_ANM, 0.0f);
    m_mech->GetEffectController()->PlaySoundAtMech(SE_ZF051_SLOTBUTTON);
    m_mech->m_slotManager->StopSlotByPlayer(m_index);
    m_mech->ApplyDamage(param);
    if (m_mech->GetSlotManager()->GetSpinningMask()) {
        /* Alternates between the two messages, starting with MESSAGE_SLOT_STOP_1. */
        static int s_useFirstMessage = 0;
        s_useFirstMessage ^= 1;
        MessageId message = s_useFirstMessage ? MESSAGE_SLOT_STOP_1 : MESSAGE_SLOT_STOP_2;
        EggLastMech::ShowMessage(message);
    }
}

} // namespace EggLastMech
