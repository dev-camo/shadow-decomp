/* The DOOR and MORPHDOOR gadgets: Door::SetDoor and Door::SetMorphDoor (behaviour in the class
 * comments). File name inferred from the namespace. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * SetDoor binds OnCommand to its character info's command unit with
 * boost::bind(&SetDoor::OnCommand, this, _1), and SetMorphDoor binds OnDraw to its draw layer with
 * boost::bind(&SetMorphDoor::OnDraw, this, _1); their managers, invokers and copy functions come
 * from the boost headers. */
#include <cstring>
#include "Game/Door.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/CharCommonCommand.h"
#include "Game/GadgetCharCollision.h"
#include "Game/SwitchManager.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/RpAtomicMCC.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "rw/rpworld.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace Door {

/* The numbers of the emitters in the door models (names inferred): the first two show whether the
 * door can be opened, the other two play when it starts to close or open. No door model on the USA
 * disc (GUPE8P) has EMITTER_CLOSE. */
enum { EMITTER_UNLOCKED = 501, EMITTER_LOCKED = 502, EMITTER_CLOSE = 503, EMITTER_OPEN = 504 };

const char *SetDoor::s_name = "SetDoor";

SetDoor::SetDoor(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DOOR, CharInfo::CATEGORY_GADGET);
}

SetDoor::~SetDoor() {
    if (m_probe.get() != 0) {
        CharaColliManagerSingleton::Instance()->Release(&m_probe);
    }
}

void SetDoor::Init() {
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SetDoor::OnCommand, this, _1));
    ReadOwner(m_owner);

    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "DOOR.BIN"));
    m_modelIndex = m_params.model;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "DOOR.BIN");
    m_model->CreateModel(m_modelIndex, 1);
    m_model->SetupMotion(m_modelIndex);
    m_model->EnableMotionYMove();
    m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo),
                                    m_modelIndex);

    Vector3 center(m_params.x, m_params.y + m_params.height, m_params.z);
    Vector3 size(m_params.width, m_params.height, m_params.depth);

    m_probe = CharaColliManagerSingleton::Instance()->CreateBox(m_charInfo, size, 0x40000,
                                                                CULLING_GROUP_TRIGGER, 0, center,
                                                                g_zeroRotation, ROTATE_ORDER_XYZ);
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

void SetDoor::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (m_params.type == SetDoorParams::TYPE_KEY) {
            SetState(STATE_LOCKED);
        } else {
            SetState(STATE_CLOSED);
        }

        m_particleCtrl.reset();
        m_particleCtrl = CreateGadgetParticleCtrl();
        {
            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl.get() != 0) {
            if (m_state == STATE_LOCKED) {
                m_particleCtrl->PlayRefExternal(EMITTER_LOCKED);
            } else {
                m_particleCtrl->PlayRefExternal(EMITTER_UNLOCKED);
            }
        }
        break;

    case STATE_LOCKED:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            SetState(STATE_UNLOCKED);
            PlayMotion(MOTION_OPEN);
            m_particleCtrl->Clear();
            m_particleCtrl->PlayRefExternal(EMITTER_UNLOCKED);
            m_particleCtrl->Play(EMITTER_OPEN);
        }
        break;

    case STATE_CLOSED:
        if (IsTouched()) {
            SetState(STATE_OPENING);
            PlayMotion(MOTION_OPEN);
            PlayStateSound(SOUND_OPEN);
            m_particleCtrl->Play(EMITTER_OPEN);
        }
        break;

    case STATE_OPENING:
        if (IsMotionFinished()) {
            SetState(STATE_OPEN);
            PlayStateSound(SOUND_OPEN_END);
        }
        break;

    case STATE_OPEN:
        if (!IsTouched()) {
            SetState(STATE_CLOSING);
            PlayMotion(MOTION_CLOSE);
            PlayStateSound(SOUND_CLOSE_START);
            m_particleCtrl->Play(EMITTER_CLOSE);
        }
        break;

    case STATE_CLOSING:
        if (IsMotionFinished()) {
            PlayStateSound(SOUND_CLOSE);
            SetState(STATE_CLOSED);
        }
        break;
    }

    UpdateModelMatrix();
}

void SetDoor::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        if (m_params.model != m_modelIndex) {
            int count = m_model->GetModelCount();

            m_modelIndex = m_params.model;
            if (m_modelIndex < 0) {
                m_modelIndex = 0;
            }
            if (m_modelIndex > count - 1) {
                m_modelIndex = count - 1;
            }
            ChangeModel(m_modelIndex);
            m_params.model = m_modelIndex;
            owner->SetParams(&m_params, sizeof(m_params));
        }
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }

    if (m_probe.get() != 0) {
        Vector3 center(m_params.x, m_params.y + m_params.height, m_params.z);

        m_probe->SetRangeCenter(&center, -2);
        m_probe->SetSize(m_params.width, m_params.height, m_params.depth, -2);
        m_probe->DrawDebug();
    }
}

void SetDoor::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_START;
}

void SetDoor::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

