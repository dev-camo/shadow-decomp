/* The FIRE_VINE gadget: Vine::Vine and the fire balls it shoots, Vine::FireBall and
 * Vine::FireBallBlast (class names from RTTI; behaviour in the class comments). File name inferred
 * from the classes. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The vine model's damage callback, the fire ball's collision callback and the blast's callback
 * before a hit are boost::function objects built with boost::bind(&Class::Method, this, _1); their
 * managers, invokers and copy functions come from the boost headers. */
/* The unit's .rodata starts with what these headers produce, in this order: the type names of
 * TNumEdit.h at USA (GUPE8P) 0x804C1588, the axes of FrameRotationAxes.h at 0x804C15BC, the zero
 * templates of ToRwV3d.h at 0x804C15E0 (CharaColliBaseCharInfo.h includes it through RangeBase.h),
 * the type names of CharaColliBaseCharInfo.h at 0x804C15FC and the zero template of
 * EffectLauncher.h, which GadgetStageData.h includes, at 0x804C166C.
 * Matching workaround: FrameRotationAxes.h is included only for its axes; nothing here calls its
 * functions. The stand-in inline functions of TNumEdit.h and CharaColliBaseCharInfo.h (see
 * TNumEdit.h) emit the names; revisit when the original inline functions or their real callers are
 * recovered. They also emit four RTTI base lists at the start of this object's .data (+0x00,
 * +0x0C, +0x18, +0x24), which the linker drops. */
#include "Game/TNumEdit.h"
#include "Game/FrameRotationAxes.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/Vine.h"
#include "Game/AdjustAngle.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetStageData.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/MotionSequenceModule.h"
#include "Game/UnkFrameSearch_80169E8C.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/MotionControl.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

static const char *s_modelFile = "VINE.BIN";
/* The names of the two models' entries, motions and attack nodes. */
static const char *s_vine = "vine";
static const char *s_seed = "seed";
/* The event of the vine's attack motion at which it shoots a fire ball (name inferred). */
static const unsigned short s_fireBallEvent = 0x5000;

/* The motion sequence tables of the vine and the seed: one single-entry group per motion
 * (see MotionSequenceModule.h). */
static const UnkEnemyParaEntry_800C9178 s_vineEntry0[1] = {
    {5, -1, -1, 30, 1},
};
static const UnkEnemyParaEntry_800C9178 s_vineEntry1[1] = {
    {4, -1, -1, 30, 0},
};
static const UnkEnemyParaEntry_800C9178 s_vineEntry2[1] = {
    {3, -1, -1, 30, 0},
};
static const UnkEnemyParaEntry_800C9178 s_vineEntry3[1] = {
    {1, -1, -1, 30, 0},
};
static const UnkEnemyParaEntry_800C9178 s_vineEntry4[1] = {
    {2, -1, -1, 30, 0},
};
static const UnkEnemyParaGroup_800C961C s_vineGroups[5] = {
    {s_vineEntry0, 1, -1}, {s_vineEntry1, 1, -1}, {s_vineEntry2, 1, -1},
    {s_vineEntry3, 1, -1}, {s_vineEntry4, 1, -1},
};
static const UnkEnemyParaData_8017B8E4 s_vineSequences = {s_vineGroups, 5};

static const UnkEnemyParaEntry_800C9178 s_seedEntry0[1] = {
    {1, -1, -1, 30, 0},
};
static const UnkEnemyParaEntry_800C9178 s_seedEntry1[1] = {
    {2, -1, -1, 30, 0},
};
static const UnkEnemyParaGroup_800C961C s_seedGroups[2] = {
    {s_seedEntry0, 1, -1},
    {s_seedEntry1, 1, -1},
};
static const UnkEnemyParaData_8017B8E4 s_seedSequences = {s_seedGroups, 2};

namespace Vine {

const char *Vine::s_name = "Vine";

Vine::Vine(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_VINE, CharInfo::CATEGORY_GADGET, "Vine");
    ReadOwner(owner);

