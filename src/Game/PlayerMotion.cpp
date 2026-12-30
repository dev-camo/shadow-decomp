/* Player::PlayerMotion (class name from RTTI). File name inferred from the class. The task owns
 * its player reference and weak effect handles; its motion control is supplied by derived tasks.
 * Definitions follow reverse address order for deferred inlining. */
#include "Game/PlayerMotion.h"
#include "Game/EffectElement.h"
#include "Game/MinMax.h"
#include "Game/NearZero.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SoundBase.h"
#include "Game/WeaponBase.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/MotionControl.h"
#include <cstring>

namespace Player {

void PlayerMotionNode::Update() {
    if (isUsed) {
        if (matrix != 0) {
            Vector3 newPosition(GetTranslation(matrix));
            forward = matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
            up = matrix->TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
            movement = newPosition - position;
            position = newPosition;
        } else {
            forward = Vector3(0.0f, 0.0f, -1.0f);
            up = Vector3(0.0f, 1.0f, 0.0f);
            movement.Clear();
            position.Clear();
        }
    }
}

PlayerMotionNode::PlayerMotionNode() {}

PlayerMotion::PlayerMotion(Task *parent, const boost::shared_ptr<PlayerBase> &owner)
    : Task(parent), m_owner(owner) {
    m_owner->m_motion = this;
    m_name = "Motion";
    m_stateFlags.Clear();
    m_firstMotionId = 0;
    m_playWork = 0;
    m_lightNum = 0;
    m_phase = 0;
    std::memset(m_nodes, 0, sizeof(m_nodes));
    for (int i = 0; i < 2; ++i) {
        m_requestedMotions[i] = -1;
    }
    m_previousMotionState = STATE_MAX;
    m_motionState = STATE_MAX;
    m_blendFrames = 0.0f;
    m_requestedFrame = -1.0f;
    m_motionParameter = 0.0f;
    m_speedFactor = 1.0f;
    for (int i = 0; i < 2; ++i) {
        m_currentMotions[i] = -1;
    }
    m_blendRatio = 0.0f;
}

PlayerMotion::~PlayerMotion() {
    m_owner->m_motion = 0;
    for (int i = 0; i < EFFECT_SLOT_MAX; ++i) {
        if (!m_effects[i].expired()) {
            m_effects[i].lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
        }
    }
}

void PlayerMotion::Update(float dt) {
    /* It takes about 0.05 s to raise the weapon and 0.27 s to lower it. */
    float seconds = m_owner->GetFrameTime()->time;
    float weight = GetIKWeight(LIMB_LEFT_ARM);
    if (m_stateFlags.Test(FLAG_AIMING)) {
        weight += 60.0f * (0.333f * seconds);
    } else {
        weight -= 60.0f * (0.0625f * seconds);
    }
    weight = Clamp(weight, 0.0f, 1.0f);
    SetIKWeight(LIMB_LEFT_ARM, weight);

    bool hidden = m_owner->IsHidden();
    static const EffectSlot slots[] = {EFFECT_SLOT_JUMP, EFFECT_SLOT_BELT, EFFECT_SLOT_AWAKE};
    for (unsigned int i = 0; i < 3; ++i) {
        boost::shared_ptr< ::Effect::System::EffectElement> effect(m_effects[slots[i]].lock());
        if (effect) {
            if (hidden) {
                effect->SetFlags(::Effect::System::ELEMENT_HIDDEN);
            } else {
                effect->ClearFlags(::Effect::System::ELEMENT_HIDDEN);
            }
        }
    }
}

void PlayerMotion::SetRequestedFrame(float frame) {
    m_requestedFrame = frame;
}

void PlayerMotion::SetMotionParameter(float parameter) {
    m_motionParameter = parameter;
}

PlayerMotion::State PlayerMotion::GetMotionState() {
    return m_motionState;
}

PlayerMotionNode *PlayerMotion::GetNode(Node node) {
    PlayerMotionNode *motionNode = &m_nodes[node];
    if (!motionNode->isUsed) {
        motionNode->isUsed = true;
        motionNode->Update();
    }
    return motionNode;
}

_stMtnPlayWork *PlayerMotion::GetPlayWork() {
    return m_playWork;
}

void PlayerMotion::GetHandPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right) {
    left = 0;
    right = 0;
}

int PlayerMotion::GetEyelidFrame() {
    return 0;
}

