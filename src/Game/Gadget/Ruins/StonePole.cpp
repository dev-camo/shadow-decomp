/* PoleHolder (class name from RTTI; the gadget's descriptor is "STONE_POLE"): a stone pole with
 * five stones that falls when the character nearest to it (in three dimensions) comes into its
 * range, or when an attack whose damage has a magnitude of at least 0.0001 hits it (behaviour
 * inferred). The pole is a StonePoleFlat, StonePoleSlope or StonePoleAir (StonePole), and its
 * stones are FallingStoneSoft or FallingStoneHard (FallingStone); all class names come from RTTI.
 * The file name is inferred from the pole's class and the link order: most files of this folder are
 * linked in alphabetical order, and this one stands between RollCircle.cpp and StoneStatue.cpp.
 * Method names marked "(name inferred)" in the header are not original. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/Ruins/StonePole.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The radius that FallingStone::UpdatePosition divides a slope stone's rolled distance by, and the
 * height whose half StonePole::UpdateModelMatrix puts the collision object above the pole's
 * position (names inferred from their uses). */
static const float s_rollRadius = MetersToUnits(3.0f);
static const float s_collisionHeight = MetersToUnits(3.0f);

FallingStone::FallingStone(SetAdapter *owner, StonePole *pole, u32 index)
    : m_index(index), m_pole(pole), m_owner(owner), m_rolledDistance(0.0f) {
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FALLING_STONE, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "STONEPOLE.BIN");
}

FallingStone::~FallingStone() {}

void FallingStone::Update(StonePole::State poleState, float dt) {
    UpdatePosition(poleState, dt);
    UpdateModelMatrix();
    m_model->Update(dt);
}

void FallingStone::ResetFromOwner() {
    UpdatePosition(StonePole::STATE_STANDING, 0.0f);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void FallingStone::UpdatePosition(StonePole::State poleState, float dt) {
    if (poleState != StonePole::STATE_FALLEN) {
        boost::shared_ptr<_stMtnPlayWork> motion = m_pole->m_motion.lock();

        if (motion) {
            Matrix34 matrix;
            MotionTransform *transform =
                stMtnGetNodeTransform(motion.get(), m_pole->GetStoneNode(m_index));

            MotionMatrixToMatrix34(&matrix, &transform->matrix);
            GetMatrixTranslation(&m_charInfo->m_position, &matrix);
            GetRotYXZ(&m_charInfo->m_rotation, &matrix);
        }
    } else if (m_pole->m_holder->GetParams()->type != PoleHolderParams::TYPE_FLAT) {
        Vector3 move = *(m_pole->GetRollVelocity());
        move *= dt;
        move = RotateY(move, m_pole->m_charInfo->m_rotation.y);
        m_charInfo->m_position += move;

        float distance = move.Length();

        m_rolledDistance += distance;

        if (m_pole->m_holder->GetParams()->type == PoleHolderParams::TYPE_SLOPE) {
            float angle = 2.0f * (distance / s_rollRadius);

            if (m_pole->m_holder->GetParams()->fall != PoleHolderParams::FALL_LEFT) {
                m_charInfo->m_rotation.y += angle;
            } else {
                m_charInfo->m_rotation.y -= angle;
            }
        }

        if (m_rolledDistance > m_pole->m_holder->GetParams()->rollingDistance) {
            if (m_pole->m_holder->GetParams()->type == PoleHolderParams::TYPE_SLOPE) {
                Break();
            }
            m_pole->QueueStoneRemoval(m_index);
        }
    }
}

void FallingStone::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
        UpdateAttachments();
    }
}