    m_models[0] = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[0]->CreateModel(s_vine, 0);
    m_models[1] = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_models[1]->CreateModel(s_seed, 0);
    m_models[1]->Hide();
    m_models[0]->SetupMotion(s_vine);
    m_models[0]->EnableMotionYMove();
    m_models[1]->SetupMotion(s_seed);
    m_models[1]->EnableMotionYMove();
    SetupSequences();

    m_models[0]->EnableCollisionSetting(s_vine, boost::weak_ptr<CharInfo>(m_charInfo), s_vine);
    {
        /* The original destroys weakAttack after the seed's two calls below and before the frame
         * search: they live in this block. */
        boost::weak_ptr<CharaColliAttack> weakAttack = m_models[0]->CreateAttack(s_vine);
        if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&Vine::OnDamage, this, _1));
        }
        m_models[1]->EnableCollisionSetting(s_seed, boost::weak_ptr<CharInfo>(m_charInfo));
        m_models[1]->DisableCollision(s_seed, -1);
    }

    UnkFrameSearch_80169E8C search;
    search.id = 1;
    m_models[0]->ForAllParts(fn_80169E8C, &search);
    m_launchFrame = search.frame;

    m_target = fn_801E72DC(0x800);
    UpdateModelMatrix();
}

Vine::~Vine() {
    fn_801E7108(m_target);
    DeleteSequences();
}

void Vine::UpdateBody(float dt) {
    for (int i = 0; i < 2; i++) {
        if (m_models[i].get() != 0) {
            m_models[i]->Update(dt);
        }
    }
    UpdateSequences(dt);

    switch (m_state) {
    case STATE_START:
        UpdateStart(dt);
        break;
    case STATE_WAIT:
        UpdateWait(dt);
        break;
    case STATE_ATTACK:
        UpdateAttack(dt);
        break;
    case STATE_DIE:
        UpdateDie(dt);
        break;
    case STATE_DEAD:
        UpdateDead(dt);
        break;
    case STATE_REVIVE:
        UpdateRevive(dt);
        break;
    case STATE_DAMAGE:
        UpdateDamage(dt);
        break;
    case STATE_8:
        /* Matching workaround: an empty arm for state 8, whose body is unknown (nothing in this
         * file enters state 8). The original tests the state against 8 and its jump table has an
         * entry for 8; without this arm the bound becomes 7, one word of UpdateBody differs and the
         * table loses that entry. Revisit when what state 8 does is found. */
        break;
    }

    UpdateModelMatrix();
}

void Vine::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    if (m_models[0].get() != 0) {
        m_models[0]->UpdateMotion();
        m_models[0]->DrawDebug();

        UnkRotation3 rotation;

        rotation.x = DegreesToRadians(90.0f);
        DrawDebugCylinder(m_charInfo->m_position, rotation, ROTATE_ORDER_XYZ, 5.0f,
                          m_params.radius);
    }
}

void Vine::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_health = 3.0f;
    m_timer = 0.0f;
    SetState(STATE_WAIT);
}

void Vine::UpdateModelMatrix() {
    static const float s_turnStep = DegreesToRadians(2.0f);
    static const float s_halfTurn = DegreesToRadians(180.0f);

    if (m_state == STATE_WAIT || m_state == STATE_ATTACK) {
        Matrix34 rotation;

        rotation = g_identityMatrix;
        rotation.RotateY(m_charInfo->m_rotation.y);
        rotation.RotateX(m_charInfo->m_rotation.x);
        rotation.RotateZ(m_charInfo->m_rotation.z);

        /* The vine's up direction, then the direction to the target. */
        Vector3 direction(0.0f, 1.0f, 0.0f);

        direction = rotation * direction;
        if (direction.y < 0.0f) {
            float yaw;
            float pitch;

            direction = m_targetPosition - m_charInfo->m_position;
            GetAngleXY(direction, &pitch, &yaw);
            yaw += s_halfTurn;
            m_charInfo->m_rotation.y = AdjustAngle(yaw, m_charInfo->m_rotation.y, s_turnStep);
        } else {
            float yaw;
            float pitch;

            direction = m_targetPosition - m_charInfo->m_position;
            GetAngleXY(direction, &pitch, &yaw);
            m_charInfo->m_rotation.y = AdjustAngle(yaw, m_charInfo->m_rotation.y, s_turnStep);
        }
    }

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    for (int i = 0; i < 2; i++) {
        if (m_models[i].get() != 0) {
            m_models[i]->SetMatrix(&matrix);
        }
    }

    if (m_launchFrame != 0 && m_target.get() != 0) {
        RwMatrix *ltm = RwFrameGetLTM(m_launchFrame);

        fn_800CCE38(m_target.get(), Vector3(ltm->pos.x, ltm->pos.y, ltm->pos.z));
    }
}

