/* Game/Npc.cpp (file name inferred from Player::Npc::Npc RTTI; USA (GUPE8P)
 * 0x800735D0..0x800746E0). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
/* Matching workaround: nothing in this file uses the first header. The file's .sbss has the first
 * copy of its class's instance pointer (USA 0x805EE340), directly behind that of
 * UnkManager_80074470 (0x805EE33C); the compiler lays them out in the reverse of the order in which
 * the headers bring them. Revisit if a header that brings it is found. */
#include "Game/SaveCycleCardTaskOwner.h"
#include "Game/Npc.h"
#include "Game/Mission.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerExecuter.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/MissionManager.h"
#include "Game/PlayerManager.h"
#include "Game/UnkManager_80074470.h"
#include "Game/NpcMessage.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>
#include "layout_check.h"

/* Matching workaround: keeping inline on fn_80074200 and fn_800740E4 keeps them weak and places
 * them at their original positions (USA 0x800740E4 and 0x80074200); without inline they become
 * global and move to the end of .text, reordering 34 pairs of functions. Revisit when their
 * owning classes define them as inline members. */
extern "C" inline boost::shared_ptr<Player::Behavior::Behavior>
fn_80074200(Player::Executer *executer) {
    return executer->m_behavior;
}

extern "C" inline boost::weak_ptr<Mission::Mission> fn_800740E4(MissionManager *manager, int id) {
    return manager->field_0x8[id];
}

namespace Player {
namespace Npc {

class UnkNpcState_800745C8 {
  public:
    UnkNpcState_800745C8(MissionType type);
    ~UnkNpcState_800745C8();

    bool fn_8007435C(const boost::shared_ptr<PlayerBase> &self,
                     const boost::weak_ptr<CharInfo> &other);

