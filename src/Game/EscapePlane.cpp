/* The ESCAPE_PLANE gadget (classes described in Game/EscapePlane.h): EscapePlane::SetEscapePlane
 * and the functions that create and destroy it together with its EscapePlaneController::Controller.
 * File name inferred from the namespace. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The attack object's callback is a boost::function object built with
 * boost::bind(&SetEscapePlane::OnDamage, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/EscapePlane.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EscapePlaneController.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Target.h"
#include "Game/GadgetUtility.h"
#include "Game/MissionManager.h"
#include "Game/MessageManager.h"
#include "Game/GiMissionTarget.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "Game/RangeBase.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The model file of SetEscapePlane; the descriptor's load hook passes the same string. */
static const char *s_fileName = "ESCAPEPLANE.BIN";

/* The ids of the frames that FindFrames keeps (name inferred). */
static s32 s_frameIds[3] = {111, 222, 333};

/* The offset that UpdateModelMatrix negates for the hangar model's matrix (name inferred). The
 * file's start-up function initialises it. */
static Vector3 s_hangarOffset(0.186f, -59.141f, 6.969f);

/* The range that FindFrames gives each target, and what UpdateModelMatrix adds to the y of the
 * character info's position for m_missionTarget (names inferred). */
static const float s_targetRange = MetersToUnits(100.0f);
static const float s_missionTargetHeight = MetersToUnits(-5.0f);

namespace EscapePlane {

SetEscapePlane::SetEscapePlane() : m_health(800.0f) {}

SetEscapePlane::~SetEscapePlane() {
    ReleaseFrames();
}

void SetEscapePlane::Initialize() {
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ESCAPE_PLANE, CharInfo::CATEGORY_GADGET);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_fileName);
    m_model->CreateModel(0, 0);
    m_hangarModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_fileName);
    m_hangarModel->CreateModel(2, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> attackRef = m_model->CreateAttack(0);

    if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&SetEscapePlane::OnDamage, this, _1));
    }

    FindFrames();

    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Dark, GiMissionTarget::ORIENTATION_UPSIDE_DOWN);
    m_missionTarget->SetVisible(true);

    UpdateModelMatrix();

    m_timer = 0.0f;
    m_hitTimer = 0.0f;
    m_state = STATE_START;
    m_hitRangeId = 0;
    m_flags.Clear();

    if (m_model.get() != 0) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->PlayRefExternal(-1);
    }
}

void SetEscapePlane::UnkSlot3() {}

void SetEscapePlane::Update(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_hangarModel.get() != 0) {
        m_hangarModel->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    m_hitTimer -= dt;
    if (m_hitTimer < 0.0f) {
        m_hitTimer = 0.0f;
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_STAGE0;
        break;

    case STATE_STAGE0:
        if (m_health < 600.0f) {
            SetStage(STAGE_DAMAGE_25);
            m_state = STATE_STAGE1;

            int branch = GetMessageBranch(MissionManager::Instance()->m_selected);
            if (branch != -1) {
                MessageManager::Instance()->EntryMessage(0x4F2, branch, 0, 0);
            }
        }
        break;

    case STATE_STAGE1:
        if (m_health < 400.0f) {
            SetStage(STAGE_DAMAGE_50);
            m_state = STATE_STAGE2;

            int branch = GetMessageBranch(MissionManager::Instance()->m_selected);
            if (branch != -1) {
                MessageManager::Instance()->EntryMessage(0x4F3, branch, 0, 0);
            }
        }
        break;

    case STATE_STAGE2:
        if (m_health < 200.0f) {
            SetStage(STAGE_DAMAGE_75);
            m_state = STATE_STAGE3;

            int branch = GetMessageBranch(MissionManager::Instance()->m_selected);
            if (branch != -1) {
                MessageManager::Instance()->EntryMessage(0x4F4, branch, 0, 0);
            }
        }
        break;

    case STATE_STAGE3:
        if (m_health <= 0.0f) {
            SetStage(STAGE_DESTROYED);
            m_state = STATE_DEFEATED;
        }
        break;

    case STATE_DEFEATED:
        m_timer = 4.0f;
        m_state = STATE_COUNTDOWN;
        break;

    case STATE_COUNTDOWN:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_flags.Set(FLAG_FINISHED);
            m_state = STATE_FINISHED;
        }
        break;

    case STATE_FINISHED:
        break;
    }

    if (m_flags.Test(FLAG_STAGE_SOUND)) {
        AudioManager::Instance()->Play(SE_Z8052_PLANEFLAME_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }
}

void SetEscapePlane::UpdateModelMatrix() {
    if (m_hangarModel.get() != 0) {
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(m_charInfo->m_position);
        matrix.Translate(-s_hangarOffset);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_hangarModel->SetMatrix(&matrix);
    }

    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    for (int i = 0; i < 3; i++) {
        if (m_frames[i] != 0) {
            RwMatrix *ltm = RwFrameGetLTM(m_frames[i]);
            m_targets[i]->SetPosition(Vector3(ltm->pos.x, ltm->pos.y, ltm->pos.z));
        }
    }

    if (m_missionTarget.get() != 0) {
        Vector3 position(m_charInfo->m_position);

        position.y += s_missionTargetHeight;
        m_missionTarget->SetPosition(position);
    }
}

