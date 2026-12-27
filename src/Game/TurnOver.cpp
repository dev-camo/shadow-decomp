/* The TANK and TURNOVER gadgets (class described in Game/TurnOver.h). File name inferred from the
 * namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The character info's command handler and the probe's two callbacks are boost::function objects
 * built with boost::bind(&TurnOverTask::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
#include <cstdio>
#include "Game/TurnOver.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/UnkFrameSearch_80169E8C.h"
#include "Game/fn_80169BB0.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/MotionControl.h"
#include "Game/ResourceManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The range that UpdateLineTarget gives the line target (name inferred). */
static const float s_lineTargetRange = MetersToUnits(2.0f);

namespace TurnOver {

TurnOverTask::TurnOverTask(Task *parent, SetAdapter *owner, ResourceKey modelKey,
                           const char *fileName)
    : Gadget(parent, owner) {
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_TURN_OVER, CharInfo::CATEGORY_GADGET, "TurnOver");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&TurnOverTask::OnCommand, this, _1));
    ReadOwner(owner);

    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(modelKey, fileName));
    m_modelIndex = m_params.model;
    m_model = CreateGadgetModelInfo(modelKey, fileName);
    m_model->CreateModel(m_modelIndex, 0);
    m_model->SetupMotion(m_modelIndex);
    m_model->EnableMotionYMove();
    m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo),
                                    m_modelIndex);
    CreateProbe();

    if (m_charCollision.get() != 0) {
        m_charCollision->m_probe->UnkSlot2(-1);
    }

    m_lineTarget = fn_801E29D8(boost::weak_ptr<CharInfo>(m_charInfo), 0x40);

    /* ResetFromOwner repeats the model calls above and this search after it changes the model
     * entry; the original has the code in place in both functions, and an inline helper for the
     * search stays out of line here (its body calls inline code: the search's constructor and the
     * smart pointer's operator->). */
    UnkFrameSearch_80169E8C search;

    /* The original clears the frame before each search, also before the first one, after the
     * search's constructor has already cleared it (USA (GUPE8P) stores at 0x80126FAC and
     * 0x80126FC4). */
    search.id = 1000;
    search.frame = 0;
    m_model->ForAllParts(fn_80169E8C, &search);
    m_frame1000 = search.frame;
    search.id = 1001;
    search.frame = 0;
    m_model->ForAllParts(fn_80169E8C, &search);
    m_frame1001 = search.frame;

    UpdateLineTarget();
    UpdatePositions();
}

TurnOverTask::~TurnOverTask() {
    ReleaseProbe();
}

void TurnOverTask::UpdateBody(float dt) {
    m_model->Update(dt);

    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }

    switch (m_state) {
    case STATE_RESET:
        if (m_model.get() != 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
        }

        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(4);
        }

        m_state = STATE_IDLE;
        break;
    case STATE_LIFTING:
        if (!m_soundFlags.Test(1)) {
            m_timer -= dt;
            if (m_timer <= 0.0f) {
                PlaySound(0);
                m_soundFlags.Set(1);
            }
        }
        break;
    case STATE_CANCELLING:
        if (m_model->IsMotionEnd(m_modelIndex)) {
            m_state = STATE_IDLE;

            if (m_particleCtrl.get() != 0) {
                m_particleCtrl->Play(1);
            }

            fn_80169B80(5, &m_charInfo->m_position);
            PlaySound(1);
        }
        break;
    case STATE_TURNING:
        if (m_motion.expired()) {
            m_state = STATE_WAITING;

            if (m_charCollision.get() != 0) {
                m_charCollision->m_probe->UnkSlot2(-1);
            }

            fn_80169AEC(8, 2.0f, &m_charInfo->m_position);
        } else {
            boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock();

            if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
                m_state = STATE_WAITING;

                if (m_charCollision.get() != 0) {
                    m_charCollision->m_probe->UnkSlot2(-1);
                }
            }

            /* stMtnGetEventData copies the data of the motion's events 0x5001 and 0x5000 into these
             * buffers; their first words are a sound id and the number passed to the particle
             * control's Play. The two-word size is inferred from the 8-byte stack slots that the
             * original gives each buffer. */
            u32 sound[2];

            if (stMtnGetEventData(motion.get(), 0, 0x5001, sound, 0) != 0) {
                AudioManager::Instance()->Play(sound[0], &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }

            s32 emitterNum[2];

            if (stMtnGetEventData(motion.get(), 0, 0x5000, emitterNum, 0) != 0) {
                if (m_particleCtrl.get() != 0) {
                    m_particleCtrl->Play(emitterNum[0]);
                }
            }
        }
        break;
    case STATE_WAITING:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_timer = 1.5f;
            m_model->StartBlink(-1.0f);
            m_state = STATE_FINISHING;
        }
        break;
    case STATE_FINISHING:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            Deactivate();
            Finish();
        }
        break;
    }

    UpdatePositions();
}