FallingStoneHard::FallingStoneHard(SetAdapter *owner, StonePole *pole, u32 index)
    : FallingStone(owner, pole, index), m_health(2.0f) {
    m_model->CreateModel("StoneHard", 0);
    m_model->EnableCollisionSetting("StoneColli", boost::weak_ptr<CharInfo>(m_charInfo));

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Weapon | Target::Status::LookAt);
    m_target->ClearFlags(Target::Status::Enabled);

    m_attack = m_model->CreateAttack("StoneColli");

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

    if (attack) {
        attack->m_attackEnabled = false;
        attack->m_damage = 1.0f;
        attack->m_strength = ATTACK_LEVEL_4;
        attack->m_kindFlags = ATTACK_KIND_BODY;
        attack->m_hitBeforeCallback =
            AttackCallback(boost::bind(&FallingStoneHard::OnHitBefore, this, _1));
        attack->m_hitAfterCallback =
            AttackCallback(boost::bind(&FallingStoneHard::OnHitAfter, this, _1));
        attack->m_damageEnabled = true;
        attack->m_defense = ATTACK_LEVEL_0;
        attack->m_damageCallback =
            AttackCallback(boost::bind(&FallingStoneHard::OnDamage, this, _1));
    }
}

FallingStoneHard::~FallingStoneHard() {
    m_sound.Stop();
}

void FallingStoneHard::UpdateAttachments() {
    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }

    if (m_pole->m_holder->GetParams()->type == PoleHolderParams::TYPE_SLOPE && m_sound.m_owner) {
        m_sound.SetPosition(&m_charInfo->m_position);
    }
}

void FallingStoneHard::Break() {
    EffectCrash3DRParams breakEffect(m_charInfo, 0);

    breakEffect.clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "CN0000ROLLOBJECTHEADBRK.DFF"));
    breakEffect.speed = 1.0f;
    breakEffect.playsEffects = 1;

    if (m_pole->m_holder->GetParams()->type == PoleHolderParams::TYPE_FLAT) {
        breakEffect.bounce = 1;
        breakEffect.groundY = m_pole->m_charInfo->m_position.y;
    } else {
        breakEffect.bounce = 0;
    }

    SetEffectCrash3D_R(&breakEffect);
    AudioManager::Instance()->Play(SE_Z3050_PILLARCRASH, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

void FallingStoneHard::OnFallStart() {
    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

    if (attack) {
        attack->m_attackEnabled = true;
    }

    if (m_target) {
        m_target->SetFlags(Target::Status::Enabled);
    }
}

void FallingStoneHard::OnFallEnd() {
    if (m_pole->m_holder->GetParams()->type == PoleHolderParams::TYPE_SLOPE) {
        m_sound = PlayLoopFollowing(SE_Z3052_PIECEROLLING, &m_charInfo->m_position, this);
    }
}

void FallingStoneHard::OnStop() {
    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

    if (attack) {
        attack->m_attackEnabled = false;
    }
}

void FallingStoneHard::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = *(m_pole->GetRollVelocity());
    param.m_direction *= 1.0f;
    param.m_speed = param.m_direction.Length();

    param.m_direction = RotateY(param.m_direction, m_pole->m_charInfo->m_rotation.y);
    param.m_direction.Normalize();
    param.m_damage = 1.0f;
}

void FallingStoneHard::OnHitAfter(AttackCallbackParam &param) {
    if ((param.m_result & ATTACK_RESULT_FLAG_HIT) != 0 && !m_pole->IsStoneRemovalQueued(m_index)) {
        Break();
        m_pole->QueueStoneRemoval(m_index);
    }
}

void FallingStoneHard::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (m_pole->m_state == StonePole::STATE_STANDING && !IsZero(param.m_damage)) {
        m_pole->Fall();
    }

    m_health -= param.m_damage;

    if (m_health < 0.0001f) {
        param.m_result = ATTACK_RESULT_DESTROYED;

        if (!m_pole->IsStoneRemovalQueued(m_index)) {
            /* The attacker's pointer is released before Break(), as in the original. */
            {
                boost::shared_ptr<CharInfo> attacker(GetAttacker(param));

                if (attacker) {
                    AddScore(attacker, SCORE_CANYON_STONE_POLE);
                }
            }

            Break();
            m_pole->QueueStoneRemoval(m_index);
        }
    }
}

FallingStoneSoft::FallingStoneSoft(SetAdapter *owner, StonePole *pole, u32 index)
    : FallingStone(owner, pole, index) {
    m_model->CreateModel("StoneSoft", 0);
    m_model->EnableCollisionSetting("StoneColli", boost::weak_ptr<CharInfo>(m_charInfo));
    m_attack = m_model->CreateAttack("StoneColli");

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

    if (attack) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback =
            AttackCallback(boost::bind(&FallingStoneSoft::OnDamage, this, _1));
    }
}

