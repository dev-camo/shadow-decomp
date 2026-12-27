/* The SecretKey gadget (behaviour in the class comment) and the key list that the gadget and the
 * SECRETDOOR gadget use. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&SecretKey::OnCollision, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/SecretKey.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GameState.h"
#include "Game/SwitchManager.h"
#include "Game/StageStatus.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

/* The length of the key list and the entry value that marks a free entry (names inferred). */
enum {
    KEY_COUNT = 5,
    KEY_FREE = -1,
};

/* The key list (name inferred; see fn_8011BDA4 to fn_8011BED0 in the header). */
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
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xDE);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&SecretKey::OnCollision, this, _1));
    m_model->SetupMotion("mtn");
    m_model->EnableMotionYMove();
    m_model->EnableMotionLoop("mtn");
    m_model->RequestMotion(0);
    m_effect = PlayCommonEffect(&m_charInfo->m_position, 0x8D);
    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::Vacuum);
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

SecretKey::~SecretKey() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }

        m_effect.reset();
    }
}

void SecretKey::UpdateBody(float dt) {
    if (m_model.get() != 0) {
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
    case STATE_TAKEN:
        fn_8011BED0(m_keyId);
        AudioManager::Instance()->Play(0xE017, 0, 0);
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

    if (m_model.get() != 0) {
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
    if (m_model.get() != 0) {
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

        if (effect.get() != 0) {
            effect->SetBasePosition(m_charInfo->m_position);
        }
    }

    if (m_target.get() != 0) {
        fn_800CCE38(m_target.get(), m_charInfo->m_position);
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

/* Lists the key's model resource, the number the constructor loads the model from, and calls
 * fn_8011BE14, which clears the key list and copies it back from the selected record when
 * UnkObject_800BB74C::Instance does not return null. */
extern "C" void fn_8011BF8C(void) {
    RequestResourceByIndex(0xDE, REQUEST_BIN);
    fn_8011BE14();
}

extern "C" void fn_8011BF88(void) {}

void SecretKey::SecretKey::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SecretKey(parent, owner);
}

namespace SecretKey {

VacuumSecretKey::VacuumSecretKey(VacuumCommand *command, boost::shared_ptr<GadgetModelInfo> model,
                                 s32 keyId)
    : VacuumObject(fn_80237EDC(command), command), m_keyId(keyId) {
    m_model = model;
}

void VacuumSecretKey::Update(float dt) {
    VacuumObject::Update(dt);

    if (m_model.get() != 0) {
        Vector3 position = GetPosition();
        UnkRotation3 rotation = GetRotation();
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
    fn_8011BED0(m_keyId);

    /* Not used, but the prototype computes it (0x8011AF20). */
    Vector3 position = GetPosition();

    AudioManager::Instance()->Play(0xE017, 0, 0);
}

} // namespace SecretKey

extern "C" bool fn_8011BED0(s32 id) {
    for (int i = 0; i < KEY_COUNT; i++) {
        if (s_keys[i] == KEY_FREE) {
            s_keys[i] = id;
            StageStatus::Instance()->m_keys.MarkChanged();
            return true;
        }
    }

    return false;
}

extern "C" u32 fn_8011BE9C(void) {
    u32 count = 0;

    for (int i = 0; i < KEY_COUNT; i++) {
        if (s_keys[i] != KEY_FREE) {
            count++;
        }
    }

    return count;
}

extern "C" void fn_8011BE14(void) {
    for (int i = 0; i < KEY_COUNT; i++) {
        s_keys[i] = KEY_FREE;
    }

    UnkObject_800BB74C *object = UnkObject_800BB74C::Instance();

    if (object != 0) {
        for (int i = 0; i < KEY_COUNT; i++) {
            s_keys[i] = object->field_0x0.field_0x30.field_0x78[g_gameState.currentStage.stageIndex]
                            .field_0x4C[i];
        }
    }
}

extern "C" bool fn_8011BDA4(void) {
    UnkObject_800BB74C *object = UnkObject_800BB74C::Instance();

    if (object != 0) {
        /* The original reads it once before the loop: the stores below may alias this s32, so a
         * read inside the loop would be reloaded on every iteration. */
        s32 index = g_gameState.currentStage.stageIndex;

        for (int i = 0; i < KEY_COUNT; i++) {
            object->field_0x0.field_0x30.field_0x78[index].field_0x4C[i] = s_keys[i];
        }

        return true;
    }

    return false;
}

GadgetTypeInfo lbl_805271CC = {
    "SECRETKEY", fn_8011BF8C, fn_8011BF88, SecretKey::SecretKey::Create, 0, 0, 0x1D, 1, 0, 10, 0,
};

namespace SecretKey {

VacuumSecretKey::~VacuumSecretKey() {}

} // namespace SecretKey