void TurnOverTask::ResetFromOwner(SetAdapter *owner) {
    s32 previousModel = m_params.model;

    ReadOwner(owner);

    if (previousModel != m_params.model) {
        m_particleCtrl.reset();
        ReleaseProbe();
        m_model->DisableAllCollisionSettings();
        m_model->ReleaseAllMotions();
        m_model->DeleteAllModels();

        if (!m_model->HasModel(m_params.model)) {
            return;
        }

        m_modelIndex = m_params.model;
        m_model->CreateModel(m_modelIndex, 0);
        m_model->SetupMotion(m_modelIndex);
        m_model->EnableMotionYMove();
        m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo),
                                        m_modelIndex);

        UnkFrameSearch_80169E8C search;

        search.id = 1000;
        search.frame = 0;
        m_model->ForAllParts(fn_80169E8C, &search);
        m_frame1000 = search.frame;
        search.id = 1001;
        search.frame = 0;
        m_model->ForAllParts(fn_80169E8C, &search);
        m_frame1001 = search.frame;
    }

    /* Queues a debug cross at each end of the line target's segment and a debug line between
     * them. The ends are computed as in UpdatePositions; the original has that code in place in
     * both functions, and an inline helper for it stays out of line here (it uses the vector's
     * inline constructor). */
    RwMatrix *startMatrix = RwFrameGetLTM(m_frame1000);
    Vector3 start(startMatrix->pos.x, startMatrix->pos.y, startMatrix->pos.z);
    RwMatrix *endMatrix = RwFrameGetLTM(m_frame1001);
    Vector3 end(endMatrix->pos.x, endMatrix->pos.y, endMatrix->pos.z);

    start.y += 1.0f;
    end.y += 1.0f;
    DrawDebugCross(start, 10.0f);
    DrawDebugCross(end, 10.0f);
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    UpdatePositions();
    UpdateLineTarget();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    if (m_charCollision.get() != 0) {
        m_charCollision->DrawDebug();
    }
}

void TurnOverTask::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_RESET;
}

void TurnOverTask::UpdatePositions() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);

    RwMatrix *startMatrix = RwFrameGetLTM(m_frame1000);
    Vector3 start(startMatrix->pos.x, startMatrix->pos.y, startMatrix->pos.z);
    RwMatrix *endMatrix = RwFrameGetLTM(m_frame1001);
    Vector3 end(endMatrix->pos.x, endMatrix->pos.y, endMatrix->pos.z);

    start.y += 1.0f;
    end.y += 1.0f;

    /* Matching workaround: the segment is a named local, so its construction (USA (GUPE8P)
     * 0x8012634C) comes before the load of m_lineTarget (0x80126350), as in the original; passed
     * as a temporary, the line target is read first and 10 words differ. Revisit if another form
     * gives the original's order. */
    Line segment(start, end);

    fn_801E2C9C(m_lineTarget.get(), segment);
}

void TurnOverTask::UpdateLineTarget() {
    if (m_lineTarget.get() != 0) {
        m_lineTarget->SetRange(s_lineTargetRange);

        Vector3 axis(0.0f, 0.0f, 1.0f);
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.RotateY(m_charInfo->m_rotation.y);

        axis = matrix * axis;
        fn_801E73B0(m_lineTarget.get(), axis);
    }
}

void TurnOverTask::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 14:
        if (m_state == STATE_IDLE) {
            m_state = STATE_LIFTING;
            m_timer = 0.2f;
            m_soundFlags.Reset(1);
            m_model->RequestMotion(m_modelIndex, 1);
            UpdatePositions();

            if (m_particleCtrl.get() != 0) {
                m_particleCtrl->Play(1);
            }
        }
        break;
    case 13:
        if (m_state == STATE_LIFTING) {
            m_user = static_cast<UseCommand &>(command).m_user;
            m_state = STATE_TURNING;
            m_timer = 2.0f;
            m_model->RequestMotion(m_modelIndex, 2);
            UpdatePositions();
            m_motion = m_model->GetMotionPlayWork(m_modelIndex);

            if (m_particleCtrl.get() != 0) {
                m_particleCtrl->Play(2);
            }

            if (m_charCollision.get() != 0) {
                m_charCollision->m_probe->UnkSlot1(-1);
            }
        }
        break;
    case 15:
        if (m_state == STATE_LIFTING) {
            m_user.reset();
            m_state = STATE_CANCELLING;
            m_model->RequestMotion(m_modelIndex, 3);
            UpdatePositions();
        }
        break;
    case 28:
        if (boost::shared_ptr<CharInfo> user = m_user.lock()) {
            ScoreCommand &score = static_cast<ScoreCommand &>(command);

            user->ReceiveCommand(new ScoreCommand(score.m_darkScore, score.m_normalScore,
                                                  score.m_heroScore, score.m_darkGauge,
                                                  score.m_heroGauge));
        }
        break;
    }
}