FallingStoneSoft::~FallingStoneSoft() {}

void FallingStoneSoft::UpdateAttachments() {}

void FallingStoneSoft::Break() {
    EffectCrash3DRParams breakEffect(m_charInfo, 0);

    breakEffect.clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "CN0000ROLLOBJECTNMLBRK.DFF"));
    breakEffect.speed = 1.0f;
    breakEffect.playsEffects = 1;
    breakEffect.bounce = 0;
    SetEffectCrash3D_R(&breakEffect);
}

void FallingStoneSoft::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (m_pole->m_state == StonePole::STATE_STANDING && !IsZero(param.m_damage)) {
        m_pole->Fall();
    }
}

boost::shared_ptr<FallingStone> FallingStone::Create(SetAdapter *owner, StonePole *pole, u32 index,
                                                     PoleHolderParams::Step kind) {
    if (kind == PoleHolderParams::STEP_HARD) {
        return boost::shared_ptr<FallingStone>(new FallingStoneHard(owner, pole, index));
    }
    return boost::shared_ptr<FallingStone>(new FallingStoneSoft(owner, pole, index));
}

StonePole::StonePole(PoleHolder *holder, SetAdapter *owner)
    : m_soundPlayed(false), m_holder(holder), m_owner(owner), m_state(STATE_STANDING),
      m_softStonesBroken(false), m_motionPaused(false) {
    m_stones.clear();
    m_removalQueue.clear();
    m_removalQueue.reserve(5);

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_STONE_POLE, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "STONEPOLE.BIN");
    m_model->CreateModel(m_holder->GetParams()->type, 0);
    CreateCollision();
    m_model->SetupMotion(m_holder->GetParams()->type);
    m_model->RequestMotion(m_holder->GetParams()->type);
    m_motion = m_model->GetMotionPlayWork(m_holder->GetParams()->type);

    boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock();

    if (m_holder->GetParams()->fall != PoleHolderParams::FALL_LEFT) {
        stMtnControlWorkFlag(motion.get(), 0, ST_MTN_FLG_MIRROR, ST_MTN_FLAG_CTRL_SET);
    }
    stMtnRequestFrameSpeed(motion.get(), 0, 0.0f);

    ReadOwner(owner);
    UpdateModelMatrix();
    CreateStones();
}

StonePole::~StonePole() {
    if (m_state > STATE_STANDING) {
        m_owner->Deactivate();
    }
}

bool StonePole::IsStoneRemovalQueued(u32 index) {
    if (!m_removalQueue.empty()) {
        for (std::vector<u32>::iterator it = m_removalQueue.begin(); it != m_removalQueue.end();
             it++) {
            if (*it == index) {
                return true;
            }
        }
    }
    return false;
}

void StonePole::QueueStoneRemoval(u32 index) {
    m_removalQueue.push_back(index);
}

FallingStone *StonePole::FindStone(u32 index) {
    for (std::list<boost::shared_ptr<FallingStone> >::iterator it = m_stones.begin();
         it != m_stones.end(); it++) {
        if ((*it)->m_index == index) {
            return (*it).get();
        }
    }
    return 0;
}

