/* The EGG_BALLOON gadget (classes described in Game/EggBalloon.h): EggBalloon::SetEggBalloon and
 * the functions that create and destroy it together with its EggBalloonController::Controller. File
 * name inferred from the namespace. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first).
 *
 * The attack object's callback is a boost::function object built with
 * boost::bind(&SetEggBalloon::OnDamage, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/EggBalloon.h"
#include "Game/AdjustAngle.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EggBalloonController.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/Target.h"
#include "Game/GadgetUtility.h"
#include "Game/MissionManager.h"
#include "Game/MessageManager.h"
#include "Game/GiMissionTarget.h"
#include "Game/Bullet.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ClumpUtility.h"
#include "Game/ResourceRequest.h"
#include "Game/ThrowBomb.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The model file of SetEggBalloon; the descriptor's load hook passes the same string. */
static const char *s_fileName = "EGGBALLOON.BIN";

/* Half a turn. The file's start-up function (USA 0x80147AC0) initialises it and nothing in the
 * file reads it; the declaration that produced it is unknown. */
static const float s_halfTurn = DegreesToRadians(180.0f);

/* What FindFrames and FindMatrixFrames pass to FindPartChildFrame (name inferred): the id of a
 * frame to look for below the frame of the part whose id is partId, and the frame found. Its
 * constructor sets both ids to -1 and the frame to null. */
struct PartChildFrameSearch {
    PartChildFrameSearch() : frameId(-1), partId(-1), frame(0) {}

    /* 0x0 */ s32 frameId;
    /* 0x4 */ s32 partId;
    /* 0x8 */ RwFrame *frame;
};
CHECK_SIZEOF(PartChildFrameSearch, 0xC);

/* The part callback (name inferred): for the part whose id equals the searched part id, looks up
 * the searched frame id below the frame of its clump (nRenderWare::SearchFrameFromFrameID) and
 * stops the walk once a frame is found. */
static GadgetModelPart *FindPartChildFrame(GadgetModelPart *part, void *userData) {
    PartChildFrameSearch *search = static_cast<PartChildFrameSearch *>(userData);

    if (search != 0 && part->clump != 0 && part->id == search->partId) {
        search->frame = nRenderWare::SearchFrameFromFrameID(
            static_cast<RwFrame *>(part->clump->object.parent), search->frameId);
        if (search->frame != 0) {
            return 0;
        }
    }
    return part;
}

namespace EggBalloon {

SetEggBalloon::SetEggBalloon() : m_health(400.0f) {}

SetEggBalloon::~SetEggBalloon() {
    ReleaseFrames();
}

void SetEggBalloon::Initialize() {
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_EGG_BALLOON, CharInfo::CATEGORY_GADGET, "SetEggBalloon");

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_fileName);
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->RequestMotion(0, 1);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> attackRef = m_model->CreateAttack(0);

    if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&SetEggBalloon::OnDamage, this, _1));
    }

    FindFrames(0);

    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
    m_missionTarget->SetVisible(true);
    m_missionTarget->SetFarDistance(300.0f);

    FindMatrixFrames(0);
    UpdateModelMatrix();

    m_hitTimer = 0.0f;
    m_fireTime = 0.0f;
    m_shotTimer = 0.0f;
    m_shotInterval = 1.0f;
    m_timer = 0.0f;
    m_state = STATE_START;
    m_flags.Clear();

    for (int i = 0; i < 6; i++) {
        m_angles[i].Clear();
    }
}

void SetEggBalloon::UnkSlot3() {}

