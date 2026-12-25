/* BkLarvaGenerator, its base SetEnemyBase, and BkLarva, the BK_LARVA enemy (class names from the
 * names their constructors store); original filename unknown. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
/* The unit's .rodata starts with what these headers produce, in this order: the zero templates of
 * ToRwV3d.h (USA (GUPE8P) 0x804C8380), which CharaColliBaseCharInfo.h includes through
 * RangeBase.h, the type names of CharaColliBaseCharInfo.h and TNumEdit.h, FrameRotationAxes.h's
 * three axes and the zero template of EffectLauncher.h (0x804C8464).
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit the type
 * names; revisit when the original inline functions or their real callers are recovered. */
#include "Game/AllocateMemory.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/FrameRotationAxes.h"
#include "Game/BkLarva.h"

#include "Game/AngleConversion.h"
#include "Game/AttackCallback.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectLauncher.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyDispCommon.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParamCommon.h"
#include "Game/EnemyVacuumObject.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GiMissionTarget.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerManage.h"
#include "Game/ResourceOneFile.h"
#include "Game/Singleton.h"
#include "Game/TBlockManage.h"
#include "Game/EnemyRender.h"
#include "Game/AudioManager.h"
#include "Game/Target.h"
#include "Game/Task.h"
#include "Game/SetAdapter.h"
#include "Game/GameState.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_801A1FA0.h"
#include "Game/ClumpUtility.h"
#include "rw/rwcore.h"
#include "Game/fn_80177CF8.h"
#include "Game/fn_8020D1E8.h"
#include "Game/fn_8040_random.h"
#include "Game/UnkManager_80074194.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include <cmath>
#include <cstring>
#include <cstdio>

_stMtnPlayWork *BkLarvaGenerator::s_motions[5];

int BkLarvaGenerator::s_count;

u32 BkLarvaGenerator::s_motionFrame;

const char *BkLarva::s_name = "BkLarva";

const char *SetEnemyBase::s_name = "SetEnemyBase";

SetEnemyBase::SetEnemyBase(Task *parent, SetAdapter *owner) : Task(parent) {
    m_name = s_name;
    m_owner = 0;
    m_buffer = 0;
    if (owner != 0) {
        m_owner = owner;
        m_owner->AttachTask(this);
    }
}

SetEnemyBase::~SetEnemyBase() {
    if (m_buffer != 0) {
        FreeMemory(m_buffer);
    }
    if (m_owner != 0) {
        m_owner->DetachTask();
        m_owner = 0;
    }
}

void SetEnemyBase::Update(float dt) {
    if (m_owner != 0) {
        if (m_owner->MustFinish()) {
            Finish();
            return;
        }
        if (m_owner->IsOutOfRange()) {
            Finish();
            return;
        }
    }
    UpdateBody(dt);
}

