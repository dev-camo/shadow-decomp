/* ShootingGame::Score (class name from RTTI; the gadget's descriptor is "SHOOTING_PANEL"; behaviour
 * in the class comment). File name inferred from the class. Method names marked "(name inferred)"
 * in the header are not original. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The attack object's callback is a boost::function object built with boost::bind(&Score::OnDamage,
 * this, _1); its manager, invoker and copy functions come from the boost headers. */
#include "Game/ShootingGameScore.h"
#include "Game/CharaColliAttack.h"
#include "Game/ColorARGB.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ShootingGameManagerTask.h"
#include "Game/MotionControl.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *ShootingGame::Score::s_name = "ShootingGame::Score";

static const char *s_modelFile = "SHOOTINGGAMESCORE.BIN";

namespace ShootingGame {

Score::Score(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_id(-1) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SCORE, CharInfo::CATEGORY_GADGET, "Score");
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);

    if (ManagerTask::s_table != 0 &&
        ManagerTask::s_table->IsState(m_id, GameEntry::STATE_STARTED)) {
        if (!ManagerTask::s_table->HasHitMotionEnded(m_id)) {
            SetupModel(1);
            m_model->SetupMotion("hit");
            m_model->EnableMotionYMove();
            m_model->RequestMotion("hit");

            boost::weak_ptr<_stMtnPlayWork> weakMotion = m_model->GetMotionPlayWork("hit");
            if (boost::shared_ptr<_stMtnPlayWork> motion = weakMotion.lock()) {
                float frame = ManagerTask::s_table->GetCurrentFrame(m_id);

                stMtnRequestCurrentFrame(motion.get(), 0, frame);
            }
            m_state = STATE_HIT_MOTION;
        } else {
            SetupModel(2);
            m_model->SetupMotion("act");
            m_model->EnableMotionYMove();
            m_model->RequestMotion("act");

            boost::weak_ptr<_stMtnPlayWork> weakMotion = m_model->GetMotionPlayWork("act");
            if (boost::shared_ptr<_stMtnPlayWork> motion = weakMotion.lock()) {
                float frame = ManagerTask::s_table->GetCurrentFrame(m_id);

                stMtnRequestCurrentFrame(motion.get(), 0, frame);
            }
            m_state = STATE_ACT_MOTION;
        }
    } else {
        SetupModel(0);
    }

    UpdateModelMatrix();
}

Score::~Score() {}

void Score::UpdateBody(float dt) {
    m_model->Update(dt);

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAITING;
        break;

    case STATE_WAITING:
        if (ManagerTask::s_table != 0) {
            if (ManagerTask::s_table->IsState(m_id, GameEntry::STATE_STARTED)) {
                ClearModel();
                SetupModel(1);
                m_model->SetupMotion("hit");
                m_model->EnableMotionYMove();
                m_model->RequestMotion("hit");
                UpdateModelMatrix();
                m_state = STATE_HIT_MOTION;
            } else if (ManagerTask::s_table->IsState(m_id, GameEntry::STATE_RESET)) {
                m_state = STATE_FINISHING;
            }
        }
        break;

    case STATE_HIT_MOTION: {
        if (ManagerTask::s_table != 0 &&
            ManagerTask::s_table->IsState(m_id, GameEntry::STATE_RESET)) {
            m_model->StartBlink(-1.0f);
            m_timer = 2.0f;
            m_state = STATE_FINISHING;
            break;
        }

        boost::weak_ptr<_stMtnPlayWork> weakMotion = m_model->GetMotionPlayWork("hit");
        if (!weakMotion.expired()) {
            boost::shared_ptr<_stMtnPlayWork> motion = weakMotion.lock();

            if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_state = STATE_ACT_MOTION;
                ClearModel();
                SetupModel(2);
                m_model->SetupMotion("act");
                m_model->EnableMotionYMove();
                m_model->RequestMotion("act");
                ManagerTask::s_table->SetHitMotionEnded(m_id);
            }
            if (m_hitFlags.Test(HIT_FLAG_STARTED_GAME)) {
                MotionRange range;

                stMtnGetRange(motion.get(), 0, &range);
                ManagerTask::s_table->SetRange(m_id, &range);
            }
        }
        break;
    }

    case STATE_ACT_MOTION: {
        if (ManagerTask::s_table != 0 &&
            ManagerTask::s_table->IsState(m_id, GameEntry::STATE_RESET)) {
            m_model->StartBlink(-1.0f);
            m_timer = 2.0f;
            m_state = STATE_FINISHING;
            break;
        }

        boost::weak_ptr<_stMtnPlayWork> weakMotion = m_model->GetMotionPlayWork("act");
        if (!weakMotion.expired()) {
            boost::shared_ptr<_stMtnPlayWork> motion = weakMotion.lock();

            if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_state = STATE_FINISHING;
                m_timer = 2.0f;
                m_model->StartBlink(-1.0f);
            }
            if (m_hitFlags.Test(HIT_FLAG_STARTED_GAME)) {
                MotionRange range;

                stMtnGetRange(motion.get(), 0, &range);
                ManagerTask::s_table->SetRange(m_id, &range);
            }
        }

        int count = ManagerTask::s_table->GetCount(m_id);
        if (count != m_count) {
            m_count = count;

            if (m_count < 0) {
                for (int i = 0; i < kScorePartCount; i++) {
                    m_scoreMaterials[i]->SetColor(g_colorRed);
                }
            } else {
                int lit = m_count;
                if (lit > kScorePartCount) {
                    lit = kScorePartCount;
                }

                for (int i = 0; i < lit; i++) {
                    m_scoreMaterials[i]->SetColor(g_colorGreen);
                }
                for (int i = lit; i < kScorePartCount; i++) {
                    m_scoreMaterials[i]->SetColor(g_colorBlack);
                }
            }
        }
        break;
    }

    case STATE_FINISHING:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_FINISHED;
        }
        break;

    case STATE_FINISHED:
        if (m_hitFlags.Test(HIT_FLAG_STARTED_GAME) && ManagerTask::s_table != 0) {
            ManagerTask::s_table->Finish(m_id, m_attacker);
        }
        Deactivate();
        Finish();
        break;
    }

    UpdateModelMatrix();
}