    /* 0x00 */ UnkBitFlags_80014E04 field_0x0;
    /* 0x04 */ MissionType m_missionType; /* name inferred */
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ boost::weak_ptr<PlayerBase> field_0x1C;
};
CHECK_SIZEOF(UnkNpcState_800745C8, 0x24);

UnkNpcState_800745C8::UnkNpcState_800745C8(MissionType type)
    : field_0x0(), m_missionType(type), field_0x1C() {
    field_0x8 = 1.0f;
    field_0xC = 400.0f;
    field_0x10 = 100.0f;
    field_0x14 = 0.0f;
    field_0x18 = 0;
}

UnkNpcState_800745C8::~UnkNpcState_800745C8() {}

bool UnkNpcState_800745C8::fn_8007435C(const boost::shared_ptr<PlayerBase> &self,
                                       const boost::weak_ptr<CharInfo> &other) {
    if (other.expired()) {
        return false;
    }
    boost::shared_ptr<CharInfo> target = other.lock();
    if (DistanceSquared(self->m_position, target->m_position) > field_0x10 * field_0x10) {
        return false;
    }
    if (!self->m_executer->IsBehavior(Behavior::Type::Idle) &&
        !self->m_executer->IsBehavior(Behavior::Type::Ground)) {
        return false;
    }
    if (UnkManager_80074470::Instance()->field_0x8 != StageAction::Play) {
        return false;
    }
    return true;
}

Npc::Npc(int arg0, UnkCharacterId character, const char *name, MissionType type)
    : PlayerBase(arg0, character, name), field_0x290(new UnkNpcState_800745C8(type)) {}

Npc::~Npc() {}

void Npc::fn_80073AD0() {
    float dt = *field_0x60;
    {
        boost::shared_ptr<Behavior::Behavior> behavior = fn_80074200(m_executer);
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
    if (fn_80073914()) {
        if (field_0x290->field_0x8 < 1.0f) {
            field_0x290->field_0x8 += dt / 0.1f;
            if (field_0x290->field_0x8 > 1.0f) {
                field_0x290->field_0x8 = 1.0f;
            }
        }
        return;
    }
    if (field_0x290->field_0x8 > 0.0f) {
        field_0x290->field_0x8 -= dt / 0.1f;
        if (field_0x290->field_0x8 < 0.0f) {
            field_0x290->field_0x8 = 0.0f;
        }
    }
    if (!fn_80073708()) {
        boost::weak_ptr<CharInfo> nearest =
            PlayerManager::Instance()->GetNearestPlayer(&m_position);
        if (field_0x290->fn_8007435C(m_self.lock(), nearest)) {
            boost::shared_ptr<PlayerBase> player =
                boost::dynamic_pointer_cast<PlayerBase>(nearest.lock());
            fn_80073730(true);
            fn_80073664(player);
            MissionManager::Instance()->fn_8016DE3C(fn_80073A08());
            s32 &metFlag = g_gameState.sequence.metCharacters[m_character];
            {
                boost::weak_ptr<Mission::Mission> weakMission =
                    fn_800740E4(MissionManager::Instance(), fn_80073A08());
                boost::shared_ptr<Mission::Mission> mission = weakMission.lock();
                if (mission && !mission->Field0xCEquals(2)) {
                    mission->SetField0x14(1);
                }
            }
            CallMessageChangeNpc(m_self);
            if (metFlag == 0) {
                metFlag = 1;
                if (!g_gameState.currentStage.isBoss) {
                    m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::FirstMeet));
                }
            }
            field_0x290->field_0x18++;
        }
    }
}

void Npc::Show() {
    field_0x290->field_0x0.Reset(1);
}

void Npc::Hide() {
    field_0x290->field_0x0.Set(1);
}

bool Npc::IsHidden() {
    return field_0x290->field_0x0.Test(1) || field_0x290->field_0x8 >= 1.0f;
}

void Npc::fn_80073A14(MissionType type) {
    field_0x290->m_missionType = type;
}

MissionType Npc::fn_80073A08() {
    return field_0x290->m_missionType;
}

void Npc::fn_800739E0() {
    field_0x290->field_0x0.Set(4);
}

bool Npc::fn_800739B8() {
    return field_0x290->field_0x0.Test(4);
}

void Npc::fn_8007398C() {
    field_0x290->field_0x8 = 1.0f;
    fn_80073964();
}

void Npc::fn_80073964() {
    field_0x290->field_0x0.Set(2);
}

void Npc::fn_8007393C() {
    field_0x290->field_0x0.Reset(2);
}

bool Npc::fn_80073914() {
    return field_0x290->field_0x0.Test(2);
}

float Npc::fn_80073908() {
    return field_0x290->field_0x8;
}

Matrix34 Npc::fn_80073844() {
    Matrix34 mat = Matrix34::Translation(m_position);
    float z = 1.5f * field_0x290->field_0x8 + 1.0f;
    float y = 1.0f - std::pow(field_0x290->field_0x8, 0.4f);
    float x = 1.5f * field_0x290->field_0x8 + 1.0f;
    Vector3 scale;
    scale.z = z;
    scale.y = y;
    scale.x = x;
    mat.Scale(scale);
    mat.Translate(-m_position);
    return mat;
}

void Npc::fn_80073838(float value) {
    field_0x290->field_0xC = value;
}

float Npc::fn_8007382C() {
    return field_0x290->field_0xC;
}

void Npc::fn_80073820(float value) {
    field_0x290->field_0x14 = value;
}

float Npc::fn_80073814() {
    return field_0x290->field_0x14;
}

Vector3 Npc::fn_8007378C() {
    Matrix34 mat = m_smoothNormalMatrix;
    mat.RotateY(m_rotation.y);
    mat.RotateX(m_rotation.x);
    mat.RotateZ(m_rotation.z);
    return mat * Vector3(0.0f, -fn_80073814(), 0.0f);
}

void Npc::fn_80073770(float value) {
    if (m_character == CHARACTER_BOSS_SONIC) {
        value = 0.0f;
    }
    field_0x290->field_0x10 = value;
}

void Npc::fn_80073730(bool enable) {
    if (enable) {
        field_0x290->field_0x0.Set(0);
    } else {
        field_0x290->field_0x0.Reset(0);
    }
}

bool Npc::fn_80073708() {
    return field_0x290->field_0x0.Test(0);
}

int Npc::fn_800736FC() {
    return field_0x290->field_0x18;
}

bool Npc::fn_800736E4() {
    return field_0x290->field_0x18 > 0;
}

void Npc::fn_80073664(const boost::weak_ptr<PlayerBase> &target) {
    field_0x290->field_0x1C = target;
    field_0x290->field_0x0.Set(3);
}

boost::weak_ptr<PlayerBase> Npc::fn_8007363C() {
    return field_0x290->field_0x1C;
}

} // namespace Npc
} // namespace Player