BkLarva::BkLarva(BkLarvaGenerator *generator, int index) : Task(generator), m_generator(generator) {
    m_name = s_name;
    m_index = index;
    m_motionIndex = index % 5;
    m_timer = fn_8040EE90();
    m_charInfo = fn_801A0030(0xA2);
    m_charInfo->fn_8019FD64(CharCommandHandler(boost::bind(&BkLarva::fn_8018A6D0, this, _1)));
    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0x20C80);
    m_target->SetFlags(1);
    if (fn_8020D1E8() & 4) {
        m_missionTarget = fn_802B4254(MISSION_HERO, 0);
        if (m_missionTarget) {
            fn_802B4510(m_missionTarget.get(), 1);
        }
    }
    field_0x44.fn_801A3CA4(RESOURCE_BK_LARVA, 3, 0);
    MotionTransform *transform =
        stMtnGetNodeTransform(BkLarvaGenerator::s_motions[m_motionIndex], 10);
    fn_80016390(&field_0x4C, &transform->matrix);
    fn_8018B3F0();
    m_collision = WorldSingleton::Instance()->fn_800C7DEC(m_charInfo, 6.0f, 0, 5, 0,
                                                          Vector3(0.0f, 6.0f, 0.0f));
    m_collision->SetField0x2C(1);
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attackWeak =
        WorldSingleton::Instance()->fn_800C4374(m_collision);
    if (boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            attackWeak.lock()) {
        attack->field_0x34 = 1.0f;
        attack->field_0x38 = 1;
        attack->field_0x3C = 1;
        attack->field_0x40 = 1;
        attack->field_0x54 = 1;
        attack->field_0x10 = AttackCallback(boost::bind(&BkLarva::fn_8018A644, this, _1));
        attack->field_0x55 = 1;
        attack->field_0x1C = AttackCallback(boost::bind(&BkLarva::fn_8018A41C, this, _1));
    }
    if (m_generator->m_setData.appearType == 1) {
        objRpClumpForAllAtomicsToHide(field_0x44.fn_801A378C());
        if (m_missionTarget) {
            fn_802B4510(m_missionTarget.get(), 0);
        }
        field_0x98 = true;
        field_0xCC = 0;
    } else {
        field_0x98 = false;
        field_0xCC = 2;
    }
}

/* Stops the movement sound if it still plays, releasing its place in the generator's count. */
BkLarva::~BkLarva() {
    if (field_0xA8.m_owner != 0) {
        m_generator->m_soundCount--;
        field_0xA8.Stop();
    }
}

/* Places the larva at a random point of the generator's disc: up to AppearRange from its centre
 * in a random direction, raised by Offset_Y for DROP, turned by the generator's rotation; the
 * larva takes the generator's rotation and starts at rest (behaviour inferred). */
void BkLarva::fn_8018B3F0() {
    float range = m_generator->m_setData.appearRange;
    float distance = range * fn_8040EE90();
    float height = 0.0f;
    if (m_generator->m_setData.appearType == 1) {
        height = m_generator->m_setData.offsetY;
    }
    Vector3 offset(distance, height, 0.0f);
    offset = RotateY(offset, fn_8040EC80(0.0f, 2.0f * lbl_805FAD38));
    offset = m_generator->m_matrix * offset;
    m_charInfo->m_position = m_generator->m_position + offset;
    m_charInfo->m_rotation = m_generator->m_rotation;
    m_charInfo->field_0x18.Clear();
}

/* Moves the larva by its velocity and push, lets a shown larva fall, keeps it inside the
 * generator's boundary, then places its model: the shared motion's frame 10, lowered by 2, turned
 * by the character info's rotation and moved to its position; the target goes 5 above it. */