bool SetEscapePlane::IsFinished() {
    return m_flags.Test(FLAG_FINISHED);
}

void SetEscapePlane::UnkSlot7() {}

void SetEscapePlane::UnkSlot8() {
    if (m_health < 200.0f) {
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(75);
        }
    } else if (m_health < 400.0f) {
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(50);
        }
    } else if (m_health < 600.0f) {
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(25);
        }
    }
}

void SetEscapePlane::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_hitTimer > 0.0f) {
        return;
    }

    if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
        if ((attack->m_kindFlags &
             (ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET | ATTACK_KIND_STICK | ATTACK_KIND_LASER |
              ATTACK_KIND_EXPLOSION)) == 0) {
            return;
        }

        m_health -= param.m_damage;
        m_hitTimer = 0.5f;

        if (param.m_defenderRange != 0) {
            m_hitRangeId = param.m_defenderRange->m_id;
        } else {
            m_hitRangeId = 0;
        }

        if (m_health > 0.0f) {
            param.m_result = ATTACK_RESULT_DAMAGED;
            AudioManager::Instance()->Play(SE_Z8048_PLANEDAMAGE, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            param.m_result = ATTACK_RESULT_DESTROYED;
        }
    }
}

void SetEscapePlane::SetStage(Stage stage) {
    switch (stage) {
    case STAGE_DAMAGE_25:
        m_particleCtrl.reset();
        ReleaseFrames();
        m_model->DeleteAllModels();
        m_model->CreateModel(1, 0);
        FindFrames();
        UpdateModelMatrix();

        if (m_model.get() != 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(25);
        }
        AudioManager::Instance()->Play(SE_Z8050_PLANEEXPL2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;

    case STAGE_DAMAGE_50:
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Deactivate(25);
            m_particleCtrl->PlayRefExternal(50);
        }
        AudioManager::Instance()->Play(SE_Z8050_PLANEEXPL2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;

    case STAGE_DAMAGE_75:
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Deactivate(50);
            m_particleCtrl->PlayRefExternal(75);
        }
        AudioManager::Instance()->Play(SE_Z8050_PLANEEXPL2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;

    case STAGE_DESTROYED:
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Deactivate(75);
            m_particleCtrl->Play(100);
        }
        AudioManager::Instance()->Play(SE_Z8050_PLANEEXPL2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    }

    switch (stage) {
    case STAGE_DAMAGE_25:
    case STAGE_DAMAGE_50:
    case STAGE_DAMAGE_75:
        if (m_particleCtrl.get() != 0) {
            switch (m_hitRangeId) {
            case 1:
                m_particleCtrl->Play(2);
                break;
            case 3:
                m_particleCtrl->Play(4);
                break;
            case 5:
                m_particleCtrl->Play(6);
                break;
            }
        }
        break;
    }

    m_flags.Set(FLAG_STAGE_SOUND);
}

void SetEscapePlane::FindFrames() {
    GadgetUtility::FrameSearch search;

    for (int i = 0; i < 3; i++) {
        search.id = s_frameIds[i];
        search.frame = 0;
        m_model->ForAllParts(GadgetUtility::FindFrame, &search);
        m_frames[i] = search.frame;

        m_targets[i] = Target::Create(Target::Status::Weapon);
        m_targets[i]->SetRange(s_targetRange);
    }
}

void SetEscapePlane::ReleaseFrames() {
    for (int i = 0; i < 3; i++) {
        m_frames[i] = 0;
        if (m_targets[i].get() != 0) {
            Target::Release(m_targets[i]);
        }
    }
}

} // namespace EscapePlane

/* The controller of the current SetEscapePlane (name inferred).
 * Matching workaround: defined here rather than at the top of the file. The original's .sbss has
 * it after the three one-byte objects of the boost function templates that Initialize
 * instantiates (USA 0x805EFFCC-0x805EFFD4) and before the one of the shared_ptr constructor that
 * CreateController uses (0x805EFFDC); defined at the top it comes before the three. Revisit if the
 * original order of the file's definitions is found. */
static EscapePlaneController::Controller *s_controller;

namespace EscapePlane {

void CreateController() {
    boost::shared_ptr<PathObject> object = boost::shared_ptr<PathObject>(new SetEscapePlane());

    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Manager);

    s_controller = new EscapePlaneController::Controller(parent, object);
}

void DestroyController() {
    if (s_controller != 0) {
        delete s_controller;
        s_controller = 0;
    }
}

void ResumeController() {
    if (s_controller != 0) {
        s_controller->Resume();
    }
}

void RestartController() {
    if (s_controller != 0) {
        delete s_controller;
        s_controller = 0;
    }
    CreateController();
}

/* The descriptor's load hook: adds the model file to the list of resources to load (name and
 * namespace placement inferred). */
void Initialize() {
    RequestResource("ESCAPEPLANE.BIN", REQUEST_BIN);
}

/* The descriptor's unload hook (name and namespace placement inferred). */
void Finalize() {}

boost::weak_ptr<CharInfo> SetEscapePlane::GetCharInfo() {
    return m_charInfo;
}

} // namespace EscapePlane

GadgetTypeInfo g_escapePlaneGadgetTypeInfo = {
    "ESCAPE_PLANE", EscapePlane::Initialize, EscapePlane::Finalize, 0, 0, 0, 0x13EC, 1, 0x80, 10, 0,
};