void StonePole::Update(float dt) {
    RemoveQueuedStones();
    m_model->Update(dt);

    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    if (m_state == STATE_STANDING) {
        if (!m_motionPaused) {
            m_model->PauseMotion(m_holder->GetParams()->type);
            m_motionPaused = true;
        }

        if (IsCharacterInRange()) {
            Fall();
        }
    } else {
        if (m_collision) {
            m_collision.reset();
        }

        if (!m_softStonesBroken) {
            MotionRange range;

            stMtnGetRange(m_motion.lock().get(), 0, &range);

            if (range.currentFrame > 70.0f) {
                for (int i = 0;
                     i < sizeof(m_holder->m_params.steps) / sizeof(m_holder->m_params.steps[0]);
                     i++) {
                    if (m_holder->GetParams()->steps[i] == PoleHolderParams::STEP_SOFT) {
                        FallingStone *stone = FindStone(i);

                        if (stone) {
                            stone->Break();
                            QueueStoneRemoval(i);
                        }
                    }
                }

                AudioManager::Instance()->Play(SE_Z3049_PILLARFALL, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_softStonesBroken = true;
            }
        }

        if (m_state == STATE_FALLING) {
            if (stMtnControlWorkFlag(m_motion.lock().get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_state = STATE_FALLEN;
                m_model->PauseMotion(m_holder->GetParams()->type);
                m_motionPaused = true;
                OnFallEnd();

                for (std::list<boost::shared_ptr<FallingStone> >::iterator it = m_stones.begin();
                     it != m_stones.end(); it++) {
                    (*it)->OnFallEnd();
                }
            }
        }
    }

    for (std::list<boost::shared_ptr<FallingStone> >::iterator it = m_stones.begin();
         it != m_stones.end(); it++) {
        (*it)->Update(m_state, dt);
    }

    UpdateSound(dt);
}

void StonePole::ResetFromOwner(SetAdapter *owner) {
    if (m_motionPaused) {
        m_model->ResumeMotion(m_holder->GetParams()->type);
        m_motionPaused = false;
    }

    if (m_state > STATE_STANDING) {
        Reset();
        CreateStones();
    }

    ReadOwner(owner);
    UpdateModelMatrix();
    UnkSlot5();
    m_model->UpdateMotion();

    for (std::list<boost::shared_ptr<FallingStone> >::iterator it = m_stones.begin();
         it != m_stones.end(); it++) {
        (*it)->ResetFromOwner();
    }

    DrawRange();
    m_model->DrawDebug();

    if (m_collision) {
        m_collision->DrawDebug();
    }

    UnkSlot4();
}

void StonePole::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void StonePole::Reset() {
    boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock();

    stMtnRequestFrameSpeed(motion.get(), 0, 0.0f);
    stMtnRequestCurrentFrame(motion.get(), 0, 0.0f);
    CreateCollision();
    UnkSlot6();
    m_state = STATE_STANDING;
    m_softStonesBroken = false;
    m_soundPlayed = false;
}

void StonePole::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);

    if (m_collision) {
        Vector3 center(0.0f, 0.5f * s_collisionHeight, 0.0f);

        center += m_charInfo->m_position;
        m_collision->SetPosition(center);
        m_collision->SetRotation(m_charInfo->m_rotation);
    }
}

void StonePole::CreateStones() {
    m_stones.clear();

    /* The loop bound is unsigned (a sizeof quotient), here and in StonePole::Update: the original
     * compares unsigned and tests before the first iteration, which an int bound of 5 folds away.
     * For PoleHolder::ResetFromOwner the PS2 release (SLUS-21261) shows it (0x2EDFD0). */
    for (int i = 0; i < sizeof(m_holder->m_params.steps) / sizeof(m_holder->m_params.steps[0]);
         i++) {
        m_stones.push_back(FallingStone::Create(
            m_owner, this, i,
            static_cast<PoleHolderParams::Step>(m_holder->GetParams()->steps[i])));
    }
}

void StonePole::RemoveQueuedStones() {
    if (!m_removalQueue.empty()) {
        for (std::vector<u32>::iterator it = m_removalQueue.begin(); it != m_removalQueue.end();
             it++) {
            RemoveStone(*it);
        }
        m_removalQueue.clear();
    }
}

void StonePole::RemoveStone(u32 index) {
    for (std::list<boost::shared_ptr<FallingStone> >::iterator it = m_stones.begin();
         it != m_stones.end(); it++) {
        if ((*it)->m_index == index) {
            m_stones.erase(it);
            return;
        }
    }
}