void Vine::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAIT || m_state == STATE_ATTACK) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags &
                 (ATTACK_KIND_BODY | ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET |
                  ATTACK_KIND_STICK | ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION)) == 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
        }

        m_health -= param.m_damage;
        if (m_health <= 0.0f) {
            SetState(STATE_DIE);
        } else {
            SetState(STATE_DAMAGE);
        }
        param.m_result = ATTACK_RESULT_DAMAGED;
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

void Vine::ShootFireBall() {
    if (m_models[0].get() != 0 && m_launchFrame != 0) {
        FireBallParam_8014EDBC param;
        RwMatrix *ltm = RwFrameGetLTM(m_launchFrame);

        param.m_position.x = ltm->pos.x;
        param.m_position.y = ltm->pos.y;
        param.m_position.z = ltm->pos.z;

        param.m_velocity = (m_targetPosition - param.m_position).Normalized();
        param.m_velocity *= 3.0f;
        FireBall::Create(param);
        AudioManager::Instance()->Play(0x7543, &param.m_position, 0, SE_OPTION_POSITION);
    }
}

bool Vine::UpdateTarget() {
    if (m_targetInfo.expired()) {
        boost::weak_ptr<CharInfo> nearest;

        nearest = PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position);
        if (!nearest.expired()) {
            boost::shared_ptr<CharInfo> info = nearest.lock();
            Vector3 infoPosition;
            Vector3 position;

            infoPosition = info->m_position;
            infoPosition.y = 0.0f;
            position = m_charInfo->m_position;
            position.y = 0.0f;
            const Vector3 &offset = infoPosition - position;
            float radiusSq = m_params.radius * m_params.radius;
            if (offset.LengthSquared() < radiusSq) {
                m_targetInfo = info;
                m_targetPosition = info->m_position;
                return true;
            }
        }
    } else if (boost::shared_ptr<CharInfo> info = m_targetInfo.lock()) {
        Vector3 infoPosition;
        Vector3 position;

        infoPosition = info->m_position;
        infoPosition.y = 0.0f;
        position = m_charInfo->m_position;
        position.y = 0.0f;
        const Vector3 &offset = infoPosition - position;
        if (offset.LengthSquared() > GetLoseDistanceSq()) {
            m_targetInfo.reset();
            return false;
        }
        m_targetPosition = info->m_position;
        return true;
    }
    return false;
}

/* STATE_START: enters STATE_WAIT. */
void Vine::UpdateStart(float dt) {
    switch (m_step) {
    case 0:
        SetState(STATE_WAIT);
        break;
    /* Matching workaround: empty arms for steps 1 and 2, whose bodies are unknown (nothing in this
     * file sets step 2). With both arms the function is 0x28 bytes, as in the original; without
     * case 2 it is 0x2C bytes, without case 1 0x34 and without both 0x20. Each of the other state
     * functions likewise has an empty case 2: without it the original's extra branch after the
     * compares is lost and the function is one word shorter. Revisit when the body of step 2 is
     * found. */
    case 1:
        break;
    case 2:
        break;
    }
}

/* STATE_WAIT: plays the vine's group 0 and attacks once a target has been there for
 * "attack sec". */
void Vine::UpdateWait(float dt) {
    switch (m_step) {
    case 0:
        SetSequenceGroup(0, 0);
        m_step = 1;
        m_timer = m_params.attackSec;
        break;
    case 1:
        if (UpdateTarget()) {
            m_timer -= dt;
            if (m_timer < 0.0f) {
                SetState(STATE_ATTACK);
            }
        }
        break;
    case 2: /* Matching workaround: as above (the original's branch for step 2). */
        break;
    }
}