void Score::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void Score::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_id, sizeof(m_id));
    m_state = STATE_START;
    m_timer = 0.0f;
    m_count = -1;
    for (int i = 0; i < kScorePartCount; i++) {
        m_scoreMaterials[i] = 0;
    }
}

void Score::UpdateModelMatrix() {
    Matrix34 matrix;

    m_charInfo->GetMatrix(&matrix);
    m_model->SetMatrix(&matrix);
}

void Score::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST) {
                param.m_result = ATTACK_RESULT_DESTROYED;
                if (ManagerTask::s_table != 0) {
                    ManagerTask::s_table->Reset(m_id);
                }
                return;
            }
            if (attack->m_kindFlags & ATTACK_KIND_JUMP) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
        }

        param.m_result = ATTACK_RESULT_DAMAGED;
        /* The copy of the attack's pointer is released before the table is checked. */
        {
            boost::weak_ptr<CharaColliAttack> weakAttack = param.m_attacker;

            if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
                m_attacker = attack->m_owner;
            }
        }

        if (ManagerTask::s_table != 0 &&
            !ManagerTask::s_table->IsState(m_id, GameEntry::STATE_STARTED)) {
            ManagerTask::s_table->Start(m_id);
            m_hitFlags.Set(HIT_FLAG_STARTED_GAME);
        }
    } else if (m_state == STATE_HIT_MOTION || m_state == STATE_ACT_MOTION) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST) {
                param.m_result = ATTACK_RESULT_DESTROYED;
                if (ManagerTask::s_table != 0) {
                    ManagerTask::s_table->Reset(m_id);
                }
                /* The original leaves this branch through a separate exit after releasing
                 * attack (a plain fall-through shares the release code). */
                return;
            }
        }
    }
}

void Score::SetupModel(int index) {
    m_model->CreateModel(index, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&Score::OnDamage, this, _1));
    }

    if (index == 2) {
        for (int i = 0; i < kScorePartCount; i++) {
            m_model->EnableMaterialSetting(i);
            m_scoreMaterials[i] = m_model->GetMaterialState(i);
        }
    }
}

void Score::ClearModel() {
    m_model->DisableAllMaterialSettings();
    m_model->DisableAllCollisionSettings();
    m_model->ReleaseAllMotions();
    m_model->DeleteAllModels();
}

bool Score::IsFinished() {
    if (m_owner != 0) {
        if (m_owner->MustFinish()) {
            Finish();
            return true;
        }

        /* A panel whose attack started the entry does not test the range while the entry stays
         * started. */
        if (m_hitFlags.Test(HIT_FLAG_STARTED_GAME) && ManagerTask::s_table != 0 &&
            ManagerTask::s_table->IsState(m_id, GameEntry::STATE_STARTED)) {
            return false;
        }

        if (m_owner->IsOutOfRange()) {
            Finish();
            return true;
        }
    }
    return false;
}

} // namespace ShootingGame

void ShootingGame::Score::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void ShootingGame::Score::Finalize() {}

void ShootingGame::Score::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Score(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Id", 1, 1, 255, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_shootingGameScoreGadgetTypeInfo = {
    "SHOOTING_PANEL",
    ShootingGame::Score::Initialize,
    ShootingGame::Score::Finalize,
    ShootingGame::Score::Create,
    0,
    0,
    0xC83,
    1,
    0,
    10,
    s_paramInfo,
};
