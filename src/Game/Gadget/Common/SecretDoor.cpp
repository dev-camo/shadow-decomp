/* The SecretDoor gadget (class described in SecretDoor.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Common/SecretDoor.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Gadget/Common/SecretKey.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

static const char *s_modelFile = "SECRETDOOR.BIN";

/* The squared distance from the character within which the door handles new keys (inferred from the
 * comparison in UpdateBody). */
static const float s_keyDistanceSquared = MetersToUnits(10.0f) * MetersToUnits(10.0f);

namespace SecretDoor {

const char *SecretDoor::s_name = "SecretDoor";

/* The model walks the parts synchronously, passing this record to RemoveLockPart. */
struct RemoveLocksContext {
    /* Matching workaround: the default constructor is inferred. RemoveLocks clears the word
     * and byte before storing both arguments (USA (GUPE8P) 0x8011B76C-0x8011B77C). EggBalloon
     * clears both fields of its frame search before setting them for the same walk at
     * 0x80146408-0x80146428. Direct initialization gives 14 words and an aggregate gives 19,
     * against the original 18. Revisit if the original callback type is found. */
    RemoveLocksContext() : count(0), showEffect(false) {}

    /* 0x0 */ s32 count; /* clumps still to remove */
    /* 0x4 */ bool showEffect;
};
CHECK_OFFSETOF(RemoveLocksContext, count, 0x0);
CHECK_OFFSETOF(RemoveLocksContext, showEffect, 0x4);
CHECK_SIZEOF(RemoveLocksContext, 0x8);

/* RemoveLocks's part callback (name inferred). When the count is 0 or less on entry it returns
 * null, which ends the walk, so the walk stops at the part after the removal that brought the count
 * to 0 (or when the parts run out). Otherwise, for a part whose word at 0x8 is nonzero and whose
 * clump is in a world, it removes the clump from that world and lowers the count; with showEffect
 * and when the clump has a frame, it also starts COMMON_EFFECT_SECRET_DOOR_UNLOCK at the frame's
 * world matrix and plays SE_SY24_UNLOCK in between. It returns the part to go on with the walk. */
static GadgetModelPart *RemoveLockPart(GadgetModelPart *part, void *userData) {
    RemoveLocksContext *context = static_cast<RemoveLocksContext *>(userData);

    if (context->count > 0) {
        if (part->id != 0) {
            RpWorld *world = RpClumpGetWorld(part->clump);

            if (world) {
                RpWorldRemoveClump(world, part->clump);

                if (context->showEffect) {
                    RwFrame *frame = static_cast<RwFrame *>(part->clump->object.parent);

                    if (frame) {
                        RwMatrix *ltm = RwFrameGetLTM(frame);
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

                        PlayCommonEffect(&matrix, COMMON_EFFECT_SECRET_DOOR_UNLOCK);
                        AudioManager::Instance()->Play(SE_SY24_UNLOCK, 0, 0);
                    }
                }

                context->count--;
            }
        }

        return part;
    }

    return 0;
}

SecretDoor::SecretDoor(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SECRET_DOOR, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col0", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->EnableCollisionSetting("col1", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->SetupMotion("mtn");
    m_model->EnableMotionYMove();
    UpdateModelMatrix();
}

SecretDoor::~SecretDoor() {}

/* Advances the model when it exists, plays SE_SY25_IRONDOOR (no position, keyed to the gadget)
 * while FLAG_OPENING is set, works on m_state and finally places the model (UpdateModelMatrix).
 * m_model is checked only before its Update; the model calls of STATE_START, of the opening, of
 * STATE_OPENING and of RemoveLocks do not check it. */
void SecretDoor::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    if (m_flags.Test(FLAG_OPENING)) {
        AudioManager::Instance()->Play(SE_SY25_IRONDOOR, 0, this, SE_OPTION_RENEW, 0, 2);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAIT_KEYS;
        m_character = PlayerManager::Instance()->GetPlayer(g_player1Id);

        /* When the owner has FLAG_TYPE_SPECIFIC, the door removes up
         * to KEY_COUNT lock parts without effects and opens at once, without setting the owner
         * bits. */
        if (m_owner && m_owner->TestFlags(SetAdapter::FLAG_TYPE_SPECIFIC)) {
            RemoveLocks(KEY_COUNT, false);
            m_model->DisableCollisionSetting(1);
            m_state = STATE_OPENING;
            m_model->RequestMotion(0);
            m_flags.Set(FLAG_OPENING);
        }
        break;

    case STATE_WAIT_KEYS: {
        u32 keyCount = SecretKey::GetKeyCount();

        if (keyCount != 0) {
            if (m_keyCount != keyCount) {
                if (!m_character.expired()) {
                    boost::shared_ptr<CharInfo> character = m_character.lock();
                    const Vector3 &offset = m_charInfo->m_position - character->m_position;

                    /* False for NaN. A result that is not taken here is compared again on the
                     * next update. */
                    if (offset.LengthSquared() <= s_keyDistanceSquared) {
                        m_state = STATE_UNLOCK;
                        m_timer = 0.5f;
                        m_pendingLocks = keyCount - m_keyCount;
                        m_keyCount = keyCount;
                    }
                }
            } else if (m_keyCount >= KEY_COUNT) {
                m_model->DisableCollisionSetting(1);
                m_state = STATE_OPENING;
                m_model->RequestMotion(0);
                m_flags.Set(FLAG_OPENING);

                /* The original reads m_owner once (0x8011B99C) and passes that value to both calls;
                 * a member read after the first call would be loaded again, because the call may
                 * change it. */
                SetAdapter *owner = m_owner;

                if (owner) {
                    owner->SetFlags(SetAdapter::FLAG_TYPE_SPECIFIC);
                    owner->SetFlags(SetAdapter::FLAG_SAVED);
                }
            }
        }
        break;
    }

    case STATE_UNLOCK:
        m_timer -= dt;

        /* False for NaN. Each expiry with m_pendingLocks above 0 makes one removal attempt and
         * lowers m_pendingLocks, whether or not the walk removed a clump. When m_pendingLocks is
         * <= 0, the expiry returns to STATE_WAIT_KEYS instead, so one more 0.5-second wait follows
         * the last attempt. */
        if (m_timer <= 0.0f) {
            m_timer = 0.5f;

            if (m_pendingLocks <= 0) {
                m_state = STATE_WAIT_KEYS;
            } else {
                RemoveLocks(1, true);
                m_pendingLocks--;
            }
        }
        break;

    case STATE_OPENING:
        if (m_model->IsMotionEnd(0)) {
            m_flags.Reset(FLAG_OPENING);
            m_state = STATE_OPEN;
        }
        break;

    /* STATE_OPENING stores this state; nothing more happens in it until a reset (ReadOwner) returns
     * to STATE_START. */
    case STATE_OPEN:
        break;
    }

    UpdateModelMatrix();
}

void SecretDoor::RemoveLocks(int count, bool showEffect) {
    RemoveLocksContext context;

    context.count = count;
    context.showEffect = showEffect;
    m_model->ForAllParts(RemoveLockPart, &context);
}

void SecretDoor::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void SecretDoor::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    m_keyCount = 0;
    m_timer = 0.0f;
    m_state = STATE_START;
}

void SecretDoor::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

} // namespace SecretDoor

void SecretDoor::SecretDoor::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void SecretDoor::SecretDoor::Finalize() {}

void SecretDoor::SecretDoor::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SecretDoor(parent, owner);
}

GadgetTypeInfo g_secretDoorGadgetTypeInfo = {
    "SECRETDOOR",
    SecretDoor::SecretDoor::Initialize,
    SecretDoor::SecretDoor::Finalize,
    SecretDoor::SecretDoor::Create,
    0,
    0,
    0x1E,
    1,
    0,
    10,
    0,
};