void BkLarva::fn_8018B12C(float dt) {
    Vector3 previous(m_charInfo->m_position);
    m_charInfo->m_position += m_charInfo->field_0x18 * dt;
    m_charInfo->m_position += m_charInfo->field_0x9C;
    m_charInfo->field_0x9C.Clear();
    if (field_0x98) {
        m_charInfo->field_0x18.y -= lbl_804CC424[ENEMY_BK_LARVA][6] * dt;
    }
    if (!m_generator->m_boundary.fn_801A69A0(m_charInfo->m_position)) {
        m_charInfo->m_position = previous;
    }
    RwV3d position;
    position.x = m_charInfo->m_position.x;
    position.y = m_charInfo->m_position.y;
    position.z = m_charInfo->m_position.z;
    MotionTransform *transform =
        stMtnGetNodeTransform(BkLarvaGenerator::s_motions[m_motionIndex], 10);
    fn_80016390(&field_0x4C, &transform->matrix);
    RwMatrix *modelling = &field_0x44.fn_801A3750()->modelling;
    *modelling = field_0x4C;
    RwV3d lower;
    lower.x = 0.0f;
    lower.y = -2.0f;
    lower.z = 0.0f;
    RwMatrixTranslate(modelling, &lower, rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(modelling, &s_zAxis, RadiansToDegrees(m_charInfo->m_rotation.z),
                   rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(modelling, &s_xAxis, RadiansToDegrees(m_charInfo->m_rotation.x),
                   rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(modelling, &s_yAxis, RadiansToDegrees(m_charInfo->m_rotation.y),
                   rwCOMBINEPOSTCONCAT);
    RwMatrixTranslate(modelling, &position, rwCOMBINEPOSTCONCAT);
    RwFrameUpdateObjects(field_0x44.fn_801A3750());
    RwV3d top;
    top.x = 0.0f;
    top.y = 5.0f;
    top.z = 0.0f;
    RwV3dTransformPoint(&top, &top, modelling);
    Vector3 targetPosition(top.x, top.y, top.z);
    fn_800CCE38(m_target.get(), targetPosition);
}

/* The larva's update. Hidden larvae wait for the player to enter the generator's boundary; a
 * shown larva falls to the generator's height, then alternates between waiting and moving (towards
 * the player while the player is inside the boundary, otherwise in a random direction), with at
 * most three movement sounds at a time. A hit larva (state 4) spins and, when its timer runs out,
 * ends with sound 0x6009 and effect 0x78. */
void BkLarva::Update(float dt) {
    switch (field_0xCC) {
    case STATE_HIDDEN:
        if (!m_generator->field_0x138) {
            return;
        }
        if (m_timer < 0.0f) {
            objRpClumpForAllAtomicsToRender(field_0x44.fn_801A378C());
            if (m_missionTarget) {
                fn_802B4510(m_missionTarget.get(), 1);
            }
            field_0xCC = STATE_FALL;
        }
        break;
    case STATE_FALL:
        fn_8018A92C();
        if (m_charInfo->m_position.y < m_generator->m_position.y) {
            m_charInfo->m_position.y = m_generator->m_position.y;
            m_charInfo->field_0x18.y = 0.0f;
            m_timer = fn_8040EC80(1.0f, 2.0f);
            field_0x98 = false;
            field_0xCC = STATE_WAIT;
        }
        break;
    case STATE_WAIT:
        fn_8018A92C();
        if (m_timer < 0.0f) {
            m_timer = fn_8040EC80(1.0f, 2.0f);
            if (m_generator->field_0x138) {
                boost::weak_ptr<CharInfo> player =
                    fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
                boost::shared_ptr<CharInfo> character = player.lock();
                Vector3 direction(0.0f, 0.0f, 0.0f);
                if (character) {
                    direction = character->m_position - m_charInfo->m_position;
                }
                direction = m_generator->field_0xFC * direction;
                direction.y = 0.0f;
                direction.Normalize();
                float minSpeed = m_generator->fn_80189600();
                direction = direction * fn_8040EC80(minSpeed, m_generator->fn_8018B114());
                direction = RotateY(direction, fn_8040EC80(-10.0f * (lbl_805FAD38 / 180.0f),
                                                           10.0f * (lbl_805FAD38 / 180.0f)));
                m_charInfo->field_0x18 = m_generator->m_matrix * direction;
            } else {
                float maxSpeed = m_generator->fn_8018B114();
                Vector3 velocity(fn_8040EC80(m_generator->fn_80189600(), maxSpeed), 0.0f, 0.0f);
                velocity = RotateY(velocity, lbl_805FAD38 * (2.0f * fn_8040EE90()));
                m_charInfo->field_0x18 = m_generator->m_matrix * velocity;
            }
            if (m_generator->m_soundCount < 3) {
                m_generator->m_soundCount++;
                field_0xA8 = PlayLoopFollowingByTable(0x6024, &m_charInfo->m_position, this);
            }
            field_0xCC = STATE_MOVE;
        }
        break;
    case STATE_MOVE:
        fn_8018A92C();
        if (m_timer < 0.0f) {
            m_timer = fn_8040EC80(0.5f, 1.0f);
            m_charInfo->field_0x18.Clear();
            if (field_0xA8.m_owner != 0) {
                m_generator->m_soundCount--;
                field_0xA8.Stop();
            }
            field_0xCC = STATE_WAIT;
        }
        break;
    case STATE_HIT:
        m_timer = 0.5f;
        field_0x98 = true;
        m_target->ClearFlags(1);
        m_collision->UnkSlot2(-1);
        if (m_missionTarget) {
            fn_802B4510(m_missionTarget.get(), 0);
        }
        m_spinX = lbl_805FAD38 * (2.0f * (1.0f + fn_8040EE90()));
        m_spinZ = lbl_805FAD38 * (0.2f * (fn_8040EE90() - 0.5f));
        m_generator->field_0x148--;
        field_0xCC = STATE_SPIN;
        break;
    case STATE_SPIN:
        if (m_timer < 0.0f) {
            RwMatrix *modelling = &field_0x44.fn_801A3750()->modelling;
            if (modelling != 0) {
                Matrix34 matrix = fn_800635A4(modelling);
                AudioManager::Instance()->Play(0x6009, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                fn_801A1ED8(&matrix, 0x78);
            }
            Finish();
            return;
        }
        m_charInfo->m_rotation.x += m_spinX * dt;
        m_charInfo->m_rotation.z += m_spinZ * dt;
        if (g_gameState.clock.stageFrameCount & 1) {
            objRpClumpForAllAtomicsToHide(field_0x44.fn_801A378C());
        } else {
            objRpClumpForAllAtomicsToRender(field_0x44.fn_801A378C());
        }
        break;
    }
    fn_8018B12C(dt);
    if (m_missionTarget && fn_802B4548(m_missionTarget.get())) {
        const Vector3 &position = m_charInfo->m_position + Vector3(0.0f, 10.0f, 0.0f);
        fn_802B44C8(m_missionTarget.get(), &position);
    }
    m_timer -= dt;
}

/* One collision push of fn_8018A92C: the hit's depth and its push direction. */
struct BkLarvaPush {
    BkLarvaPush() {}

    float depth;
    Vector3 direction;
};

/* Pushes the larva out of what its collision sphere touches: each hit's normal is flattened in
 * the generator's frame and scaled by the hit's depth (at most 16 hits), and the character info's
 * vector at 0x9C gets half of the depth-weighted sum (behaviour inferred). */
void BkLarva::fn_8018A92C() {
    if (m_collision.get() == 0) {
        return;
    }
    SonicteamUSA::System::Collision::CollisionResultList *hits = m_collision->GetHits();
    if (hits != 0 && hits->Size() > 0) {
        UnkProbeIterator_80027374 it(hits->Begin());
        static BkLarvaPush s_pushes[16];
        static int s_count = 0;
        s_count = 0;
        float total = 0.0f;
        for (; it != hits->End(); ++it) {
            UnkProbeHit_8001E9BC *hit = it.node->GetHit();
            if (hit == 0 || it.node->GetRangeFlags() == 0 ||
                (it.node->GetRangeFlags() & 0x140000) != 0) {
                continue;
            }
            Vector3 direction = hit->GetFaceNormal();
            direction = m_generator->field_0xFC * direction;
            direction.y = 0.0f;
            float depth = hit->m_info.GetSeparation();
            direction *= -depth;
            direction = m_generator->m_matrix * direction;
            total += depth;
            s_pushes[s_count].depth = depth;
            s_pushes[s_count].direction = direction;
            if (++s_count >= 16) {
                s_count = 15;
            }
        }
        if (s_count != 0) {
            for (int i = 0; i < s_count; i++) {
                m_charInfo->field_0x9C +=
                    s_pushes[i].direction * (s_pushes[i].depth / total) * 0.5f;
            }
        }
    }
}

/* The model a vacuumed larva leaves behind: its single part. */
static const Unk801A35ACEntry s_vacuumModelParts[1] = {
    {3, -1},
};

/* For a vacuum command (0x14) a model of the larva is pulled in by an EnemyVacuumObject, the kill
 * is reported for the generator's owner (with bit 2 when fn_8021C958 holds for the vacuum's
 * owner, after effect 0x5F), the generator's count of larvae still to spawn drops and the larva
 * ends. Every command is then marked received, so the original's fallback (a weak pointer to the
 * character info, then the "not received" report) never runs. */
void BkLarva::fn_8018A6D0(CharCommand &command) {
    switch (command.m_type) {
    case 0x14: {
        VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
        UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
        unsigned int boneId = resources->GetBoneId(RESOURCE_BK_LARVA, 4);
        u32 motionId = resources->GetMotionId(RESOURCE_BK_LARVA, 5);
        boost::shared_ptr<EnemyRender> model = fn_802CDB08(
            RESOURCE_BK_LARVA, Unk801A35ACDescriptor(s_vacuumModelParts, 1), boneId, motionId);
        if (model) {
            model->fn_802CD68C(1, 30.0f);
            fn_8028CFC4(&vacuum, model, &m_charInfo->m_position, &m_charInfo->m_rotation, true);
        }
        unsigned int flags = 1;
        if (boost::shared_ptr<CharInfo> attacker = fn_801DADFC(&vacuum).lock()) {
            AddScore(attacker, SCORE_BK_LARVA);
            if (fn_8021C958(attacker)) {
                flags |= 4;
            }
        }
        Sonicteam::System::Singleton<Unk801A2AF4,
                                     Sonicteam::System::CreateStatic<Unk801A2AF4> >::Instance()
            ->fn_801A2150(m_generator->m_owner, 2, flags);
        m_generator->field_0x148--;
        Finish();
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.fn_801D9CFC(boost::weak_ptr<CharInfo>(m_charInfo));
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        printf("Command isn't Received ! : (%d)%s\n", command.m_type, command.fn_801D9CA8());
    }
}

/* Records where the hit came from: param.field_0x34 = the hit point minus the attacker's
 * position. */
void BkLarva::fn_8018A644(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> attacker = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - attacker->m_position;
}

/* The larva is hit: it is knocked away (away from the hit and up when the generator's up
 * direction points mostly up, along that up direction otherwise unless it points below -0.001),
 * faces the hit, plays one of two sounds and effect 0x6C, reports the kill as the vacuum command
 * does and moves to state 4. Parameter row 9 of the enemy tables is the larva's. */
void BkLarva::fn_8018A41C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.field_0x54 = 1;
    Vector3 velocity(0.0f, 0.0f, 0.0f);
    if (m_generator->m_up.y > 0.8f) {
        velocity = param.field_0x34;
        velocity.y = 0.0f;
        velocity *= lbl_804CC604[ENEMY_BK_LARVA][0];
        velocity.y = 0.5f * (lbl_804CC424[ENEMY_BK_LARVA][6] * lbl_804CC604[ENEMY_BK_LARVA][1]);
    } else if (m_generator->m_up.y >= -0.001f) {
        velocity = m_generator->m_up;
        velocity *= 20.0f;
    }
    m_charInfo->field_0x18 = velocity;
    m_charInfo->m_rotation.y = std::atan2(param.field_0x34.x, param.field_0x34.z);
    if (static_cast<int>(2.0f * fn_8040EE90()) != 0) {
        AudioManager::Instance()->Play(0x6004, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(0x6005, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
    }
    fn_801A1F54(&param.field_0x18, &param.field_0x24, 0x6C);
    unsigned int flags = 1;
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
        param.field_0x0.lock();
    if (attack.get() != 0) {
        boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();
        if (attacker.get() != 0) {
            AddScore(attacker, SCORE_BK_LARVA);
            if (fn_8021C958(attacker)) {
                flags |= 4;
            }
        }
    }
    Sonicteam::System::Singleton<Unk801A2AF4,
                                 Sonicteam::System::CreateStatic<Unk801A2AF4> >::Instance()
        ->fn_801A2150(m_generator->m_owner, 2, flags);
    field_0xCC = 4;
}

const char *BkLarvaGenerator::s_name = "BkLarvaGenerator";

BkLarvaGenerator::BkLarvaGenerator(Task *parent, SetAdapter *owner)
    : SetEnemyBase(parent, owner), field_0x13C(20.0f), field_0x140(0), m_soundCount(0) {
    m_name = s_name;
    m_charInfo = fn_801A0030(0xA2);
    m_owner->SetCharInfo(m_charInfo);
    m_owner->KeepState();
    m_charInfo->fn_8019FD64(
        CharCommandHandler(boost::bind(&BkLarvaGenerator::fn_80189610, this, _1)));
    field_0x84 = 0;
    field_0x138 = false;
    if (s_count == 0) {
        UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
        unsigned int boneId = resources->GetBoneId(RESOURCE_BK_LARVA, 4);
        u16 motion = resources->GetMotionId(RESOURCE_BK_LARVA, 5);
        for (int i = 0; i < 5; i++) {
            _stMtnPlayWork *work = stMtnCreatePlayWork(boneId, 1);
            if (work != 0) {
                stMtnRequestCurrentFrame(work, 0, 12.0f * i);
                stMtnRequestFrameSpeed(work, 0, 1.0f + (0.2f * fn_8040EE90() - 0.1f));
                stMtnRequestSingleMotion(work, motion);
                s_motions[i] = work;
            }
        }
    }
    s_count++;
    ReadOwner(m_owner);
}

BkLarvaGenerator::~BkLarvaGenerator() {
    fn_80189A4C();
    if (m_owner != 0 && field_0x148 <= 0) {
        m_owner->ClearFlags(SetAdapter::FLAG_SAVED);
        m_owner->SetFlags(SetAdapter::FLAG_KEEP_STATE_ON_CONTINUE);
        m_owner->DeactivateAndKeepState();
    }
    fn_8004EE88(this);
    if (--s_count == 0) {
        for (int i = 4; i >= 0; i--) {
            stMtnDestroyPlayWork(s_motions[i]);
        }
    }
}

/* Keeps the number of larvae still to spawn (field_0x148) in the owner's saved state, creating
 * the state on first use (name inferred). */
void BkLarvaGenerator::fn_80189A4C() {
    if (m_owner == 0) {
        return;
    }
    if (m_owner->m_adapterState == 0) {
        SBkLarvaStateData *state = new SBkLarvaStateData(field_0x148);
        if (state != 0) {
            m_owner->SetState(state);
        }
    } else {
        SBkLarvaStateData *state = dynamic_cast<SBkLarvaStateData *>(m_owner->m_adapterState);
        if (state != 0) {
            state->field_0x4 = field_0x148;
        }
    }
}

void BkLarvaGenerator::UpdateBody(float dt) {
    int index;

    fn_80189A4C();
    switch (field_0x84) {
    case STATE_WAIT_RESOURCES:
        if (UnkResourceManager_800122D4::Instance()->GetLoadState(RESOURCE_BK_LARVA) == 3 &&
            fn_80177CF8()) {
            Vector3 position;
            m_owner->GetPosition(&position);
            field_0x2C =
                lbl_8051CE88[0]->fn_8003A380(reinterpret_cast<s16 **>(&m_buffer), &position);
            field_0x84 = STATE_WAIT_BLOCKS;
        }
        break;
    case STATE_WAIT_BLOCKS: {
        bool loaded = false;
        for (int i = 0; i < static_cast<int>(field_0x2C); i++) {
            if (lbl_8051CE88[0]->fn_8003A4FC(static_cast<s16 *>(m_buffer)[i])) {
                loaded = true;
                break;
            }
        }
        if (!loaded) {
            break;
        }
        if (m_buffer != 0) {
            FreeMemory(m_buffer);
            m_buffer = 0;
        }
        field_0x84 = STATE_SPAWN;
    }
    case STATE_SPAWN:
        index = field_0x140;
        field_0x140++;
        new BkLarva(this, index);
        if (field_0x140 >= m_setData.num) {
            field_0x84 = STATE_WATCH;
        }
        break;
    case STATE_WATCH: {
        if ((g_gameState.clock.stageFrameCount & 7) == 0) {
            boost::weak_ptr<CharInfo> player =
                fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
            boost::shared_ptr<CharInfo> character = player.lock();
            if (character) {
                field_0x138 = m_boundary.fn_801A68C0(character->m_position);
            }
        }
        if (s_motionFrame != g_gameState.clock.stageFrameCount) {
            s_motionFrame = g_gameState.clock.stageFrameCount;
            float speed = 60.0f * dt + 0.000001f;
            for (int i = 0; i < 5; i++) {
                stMtnRequestFrameSpeed(s_motions[i], 0, speed);
                stMtnUpdatePlayWork(s_motions[i]);
            }
        }
        int count = 0;
        fn_8004EAEC(this, &count);
        if (count == 0) {
            Finish();
        }
        break;
    }
    }
}

void BkLarvaGenerator::ResetFromOwner(SetAdapter *owner) {
    fn_8004EE88(this);
    ReadOwner(owner);
    field_0x140 = 0;
    field_0x84 = 0;
}

void BkLarvaGenerator::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
    owner->GetParams(&m_setData, sizeof(m_setData));
    m_boundary.fn_801A69FC(m_position, m_rotation, m_setData);
    m_charInfo->m_position = m_position;
    m_charInfo->m_rotation = m_rotation;
    if (owner->m_adapterState != 0) {
        SBkLarvaStateData *state = dynamic_cast<SBkLarvaStateData *>(owner->m_adapterState);
        if (state != 0) {
            m_setData.num = state->field_0x4;
        }
    }
    field_0x148 = m_setData.num;
    m_matrix.SetIdentity();
    m_matrix.RotateZ(m_rotation.z);
    m_matrix.RotateX(m_rotation.x);
    m_matrix.RotateY(m_rotation.y);
    m_up = m_matrix * Vector3(0.0f, 1.0f, 0.0f);
    field_0xFC = m_matrix.Inverse();
}

void BkLarvaGenerator::fn_80189610(CharCommand &command) {
    if (command.m_type == 0x19) {
        command.m_flags |= CharCommand::FLAG_RECEIVED;
    }
}

float BkLarvaGenerator::fn_80189600() const {
    return 12.5f * m_setData.moveSpeedRatio;
}

static const char *s_appearTypeLabels[2] = {
    "AppearType : NORMAL",
    "AppearType : DROP",
};

/* Label callback of the AppearType (9) and Offset_Y (10) entries: AppearType's label records its
 * value, and Offset_Y is labelled only for DROP (1); other entries get an empty label. */
extern "C" const char *fn_8018958C(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 10:
        if (s_appearType == 1) {
            return "Offset_Y";
        }
        break;
    }
    return "";
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "Num", 10, 1, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "AppearRange", 0, 0, 0, 30.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_8018958C, 0},
    {4, "Offset_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8018958C, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

extern "C" void fn_8018952C() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_BK_LARVA, new ResourceOneFile("enemy/BkLarvaData.one", false));
}

extern "C" void fn_80189504() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_BK_LARVA);
}

void BkLarvaGenerator::Create(SetAdapter *owner) {
    new BkLarvaGenerator(TaskManager::Instance()->GetTaskRoot(14), owner);
}

GadgetTypeInfo lbl_8053081C = {
    "BK_LARVA", fn_8018952C, fn_80189504, BkLarvaGenerator::Create, 0, 0, 0x91, 2,
    0,          5,           s_paramInfo,
};
