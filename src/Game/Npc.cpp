/* Game/Npc.cpp (file name inferred from Player::Npc::Npc RTTI; USA (GUPE8P)
 * 0x800735D0..0x800746E0). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
/* Matching workaround: nothing in this file uses the first header. The file's .sbss has the first
 * copy of its class's instance pointer (USA 0x805EE340), directly behind that of StageActionManager
 * (0x805EE33C); the compiler lays them out in the reverse of the order in which the headers bring
 * them. Revisit if a header that brings it is found. */
#include "Game/SaveCycleCardTaskOwner.h"
#include "Game/Npc.h"
#include "Game/Mission.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerExecuter.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/MissionManager.h"
#include "Game/PlayerManager.h"
#include "Game/StageActionManager.h"
#include "Game/NpcMessage.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>
#include "layout_check.h"

/* Matching workaround: inline keeps fn_800740E4 weak and at its original position (USA (GUPE8P)
 * 0x800740E4); without it the function becomes global and moves to the end of .text. Revisit when
 * MissionManager defines it as an inline member. */
extern "C" inline boost::weak_ptr<Mission::Mission> fn_800740E4(MissionManager *manager, int id) {
    return manager->m_missions[id];
}

namespace Player {
namespace Npc {

/* See Npc.h, which describes what the functions of Npc do with these members (names inferred). */
class NpcImpl {
  public:
    /* The bits of m_flags. */
    enum Flag {
        FLAG_ACTIVE = 0,
        FLAG_HIDDEN = 1,
        FLAG_DISAPPEARING = 2,
        FLAG_HAS_TARGET = 3, /* set with m_followTarget; nothing reads it */
        FLAG_SAVED = 4
    };

    NpcImpl(Mission::Type::Id type);
    ~NpcImpl();

    /* Returns whether the NPC self can meet player now: the player is within the contact range, the
     * NPC's behaviour is Idle or Ground, and the stage action is Play. */
    bool CanMeet(const boost::shared_ptr<PlayerBase> &self,
                 const boost::weak_ptr<CharInfo> &player);

    /* 0x00 */ BitSet32 m_flags;
    /* 0x04 */ Mission::Type::Id m_missionType;
    /* 0x08 */ float m_disappearRatio;
    /* 0x0C */ float m_maxDistance;
    /* 0x10 */ float m_contactRange;
    /* 0x14 */ float m_centerHeight;
    /* 0x18 */ int m_meetCount;
    /* 0x1C */ boost::weak_ptr<PlayerBase> m_followTarget;
};
CHECK_SIZEOF(NpcImpl, 0x24);

NpcImpl::NpcImpl(Mission::Type::Id type) : m_flags(), m_missionType(type), m_followTarget() {
    m_disappearRatio = 1.0f;
    m_maxDistance = 400.0f;
    m_contactRange = 100.0f;
    m_centerHeight = 0.0f;
    m_meetCount = 0;
}

NpcImpl::~NpcImpl() {}

bool NpcImpl::CanMeet(const boost::shared_ptr<PlayerBase> &self,
                      const boost::weak_ptr<CharInfo> &player) {
    if (player.expired()) {
        return false;
    }
    boost::shared_ptr<CharInfo> target = player.lock();
    if (DistanceSquared(self->m_position, target->m_position) > m_contactRange * m_contactRange) {
        return false;
    }
    if (!self->m_executer->IsBehavior(Behavior::Type::Idle) &&
        !self->m_executer->IsBehavior(Behavior::Type::Ground)) {
        return false;
    }
    if (StageActionManager::Instance()->m_actionId != StageAction::Play) {
        return false;
    }
    return true;
}

Npc::Npc(Category category, UnkCharacterId character, const char *name, Mission::Type::Id type)
    : PlayerBase(category, character, name), m_impl(new NpcImpl(type)) {}

Npc::~Npc() {}

void Npc::Update() {
    float dt = GetFrameTime()->time;
    {
        boost::shared_ptr<Behavior::Behavior> behavior = m_executer->GetBehavior();
        if (IsHidden()) {
            if (!behavior || behavior->m_id != Behavior::Type::Hide) {
                m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Hide));
            }
        } else {
            if (!behavior || behavior->m_id == Behavior::Type::Hide) {
                m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Idle));
            }
        }
    }
    if (IsDisappearing()) {
        if (m_impl->m_disappearRatio < 1.0f) {
            m_impl->m_disappearRatio += dt / 0.1f;
            if (m_impl->m_disappearRatio > 1.0f) {
                m_impl->m_disappearRatio = 1.0f;
            }
        }
        return;
    }
    if (m_impl->m_disappearRatio > 0.0f) {
        m_impl->m_disappearRatio -= dt / 0.1f;
        if (m_impl->m_disappearRatio < 0.0f) {
            m_impl->m_disappearRatio = 0.0f;
        }
    }
    if (!IsActive()) {
        boost::weak_ptr<CharInfo> nearest =
            PlayerManager::Instance()->GetNearestPlayer(&m_position);
        if (m_impl->CanMeet(m_self.lock(), nearest)) {
            boost::shared_ptr<PlayerBase> player =
                boost::dynamic_pointer_cast<PlayerBase>(nearest.lock());
            SetActive(true);
            SetFollowTarget(player);
            MissionManager::Instance()->SelectMission(GetMissionType());
            s32 &metFlag = g_gameState.sequence.metCharacters[m_character];
            {
                boost::weak_ptr<Mission::Mission> weakMission =
                    fn_800740E4(MissionManager::Instance(), GetMissionType());
                boost::shared_ptr<Mission::Mission> mission = weakMission.lock();
                if (mission && !mission->IsFailed()) {
                    mission->SetInProgress(true);
                }
            }
            CallMessageChangeNpc(m_self);
            if (metFlag == 0) {
                metFlag = 1;
                if (!g_gameState.currentStage.isBoss) {
                    m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::FirstMeet));
                }
            }
            m_impl->m_meetCount++;
        }
    }
}