/* STATE_ATTACK: plays the vine's group 1, shoots a fire ball at the motion's event 0x5000 and
 * returns to STATE_WAIT when the group ends. */
void Vine::UpdateAttack(float dt) {
    switch (m_step) {
    case 0:
        SetSequenceGroup(0, 1);
        m_step = 1;
        break;
    case 1:
        if (boost::shared_ptr<_stMtnPlayWork> motion = m_motions[0].lock()) {
            /* stMtnGetEventData copies the event's data here; it is not used. */
            u8 payload[8];

            if (stMtnGetEventData(motion.get(), 0, s_fireBallEvent, payload, 0) != 0) {
                ShootFireBall();
            }
        }
        if (IsSequenceFinished(0)) {
            SetState(STATE_WAIT);
        }
        break;
    case 2: /* Matching workaround: as above (the original's branch for step 2). */
        break;
    }
}

/* STATE_DIE: plays the vine's group 3 and the seed's group 0, then enters STATE_DEAD. */
void Vine::UpdateDie(float dt) {
    switch (m_step) {
    case 0:
        m_models[1]->Show();
        m_step = 1;
        SetSequenceGroup(0, 3);
        SetSequenceGroup(1, 0);
        break;
    case 1:
        if (IsSequenceFinished(0)) {
            SetState(STATE_DEAD);
        }
        break;
    case 2: /* Matching workaround: as above (the original's branch for step 2). */
        break;
    }
}

/* STATE_DEAD: once the seed's group has ended, waits "revive sec", then enters STATE_REVIVE with
 * the vine's group 4 and the seed's group 1. */
void Vine::UpdateDead(float dt) {
    switch (m_step) {
    case 0:
        m_step = 1;
        m_timer = m_params.reviveSec;
        m_models[0]->DisableCollision(s_vine, -1);
        m_models[1]->EnableCollision(s_seed, -1);
        break;
    case 1:
        if (IsSequenceFinished(1)) {
            m_timer -= dt;
            if (m_timer <= 0.0f) {
                SetState(STATE_REVIVE);
                SetSequenceGroup(0, 4);
                SetSequenceGroup(1, 1);
            }
        }
        break;
    case 2: /* Matching workaround: as above (the original's branch for step 2). */
        break;
    }
}

/* STATE_REVIVE: restores the health, plays sound 0x7530 and enters STATE_WAIT when the vine's
 * group ends. */
void Vine::UpdateRevive(float dt) {
    switch (m_step) {
    case 0:
        m_step = 1;
        m_health = 3.0f;
        AudioManager::Instance()->Play(0x7530, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        break;
    case 1:
        if (IsSequenceFinished(0)) {
            SetState(STATE_WAIT);
            m_models[0]->EnableCollision(s_vine, -1);
            m_models[1]->Hide();
            m_models[1]->DisableCollision(s_seed, -1);
        }
        break;
    case 2: /* Matching workaround: as above (the original's branch for step 2). */
        break;
    }
}

/* STATE_DAMAGE: plays the vine's group 2, then returns to STATE_WAIT. */
void Vine::UpdateDamage(float dt) {
    switch (m_step) {
    case 0:
        SetSequenceGroup(0, 2);
        m_step = 1;
        break;
    case 1:
        if (IsSequenceFinished(0)) {
            SetState(STATE_WAIT);
        }
        break;
    case 2: /* Matching workaround: as above (the original's branch for step 2). */
        break;
    }
}

void Vine::SetupSequences() {
    m_motions[0] = m_models[0]->GetMotionPlayWork(s_vine);
    m_motionBases[0] = m_models[0]->GetMotionID(s_vine);
    m_sequences[0] = new MotionSequenceModule;
    m_sequences[0]->SetData(&s_vineSequences);
    m_sequences[0]->fn_800C9484(0);

    m_motions[1] = m_models[1]->GetMotionPlayWork(s_seed);
    m_motionBases[1] = m_models[1]->GetMotionID(s_seed);
    m_sequences[1] = new MotionSequenceModule;
    m_sequences[1]->SetData(&s_seedSequences);
    m_sequences[1]->fn_800C9484(0);
}

/* An ordinary member that only the destructor calls; the original expands it there. Its place in
 * the file follows from MotionSequenceModule's destructor, whose copy stands behind the first
 * function that uses it: between UpdateSequences and SetupSequences (USA (GUPE8P) 0x8014EFB4). */
void Vine::DeleteSequences() {
    for (int i = 0; i < 2; i++) {
        if (m_sequences[i] != 0) {
            delete m_sequences[i];
            m_sequences[i] = 0;
        }
    }
}

void Vine::UpdateSequences(float dt) {
    for (int i = 0; i < 2; i++) {
        if (m_sequences[i] != 0) {
            if (boost::shared_ptr<_stMtnPlayWork> motion = m_motions[i].lock()) {
                m_sequences[i]->fn_800C9178(motion.get(), m_motionBases[i], dt);
                m_sequences[i]->fn_800C9554(motion.get());
            }
        }
    }
}

void Vine::SetSequenceGroup(int model, int group) {
    if (m_sequences[model] != 0) {
        m_sequences[model]->fn_800C9484(group);
    }
}

bool Vine::IsSequenceFinished(int model) {
    if (m_sequences[model] != 0) {
        return m_sequences[model]->IsFinished();
    }
    return false;
}

float Vine::GetLoseDistanceSq() {
    float distance = m_params.radius + MetersToUnits(1.0f);

    return distance * distance;
}

} // namespace Vine