void TurnOverTask::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack = param.m_defender.lock();

    if (attack.get() != 0) {
        boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();

        if (attacker.get() != 0 && attacker->GetCategory() == CharInfo::CATEGORY_PLAYER) {
            param.m_isCancelled = true;
            /* Matching workaround: the explicit return gives this path its own copy of the two
             * smart pointers' destructor calls and a branch to the epilogue, as in the original
             * (USA (GUPE8P) 0x80125FAC, 0x80125FB8 and 0x80125FBC); without it the path falls
             * through to the shared destructor calls (0x80125FC8, 0x80125FD4) and the function is
             * 45 words long instead of 52. Revisit if a form without the early return matches. */
            return;
        }
    }
}

void TurnOverTask::OnHitAfter(AttackCallbackParam &param) {}

void TurnOverTask::CreateProbe() {
    void *collision = m_model->GetCollisionData(m_modelIndex);
    boost::weak_ptr<_stMtnPlayWork> motionWeak = m_model->GetMotionPlayWork(m_modelIndex);

    if (collision != 0) {
        if (boost::shared_ptr<_stMtnPlayWork> motion = motionWeak.lock()) {
            boost::shared_ptr<CharaColliBase> probe =
                CharaColliManagerSingleton::Instance()->CreateGeneralBone(
                    m_charInfo, collision, motion.get(), CULLING_GROUP_PLAYER_ATTACK, 0);
            boost::weak_ptr<CharaColliAttack> attackWeak =
                CharaColliManagerSingleton::Instance()->CreateAttack(probe);

            if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
                attack->SetAttack(3, 999.0f,
                                  ATTACK_KIND_BULLET | ATTACK_KIND_STICK | ATTACK_KIND_LASER |
                                      ATTACK_KIND_EXPLOSION | ATTACK_KIND_HOMING_BULLET,
                                  AttackCallback(boost::bind(&TurnOverTask::OnHitBefore, this, _1)),
                                  AttackCallback(boost::bind(&TurnOverTask::OnHitAfter, this, _1)));
            }

            m_charCollision = CreateGadgetCharCollision(probe);
        }
    }
}

void TurnOverTask::ReleaseProbe() {
    m_charCollision.reset();
}

void TurnOverTask::PlaySound(int sound) {
    switch (sound) {
    case 0: {
        const char *modelName = m_model->GetModelName();
        char name[64];

        sprintf(name, "%s_liftup", modelName);

        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo != 0) {
            AudioManager::Instance()->Play(soundInfo->soundId, 0, 0);
        }
        break;
    }
    case 1: {
        const char *modelName = m_model->GetModelName();
        char name[64];

        sprintf(name, "%s_cancel", modelName);

        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo != 0) {
            AudioManager::Instance()->Play(soundInfo->soundId, 0, 0);
        }
        break;
    }
    }
}

} // namespace TurnOver

extern "C" void fn_80125620(void) {
    RequestResource("TURNOVER.BIN", REQUEST_BIN);
}

extern "C" void fn_8012561C(void) {}

void TurnOver::TurnOverTask::CreateTurnOver(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new TurnOverTask(parent, owner, RESOURCE_STAGE_GADGET, "TURNOVER.BIN");
}

extern "C" void fn_8012558C(void) {
    RequestResource("TANK.BIN", REQUEST_BIN);
}

extern "C" void fn_80125588(void) {}

void TurnOver::TurnOverTask::CreateTank(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new TurnOverTask(parent, owner, RESOURCE_COMMON_GADGET, "TANK.BIN");
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "blast", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80527E0C = {
    "TURNOVER", fn_80125620, fn_8012561C, TurnOver::TurnOverTask::CreateTurnOver, 0, 0, 0x23, 1,
    0,          10,          s_paramInfo,
};

GadgetTypeInfo lbl_80527E30 = {
    "TANK", fn_8012558C, fn_80125588, TurnOver::TurnOverTask::CreateTank, 0, 0, 0x21, 1,
    0,      10,          s_paramInfo,
};