bool SetDoor::IsTouched() {
    if (m_probe.get() != 0) {
        CollisionResultList *hits = m_probe->GetHits();

        if (hits != 0 && hits->Size() > 0) {
            ColliDetectArgs args;

            args.m_hits = hits;
            return IsTouchedByPlayer(args);
        }
    }
    return false;
}

void SetDoor::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        if (transparent.m_alpha < 1.0f) {
            if (m_model.get() != 0) {
                m_model->SetOpacity(transparent.m_alpha);

                boost::shared_ptr<CharaColliBase> probe =
                    m_model->GetCollision(m_modelIndex).lock();

                if (probe.get() != 0) {
                    int flags = probe->GetRangeFlags(0);

                    flags |= s_transparentFlag;
                    probe->SetRangeFlags(flags, -1);
                }
            }
        } else if (m_model.get() != 0) {
            m_model->ResetOpacity();

            boost::shared_ptr<CharaColliBase> probe = m_model->GetCollision(m_modelIndex).lock();

            if (probe.get() != 0) {
                int flags = probe->GetRangeFlags(0);

                probe->SetRangeFlags(flags & ~s_transparentFlag, -1);
            }
        }
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

/* Each sound repeats the record lookup with its own name buffer, as the original does: its frame
 * holds four 64-byte buffers, and one helper for the lookup stays out of line at this inline
 * level. */
void SetDoor::PlayStateSound(Sound sound) {
    switch (sound) {
    case SOUND_OPEN: {
        const char *modelName = m_model->GetModelName();
        char name[64];

        memset(name, 0, sizeof(name));
        strcpy(name, modelName);
        strcat(name, "_open");

        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo != 0) {
            Vector3 position = m_charInfo->m_position;
            position.x += soundInfo->offset.x;
            position.y += soundInfo->offset.y;
            position.z += soundInfo->offset.z;
            AudioManager::Instance()->Play(soundInfo->soundId, &position, 0, SE_OPTION_POSITION);
        }
        break;
    }
    case SOUND_CLOSE: {
        const char *modelName = m_model->GetModelName();
        char name[64];

        memset(name, 0, sizeof(name));
        strcpy(name, modelName);
        strcat(name, "_close");

        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo != 0) {
            Vector3 position = m_charInfo->m_position;
            position.x += soundInfo->offset.x;
            position.y += soundInfo->offset.y;
            position.z += soundInfo->offset.z;
            AudioManager::Instance()->Play(soundInfo->soundId, &position, 0, SE_OPTION_POSITION);
        }
        break;
    }
    case SOUND_OPEN_END: {
        const char *modelName = m_model->GetModelName();
        char name[64];

        memset(name, 0, sizeof(name));
        strcpy(name, modelName);
        strcat(name, "_openend");

        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo != 0) {
            Vector3 position = m_charInfo->m_position;
            position.x += soundInfo->offset.x;
            position.y += soundInfo->offset.y;
            position.z += soundInfo->offset.z;
            AudioManager::Instance()->Play(soundInfo->soundId, &position, 0, SE_OPTION_POSITION);
        }
        break;
    }
    case SOUND_CLOSE_START: {
        const char *modelName = m_model->GetModelName();
        char name[64];

        memset(name, 0, sizeof(name));
        strcpy(name, modelName);
        strcat(name, "_closestart");

        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);
        if (soundInfo != 0) {
            Vector3 position = m_charInfo->m_position;
            position.x += soundInfo->offset.x;
            position.y += soundInfo->offset.y;
            position.z += soundInfo->offset.z;
            AudioManager::Instance()->Play(soundInfo->soundId, &position, 0, SE_OPTION_POSITION);
        }
        break;
    }
    }
}

void SetDoor::SetState(State state) {
    m_state = state;
}

void SetDoor::PlayMotion(Motion motion) {
    m_model->RequestMotion(m_modelIndex, motion);
}

bool SetDoor::IsMotionFinished() {
    return m_model->IsMotionEnd(m_modelIndex);
}

void SetDoor::ChangeModel(int index) {
    m_model->DisableAllCollisionSettings();
    m_model->ReleaseAllMotions();
    m_model->DeleteAllModels();
    m_model->CreateModel(index, 1);
    m_model->SetupMotion(index);
    m_model->EnableMotionYMove();
    m_model->EnableCollisionSetting(index, boost::weak_ptr<CharInfo>(m_charInfo), index);
}

} // namespace Door

void Door::SetDoor::Initialize() {
    RequestResource("DOOR.BIN", REQUEST_BIN);
}

void Door::SetDoor::Finalize() {}

void Door::SetDoor::Create(SetAdapter *owner) {
    SetDoor *door = new SetDoor(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);

    door->Init();
}

/* The names of the values of the "type" parameter. */
static const char *s_typeLabels[Door::SetDoorParams::TYPE_COUNT] = {"type : normal", "type : key"};