void SetEggBalloon::Update(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_damageParticleCtrl.get() != 0) {
        m_damageParticleCtrl->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    bool running = true;
    if (GadgetUtility::IsEventAction()) {
        running = false;
    }

    m_hitTimer -= dt;
    if (m_hitTimer < 0.0f) {
        m_hitTimer = 0.0f;
    }

    if (running) {
        m_fireTime -= dt;
        if (m_fireTime < 0.0f) {
            m_fireTime = 0.0f;
        }
        m_shotTimer -= dt;
        if (m_shotTimer < 0.0f) {
            m_shotTimer = 0.0f;
        }
    }

    switch (m_state) {
    case STATE_START:
        if (m_model.get() != 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(666);
        }
        m_state = STATE_STAGE0;
        break;

    case STATE_STAGE0:
        if (m_health < 300.0f) {
            SetStage(STAGE_DAMAGE_25);
            m_state = STATE_STAGE1;

            int branch = GetMessageBranch(MissionManager::Instance()->m_selected);
            if (branch != -1) {
                MessageManager::Instance()->EntryMessage(0x430, branch, 0, 0);
            }
        }
        break;

    case STATE_STAGE1:
        if (m_health < 200.0f) {
            SetStage(STAGE_DAMAGE_50);
            m_state = STATE_STAGE2;

            int branch = GetMessageBranch(MissionManager::Instance()->m_selected);
            if (branch != -1) {
                MessageManager::Instance()->EntryMessage(0x431, branch, 0, 0);
            }
        }
        break;

    case STATE_STAGE2:
        if (m_health < 100.0f) {
            SetStage(STAGE_DAMAGE_75);
            m_state = STATE_STAGE3;

            int branch = GetMessageBranch(MissionManager::Instance()->m_selected);
            if (branch != -1) {
                MessageManager::Instance()->EntryMessage(0x432, branch, 0, 0);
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
        m_timer = 2.0f;
        m_state = STATE_COUNTDOWN;
        break;

    case STATE_COUNTDOWN:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            m_state = STATE_FINISHED;
            m_flags.Set(FLAG_FINISHED);
            m_flags.Reset(FLAG_FIRE_RIGHT_GUN);
            m_flags.Reset(FLAG_FIRE_LEFT_GUN);
            m_flags.Reset(FLAG_BOMB_ATTACK);
            m_flags.Reset(FLAG_FAN_ATTACK);
        }
        break;

    case STATE_FINISHED:
        break;
    }

    if (running) {
        Aim();
        if (m_fireTime > 0.0f) {
            Fire();
        }
    }
}

void SetEggBalloon::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }

    for (int i = 0; i < 6; i++) {
        RotateY(m_aimFrames[i], rwCOMBINEREPLACE, m_angles[i].y);
        RotateX(m_aimFrames[i], rwCOMBINEPOSTCONCAT, m_angles[i].x);
        RwFrameTransform(m_aimFrames[i], &m_aimMatrices[i], rwCOMBINEPOSTCONCAT);
    }

    if (m_missionTarget.get() != 0) {
        Vector3 position(m_charInfo->m_position);

        position.y += -105.0f;
        m_missionTarget->SetPosition(position);
    }

    for (int i = 0; i < 6; i++) {
        if (m_targets[i].get() != 0) {
            RwMatrix *ltm = RwFrameGetLTM(m_aimFrames[i]);
            Vector3 position(ltm->pos.x, ltm->pos.y, ltm->pos.z);

            m_targets[i]->SetPosition(position);
        }
    }
}

bool SetEggBalloon::IsFinished() {
    return m_flags.Test(FLAG_FINISHED);
}

void SetEggBalloon::UnkSlot7() {}

void SetEggBalloon::UnkSlot8() {
    if (m_health < 100.0f) {
        if (m_damageParticleCtrl.get() != 0) {
            m_damageParticleCtrl->PlayRefExternal(75);
        }
    } else if (m_health < 200.0f) {
        if (m_damageParticleCtrl.get() != 0) {
            m_damageParticleCtrl->PlayRefExternal(50);
        }
    } else if (m_health < 300.0f) {
        if (m_damageParticleCtrl.get() != 0) {
            m_damageParticleCtrl->PlayRefExternal(25);
        }
    }

    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->PlayRefExternal(666);
    }
}

