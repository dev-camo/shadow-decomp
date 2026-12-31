/* ElecBomb (class name from RTTI; the gadget's descriptor is "ELEC_BOMB"): a bomb of the electric
 * circuit area that shows ELECBOMB.BIN. When a character comes near, it plays a sound and switches
 * parts of the model; on the next frame it explodes: it passes -1 to its particle control's Play,
 * adds one to the count of the dark mission if there is one, releases its mission target, stores
 * STATE_EXPLODED in the owner's ElecBombData, calls SetAdapter::KeepState, shakes the camera and
 * makes the pads vibrate for 2 seconds (behaviour inferred). File name inferred from the class.
 * Method names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Cyber/ElecBomb.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/weak_ptr.hpp"
#include <cstdint>

using SonicteamUSA::System::Camera::CameraManager;

const char *ElecBomb::s_name = "ElecBomb";

/* The part callback (name inferred): for a part whose bit (1 << its word at 0x8) is set in the mask
 * passed as the user data, calls objRpClumpForAllAtomicsToRender on its clump when bit 0x8000 of
 * the mask is set and objRpClumpForAllAtomicsToHide otherwise (behaviour inferred). */
static GadgetModelPart *SetPartVisibility(GadgetModelPart *part, void *userData);

ElecBomb::ElecBomb(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_BARRIER, CharInfo::CATEGORY_GADGET, "ElecBomb");
    ReadOwner(owner);

    if (owner->m_adapterState == 0) {
        ElecBombData *data = new ElecBombData;

        owner->SetState(data);
        data->m_state = STATE_WAITING;
        m_state = STATE_WAITING;
    } else {
        m_state =
            static_cast<State>(dynamic_cast<ElecBombData *>(m_owner->m_adapterState)->m_state);
    }

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "ELECBOMB.BIN");
    m_model->CreateModel(0, 0);

    if (m_state == STATE_WAITING) {
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x4));
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8003));
        m_missionTarget =
            GiMissionTarget::Create(Mission::Type::Dark, GiMissionTarget::ORIENTATION_UPRIGHT);
        m_missionTarget->SetFarDistance(1200.0f);
        m_missionTarget->SetVisible(true);
    } else {
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x3));
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8004));
    }

    UpdateModelMatrix();
}

ElecBomb::~ElecBomb() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecBomb::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_WAITING:
        if (IsCharacterNear()) {
            m_state = STATE_EXPLODING;
            m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x3));
            m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8004));
            AudioManager::Instance()->Play(SE_Z2072_BLACKBOMB, 0, 0);
        }
        break;
    case STATE_EXPLODING: {
        m_particleCtrl->Play(-1);
        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

            if (mission) {
                mission->AddCount(1, Mission::Counter::Success);
            }
        }
        m_missionTarget.reset();
        m_state = STATE_EXPLODED;

        ElecBombData *data = dynamic_cast<ElecBombData *>(m_owner->m_adapterState);

        data->m_state = STATE_EXPLODED;
        m_owner->KeepState();
        CameraManager::Instance()->StartShake(0.35f, 2.2f, 10.0f, 0);
        Vibration::StartTimed(8, 2.0f, Vibration::PAD_ALL);
        break;
    }
    case STATE_EXPLODED:
        break;
    }

    UpdateModelMatrix();
}

void ElecBomb::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    m_state = STATE_WAITING;
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
    }
}

void ElecBomb::UpdateDebug(float) {
    if (m_model) {
        DrawDebugSphere(m_charInfo->m_position, 150.0f, g_defaultDebugColor);
    }
}

bool ElecBomb::IsCharacterNear() {
    boost::shared_ptr<CharInfo> character;

    character = PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();
    if (character) {
        const Vector3 &difference = m_charInfo->m_position - character->m_position;
        if (difference.LengthSquared() <= 22500.0f) {
            AddScore(character, SCORE_ELEC_BOMB);
            return true;
        }
        return false;
    }
    return false;
}

void ElecBomb::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecBomb::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_missionTarget) {
        Vector3 above(0.0f, 170.0f, 0.0f);

        const Vector3 &position = above + m_charInfo->m_position;
        m_missionTarget->SetPosition(position);
    }
}

/* Matching workaround: the callback returns part both inside the masked branch and at the end.
 * The original's 23 instruction words need that layout. With one trailing return, 9 words
 * change: the shift constant 1 goes into r3 after part is saved instead of into r5 before it
 * (USA 0x80263F40), the field load uses r31 instead of r3, and the masked-out branch can no
 * longer skip the move of part back into r3 (in the original, r3 still holds part there), so it
 * targets +0x44 instead of +0x48 and the epilogue order changes. A guard-and-return form gives
 * 24 words. Revisit when the original form of these part callbacks is found (the ElecSearchLight
 * callback has the same pattern). */
static GadgetModelPart *SetPartVisibility(GadgetModelPart *part, void *userData) {
    /* userData carries the bit mask, not a pointer. */
    u32 mask = static_cast<u32>(reinterpret_cast<std::uintptr_t>(userData));

    if ((1 << part->id) & mask) {
        if (mask & 0x8000) {
            objRpClumpForAllAtomicsToRender(part->clump);
        } else {
            objRpClumpForAllAtomicsToHide(part->clump);
        }
        return part;
    }
    return part;
}

void ElecBomb::Initialize() {
    RequestResource("ELECBOMB.BIN", REQUEST_BIN);
}

void ElecBomb::Finalize() {}

void ElecBomb::Create(SetAdapter *owner) {
    new ElecBomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecBombGadgetTypeInfo = {
    "ELEC_BOMB", ElecBomb::Initialize, ElecBomb::Finalize, ElecBomb::Create, 0, 0, 0x7DC, 1, 0, 10,
    0,
};
