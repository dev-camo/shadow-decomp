/* BombServer (class name from RTTI; the gadget's descriptor is "BombServer"). File name inferred
 * from the class. Method names marked "(name inferred)" in the header are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Lab/BombServer.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Gadget/Common/Bomb.h"
#include "Game/Gadget/Common/HealingUnit.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The radius of the collision sphere (name inferred). */
static const float s_colliRadius = MetersToUnits(2.0f);

const char *BombServer::s_name = "BombServer";

BombServer::BombServer(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_WAIT_CLEAR) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BOMB_SERVER, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&BombServer::OnCommand, this, _1));
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "BOMBSERVER.BIN");
    SetupModel();
}

BombServer::~BombServer() {}

void BombServer::Initialize() {
    RequestResource("BOMBSERVER.BIN", REQUEST_BIN);
}

void BombServer::Finalize() {}

void BombServer::Create(SetAdapter *owner) {
    new BombServer(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void BombServer::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_WAIT_CLEAR: {
        /* Set to false when a character info in the collision sphere blocks the round
         * (inferred). */
        bool clear = true;
        CollisionResultList *hits = m_colli->GetHits();

        if (hits) {
            for (CollisionResultIterator iterator(hits->Begin()); iterator != hits->End();
                 iterator++) {
                boost::shared_ptr<CharInfo> charInfo = CharaColliManagerSingleton::Instance()
                                                           ->GetOwner((*iterator)->GetTarget())
                                                           .lock();

                if (charInfo) {
                    if (charInfo->IsPlayerOrNpc()) {
                        clear = false;
                        break;
                    }
                    /* 0xE and 0x4E are the ids that the Bomb and HealingUnit constructors
                     * (0x800F0BD4, 0x80109484) pass to GadgetCharInfo's: an item already in the
                     * sphere blocks the next round (inferred). */
                    if (charInfo->GetId() == CharInfo::ID_HEALING_UNIT ||
                        charInfo->GetId() == CharInfo::ID_BOMB) {
                        clear = false;
                        break;
                    }
                }
            }
        }

        if (clear) {
            m_timer -= dt;
            if (m_timer < 0.0f) {
                m_colli->SetRangeFlags(0x10302, -1);
                m_particleCtrl->Play(1);
                AudioManager::Instance()->Play(SE_Z6079_WARPUNIT, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_timer = 1.0f;
                m_state = STATE_WAIT_SPAWN;
            }
        }
        break;
    }

    case STATE_WAIT_SPAWN:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_colli->Disable(-1);
            if (m_params.type == TYPE_BOMB) {
                Bomb::Bomb::Create(&m_charInfo->m_position, &m_charInfo->m_rotation,
                                   m_owner->GetRangeWithMargin(),
                                   boost::weak_ptr<CharInfo>(m_charInfo));
                AudioManager::Instance()->Play(SE_Z6050_BOMBSERVER, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                HealingUnit::HealingUnit::Create(&m_charInfo->m_position, &m_charInfo->m_rotation,
                                                 m_owner->GetRangeWithMargin(),
                                                 boost::weak_ptr<CharInfo>(m_charInfo));
                AudioManager::Instance()->Play(SE_Z6051_HEELSERVER, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
            m_timer = 0.5f;
            m_state = STATE_COOLDOWN;
        }
        break;

    case STATE_COOLDOWN:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            AudioManager::Instance()->Play(SE_Z6052_GOODJOB, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_state = STATE_IDLE;
        }
        break;
    }

    m_model->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void BombServer::ResetFromOwner(SetAdapter *owner) {
    BombServerParams previous = m_params;

    ReadOwner(owner);

    if (m_params.type != previous.type) {
        m_model->DeleteAllModels();
        m_state = STATE_WAIT_CLEAR;
        m_timer = 0.0f;
        SetupModel();
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void BombServer::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_timer = 0.0f;
}

void BombServer::SetupModel() {
    m_model->CreateModel(m_params.type, 0);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();

    /* The holder is destroyed before the call to PlayExternal. */
    {
        WeakGadgetParticleCtrl weakParticleCtrl;

        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }

    m_particleCtrl->PlayExternal(2);

    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, s_colliRadius, 0x50100, CULLING_GROUP_8, 0, g_zeroVector);
    if (m_state != STATE_WAIT_CLEAR) {
        m_colli->Disable(-1);
    }
}

void BombServer::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
}

void BombServer::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_USE:
        if (m_state == STATE_IDLE || m_state == STATE_COOLDOWN) {
            m_state = STATE_WAIT_CLEAR;
            m_colli->Enable(-1);
            m_colli->SetRangeFlags(0x50100, -1);
            m_timer = 4.0f;
        }
        break;
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "Type 0:Bomb 1:HealUnit", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_bombServerGadgetTypeInfo = {
    "BombServer",
    BombServer::Initialize,
    BombServer::Finalize,
    BombServer::Create,
    0,
    0,
    0x1006,
    1,
    0,
    10,
    s_paramInfo,
};