void SetEggBalloon::OnDamage(AttackCallbackParam &param) {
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

        if (m_health > 0.0f) {
            param.m_result = ATTACK_RESULT_DAMAGED;

            if (m_flags.Test(FLAG_HIT_SOUND)) {
                AudioManager::Instance()->Play(SE_Z5079_BESHOT2, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_flags.Reset(FLAG_HIT_SOUND);
            } else {
                AudioManager::Instance()->Play(SE_Z5078_BESHOT1, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_flags.Set(FLAG_HIT_SOUND);
            }
        } else {
            param.m_result = ATTACK_RESULT_DESTROYED;
        }
    }
}

void SetEggBalloon::SetStage(Stage stage) {
    switch (stage) {
    case STAGE_DAMAGE_25:
        ReleaseFrames();
        m_damageParticleCtrl.reset();
        m_particleCtrl.reset();

        m_model->ReleaseAllMotions();
        m_model->DeleteAllModels();
        m_model->CreateModel(1, 0);
        m_model->SetupMotion(1);
        m_model->EnableMotionYMove();
        m_model->RequestMotion(1, 1);
        FindFrames(1);
        FindMatrixFrames(1);
        UpdateModelMatrix();

        if (m_model.get() != 0) {
            WeakGadgetParticleCtrl weakParticleCtrl;

            m_damageParticleCtrl = CreateGadgetParticleCtrl();
            weakParticleCtrl.ptr = m_damageParticleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);

            m_particleCtrl = CreateGadgetParticleCtrl();
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }

        if (m_damageParticleCtrl.get() != 0) {
            m_damageParticleCtrl->Play(25);
            m_damageParticleCtrl->PlayRefExternal(25);
        }
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(666);
        }
        AudioManager::Instance()->Play(SE_Z5080_EBEXPLOSION, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;

    case STAGE_DAMAGE_50:
        if (m_damageParticleCtrl.get() != 0) {
            m_damageParticleCtrl->Play(25);
            m_damageParticleCtrl->Play(50);
            m_damageParticleCtrl->PlayRefExternal(50);
        }
        AudioManager::Instance()->Play(SE_Z5080_EBEXPLOSION, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;

    case STAGE_DAMAGE_75:
        if (m_damageParticleCtrl.get() != 0) {
            m_damageParticleCtrl->Play(25);
            m_damageParticleCtrl->Play(50);
            m_damageParticleCtrl->Play(75);
            m_damageParticleCtrl->PlayRefExternal(75);
        }
        AudioManager::Instance()->Play(SE_Z5080_EBEXPLOSION, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;

    case STAGE_DESTROYED:
        if (m_damageParticleCtrl.get() != 0) {
            m_damageParticleCtrl->Play(100);
        }
        AudioManager::Instance()->Play(SE_Z5080_EBEXPLOSION, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    }
}

/* Matching workaround: the tables below are defined here, before the functions that use them, not
 * at the top of the file. The original's .rodata has the name of the bound damage callback's type
 * (created when Initialize, defined above, is parsed) before these tables; defined at the top they
 * come before it. Revisit if the original order of the file's definitions is found. */
/* The ids of the drop frames (name inferred). */
static const s32 s_dropFrameIds[2] = {0x1E, 0x14};
/* The ids of the parts whose frame 10 FindFrames keeps as shot frames, by set (name inferred). */
static const s32 s_shotPartIds[2][6] = {{1, 2, 3, 4, 5, 6}, {8, 9, 10, 11, 12, 13}};
/* The ids of the frames that FindFrames keeps as sight frames (name inferred). */
static const s32 s_sightFrameIds[6] = {1, 2, 3, 4, 5, 6};

void SetEggBalloon::FindFrames(int set) {
    GadgetUtility::FrameSearch dropSearch;

    for (int i = 0; i < 2; i++) {
        dropSearch.id = s_dropFrameIds[i];
        dropSearch.frame = 0;
        m_model->ForAllParts(GadgetUtility::FindFrame, &dropSearch);
        m_dropFrames[i] = dropSearch.frame;
    }

    PartChildFrameSearch shotSearch;

    for (int i = 0; i < 6; i++) {
        shotSearch.frameId = 10;
        shotSearch.partId = s_shotPartIds[set][i];
        shotSearch.frame = 0;
        m_model->ForAllParts(FindPartChildFrame, &shotSearch);
        m_shotFrames[i] = shotSearch.frame;
    }

    GadgetUtility::FrameSearch sightSearch;

    for (int i = 0; i < 6; i++) {
        sightSearch.id = s_sightFrameIds[i];
        sightSearch.frame = 0;
        m_model->ForAllParts(GadgetUtility::FindFrame, &sightSearch);
        m_sightFrames[i] = sightSearch.frame;
    }

    for (int i = 0; i < 6; i++) {
        m_targets[i] = Target::Create(Target::Status::Weapon | Target::Status::LookAt);
    }
}

void SetEggBalloon::Aim() {
    if (m_flags.Test(FLAG_AIM_RIGHT_GUN)) {
        AimAt(3, 6);
    } else if (m_flags.Test(FLAG_AIM_LEFT_GUN)) {
        AimAt(0, 3);
    } else {
        float step = DegreesToRadians(0.5f);

        for (int i = 0; i < 6; i++) {
            m_angles[i].y = AdjustAngle(0.0f, m_angles[i].y, step);
            m_angles[i].x = AdjustAngle(0.0f, m_angles[i].x, step);
        }
    }
}

void SetEggBalloon::AimAt(int first, int last) {
    Vector3 target(0.0f, 0.0f, 0.0f);
    boost::weak_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position);

    if (!nearest.expired()) {
        boost::shared_ptr<CharInfo> character = nearest.lock();

        target = character->m_position;
    }

    /* Matching workaround: the limits are declared before the step. Declared after it (y limits,
     * step, x limits), the step and the x limits take f31, f30 and f29 instead of the original's
     * f29, f31 and f30 (9 instructions differ). Revisit with the original's source order. */
    float minY = DegreesToRadians(-40.0f);
    float maxY = DegreesToRadians(40.0f);
    float minX = DegreesToRadians(-40.0f);
    float maxX = DegreesToRadians(40.0f);
    float step = DegreesToRadians(0.5f);

    for (int i = first; i < last; i++) {
        RwMatrix *ltm = RwFrameGetLTM(m_sightFrames[i]);
        Matrix34 matrix;

        matrix.values[0][0] = ltm->right.x;
        matrix.values[0][1] = ltm->up.x;
        matrix.values[0][2] = ltm->at.x;
        matrix.values[0][3] = ltm->pos.x;
        matrix.values[1][0] = ltm->right.y;
        matrix.values[1][1] = ltm->up.y;
        matrix.values[1][2] = ltm->at.y;
        matrix.values[1][3] = ltm->pos.y;
        matrix.values[2][0] = ltm->right.z;
        matrix.values[2][1] = ltm->up.z;
        matrix.values[2][2] = ltm->at.z;
        matrix.values[2][3] = ltm->pos.z;

        Vector3 local = matrix.Inverse() * target;
        Angle3 angles = ZAxisToRotation(&local);

        if (angles.y < minY) {
            angles.y = minY;
        } else if (angles.y > maxY) {
            angles.y = maxY;
        }
        if (angles.x < minX) {
            angles.x = minX;
        } else if (angles.x > maxX) {
            angles.x = maxX;
        }

        m_angles[i].y = AdjustAngle(angles.y, m_angles[i].y, step);
        m_angles[i].x = AdjustAngle(angles.x, m_angles[i].x, step);
    }
}

void SetEggBalloon::Fire() {
    if (m_flags.Test(FLAG_FIRE_RIGHT_GUN)) {
        if (m_shotTimer > 0.0f) {
            return;
        }
        m_shotTimer = FireShots();
    } else if (m_flags.Test(FLAG_FIRE_LEFT_GUN)) {
        if (m_shotTimer > 0.0f) {
            return;
        }
        m_shotTimer = FireShots();
    } else if (m_flags.Test(FLAG_BOMB_ATTACK)) {
        if (m_shotTimer > 0.0f) {
            return;
        }
        m_shotTimer = Drop();
    } else if (m_flags.Test(FLAG_FAN_ATTACK)) {
        /* The original tests the flag and does nothing for it (the body, if there was one, is
         * unknown; revisit if found). */
    }
}

/* The ids of the parts whose frame 0xC9 FindMatrixFrames keeps as aim frames, by set (name
 * inferred). */
static const s32 s_aimPartIds[2][6] = {{1, 2, 3, 4, 5, 6}, {8, 9, 10, 11, 12, 13}};

void SetEggBalloon::FindMatrixFrames(int set) {
    PartChildFrameSearch search;

    for (int i = 0; i < 6; i++) {
        search.frameId = 0xC9;
        search.partId = s_aimPartIds[set][i];
        search.frame = 0;
        m_model->ForAllParts(FindPartChildFrame, &search);
        m_aimFrames[i] = search.frame;
        m_aimMatrices[i] = search.frame->modelling;
    }
}

void SetEggBalloon::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case GadgetCommand::GadgetCommand::TYPE_ATTACK_START: {
        GadgetCommand::AttackStartCommand &start =
            static_cast<GadgetCommand::AttackStartCommand &>(command);

        switch (start.m_kind) {
        case GadgetCommand::AttackStartCommand::KIND_RIGHT_GUN:
            m_flags.Reset(FLAG_FIRE_LEFT_GUN);
            m_flags.Reset(FLAG_AIM_LEFT_GUN);
            m_flags.Reset(FLAG_BOMB_ATTACK);
            m_flags.Reset(FLAG_FAN_ATTACK);
            if (m_flags.Test(FLAG_FIRE_RIGHT_GUN)) {
                m_fireTime += start.m_time;
            } else {
                m_fireTime = start.m_time;
                m_flags.Set(FLAG_FIRE_RIGHT_GUN);
                m_flags.Set(FLAG_AIM_RIGHT_GUN);
            }
            m_shotInterval = start.m_interval;
            break;

        case GadgetCommand::AttackStartCommand::KIND_LEFT_GUN:
            m_flags.Reset(FLAG_FIRE_RIGHT_GUN);
            m_flags.Reset(FLAG_AIM_RIGHT_GUN);
            m_flags.Reset(FLAG_BOMB_ATTACK);
            m_flags.Reset(FLAG_FAN_ATTACK);
            if (m_flags.Test(FLAG_FIRE_LEFT_GUN)) {
                m_fireTime += start.m_time;
            } else {
                m_fireTime = start.m_time;
                m_flags.Set(FLAG_FIRE_LEFT_GUN);
                m_flags.Set(FLAG_AIM_LEFT_GUN);
            }
            m_shotInterval = start.m_interval;
            break;

        case GadgetCommand::AttackStartCommand::KIND_BOMB:
            m_flags.Reset(FLAG_FIRE_RIGHT_GUN);
            m_flags.Reset(FLAG_AIM_RIGHT_GUN);
            m_flags.Reset(FLAG_FIRE_LEFT_GUN);
            m_flags.Reset(FLAG_AIM_LEFT_GUN);
            m_flags.Reset(FLAG_FAN_ATTACK);
            if (m_flags.Test(FLAG_BOMB_ATTACK)) {
                m_fireTime += start.m_time;
            } else {
                m_fireTime = start.m_time;
                m_flags.Set(FLAG_BOMB_ATTACK);
            }
            m_shotInterval = start.m_interval;
            break;

        case GadgetCommand::AttackStartCommand::KIND_FAN:
            m_flags.Reset(FLAG_FIRE_RIGHT_GUN);
            m_flags.Reset(FLAG_AIM_RIGHT_GUN);
            m_flags.Reset(FLAG_FIRE_LEFT_GUN);
            m_flags.Reset(FLAG_AIM_LEFT_GUN);
            m_flags.Reset(FLAG_BOMB_ATTACK);
            if (m_flags.Test(FLAG_FAN_ATTACK)) {
                m_fireTime += start.m_time;
            } else {
                m_fireTime = start.m_time;
                m_flags.Set(FLAG_FAN_ATTACK);
            }
            break;
        }
        break;
    }

    case GadgetCommand::GadgetCommand::TYPE_ATTACK_END:
        m_flags.Reset(FLAG_FIRE_RIGHT_GUN);
        m_flags.Reset(FLAG_AIM_RIGHT_GUN);
        m_flags.Reset(FLAG_FIRE_LEFT_GUN);
        m_flags.Reset(FLAG_AIM_LEFT_GUN);
        m_flags.Reset(FLAG_BOMB_ATTACK);
        m_flags.Reset(FLAG_FAN_ATTACK);
        m_fireTime = 0.0f;
        break;
    }
}