void StonePole::Fall() {
    for (std::list<boost::shared_ptr<FallingStone> >::iterator it = m_stones.begin();
         it != m_stones.end(); it++) {
        (*it)->OnFallStart();
    }

    UnkSlot7();
    AudioManager::Instance()->Play(SE_Z3053_STATUECRASH, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
    stMtnRequestFrameSpeed(m_motion.lock().get(), 0, 1.0f);
    m_model->ResumeMotion(m_holder->GetParams()->type);
    m_motionPaused = false;

    m_particleCtrl = CreateGadgetParticleCtrl();

    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        m_particleCtrl->Play(-1);
    }

    m_state = STATE_FALLING;
}

void StonePole::CreateCollision() {
    if (!m_collision) {
        void *collision =
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "CN0000ROLLOBJECTNML.CCL");

        m_collision = CharaColliManagerSingleton::Instance()->Create(
            collision, m_charInfo->m_position, m_charInfo->m_rotation, ROTATE_ORDER_YXZ,
            CULLING_GROUP_GADGET, 0, g_noOwner);

        boost::shared_ptr<CharaColliAttack> attack(
            CharaColliManagerSingleton::Instance()->CreateAttack(m_collision).lock());

        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&StonePole::OnDamage, this, _1));
        }
    }
}

void StonePole::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (m_state == STATE_STANDING && !IsZero(param.m_damage)) {
        Fall();
    }
}

int StonePole::IsCharacterInRange() {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (!character) {
        return 0;
    }

    Vector3 polePosition = m_charInfo->m_position;
    Vector3 characterPosition = character->m_position;
    polePosition.y = 0.0f;
    characterPosition.y = 0.0f;
    Vector3 offset = characterPosition - polePosition;

    if (offset.Length() > m_holder->GetParams()->rangeRadius) {
        return 0;
    }

    if (std::fabs(character->m_position.y - m_charInfo->m_position.y) >
        m_holder->GetParams()->rangeHeight) {
        return 0;
    }

    return 1;
}

void StonePole::DrawRange() {
    Angle3 rotation(0.5f * g_pi, 0.0f, 0.0f);

    DrawDebugCylinder(m_charInfo->m_position, m_holder->GetParams()->rangeHeight,
                      m_holder->GetParams()->rangeRadius, rotation, ROTATE_ORDER_XYZ);
}

/* The constants of each kind of stone pole stand in front of its functions, and the name of the
 * gadget follows them: the PS2 release (SLUS-21261) has them in this order (0x007EB370 to
 * 0x007EB400). Each s_rollVelocity is copied from a temporary, as the original's start-up function
 * does. */
const u32 StonePoleFlat::s_stoneNodes[5] = {1020101, 1020102, 1020103, 1020104, 1020105};
const Vector3 StonePoleFlat::s_rollVelocity = Vector3(0.0f, 0.0f, 0.0f);

StonePoleFlat::StonePoleFlat(PoleHolder *holder, SetAdapter *owner) : StonePole(holder, owner) {}

StonePoleFlat::~StonePoleFlat() {}