void Npc::Show() {
    m_impl->m_flags.Reset(NpcImpl::FLAG_HIDDEN);
}

void Npc::Hide() {
    m_impl->m_flags.Set(NpcImpl::FLAG_HIDDEN);
}

bool Npc::IsHidden() {
    return m_impl->m_flags.Test(NpcImpl::FLAG_HIDDEN) || m_impl->m_disappearRatio >= 1.0f;
}

void Npc::SetMissionType(Mission::Type::Id type) {
    m_impl->m_missionType = type;
}

Mission::Type::Id Npc::GetMissionType() {
    return m_impl->m_missionType;
}

void Npc::Save() {
    m_impl->m_flags.Set(NpcImpl::FLAG_SAVED);
}

bool Npc::IsSaved() {
    return m_impl->m_flags.Test(NpcImpl::FLAG_SAVED);
}

void Npc::DisappearAtOnce() {
    m_impl->m_disappearRatio = 1.0f;
    Disappear();
}

void Npc::Disappear() {
    m_impl->m_flags.Set(NpcImpl::FLAG_DISAPPEARING);
}

void Npc::Appear() {
    m_impl->m_flags.Reset(NpcImpl::FLAG_DISAPPEARING);
}

bool Npc::IsDisappearing() {
    return m_impl->m_flags.Test(NpcImpl::FLAG_DISAPPEARING);
}

float Npc::GetDisappearRatio() {
    return m_impl->m_disappearRatio;
}

Matrix34 Npc::GetDisappearMatrix() {
    Matrix34 mat = Matrix34::Translation(m_position);
    float z = 1.5f * m_impl->m_disappearRatio + 1.0f;
    float y = 1.0f - powf(m_impl->m_disappearRatio, 0.4f);
    float x = 1.5f * m_impl->m_disappearRatio + 1.0f;
    Vector3 scale;
    scale.z = z;
    scale.y = y;
    scale.x = x;
    mat.Scale(scale);
    mat.Translate(-m_position);
    return mat;
}

void Npc::SetMaxDistance(float distance) {
    m_impl->m_maxDistance = distance;
}

float Npc::GetMaxDistance() {
    return m_impl->m_maxDistance;
}

void Npc::SetCenterHeight(float height) {
    m_impl->m_centerHeight = height;
}

float Npc::GetCenterHeight() {
    return m_impl->m_centerHeight;
}

Vector3 Npc::GetModelOffset() {
    Matrix34 mat = m_smoothNormalMatrix;
    mat.RotateY(m_rotation.y);
    mat.RotateX(m_rotation.x);
    mat.RotateZ(m_rotation.z);
    return mat * Vector3(0.0f, -GetCenterHeight(), 0.0f);
}

void Npc::SetContactRange(float range) {
    if (m_character == CHARACTER_BOSS_SONIC) {
        range = 0.0f;
    }
    m_impl->m_contactRange = range;
}

void Npc::SetActive(bool active) {
    if (active) {
        m_impl->m_flags.Set(NpcImpl::FLAG_ACTIVE);
    } else {
        m_impl->m_flags.Reset(NpcImpl::FLAG_ACTIVE);
    }
}

bool Npc::IsActive() {
    return m_impl->m_flags.Test(NpcImpl::FLAG_ACTIVE);
}

int Npc::GetMeetCount() {
    return m_impl->m_meetCount;
}

bool Npc::HasMetPlayer() {
    return m_impl->m_meetCount > 0;
}

void Npc::SetFollowTarget(const boost::weak_ptr<PlayerBase> &target) {
    m_impl->m_followTarget = target;
    m_impl->m_flags.Set(NpcImpl::FLAG_HAS_TARGET);
}

boost::weak_ptr<PlayerBase> Npc::GetFollowTarget() {
    return m_impl->m_followTarget;
}

} // namespace Npc
} // namespace Player