float SetEggBalloon::Drop() {
    if (m_dropFrames[0] != 0) {
        RwMatrix *ltm = RwFrameGetLTM(m_dropFrames[0]);
        Vector3 position(ltm->pos.x, ltm->pos.y, ltm->pos.z);
        Vector3 velocity(0.0f, -1.0f, 0.0f);
        ThrowBombParam params;

        params.position = position;
        params.velocity = velocity;
        params.fuseTime = 5.0f;
        params.explodeOnTouch = false;
        SpawnThrowBomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget),
                       ThrowBomb::KIND_STANDARD, &params);
    }

    return m_shotInterval <= 0.0f ? 2.0f : m_shotInterval;
}

/* The direction of a shot in the space of its frame (name inferred). */
static const RwV3d s_shotDirection = {0.0f, 0.0f, 1.0f};

float SetEggBalloon::FireShots() {
    int first;
    int last;

    if (m_flags.Test(FLAG_FIRE_RIGHT_GUN)) {
        first = 3;
        last = 6;
    } else if (m_flags.Test(FLAG_FIRE_LEFT_GUN)) {
        first = 0;
        last = 3;
    } else {
        return 1.0f;
    }

    for (int i = first; i < last; i++) {
        if (m_shotFrames[i] != 0) {
            RwMatrix *ltm = RwFrameGetLTM(m_shotFrames[i]);
            RwV3d origin = ltm->pos;
            RwV3d forward = s_shotDirection;

            RwV3dTransformVector(&forward, &forward, ltm);

            Vector3 position(origin.x, origin.y, origin.z);
            Vector3 direction(forward.x, forward.y, forward.z);
            Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_charInfo),
                                               Weapon::Bullet::Side::Enemy, position, direction);
            Weapon::Bullet::Create(Weapon::Kind::EggBazooka, params);
        }
    }

    return m_shotInterval <= 0.0f ? 1.0f : m_shotInterval;
}

} // namespace EggBalloon

/* The controller of the current SetEggBalloon (name inferred).
 * Matching workaround: defined here rather than at the top of the file. The original's .sbss has
 * it after the three one-byte objects that the boost function code emitted for Initialize uses
 * and before the one of the shared_ptr constructor that CreateController uses; defined at the top
 * it comes before them. Revisit if the original order of the file's definitions is found. */
static EggBalloonController::Controller *s_controller;

namespace EggBalloon {

void CreateController() {
    boost::shared_ptr<PathObject> object = boost::shared_ptr<PathObject>(new SetEggBalloon());

    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Manager);

    s_controller = new EggBalloonController::Controller(parent, object);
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
    RequestResource("EGGBALLOON.BIN", REQUEST_BIN);
}

/* The descriptor's unload hook (name and namespace placement inferred). */
void Finalize() {}

boost::weak_ptr<CharInfo> SetEggBalloon::GetCharInfo() {
    return m_charInfo;
}

} // namespace EggBalloon

GadgetTypeInfo g_eggBalloonGadgetTypeInfo = {
    "EGG_BALLOON", EggBalloon::Initialize, EggBalloon::Finalize, 0, 0, 0, 0x1450, 1, 0x80, 10, 0,
};