void PlayerMotion::SetLookAtTarget(bool enabled) {
    if (enabled) {
        m_stateFlags.Set(FLAG_LOOK_AT_TARGET);
    } else {
        m_stateFlags.Reset(FLAG_LOOK_AT_TARGET);
    }
}

void PlayerMotion::SetAiming(bool enabled) {
    if (enabled) {
        m_stateFlags.Set(FLAG_AIMING);
    } else {
        m_stateFlags.Reset(FLAG_AIMING);
    }
}

bool PlayerMotion::IsAimed() {
    float weight = GetIKWeight(LIMB_LEFT_ARM);
    bool isAimed = false;
    if (m_stateFlags.Test(FLAG_AIMING) && weight >= 1.0f) {
        isAimed = true;
    }
    return isAimed;
}

void PlayerMotion::SetLight(int lightNum) {
    m_lightNum = lightNum;
}

void PlayerMotion::UpdateLight() {
    if (m_owner->m_weapon != 0 && m_owner->m_weapon->HasFired()) {
        m_materialParam.lightNum = 3;
    } else {
        m_materialParam.lightNum = m_lightNum;
    }
}

void PlayerMotion::SetAlpha(float alpha) {
    alpha = Clamp(alpha, 0.0f, 1.0f);
    m_materialParam.SetAlpha(alpha);
}

MaterialParam *PlayerMotion::GetMaterialParam() {
    return &m_materialParam;
}