void StonePoleFlat::UpdateSound(float dt) {
    if (!m_stones.empty() && !m_soundPlayed) {
        MotionRange range;

        stMtnGetRange(m_motion.lock().get(), 0, &range);

        if (range.currentFrame > 65.0f) {
            AudioManager::Instance()->Play(SE_Z3051_PIECELANDING, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_soundPlayed = true;
        }
    }
}

void StonePoleFlat::UnkSlot4() {}

void StonePoleFlat::UnkSlot5() {}

void StonePoleFlat::UnkSlot6() {}

void StonePoleFlat::UnkSlot7() {}

void StonePoleFlat::OnFallEnd() {
    for (std::list<boost::shared_ptr<FallingStone> >::iterator it = m_stones.begin();
         it != m_stones.end(); it++) {
        (*it)->OnStop();
    }

    m_model->Hide();
}

const u32 StonePoleSlope::s_stoneNodes[5] = {1020113, 1020114, 1020115, 1020116, 1020117};
const Vector3 StonePoleSlope::s_rollVelocity = Vector3(0.0f, -14.101201f, 68.6502f);

StonePoleSlope::StonePoleSlope(PoleHolder *holder, SetAdapter *owner) : StonePole(holder, owner) {
    UnkSlot5();
}

StonePoleSlope::~StonePoleSlope() {}

void StonePoleSlope::UnkSlot5() {}

void StonePoleSlope::UpdateSound(float dt) {
    if (!m_stones.empty() && !m_soundPlayed) {
        MotionRange range;

        stMtnGetRange(m_motion.lock().get(), 0, &range);

        if (range.currentFrame > 80.0f) {
            AudioManager::Instance()->Play(SE_Z3051_PIECELANDING, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_soundPlayed = true;
        }
    }
}

void StonePoleSlope::OnFallEnd() {
    m_model->Hide();
}

const u32 StonePoleAir::s_stoneNodes[5] = {1040201, 1040202, 1040203, 1040204, 1040205};
const Vector3 StonePoleAir::s_rollVelocity = Vector3(0.0f, -707.59344f, 0.0f);

StonePoleAir::StonePoleAir(PoleHolder *holder, SetAdapter *owner) : StonePole(holder, owner) {
    UnkSlot5();
}

StonePoleAir::~StonePoleAir() {}

void StonePoleAir::UnkSlot5() {}

void StonePoleAir::OnFallEnd() {
    m_model->Hide();
}

const char *PoleHolder::s_name = "PoleHolder";

PoleHolder::PoleHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    ReadParams(owner);
}

PoleHolder::~PoleHolder() {}

void PoleHolder::Initialize() {
    RequestResource("STONEPOLE.BIN", REQUEST_BIN);
}

void PoleHolder::Finalize() {}

void PoleHolder::Create(SetAdapter *owner) {
    PoleHolder *holder =
        new PoleHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);

    holder->CreatePole(owner);
}

void PoleHolder::UpdateBody(float dt) {
    if (m_pole) {
        m_pole->Update(dt);

        if (m_pole->m_stones.empty()) {
            Finish();
        }
    }
}

void PoleHolder::ResetFromOwner(SetAdapter *owner) {
    PoleHolderParams previous = m_params;

    ReadParams(owner);

    if (previous.type != m_params.type || previous.fall != m_params.fall) {
        CreatePole(owner);
    } else {
        for (int i = 0; i < sizeof(m_params.steps) / sizeof(m_params.steps[0]); i++) {
            if (previous.steps[i] != m_params.steps[i]) {
                m_pole->CreateStones();
                break;
            }
        }
    }

    m_pole->ResetFromOwner(owner);
}

void PoleHolder::ReadParams(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));

    m_params.rangeRadius = MetersToUnits(m_params.rangeRadius);
    m_params.rangeHeight = 0.5f * MetersToUnits(m_params.rangeHeight);
    m_params.rollingSpeed = MetersToUnits(m_params.rollingSpeed);
    m_params.rollingDistance = MetersToUnits(m_params.rollingDistance);
}

void PoleHolder::CreatePole(SetAdapter *owner) {
    if (m_params.type == PoleHolderParams::TYPE_FLAT) {
        m_pole = boost::shared_ptr<StonePole>(new StonePoleFlat(this, owner));
    } else if (m_params.type == PoleHolderParams::TYPE_SLOPE) {
        m_pole = boost::shared_ptr<StonePole>(new StonePoleSlope(this, owner));
    } else {
        m_pole = boost::shared_ptr<StonePole>(new StonePoleAir(this, owner));
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "0:FLAT 1:SLOPE 2:AIR", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "FALL L/R 0:L 1:R", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_R m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_HEIGHT m", 0, 0, 0, 15.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "ROLLING_SPD m/sec", 0, 0, 0, 5.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "ROLLING_DISTANCE m", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_UINT32, "STEP_2 0:SOFT 1:HARD", 1, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "STEP_3 0:SOFT 1:HARD", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "STEP_4 0:SOFT 1:HARD", 1, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "STEP_5 0:SOFT 1:HARD", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "STEP_6 0:SOFT 1:HARD", 1, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_poleHolderGadgetTypeInfo = {
    "STONE_POLE",
    PoleHolder::Initialize,
    PoleHolder::Finalize,
    PoleHolder::Create,
    0,
    0,
    0x837,
    1,
    0,
    20,
    s_paramInfo,
};
