/* Player::PlayerBase (USA (GUPE8P) 0x80078B2C..0x8007A568). Class names from RTTI
 * (Player::PlayerBase at 0x804AF698, Player::PlayerObject at 0x804AF6B8). Definitions are ordered
 * in reverse address order for MWCC -inline deferred. */
#include "Game/Player/PlayerBase.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCharaColliMove.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/Player/Player.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerHistory.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerOption.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/MaterialParam.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

namespace Player {

PlayerBase::PlayerBase(Category category, CharacterId character, const char *name)
    : PlayerObject(ID_PLAYER), m_input(new PlayerInput()) {
    m_category = category;
    SetName(name);
    m_character = character;
    m_rotateOrder = ROTATE_ORDER_ZXY;
    m_invincibleCount = 0;
    m_unlimitedBulletCount = 0;
    m_ignoreInputCount = 0;
    m_ignoreInputTime = 0.0f;
    m_ignoreAccelCount = 0;
    m_ignoreAccelTime = 0.0f;
    m_pickupWaitTime = 0.0f;
    m_hangWaitTime = 0.0f;
    m_inputVector.Clear();
    m_rootMove.Clear();
    m_previousPosition = m_position;
    Vector3 up(0.0f, 1.0f, 0.0f);
    m_worldUp = up;
    m_up = up;
    m_gravity.Clear();
    m_upMatrix.SetIdentity();
    m_smoothNormal = up;
    m_smoothNormalQuat.SetIdentity();
    m_smoothNormalMatrix.SetIdentity();
    m_normal = m_smoothNormal;
    m_normalQuat = m_smoothNormalQuat;
    m_normalMatrix = m_smoothNormalMatrix;
    m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    m_controller = NULL;
    m_charaColliMove = NULL;
    m_executer = NULL;
    m_motion = NULL;
    m_attack = NULL;
    m_weapon = NULL;
    m_effect = NULL;
    m_sound = NULL;
    field_0x244 = NULL;
    m_charaColli = NULL;
    m_target = NULL;
    m_options = NULL;
    m_history = NULL;
    m_watchTask = NULL;
    m_rootTask = NULL;
    m_radius = 0.0f;
    m_ground = new GroundRecord();
    m_invincibleTime = 0.0f;
    for (int i = 0; i < 2; ++i) {
        m_ignoreCameraTransparentCounts[i] = 0;
        m_cameraAlphas[i] = 1.0f;
    }
    CharacterResourceManager::Kind kind = CharacterResourceManager::GetKind(m_character);
    CharacterResourceManagerSingleton::Instance()->AddRef(kind);
}

PlayerBase::~PlayerBase() {
    fn_80094070();
    if (m_ground) {
        delete m_ground;
        m_ground = NULL;
    }
    if (m_history) {
        delete m_history;
        m_history = NULL;
    }
    if (field_0x244) {
        delete field_0x244;
        field_0x244 = NULL;
    }
    CharacterResourceManager::Kind kind = CharacterResourceManager::GetKind(m_character);
    CharacterResourceManagerSingleton::Instance()->Release(kind);
}

void PlayerBase::Initialize() {
    m_history = new PlayerHistory(this);
    m_options = new PlayerOptions(m_self.lock());
}

void PlayerBase::ReceiveCommand(CharCommand *command) {
    SendCommand(m_commandUnit, command);
}

void PlayerBase::ExecuteCommand(CharCommand *command) {
    command->Execute(boost::weak_ptr<CharInfo>(m_self));
}

void PlayerBase::SetUserID(int userID) {
    m_userID = userID;
    if (m_options) {
        m_options->SetUserID(userID);
    }
}

void PlayerBase::UpdateGround() {
    Vector3 pos((m_position - m_smoothNormal * m_radius) + m_worldUp);
    m_ground->Find(pos, m_worldUp * -300.0f, NULL);
}

bool PlayerBase::IsDamageFatal() {
    s32 index = GetUserID();
    if (m_status.Test(PlayerStatus::Super)) {
        return false;
    }
    if (m_status.Test(PlayerStatus::Barrier)) {
        return false;
    }
    if (index >= 0) {
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(index);
        if (playerStatus) {
            return playerStatus->m_rings.Get() == 0;
        }
    }
    return false;
}

void PlayerBase::UpdatePosition() {
    MovePlayer(m_self.lock(), GetFrameTime()->time);
}

Vector3 PlayerBase::GetForward() {
    Vector3 forward(0.0f, 0.0f, -1.0f);
    return TransformDirection(forward);
}

Vector3 PlayerBase::GetUp() {
    Vector3 up(0.0f, 1.0f, 0.0f);
    return TransformDirection(up);
}

Vector3 PlayerBase::TransformDirection(const Vector3 &offset) {
    Matrix34 mtx;
    mtx = m_normalMatrix;
    mtx.RotateY(m_rotation.y);
    mtx.RotateX(m_rotation.x);
    mtx.RotateZ(m_rotation.z);
    return mtx * offset;
}

Vector3 PlayerBase::GetLocalDirection(const Vector3 &target) {
    Vector3 diff(target - m_position);
    float lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (lenSq < 0.0001f) {
        return Vector3(0.0f, 0.0f, -1.0f);
    }
    diff = m_normalMatrix.Inverse() * diff;
    diff = RotateY(diff, -m_rotation.y);
    diff = RotateX(diff, -m_rotation.x);
    diff = RotateZ(diff, -m_rotation.z);
    return diff.Normalized();
}

void PlayerBase::EndAwake() {
    m_status.Reset(PlayerStatus::DarkAwake);
    m_status.Reset(PlayerStatus::HeroAwake);
}

void PlayerBase::StopChaosControl() {
    if (m_status.Test(PlayerStatus::ChaosControl) || m_status.Test(PlayerStatus::Slow)) {
        ReceiveCommand(new StartActionCommand(0));
    }
}

void PlayerBase::SetInvincible(bool add) {
    if (add) {
        m_invincibleCount++;
    } else {
        m_invincibleCount--;
    }
    if (m_invincibleCount > 0) {
        m_status.Set(PlayerStatus::Invincible);
    } else {
        m_status.Reset(PlayerStatus::Invincible);
    }
}

void PlayerBase::SetUnlimitedBullet(bool add) {
    if (add) {
        m_unlimitedBulletCount++;
    } else {
        m_unlimitedBulletCount--;
    }
    if (m_unlimitedBulletCount > 0) {
        m_status.Set(PlayerStatus::UnlimitedBullet);
    } else {
        m_status.Reset(PlayerStatus::UnlimitedBullet);
    }
}

void PlayerBase::IgnoreInputForTime(float duration) {
    if (m_ignoreInputTime < duration) {
        m_ignoreInputTime = duration;
    }
    if (!m_status.Test(PlayerStatus::IgnoreInputForTime)) {
        m_status.Set(PlayerStatus::IgnoreInputForTime);
        StartIgnoreInput();
    }
}

void PlayerBase::IgnoreInputUntilFall() {
    if (!m_status.Test(PlayerStatus::IgnoreInputUntilFall)) {
        m_status.Set(PlayerStatus::IgnoreInputUntilFall);
        StartIgnoreInput();
    }
}

void PlayerBase::StartIgnoreInput() {
    m_ignoreInputCount++;
    m_status.Set(PlayerStatus::IgnoreInput);
    StartIgnoreAccel();
}

void PlayerBase::EndIgnoreInput() {
    m_ignoreInputCount--;
    if (m_ignoreInputCount == 0) {
        m_status.Reset(PlayerStatus::IgnoreInput);
    }
    EndIgnoreAccel();
}

void PlayerBase::IgnoreAccelForTime(float duration) {
    if (m_ignoreAccelTime < duration) {
        m_ignoreAccelTime = duration;
    }
    if (!m_status.Test(PlayerStatus::IgnoreAccelForTime)) {
        m_status.Set(PlayerStatus::IgnoreAccelForTime);
        StartIgnoreAccel();
    }
}

void PlayerBase::IgnoreAccelUntilFall() {
    if (!m_status.Test(PlayerStatus::IgnoreAccelUntilFall)) {
        m_status.Set(PlayerStatus::IgnoreAccelUntilFall);
        StartIgnoreAccel();
    }
}

void PlayerBase::StartIgnoreAccel() {
    m_ignoreAccelCount++;
    m_status.Set(PlayerStatus::IgnoreAccel);
}

void PlayerBase::EndIgnoreAccel() {
    m_ignoreAccelCount--;
    if (m_ignoreAccelCount == 0) {
        m_status.Reset(PlayerStatus::IgnoreAccel);
    }
}

void PlayerBase::SetInvincibleTime(float duration) {
    if (duration >= m_invincibleTime) {
        m_invincibleTime = duration;
    }
    if (m_invincibleTime > 0.0f) {
        m_status.Set(PlayerStatus::InvincibleForTime);
    }
}

void PlayerBase::ClearInvincibleTime() {
    if (m_invincibleTime > 0.0f) {
        m_invincibleTime = 0.0f;
        m_status.Reset(PlayerStatus::InvincibleForTime);
    }
}

void PlayerBase::UpdateInvincibleTime(float dt) {
    if (m_invincibleTime > 0.0f) {
        m_status.Set(PlayerStatus::InvincibleForTime);
        m_invincibleTime -= dt;
        if (m_invincibleTime <= 0.0f) {
            m_invincibleTime = 0.0f;
            m_status.Reset(PlayerStatus::InvincibleForTime);
        }
    }
}

void PlayerBase::SetIgnoreCameraTranparent(int index, bool add) {
    if (add) {
        m_ignoreCameraTransparentCounts[index]++;
    } else {
        m_ignoreCameraTransparentCounts[index]--;
    }
}

void PlayerBase::SetCameraAlpha(int index, float value) {
    m_cameraAlphas[index] = value;
}

void PlayerBase::UpdateCameraAlpha() {
    if (m_motion) {
        MaterialParam *params = m_motion->GetMaterialParam();
        for (int i = 0; i < 2; ++i) {
            float value = m_cameraAlphas[i];
            if (m_ignoreCameraTransparentCounts[i] > 0) {
                value = 1.0f;
            }
            params->SetAlphaFactor(value, i);
        }
    }
}

void PlayerBase::SetMoveCallback(const CharaColliMoveCallback &callback) {
    if (m_charaColliMove) {
        m_charaColliMove->SetCallback(callback);
    }
}

void PlayerBase::ResetMoveCallback() {
    if (m_charaColliMove) {
        m_charaColliMove->ResetCallback();
    }
}

void PlayerBase::SetMoveRecord(const CharaColliMoveRecord &record) {
    if (m_charaColliMove) {
        m_charaColliMove->SetRecord(record);
    }
}

void PlayerBase::ClearMoveRecord() {
    if (m_charaColliMove) {
        m_charaColliMove->ClearRecord();
    }
}

CharaColliMoveRecord *PlayerBase::GetMoveRecord() const {
    if (m_charaColliMove) {
        return m_charaColliMove->GetRecord();
    }
    return NULL;
}

Vector3 PlayerBase::GetRideVelocity() const {
    if (m_charaColliMove) {
        return m_charaColliMove->GetVelocity();
    }
    return g_zeroVector;
}

void PlayerBase::AddHistoryRecord() {
    m_history->AddRecord();
}

void PlayerBase::AddHistoryCommand(const CharCommand &command) {
    m_history->AddCommand(command);
}

PlayerHistoryRecord *PlayerBase::GetHistoryRecord(int pos) {
    return m_history->GetRecord(pos);
}

int PlayerBase::GetResourceKey() {
    CharacterResourceManager::Kind kind = CharacterResourceManager::GetKind(GetCharacter());
    return CharacterResourceManagerSingleton::Instance()->GetResourceKey(kind);
}

void PlayerBase::Finalize() {
    if (m_rootTask) {
        m_rootTask->Finish();
        m_rootTask = NULL;
    }
    if (m_watchTask) {
        m_watchTask->Finish();
        m_watchTask = NULL;
    }
    if (m_charaColli) {
        delete m_charaColli;
        m_charaColli = NULL;
    }
    if (m_target) {
        delete m_target;
        m_target = NULL;
    }
    if (m_options) {
        delete m_options;
        m_options = NULL;
    }
    m_commandUnit->m_handler.Clear();
}

} // namespace Player
