/* The ArtWork::Ornament gadget (class described in ArtWorkOrnament.h): the descriptors "ART WORK"
 * (ARTISTWORK.BIN) and "ART WORK ZONE" (ARTWORKZONE.BIN). The file name is inferred from the class
 * and its namespace: most files of this folder are linked in alphabetical order, and this one
 * stands in front of Balloon.cpp. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Common/ArtWorkOrnament.h"
#include "Game/Gadget/GadgetBuilderCrashInfoCtrl.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionEventId.h"
#include "Game/Common/TaskManager.h"
#include "boost/weak_ptr.hpp"

const char *ArtWork::Ornament::s_name = "Ornament";

ArtWork::Ornament::Ornament(Task *parent, SetAdapter *owner, const char *fileName)
    : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ORNAMENT, CharInfo::CATEGORY_GADGET);
    m_loadedModelIndex = m_params.model;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, fileName);
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, fileName));
    if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_params.model)) {
        MarkError();
        Deactivate();
        Finish();
        return;
    }

    m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_params.model);
    m_model->CreateModel(m_crashInfo->GetModelName(), 0);
    const char *modelName = m_crashInfo->GetModelName();
    const char *collisionName = m_crashInfo->GetCollisionName();
    if (m_model->SetupMotion(modelName)) {
        m_model->EnableMotionYMove();
        m_model->RequestMotion(modelName, 1);
        m_hasMotion = true;
        if (collisionName) {
            m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo),
                                            modelName);
        }
    } else {
        m_hasMotion = false;
        if (collisionName) {
            m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo));
        }
    }
    ReadOwner(m_owner);
    UpdateModelMatrix();
    SetName(m_model->GetModelName());
}

ArtWork::Ornament::~Ornament() {
    m_particleCtrl.reset();
    m_sound.Stop();
}

void ArtWork::Ornament::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
    switch (m_state) {
    case STATE_START: {
        m_state = STATE_ACTIVE;
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();
            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayRefExternal(-1);
        }
        const char *modelName = m_crashInfo->GetModelName();
        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, modelName);
        if (soundInfo) {
            Vector3 position(soundInfo->offset.x, soundInfo->offset.y, soundInfo->offset.z);
            position += m_charInfo->m_position;
            m_sound = PlayLoopAt(static_cast<u16>(soundInfo->soundId), &position, this);
        }
        break;
    }
    case STATE_ACTIVE:
        if (m_hasMotion) {
            boost::shared_ptr<_stMtnPlayWork> motion =
                m_model->GetMotionPlayWork(m_crashInfo->GetModelName()).lock();
            if (motion) {
                _stMtnPlayWork *control = motion.get();
                unsigned short eventId;
                void *payload;
                while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                    if (eventId == MOTION_EVENT_SOUND_FRAME) {
                        u32 *sound = static_cast<u32 *>(payload);
                        AudioManager::Instance()->Play(static_cast<u16>(*sound),
                                                       &m_charInfo->m_position, 0,
                                                       SE_OPTION_POSITION);
                    }
                    control = 0;
                }
            }
        }
        break;
    case STATE_UNUSED_2:
        break;
    }
    UpdateModelMatrix();
}

void ArtWork::Ornament::ResetFromOwner(SetAdapter *owner) {
    int previousModel = m_params.model;
    ReadOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        if (m_params.model != previousModel) {
            m_particleCtrl.reset();
            m_sound.Stop();
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_crashInfo.reset();
            if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_params.model)) {
                return;
            }
            m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_params.model);
            m_loadedModelIndex = m_params.model;
            m_model->CreateModel(m_crashInfo->GetModelName(), 0);
            const char *modelName = m_crashInfo->GetModelName();
            const char *collisionName = m_crashInfo->GetCollisionName();
            if (m_model->SetupMotion(modelName)) {
                m_model->EnableMotionYMove();
                m_model->RequestMotion(modelName, 1);
                if (collisionName) {
                    m_model->EnableCollisionSetting(
                        collisionName, boost::weak_ptr<CharInfo>(m_charInfo), modelName);
                }
            } else if (collisionName) {
                m_model->EnableCollisionSetting(collisionName,
                                                boost::weak_ptr<CharInfo>(m_charInfo));
            }
        }
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ArtWork::Ornament::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
}

void ArtWork::Ornament::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;
        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.Scale(m_params.scaleX, m_params.scaleY, m_params.scaleZ);
        m_model->SetMatrix(&matrix);
    }
}

void ArtWork::Ornament::Initialize() {
    RequestResource("ARTISTWORK.BIN", REQUEST_BIN);
}
void ArtWork::Ornament::Finalize() {}
void ArtWork::Ornament::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    new ArtWork::Ornament(parent, owner, "ARTISTWORK.BIN");
}
void ArtWork::Ornament::InitializeZone() {
    RequestResource("ARTWORKZONE.BIN", REQUEST_BIN);
}
void ArtWork::Ornament::FinalizeZone() {}
void ArtWork::Ornament::CreateZone(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    new ArtWork::Ornament(parent, owner, "ARTWORKZONE.BIN");
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, -65536, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale X", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Y", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Z", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};
GadgetTypeInfo g_ornamentGadgetTypeInfo = {
    "ART WORK",
    ArtWork::Ornament::Initialize,
    ArtWork::Ornament::Finalize,
    ArtWork::Ornament::Create,
    0,
    0,
    0x2588,
    1,
    0,
    10,
    s_paramInfo,
};
GadgetTypeInfo g_ornamentZoneGadgetTypeInfo = {
    "ART WORK ZONE",
    ArtWork::Ornament::InitializeZone,
    ArtWork::Ornament::FinalizeZone,
    ArtWork::Ornament::CreateZone,
    0,
    0,
    0x2590,
    1,
    0,
    10,
    s_paramInfo,
};
