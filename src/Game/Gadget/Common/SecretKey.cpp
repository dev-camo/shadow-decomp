/* The SecretKey gadget (behaviour in the class comment) and the key list that the gadget and the
 * SECRETDOOR gadget use. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&SecretKey::OnCollision, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Common/SecretKey.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Common/SaveData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

/* The length of the key list and the entry value that marks a free entry (names inferred). */
enum {
    KEY_COUNT = 5,
    KEY_FREE = -1,
};

/* The key list (name inferred; see SaveKeys to AddKey in the header). */
static s32 s_keys[KEY_COUNT];

/* Whether id is in the key list. An inline function (name inferred) that UpdateBody expands: it
 * sets 1 at the match and 0 when the loop ends and then tests that value (USA (GUPE8P) 0x8011C250,
 * 0x8011C260 and 0x8011C264), where a flag in UpdateBody would be cleared before the loop. The
 * North American Xbox release has it as a function at 0x1B2AF0. */
static inline bool HasKey(s32 id) {
    for (int i = 0; i < KEY_COUNT; i++) {
        if (id == s_keys[i]) {
            return true;
        }
    }

    return false;
}

namespace SecretKey {

const char *SecretKey::s_name = "SecretKey";

SecretKey::SecretKey(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SECRET_KEY, CharInfo::CATEGORY_GADGET);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::SECRETKEY_BIN);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&SecretKey::OnCollision, this, _1));
    m_model->SetupMotion("mtn");
    m_model->EnableMotionYMove();
    m_model->EnableMotionLoop("mtn");
    m_model->RequestMotion(0);
    m_effect = PlayCommonEffect(&m_charInfo->m_position, COMMON_EFFECT_TWINKLE_A);
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

SecretKey::~SecretKey() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->Deactivate();
        }

        m_effect.reset();
    }
}

void SecretKey::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_RESET:
        if (HasKey(m_keyId)) {
            Finish();
        } else {
            m_state = STATE_WAITING;
        }
        break;
    case STATE_WAITING:
        break;
    case STATE_TAKEN:
        AddKey(m_keyId);
        AudioManager::Instance()->Play(SE_SY23_GETKEY, 0, 0);
        Finish();
        break;
    case STATE_VACUUMED:
        Finish();
        break;
    }

    UpdateModelMatrix();
}

void SecretKey::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void SecretKey::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_keyId);
    m_state = STATE_RESET;
}

void SecretKey::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }

    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->SetBasePosition(m_charInfo->m_position);
        }
    }

    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void SecretKey::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayer(args)) {
        m_state = STATE_TAKEN;
    }
}

void SecretKey::Finish() {
    SwitchManager::Instance()->SetState(m_keyId, 1);
    Deactivate();
    Task::Finish();
}

} // namespace SecretKey

void SecretKey::SecretKey::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::SECRETKEY_BIN, REQUEST_BIN);
    LoadKeys();
}

void SecretKey::SecretKey::Finalize() {}

void SecretKey::SecretKey::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SecretKey(parent, owner);
}

namespace SecretKey {

VacuumSecretKey::VacuumSecretKey(VacuumCommand *command, boost::shared_ptr<GadgetModelInfo> model,
                                 s32 keyId)
    : VacuumObject(SelectAbsorbVacuumKind(command), command), m_keyId(keyId) {
    m_model = model;
}

void VacuumSecretKey::Update(float dt) {
    VacuumObject::Update(dt);

    if (m_model) {
        Vector3 position = GetPosition();
        Angle3 rotation = GetRotation();
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(position);
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        m_model->SetMatrix(&matrix);
        m_model->Update(dt);
    }
}

void VacuumSecretKey::OnArrived() {
    AddKey(m_keyId);

    /* Not used, but the prototype computes it (0x8011AF20). */
    Vector3 position = GetPosition();

    AudioManager::Instance()->Play(SE_SY23_GETKEY, 0, 0);
}

bool AddKey(s32 id) {
    for (int i = 0; i < KEY_COUNT; i++) {
        if (s_keys[i] == KEY_FREE) {
            s_keys[i] = id;
            StageStatus::Instance()->m_keys.MarkChanged();
            return true;
        }
    }

    return false;
}

u32 GetKeyCount() {
    u32 count = 0;

    for (int i = 0; i < KEY_COUNT; i++) {
        if (s_keys[i] != KEY_FREE) {
            count++;
        }
    }

    return count;
}

void LoadKeys() {
    for (int i = 0; i < KEY_COUNT; i++) {
        s_keys[i] = KEY_FREE;
    }

    SaveData *save = SaveData::Instance();

    if (save) {
        Stage::Id stage = g_gameState.currentStage.stage;

        for (int i = 0; i < KEY_COUNT; i++) {
            s_keys[i] = save->m_current.game.stageRecords[stage].secretKeys[i];
        }
    }
}

bool SaveKeys() {
    SaveData *save = SaveData::Instance();

    if (save) {
        Stage::Id stage = g_gameState.currentStage.stage;

        for (int i = 0; i < KEY_COUNT; i++) {
            save->m_current.game.stageRecords[stage].secretKeys[i] = s_keys[i];
        }

        return true;
    }

    return false;
}

} // namespace SecretKey

GadgetTypeInfo g_secretKeyGadgetTypeInfo = {
    "SECRETKEY",
    SecretKey::SecretKey::Initialize,
    SecretKey::SecretKey::Finalize,
    SecretKey::SecretKey::Create,
    0,
    0,
    0x1D,
    1,
    0,
    10,
    0,
};

namespace SecretKey {

VacuumSecretKey::~VacuumSecretKey() {}

} // namespace SecretKey