void PlayerMotion::ApplyRequestedMotions() {
    if (m_playWork != 0) {
        bool changed = false;
        for (int i = 0; i < 2; ++i) {
            if (m_currentMotions[i] != m_requestedMotions[i]) {
                changed = true;
            }
        }
        if (changed) {
            for (int i = 0; i < 2; ++i) {
                m_currentMotions[i] = -1;
            }
            m_currentMotions[0] = m_requestedMotions[0];
            stMtnRequestFrameSpeed(m_playWork, 0, 0.0f);
            if (m_blendFrames > 1.0f) {
                stMtnPrepareBlendWithTarget(m_playWork, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
                stMtnRequestBlendFrame(m_playWork, 0, m_blendFrames);
            } else {
                stMtnAbortBlend(m_playWork, 0);
            }
            if (m_currentMotions[0] >= 0) {
                stMtnRequestSingleMotion(m_playWork,
                                         static_cast<unsigned short>(m_currentMotions[0]));
            }
            stMtnControlWorkFlag(m_playWork, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
            stMtnRequestBlendRatio(m_playWork, 0, 1.0f);
        }
        if (m_currentMotions[1] != m_requestedMotions[1] &&
            stMtnPrepareBlendWithTarget(m_playWork, ST_MTN_BLEND_TYPE_SYNC, -1, -1)) {
            m_currentMotions[1] = m_requestedMotions[1];
            if (m_currentMotions[1] >= 0) {
                stMtnRequestSingleMotion(m_playWork,
                                         static_cast<unsigned short>(m_currentMotions[1]));
            }
        }
        stMtnRequestBlendRatio(m_playWork, 0, m_blendRatio);
    }
}

void PlayerMotion::StartMotionPair() {
    m_currentMotions[0] = m_requestedMotions[0];
    m_currentMotions[1] = m_requestedMotions[1];
    stMtnRequestMotion(m_playWork, 0, static_cast<unsigned short>(m_currentMotions[1]));
    stMtnRequestMotion(m_playWork, 1, static_cast<unsigned short>(m_currentMotions[0]));
}

} // namespace Player

/* What MOTION_EVENT_ATTACK_WINDOW says about an attack, as far as it is known (names inferred). The
 * PS2 release (SLUS-21261) reads each of the first two members as one byte. */
struct AttackEventPayload {
    /* 0x0 */ Player::Attack::Part part;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ u8 field_0x8[4];
    /* 0xC */ float damage;
};
CHECK_SIZEOF(AttackEventPayload, 0x10);

namespace Player {

void PlayerMotion::DispatchMotionEvents() {
    _stMtnPlayWork *control = m_playWork;
    const AttackEventPayload *attackEvent = 0;
    bool weaponAttack = false;
    unsigned short eventId;
    void *payload;
    while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
        control = 0;
        if (m_owner->m_motionEventHandler) {
            MotionEventArgs event(eventId, payload);
            m_owner->m_motionEventHandler(event);
        }
        switch (eventId) {
        case MOTION_EVENT_ATTRIBUTE: {
            int attribute = *static_cast<int *>(payload);
            switch (attribute) {
            case MOTION_ATTRIBUTE_STEP:
            case MOTION_ATTRIBUTE_LANDING:
            case MOTION_ATTRIBUTE_SKATING_STEP:
                m_owner->m_effect->PlayStepEffect(attribute);
                break;
            }
            break;
        }
        case MOTION_EVENT_SOUND_FRAME: {
            int *args = static_cast<int *>(payload);
            m_owner->m_sound->PlayMotionSound(args[0], args[1]);
            break;
        }
        case MOTION_EVENT_ATTACK_WINDOW:
            attackEvent = static_cast<AttackEventPayload *>(payload);
            break;
        case MOTION_EVENT_WEAPON_ATTACK_WINDOW:
            weaponAttack = true;
            break;
        case MOTION_EVENT_DISPLAY_WINDOW: /* an effect at a hand or a foot */
            m_owner->m_effect->ShowRangeEffect(static_cast<const int *>(payload));
            break;
        }
    }
    if (m_owner->m_attack != 0 && !m_owner->m_status.Test(PlayerStatus::BehaviorAttack)) {
        if (attackEvent != 0) {
            m_owner->m_attack->Start(attackEvent->part, attackEvent->field_0x4,
                                     attackEvent->damage);
        } else {
            m_owner->m_attack->End();
        }
    }
    if (m_owner->m_status.Test(PlayerStatus::HasWeapon) &&
        m_owner->m_weapon->GetType() == Weapon::Type::Stick) {
        if (weaponAttack) {
            m_owner->m_weapon->StartUse();
        } else {
            m_owner->m_weapon->EndUse();
        }
    }
    for (int i = 0; i < 16; ++i) {
        if (stMtnControlWorkFlag(m_playWork, 0, i, ST_MTN_FLAG_CTRL_READ)) {
            m_owner->m_motionWorkFlags.Set(i);
        } else {
            m_owner->m_motionWorkFlags.Reset(i);
        }
    }
}

float PlayerMotion::GetMotionProgress() {
    MotionRange range;
    stMtnGetRange(m_playWork, 0, &range);
    float length = range.endFrame - range.startFrame;
    if (IsNearZero(length)) {
        return 0.0f;
    }
    return (range.currentFrame - range.startFrame) / length;
}

void PlayerMotion::SetMotionProgress(float progress) {
    MotionRange range;
    if (m_currentMotions[1] >= 0) {
        for (int i = 0; i < 2; ++i) {
            MotionResourceGetRange(&range, static_cast<unsigned short>(m_currentMotions[1 - i]));
            stMtnRequestCurrentFrame(
                m_playWork, i, progress * (range.endFrame - range.startFrame) + range.startFrame);
        }
    } else if (MotionResourceGetRange(&range, static_cast<unsigned short>(m_currentMotions[0]))) {
        stMtnRequestCurrentFrame(m_playWork, 0,
                                 progress * (range.endFrame - range.startFrame) + range.startFrame);
    }
}

float PlayerMotion::CalcFrameSpeed() {
    float speed;
    if (m_currentMotions[1] < 0) {
        speed = m_speedFactor;
    } else {
        /* A failed lookup leaves its range untouched; both original calls are unchecked. */
        MotionRange range0;
        MotionRange range1;
        MotionResourceGetRange(&range1, static_cast<unsigned short>(m_currentMotions[1]));
        MotionResourceGetRange(&range0, static_cast<unsigned short>(m_currentMotions[0]));
        float length0 = range0.endFrame - range0.startFrame;
        float length1 = range1.endFrame - range1.startFrame;
        float ratio = length0 / length1;
        speed = m_speedFactor / ((ratio - 1.0f) * (1.0f - m_blendRatio) + 1.0f);
    }
    return speed * m_owner->GetFrameTime()->scale + 0.000001f;
}

void PlayerMotion::UpdateBodyNodes() {
    for (int i = 0; i < NODE_MAX; ++i) {
        PlayerMotionNode &node = m_nodes[i];
        if (node.isBodyNode) {
            node.Update();
        }
    }
}

void PlayerMotion::UpdateHandNodes() {
    for (int i = 0; i < NODE_MAX; ++i) {
        PlayerMotionNode &node = m_nodes[i];
        if (!node.isBodyNode) {
            node.Update();
        }
    }
}

bool IsMotionEnd(const boost::shared_ptr<PlayerBase> &player) {
    return player->m_motionWorkFlags.Test(3);
}

} // namespace Player