/* Uses the literal: the original takes the string's address here instead of loading s_modelFile. */
extern "C" void fn_8014EE20(void) {
    RequestResource("VINE.BIN", REQUEST_BIN);
}

extern "C" void fn_8014EE1C(void) {}

void Vine::Vine::Create(SetAdapter *owner) {
    new Vine(TaskManager::Instance()->GetTaskRoot(11), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "radius", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "attack sec", 0, 0, 0, 1.0f, 0.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "revive sec", 0, 0, 0, 1.0f, 0.0f, 10000.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_8052A494 = {
    "FIRE_VINE", fn_8014EE20, fn_8014EE1C, Vine::Vine::Create, 0, 0, 0x1131, 1, 0, 10, s_paramInfo,
};

namespace Vine {

const char *FireBall::s_name = "FireBall";

FireBallParam_8014EDBC::FireBallParam_8014EDBC() : m_lifetime(5.0f) {}

FireBallParam_8014EDBC &FireBallParam_8014EDBC::operator=(const FireBallParam_8014EDBC &other) {
    m_position = other.m_position;
    m_velocity = other.m_velocity;
    m_lifetime = other.m_lifetime;
    return *this;
}

FireBall::FireBall(Task *parent, const FireBallParam_8014EDBC &param) : Task(parent) {
    m_name = s_name;
    m_param = param;
    m_clump = RpClumpClone(static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "JG0000FVINEBALL.DFF")));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_FIRE_BALL, CharInfo::CATEGORY_GADGET, "FireBall");
    m_charInfo->m_position = m_param.m_position;
    m_particleCtrl = CreateGadgetParticleCtrl(m_clump);
    m_particleCtrl->PlayRefExternal(-1);

    void *collision =
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "JG0000FVINEBALL.CCL");
    {
        /* The original destroys probe before it clears m_state: it lives in this block. */
        boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->Create(
            m_charInfo, collision, CULLING_GROUP_ENEMY_ATTACK, 0);

        m_charCollision = CreateGadgetCharCollision(probe);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&FireBall::OnCollision, this, _1));
    }
    m_state = 0;
}