/* The label callback of the descriptor's first parameter (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", Door::SetDoorParams::TYPE_NORMAL, Door::SetDoorParams::TYPE_NORMAL,
     Door::SetDoorParams::TYPE_KEY, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "model", 0, 0, 256, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "width", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "height", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "depth", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_doorGadgetTypeInfo = {
    "DOOR",
    Door::SetDoor::Initialize,
    Door::SetDoor::Finalize,
    Door::SetDoor::Create,
    0,
    0,
    0x1133,
    1,
    0,
    10,
    s_paramInfo,
};

namespace Door {

SetMorphDoor::SetMorphDoor(Task *parent, SetAdapter *owner, const char *clumpFile,
                           const char *dmaFile, float morphTime, float drawRadius)
    : SetDoor(parent, owner), m_clumpFile(clumpFile), m_dmaFile(dmaFile), m_morphTime(morphTime),
      m_drawRadius(drawRadius), m_clump(0), m_motion(MOTION_CLOSE), m_morphState(MORPH_FINISHED),
      m_morphTimer(0.0f) {}

SetMorphDoor::~SetMorphDoor() {}

void SetMorphDoor::Init() {
    ReadOwner(m_owner);

    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "MORPHDOOR.BIN"));
    m_modelIndex = m_params.model;

    /* SetClumpDMorphAnimation hands the .DMA resource to each atomic of the clump. The resource
     * loader returns the clump of the .DFF file as an opaque pointer (type inferred from its
     * uses). */
    m_clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, m_clumpFile));

    RpDMorphAnimation *animation = static_cast<RpDMorphAnimation *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, m_dmaFile));

    SetClumpDMorphAnimation(m_clump, animation);
    m_layer =
        CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq), "MorphDoor");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&SetMorphDoor::OnDraw, this, _1));

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "MORPHDOOR.BIN");
    m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo));

    Vector3 center(m_params.x, m_params.y + m_params.height, m_params.z);
    Vector3 size(m_params.width, m_params.height, m_params.depth);

    m_probe = CharaColliManagerSingleton::Instance()->CreateBox(m_charInfo, size, 0x40000,
                                                                CULLING_GROUP_TRIGGER, 0, center,
                                                                g_zeroRotation, ROTATE_ORDER_XYZ);
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

void SetMorphDoor::UpdateBody(float dt) {
    if (m_morphState == MORPH_RUNNING) {
        if (m_motion == MOTION_OPEN) {
            m_morphTimer += dt;

            float fraction = m_morphTimer / m_morphTime;

            SetClumpDMorphValue(m_clump, fraction);
            if (fraction > 1.0f) {
                m_morphState = MORPH_FINISHED;
            }
        } else if (m_motion == MOTION_CLOSE) {
            m_morphTimer -= dt;

            float fraction = m_morphTimer / m_morphTime;

            SetClumpDMorphValue(m_clump, fraction);
            if (fraction < 0.0f) {
                m_morphState = MORPH_FINISHED;
            }
        }
    }
    SetDoor::UpdateBody(dt);
}

void SetMorphDoor::OnDraw(RednerDrawArgs &args) {
    RwSphere sphere;

    sphere.radius = m_drawRadius;
    sphere.center.x = m_charInfo->m_position.x;
    sphere.center.y = m_charInfo->m_position.y;
    sphere.center.z = m_charInfo->m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);

        RotateZ(frame, rwCOMBINEREPLACE, m_charInfo->m_rotation.z);
        RotateX(frame, rwCOMBINEPOSTCONCAT, m_charInfo->m_rotation.x);
        RotateY(frame, rwCOMBINEPOSTCONCAT, m_charInfo->m_rotation.y);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_clump);
    }
}

void SetMorphDoor::PlayMotion(Motion motion) {
    m_motion = motion;
    m_morphState = MORPH_RUNNING;
}

bool SetMorphDoor::IsMotionFinished() {
    return m_morphState == MORPH_FINISHED;
}

void SetMorphDoor::SetState(State state) {
    switch (state) {
    case STATE_OPENING:
        m_model->DisableCollision(m_modelIndex, -1);
        break;
    case STATE_CLOSED:
        m_model->EnableCollision(m_modelIndex, -1);
        break;
    }
    m_state = state;
}

} // namespace Door

static const char *s_clumpFile = "PR0302DRAPE.DFF";
static const char *s_dmaFile = "PR0302DRAPE.DMA";

void Door::SetMorphDoor::Initialize() {
    RequestResource("MORPHDOOR.BIN", REQUEST_BIN);
    RequestResource(s_dmaFile, REQUEST_FILE);
}

void Door::SetMorphDoor::Finalize() {}

void Door::SetMorphDoor::Create(SetAdapter *owner) {
    SetMorphDoor *door = new SetMorphDoor(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget),
                                          owner, s_clumpFile, s_dmaFile, 0.25f, 80.0f);

    door->Init();
}

GadgetTypeInfo g_morphDoorGadgetTypeInfo = {
    "MORPHDOOR",
    Door::SetMorphDoor::Initialize,
    Door::SetMorphDoor::Finalize,
    Door::SetMorphDoor::Create,
    0,
    0,
    0xC89,
    1,
    0,
    10,
    s_paramInfo,
};