FireBall::~FireBall() {
    m_particleCtrl.reset();
    if (m_clump != 0) {
        if (RpWorld *world = RpClumpGetWorld(m_clump)) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

void FireBall::Update(float dt) {
    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1: {
        Vector3 hit;

        Vector3 end = m_charInfo->m_position + m_param.m_velocity;
        if (ProbeSegment(&hit, m_charInfo->m_position, end)) {
            m_charInfo->m_position = hit;
            m_state = 2;
        } else {
            m_charInfo->m_position += m_param.m_velocity;
        }
        m_param.m_lifetime -= dt;
        if (m_param.m_lifetime < 0.0f) {
            m_state = 3;
        }
        break;
    }
    case 2:
        FireBallBlast::Create(&m_charInfo->m_position);
        m_state = 3;
        break;
    case 3:
        Finish();
        break;
    }

    UpdateClumpPosition();
    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

/* Stores the vector in an RwV3d (inline function and name inferred).
 * Matching workaround: no release has a copy of this function. UpdateClumpPosition calls the smart
 * pointer's operator-> (USA (GUPE8P) 0x8014E46C, and 0x3267D0 in the PS2 release, SLUS-21261),
 * which this compiler does when the call is in an argument of an inline function whose own call is
 * a statement; with the three assignments written there it is expanded. This is not a general
 * conversion: for the same three stores the door (USA 0x801435F0) and the hint ring (0x80109A3C)
 * expand the operator. Revisit when the original function is found. */
static inline void StorePosition(RwV3d *out, const Vector3 &vector) {
    out->x = vector.x;
    out->y = vector.y;
    out->z = vector.z;
}

void FireBall::UpdateClumpPosition() {
    RwV3d position;

    StorePosition(&position, m_charInfo->m_position);
    RwFrameTranslate(static_cast<RwFrame *>(m_clump->object.parent), &position, rwCOMBINEREPLACE);
}

void FireBall::OnCollision(ColliDetectArgs &args) {
    if (m_state == 1) {
        m_state = 2;
    }
}

void FireBall::Create(const FireBallParam_8014EDBC &param) {
    new FireBall(TaskManager::Instance()->GetTaskRoot(11), param);
}

const char *FireBallBlast::s_name = "FireBallBlast";

FireBallBlast::FireBallBlast(Task *parent, const Vector3 *position) : Task(parent) {
    m_name = s_name;
    m_position = *position;

    boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_position, 1.0f, 0x40000, CULLING_GROUP_ENEMY_ATTACK, 0, g_noOwner, g_zeroVector);

    m_charCollision = CreateGadgetCharCollision(probe);

    Vector3 direction(0.0f, 1.0f, 0.0f);

    PlayStageEffect(&m_position, &direction, 0x1A);
    m_state = 0;
    m_timer = 0.0f;
    m_radius = 0.0f;
}

FireBallBlast::~FireBallBlast() {}

void FireBallBlast::Update(float dt) {
    switch (m_state) {
    case 0:
        m_timer = 0.0f;
        m_state = 1;
        m_radius = 5.0f;
        AudioManager::Instance()->Play(0x7544, &m_position, 0, SE_OPTION_POSITION);
        break;
    case 1:
        m_timer += dt;
        if (m_timer >= 0.13f) {
            m_state = 2;
            m_timer = 0.0f;
            if (m_charCollision.get() != 0) {
                boost::weak_ptr<CharaColliAttack> weakAttack =
                    CharaColliManagerSingleton::Instance()->CreateAttack(m_charCollision->m_probe);

                if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
                    attack->m_attackEnabled = true;
                    attack->m_strength = 3;
                    attack->m_damage = 2.0f;
                    attack->m_kindFlags = ATTACK_KIND_BODY;
                    attack->m_hitBeforeCallback =
                        AttackCallback(boost::bind(&FireBallBlast::OnHitBefore, this, _1));
                }
                m_charCollision->m_probe->SetSize(m_radius, -2, 0.0f, 0.0f);
            }
        }
        break;
    case 2:
        m_timer += dt;
        if (m_timer >= 0.87f) {
            m_timer = 0.87f;
            m_state = 3;
        }
        /* The radius grows from 5 to 15 while the timer runs to 0.87. */
        m_radius = (15.0f - 5.0f) / 0.87f * m_timer + 5.0f;
        if (m_radius >= 15.0f) {
            m_radius = 15.0f;
        }
        if (m_charCollision.get() != 0) {
            m_charCollision->m_probe->SetSize(m_radius, -2, 0.0f, 0.0f);
        }
        break;
    case 3:
        Finish();
        break;
    }

    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }
}

void FireBallBlast::OnHitBefore(AttackCallbackParam &param) {}

void FireBallBlast::Create(const Vector3 *position) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new FireBallBlast(parent, position);
}

} // namespace Vine
