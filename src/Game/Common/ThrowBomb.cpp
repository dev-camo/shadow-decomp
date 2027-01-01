/* The thrown bomb (ThrowBombImpl, the implementation of the ThrowBomb interface), the task that
 * updates it (ThrowBombTask), the object that stands for it while a character's vacuum pulls it in
 * (VacuumThrowBomb), and CreateThrowBomb and SpawnThrowBomb, which create it. Class names from
 * RTTI; the file name is inferred from the interface. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * The bomb's two character info handlers and its damage callback are boost::function objects built
 * with boost::bind(&ThrowBombImpl::method, this, _1); their managers, invokers and copy functions
 * come from the boost headers, and so do the shared pointer and enable_shared_from_this
 * functions. */
#include "Game/Common/ThrowBomb.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonBomb.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Common/Target.h"
#include "Game/System/Task.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/System/BitSet.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Resource/ResourceKey.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Random.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Common/VacuumObject.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/enable_shared_from_this.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <cmath>
#include "layout_check.h"

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The radius of the bomb's collision sphere and its gravity (names inferred). */
static const float s_radius = MetersToUnits(0.32f);
static const float s_gravity = MetersToUnits(-32.0f);

/* The colour the model flashes to while the fuse runs out (red; the alpha scales the bomb's own
 * alpha; name inferred). */
static const RwRGBAReal s_flashColor = {1.0f, 0.0f, 0.0f, 0.2f};

/* The stage group that selects an entry of s_effects for KIND_EGG_PIERROT and KIND_EGG_LAST_MECH
 * (type and enumerator names inferred; returned as a signed byte in the PS2 release (SLUS-21261)
 * at 0x4CB740, 0x4CB7C4, 0x4CB890, 0x4CB914, 0x4CC93C and 0x4CCA2C). */
enum StageEffectGroup {
    STAGE_EFFECT_NONE = -1,
    STAGE_EFFECT_HORROR = 0, /* stages 300 and 301 (EggPierrotData_horror.one) */
    STAGE_EFFECT_BUSOU = 1,  /* stages 501 and 602 (EggPierrotData_busou.one) */
    STAGE_EFFECT_BOSS = 2    /* stages 612, 614 and 615 (EggLastMech boss stages) */
};

/* The effect that each StageEffectGroup (see GetStageGroup) attaches to KIND_EGG_PIERROT and
 * KIND_EGG_LAST_MECH, and the model node it follows (-1: the bomb's matrix). Names inferred. */
struct ThrowBombEffect {
    /* 0x0 */ int id;
    /* 0x4 */ int node;
};
static const ThrowBombEffect s_effects[3] = {{COMMON_EFFECT_EGG_FIRE, 2000},
                                             {COMMON_EFFECT_EGG_BOMB, 3000},
                                             {EGG_LAST_MECH_EFFECT_EGGBOMB, -1}};

/* The parts of KIND_STANDARD's model (RESOURCE_GUN_BEETLE; names inferred). */
static const EnemyModelPartDesc s_parts[2] = {{GunBeetleFile::BOMB_DFF, -1},
                                              {GunBeetleFile::BOMBLIGHT_DFF, 2000}};

/* The stage group of the current stage (g_gameState.currentStage.stageNumber) for s_effects:
 * STAGE_EFFECT_HORROR for stages 300 and 301 (matching EggPierrotData_horror.one),
 * STAGE_EFFECT_BUSOU for 501 and 602 (matching EggPierrotData_busou.one), STAGE_EFFECT_BOSS for
 * 612, 614 and 615 (EggLastMech boss stages), and STAGE_EFFECT_NONE for the others (name
 * inferred). */
static inline StageEffectGroup GetStageGroup() {
    switch (g_gameState.currentStage.stageNumber) {
    case 300:
    case 301:
        return STAGE_EFFECT_HORROR;
    case 501:
    case 602:
        return STAGE_EFFECT_BUSOU;
    case 612:
    case 614:
    case 615:
        return STAGE_EFFECT_BOSS;
    default:
        return STAGE_EFFECT_NONE;
    }
}

/* ThrowBombImpl (class name from RTTI, with ThrowBomb at offset 0 and
 * enable_shared_from_this<ThrowBombImpl> at 4 as its bases): a bomb that falls, bounces off the
 * collision and explodes when its fuse runs out or when an explosion hits it while it flies.
 * Touching something does not explode it at once: after Launch with the record's flag set, a throw
 * (not a cast) or a vacuum's release, a sweep that hits sets the fuse to zero, and the bomb
 * explodes and ends its task on a later Update whose dt takes the fuse below zero (UpdateTimer does
 * not count while play is stopped, and a zero dt leaves it at zero). A character can pick it up,
 * throw it, cast it or pull it in with a vacuum.
 *
 * Unchecked: CreateCollision keeps whatever CreateSphere returns, which can be null, but Release
 * and the pickup, throw, cast and vacuum commands call m_colli's slots without a check, so they
 * require the collision object that Launch creates. The handlers and the damage callback bind the
 * raw this pointer: their owners must not call them after the bomb is destroyed. Member and method
 * names are inferred from the code. */
class ThrowBombImpl : public ThrowBomb, public boost::enable_shared_from_this<ThrowBombImpl> {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_IDLE = 0,    /* not started yet */
        STATE_FLYING = 1,  /* moves under gravity and bounces */
        STATE_PICKED = 2,  /* moves to the picker's hands */
        STATE_HELD = 3,    /* follows the grab matrix */
        STATE_VACUUMED = 4 /* replaced by a VacuumThrowBomb */
    };

    /* m_contactFlags bits (name inferred from Sweep). */
    enum ContactFlag {
        /* Set when the last sweep hit something. */
        FLAG_HIT = 0
    };

    /* KIND_EGG_LAST_MECH explodes with COMMON_BOMB_SUPER, the other kinds with COMMON_BOMB_SMALL.
     * KIND_STANDARD loads the parts of s_parts, KIND_EGG_PIERROT the model of RESOURCE_EGG_PIERROT
     * index 3; KIND_EGG_PIERROT and KIND_EGG_LAST_MECH attach their stage group's effect
     * (SetupModel). */
    ThrowBombImpl(ThrowBomb::Kind kind);
    /* Stops the effect, releases the collision object (CharaColliManager::Release) and deletes the
     * contact list. */
    virtual ~ThrowBombImpl();

    /* Places the model at matrix (node frame of m_model replaced by it) and moves the effect to
     * its node's position, or to matrix when the effect follows no node. */
    virtual void SetMatrix(const Matrix34 *matrix);
    /* Starts the bomb with the given values and creates its collision object. Requires params
     * non-null. */
    virtual void Launch(const ThrowBombParam *params);
    virtual void Finish();
    virtual void SetAlpha(float alpha);
    virtual float GetAlpha();

    /* Advances the bomb by dt: explodes it when the fuse runs out, otherwise updates the colour
     * and the state. */
    void Update(float dt);
    /* Finishes the task when it still exists. */
    void Kill();
    /* Explodes the bomb once: the blast (CreateCommonBomb, with the owner while it exists), a
     * camera shake within 200 units of the camera, effect 8 and SE_EN057_BOMB. */
    void Explode();
    /* The damage callback: while the bomb flies, an explosion sets it off
     * (ATTACK_RESULT_DESTROYED). ATTACK_RESULT_BLOCKED is stored last in every case, so it replaces
     * that result. */
    void OnDamage(AttackCallbackParam &param);
    /* The character info handlers. Unchecked: the throw and cast commands turn their velocity with
     * m_grabMatrix, which only OnSetGrabPosition writes (the pickup command does not). They are
     * accepted in the picked, held and vacuumed states (m_state >= STATE_PICKED), and in each of
     * them they require the grab callback to have run first; the state test alone does not ensure
     * it. */
    void OnCommand(CharCommand &command);
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* The vacuum's release: throws the bomb with velocity (non-null) and makes it explode on
     * touch. */
    void Release(const Vector3 *velocity);

    void CreateCharInfo();
    void CreateCollision();
    void SetupModel(ThrowBomb::Kind kind);
    /* Counts the fuse down by dt (not while play is stopped) once the bomb has started; returns
     * whether it has run out. */
    bool UpdateTimer(float dt);
    void UpdateColor();
    /* Moves the bomb under gravity, turns it by m_spin and sweeps it through the collision. */
    void UpdateFlying(float dt);
    void Sweep(float dt);
    /* Collects the collision records at the bomb's position into m_contacts. */
    void UpdateContacts();
    /* A random spin of up to 20 about x and y (RandomRange; the object is not used). */
    Vector3 RandomSpin();
    void SetPosition(const Vector3 &position);
    void SetRotation(const Angle3 &rotation);
    void SetTransform(const Vector3 &position, const Angle3 &rotation);
    const Vector3 *GetPosition();
    const Angle3 *GetRotation();
    /* Matching workaround: ThrowBombTask stores itself here through this inline member, which
     * keeps the smart pointer's operator-> out of line as the original does (USA (GUPE8P) copy at
     * 0x80209CA0); a plain member store expands the operator in place. The original accessor is
     * unknown (name inferred). Revisit when it is identified. */
    void SetTask(Task *task) {
        m_task = task;
    }
    Vector3 GetGravity() {
        return m_gravityDirection * m_gravity;
    }

    /* 0x0C */ Task *m_task; /* ThrowBombTask stores itself here */
    /* 0x10 */ State m_state;
    /* 0x14 */ BitSet32 field_0x14;     /* cleared by the constructor only */
    /* 0x18 */ BitSet32 m_contactFlags; /* ContactFlag bits */
    /* 0x1C */ EnemyModel m_model;
    /* 0x24 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x2C */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x34 */ boost::weak_ptr<CharInfo> m_owner; /* the picker or the thrower */
    /* 0x3C */ float m_gravity;
    /* 0x40 */ Vector3 m_gravityDirection;
    /* 0x4C */ Vector3 m_prevPosition;
    /* 0x58 */ Vector3 m_pickStart;
    /* 0x64 */ Vector3 m_pickTarget;
    /* 0x70 */ Vector3 m_spin;
    /* 0x7C */ Matrix34 m_grabMatrix; /* not initialised by the constructor; see OnCommand */
    /* 0xAC */ float m_timer;
    /* 0xB0 */ float m_damage; /* of the explosion */
    /* 0xB4 */ float m_pickTime;
    /* 0xB8 */ float m_pickDuration;
    /* 0xBC */ float m_alpha;
    /* 0xC0 */ boost::weak_ptr<EffectElement> m_effect;
    /* 0xC8 */ CollisionResultList *m_contacts;
    /* 0xCC */ CommonBombType m_explosionType;
    /* 0xD0 */ bool m_exploded;
    /* 0xD1 */ bool m_explodeOnTouch;
};
CHECK_OFFSETOF(ThrowBombImpl, m_task, 0xC);
CHECK_OFFSETOF(ThrowBombImpl, m_model, 0x1C);
CHECK_OFFSETOF_GC(ThrowBombImpl, m_grabMatrix, 0x7C);
CHECK_OFFSETOF_GC(ThrowBombImpl, m_effect, 0xC0);
CHECK_SIZEOF_GC(ThrowBombImpl, 0xD4);
CHECK_SIZEOF_PS2(ThrowBombImpl, 0x100);

/* ThrowBombTask (class name from RTTI, with Task as its only base): updates the bomb and ends with
 * it. */
class ThrowBombTask : public Task {
  public:
    ThrowBombTask(Task *parent, const boost::shared_ptr<ThrowBombImpl> &bomb);
    virtual ~ThrowBombTask();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<ThrowBombImpl> m_bomb;
};
CHECK_SIZEOF(ThrowBombTask, 0x30);

/* VacuumThrowBomb (class name from RTTI, with VacuumObject as its only base): the bomb while a
 * vacuum pulls it in. It moves the bomb with itself, and the vacuum's release throws it. */
class VacuumThrowBomb : public VacuumObject {
  public:
    VacuumThrowBomb(VacuumCommand *command, const boost::weak_ptr<ThrowBombImpl> &bomb);
    virtual ~VacuumThrowBomb();
    virtual void Update(float dt);
    virtual void Shoot(const Vector3 *velocity);
    virtual void OnArrived();
    virtual bool IsValid();
    virtual Matrix34 GetTargetMatrix();

    /* 0x08 */ boost::weak_ptr<ThrowBombImpl> m_bomb;
};
CHECK_SIZEOF(VacuumThrowBomb, 0x10);

static void CreateVacuumThrowBomb(VacuumCommand *command,
                                  const boost::weak_ptr<ThrowBombImpl> &bomb);

/* The filter of the bomb's collision tests (name inferred): rejects the bomb's own collision
 * object, which is the context, and what has one of the flags 0x140000. */
static bool IsBombTarget(const CollisionFilterRecord *record) {
    if (record->target && record->target == reinterpret_cast<CharaColliBase *>(record->context)) {
        return false;
    }
    if (record->flags & 0x140000) {
        return false;
    }
    return true;
}

ThrowBombImpl::ThrowBombImpl(ThrowBomb::Kind kind)
    : m_task(0), m_contacts(0), m_exploded(false), m_explodeOnTouch(false) {
    m_spin.Clear();
    m_state = STATE_IDLE;
    field_0x14.Clear();
    m_contactFlags.Clear();
    m_timer = 0.0f;
    m_damage = 4.0f;
    m_alpha = 1.0f;
    CreateCharInfo();
    m_gravityDirection.Clear();
    m_gravityDirection.y = 1.0f;
    m_gravity = s_gravity;
    if (kind == KIND_EGG_LAST_MECH) {
        m_explosionType = COMMON_BOMB_SUPER;
    } else {
        m_explosionType = COMMON_BOMB_SMALL;
    }
    SetupModel(kind);
}

ThrowBombImpl::~ThrowBombImpl() {
    if (m_contacts) {
        delete m_contacts;
        m_contacts = 0;
    }
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->RequestStop();
        m_effect.reset();
    }
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
}

void ThrowBombImpl::Update(float dt) {
    if (UpdateTimer(dt)) {
        Explode();
        Kill();
        return;
    }

    UpdateColor();

    switch (m_state) {
    case STATE_IDLE:
        return;

    case STATE_FLYING:
        UpdateFlying(dt);
        SetTransform(m_charInfo->m_position, m_charInfo->m_rotation);
        break;

    case STATE_PICKED:
        m_timer = 10.0f;
        if ((m_pickTime += dt) >= m_pickDuration) {
            m_charInfo->m_position = m_pickTarget;

            boost::shared_ptr<CharInfo> picker = m_owner.lock();

            if (picker) {
                picker->ReceiveCommand(new ReadyCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
            }
            m_state = STATE_HELD;
        } else {
            float t = m_pickTime / m_pickDuration;

            m_charInfo->m_position =
                GetParabolaPosition(m_pickStart, m_pickTarget, m_gravityDirection * -100.0f, t);
        }
        SetTransform(m_charInfo->m_position, m_charInfo->m_rotation);
        break;

    case STATE_HELD:
        m_timer = 10.0f;
        break;

    case STATE_VACUUMED:
        m_timer = 10.0f;
        break;
    }

    m_charInfo->SetTargetPosition(&m_charInfo->m_position);
}

void ThrowBombImpl::UpdateColor() {
    if (m_timer > 5.0f || m_state == STATE_IDLE) {
        m_model.SetColor(1.0f, 1.0f, 1.0f, m_alpha);
    } else if (m_timer < 1.0f) {
        if (g_gameState.clock.stageFrameCount & 1) {
            m_model.SetColor(s_flashColor.red, s_flashColor.green, s_flashColor.blue,
                             s_flashColor.alpha * m_alpha);
        } else {
            m_model.SetColor(s_flashColor.red, s_flashColor.green, s_flashColor.blue, m_alpha);
        }
    } else if (m_timer < 3.0f) {
        float wave = std::cos(2.0f * (3.0f - m_timer) * g_pi);
        float alpha = 0.8f * (wave * wave) + 0.2f;

        alpha *= m_alpha;
        m_model.SetColor(s_flashColor.red, s_flashColor.green, s_flashColor.blue, alpha);
    } else {
        float wave = std::cos((5.0f - m_timer) * g_pi);
        float alpha = 0.8f * (wave * wave) + 0.2f;

        alpha *= m_alpha;
        m_model.SetColor(s_flashColor.red, s_flashColor.green, s_flashColor.blue, alpha);
    }
}

void ThrowBombImpl::SetPosition(const Vector3 &position) {
    m_charInfo->m_position = position;
}

void ThrowBombImpl::SetRotation(const Angle3 &rotation) {
    m_charInfo->m_rotation = rotation;
}

void ThrowBombImpl::SetTransform(const Vector3 &position, const Angle3 &rotation) {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(position);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    SetMatrix(&matrix);
}

void ThrowBombImpl::SetMatrix(const Matrix34 *matrix) {
    if (m_model.m_count > 0) {
        RwFrame *frame = m_model.GetFrame();

        if (frame) {
            RwMatrix transform;

            ToRwMatrix(&transform, *matrix);
            RwMatrixUpdate(&transform);
            RwFrameTransform(frame, &transform, rwCOMBINEREPLACE);
            RwFrameUpdateObjects(frame);
        }
    }

    if (GetStageGroup() != STAGE_EFFECT_NONE) {
        if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
            if (s_effects[GetStageGroup()].node >= 0) {
                RwFrame *nodeFrame = m_model.FindFrame(s_effects[GetStageGroup()].node);

                if (nodeFrame) {
                    RwMatrix *nodeMatrix = &nodeFrame->modelling;

                    if (nodeMatrix) {
                        Matrix34 local(ToMatrix34(nodeMatrix));
                        Vector3 position = GetMatrixTranslation(Matrix34::Product(*matrix, local));

                        effect->SetBasePosition(position);
                    }
                }
            } else {
                effect->SetBaseMatrix(*matrix);
            }
        }
    }
}

const Vector3 *ThrowBombImpl::GetPosition() {
    return &m_charInfo->m_position;
}

const Angle3 *ThrowBombImpl::GetRotation() {
    return &m_charInfo->m_rotation;
}

Vector3 ThrowBombImpl::RandomSpin() {
    return Vector3(RandomRange(-20.0f, 20.0f), RandomRange(-20.0f, 20.0f), 0.0f);
}

void ThrowBombImpl::UpdateContacts() {
    if (m_contacts) {
        delete m_contacts;
        m_contacts = 0;
    }

    Sphere sphere(&m_charInfo->m_position, s_radius);

    m_contacts = CollisionManagerSingleton::Instance()->FindHits(
        &sphere, COLLISION_QUERY_OBJECTS, CULLING_GROUP_1, IsBombTarget,
        reinterpret_cast<std::intptr_t>(m_colli.get()), 0);
}

void ThrowBombImpl::Launch(const ThrowBombParam *params) {
    Matrix34 matrix;

    matrix.SetIdentity();
    matrix.Translate(params->position);
    SetMatrix(&matrix);
    m_charInfo->m_position = params->position;
    m_charInfo->m_velocity = params->velocity;
    m_timer = params->fuseTime;
    m_damage = params->damage;
    CreateCollision();
    if (params->explodeOnTouch) {
        m_explodeOnTouch = true;
    }
    UpdateContacts();
    m_charInfo->m_target->SetFlags(Target::Status::Enabled);
    m_state = STATE_FLYING;
    m_spin = RandomSpin();
}

void ThrowBombImpl::Finish() {
    Kill();
}

void ThrowBombImpl::SetAlpha(float alpha) {
    m_alpha = alpha;
}

float ThrowBombImpl::GetAlpha() {
    return m_alpha;
}

void ThrowBombImpl::Release(const Vector3 *velocity) {
    m_charInfo->m_velocity = *velocity;
    m_spin = RandomSpin();
    m_explodeOnTouch = true;
    m_colli->Enable(-1);
    m_charInfo->m_target->SetFlags(Target::Status::Enabled);
    UpdateContacts();
    m_state = STATE_FLYING;
}

void ThrowBombImpl::Sweep(float dt) {
    Sphere sphere(&m_prevPosition, s_radius);
    Vector3 motion = m_charInfo->m_position - m_prevPosition;
    int hits = 0;
    CollisionResultList *list;
    bool bounced = true;
    /* Both s_maxSteps and s_restSpeed below are plain non-const function-local statics: the North
     * American Xbox release stores them in .data (0x4EBA88 and 0x4EBA84) and the PS2 release
     * (SLUS-21261) in its main section (0x7CA858 and 0x7CA860) with no runtime guard, while
     * GameCube emits guarded .sbss startup for non-const local scalars. */
    static int s_maxSteps = 4;

    for (int i = 0; i < s_maxSteps; i++) {
        Vector3 previousMotion = motion;
        list = CollisionManagerSingleton::Instance()->FindHitsAlongMotion(
            &sphere, &motion, COLLISION_QUERY_ALL, CULLING_GROUP_1, m_contacts, IsBombTarget,
            reinterpret_cast<std::intptr_t>(m_colli.get()), true);

        if (!list) {
            break;
        }

        /* Unchecked: a returned list must have a first record. */
        CollisionResultIterator first(list->Begin());
        CollisionDetail *detail = (*first)->GetDetail();

        if (detail) {
            Vector3 normal = detail->GetFaceNormal();
            Vector3 point = detail->GetPoint();

            sphere.center = point + normal * (0.001f + (0.001f + sphere.radius));

            Vector3 travelled = previousMotion - motion;
            Vector3 normalVelocity;
            Vector3 tangentVelocity;

            SplitVector(&normalVelocity, &tangentVelocity, m_charInfo->m_velocity, normal);
            tangentVelocity *= 0.95f;
            normalVelocity *= 0.5f;

            Vector3 normalTravel;
            Vector3 tangentTravel;

            SplitVector(&normalTravel, &tangentTravel, travelled, normal);

            static float s_restSpeed = 10.0f;
            float fall = Dot(normal, GetGravity() * dt);

            if (normalVelocity.Length() < s_restSpeed - fall) {
                normalVelocity.Clear();
                normalTravel.Clear();
                bounced = false;
            }

            m_charInfo->m_velocity = tangentVelocity + -normalVelocity;

            {
                boost::weak_ptr<CharaColliBase> other = (*first)->GetTarget();

                if (!other.expired()) {
                    CharaColliBaseCharInfo *colli =
                        dynamic_cast<CharaColliBaseCharInfo *>(other.lock().get());

                    if (colli && !colli->GetOwner().expired()) {
                        boost::shared_ptr<CharInfo> charInfo = colli->GetOwner().lock();

                        if (charInfo->GetId() == CharInfo::ID_THROW_BOMB) {
                            charInfo->m_velocity.x -= m_charInfo->m_velocity.x;
                            charInfo->m_velocity.z -= m_charInfo->m_velocity.z;
                        }
                    }
                }
            }

            Vector3 axis = Cross(tangentVelocity, -normal);

            m_spin = LerpVector(&m_spin, &axis, 0.6f);
            motion = tangentTravel + -normalTravel;
        }

        delete list;
        hits++;
    }

    if (hits != 0) {
        m_contactFlags.Set(FLAG_HIT);
        if (m_explodeOnTouch) {
            m_timer = 0.0f;
        }
        if (m_contacts) {
            delete m_contacts;
            m_contacts = 0;
        }
        m_charInfo->m_position = sphere.center + motion;
        if (bounced) {
            AudioManager::Instance()->Play(SE_EN056_BOMBOUNCE, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
    }
}

void ThrowBombImpl::UpdateFlying(float dt) {
    m_charInfo->m_acceleration += GetGravity();
    m_prevPosition = m_charInfo->m_position;
    IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity, &m_charInfo->m_acceleration,
                    1.0f, dt);
    m_spin *= 0.98f;

    Quat orientation(RotationToQuat(&m_charInfo->m_rotation, ROTATE_ORDER_ZXY));

    Quat spin(m_spin.x, m_spin.y, m_spin.z, 0.0f);

    orientation += spin * orientation * 0.5f * dt;
    orientation.Normalize();
    m_charInfo->m_rotation = QuatToRotation(orientation, ROTATE_ORDER_ZXY);
    m_contactFlags.Clear();
    Sweep(dt);
    m_charInfo->m_acceleration.Clear();
}

void ThrowBombImpl::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_PICKUP:
        if (m_state == STATE_FLYING) {
            PickupCommand &pickup = static_cast<PickupCommand &>(command);

            m_pickTime = 0.0f;
            m_gravityDirection = pickup.m_up;
            m_gravity = s_gravity;
            m_pickDuration = pickup.m_duration;
            m_pickStart = m_charInfo->m_position;
            m_pickTarget = pickup.m_position + pickup.m_up * s_radius;
            m_owner = pickup.m_picker;
            m_charInfo->m_target->ClearFlags(Target::Status::Enabled);
            m_colli->Disable(-1);
            m_state = STATE_PICKED;
        }
        break;

    case CharCommand::TYPE_THROW:
        if (m_state >= STATE_PICKED) {
            m_gravityDirection = static_cast<ThrowCommand &>(command).m_up;
            m_gravity = s_gravity;
            m_charInfo->m_acceleration.Clear();
            Vector3 velocity(0.0f, MetersToUnits(10.0f), MetersToUnits(-20.0f));

            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(velocity);
            m_spin = RandomSpin();
            m_colli->Enable(-1);
            m_explodeOnTouch = true;
            UpdateContacts();
            m_state = STATE_FLYING;
        }
        break;

    case CharCommand::TYPE_CAST:
        if (m_state >= STATE_PICKED) {
            m_gravityDirection = static_cast<CastCommand &>(command).m_up;
            m_gravity = s_gravity;
            m_owner.reset();
            m_charInfo->m_acceleration.Clear();
            Vector3 velocity(0.0f, MetersToUnits(10.0f), MetersToUnits(0.0f));

            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(velocity);
            m_spin = RandomSpin();
            m_colli->Enable(-1);
            m_charInfo->m_target->SetFlags(Target::Status::Enabled);
            UpdateContacts();
            m_state = STATE_FLYING;
        }
        break;

    case CharCommand::TYPE_VACUUM:
        if (m_state == STATE_FLYING) {
            CreateVacuumThrowBomb(static_cast<VacuumCommand *>(&command),
                                  boost::weak_ptr<ThrowBombImpl>(shared_from_this()));
            m_charInfo->m_target->ClearFlags(Target::Status::Enabled);
            m_colli->Disable(-1);
            m_state = STATE_VACUUMED;
        }
        break;
    }

    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void ThrowBombImpl::OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args) {
    m_grabMatrix = *args.m_matrix;
    m_grabMatrix.Translate(0.0f, s_radius, 0.0f);

    if (m_state == STATE_HELD) {
        m_charInfo->m_position = GetMatrixTranslation(m_grabMatrix);

        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix = m_grabMatrix * matrix;
        SetMatrix(&matrix);
    }
}

bool ThrowBombImpl::UpdateTimer(float dt) {
    if (m_state >= STATE_FLYING && !g_gameState.currentStage.IsStopped()) {
        if ((m_timer -= dt) < 0.0f) {
            return true;
        }
    }
    return false;
}

void ThrowBombImpl::SetupModel(ThrowBomb::Kind kind) {
    switch (kind) {
    case KIND_STANDARD:
        m_model.Create(RESOURCE_GUN_BEETLE, EnemyModelDesc(s_parts, 2), 0);
        break;

    case KIND_EGG_PIERROT:
        m_model.Create(RESOURCE_EGG_PIERROT, EggPierrotFile::BOMB_DFF, 0);
        if (GetStageGroup() != STAGE_EFFECT_NONE) {
            m_effect = LaunchEffect(EFFECT_LAUNCHER_COMMON, s_effects[GetStageGroup()].id, 0);
        }
        break;

    case KIND_EGG_LAST_MECH:
        if (GetStageGroup() != STAGE_EFFECT_NONE) {
            m_effect = LaunchEffect(EFFECT_LAUNCHER_BOSS, s_effects[GetStageGroup()].id, 0);
        }
        break;
    }
}

void ThrowBombImpl::CreateCharInfo() {
    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(CharInfo::ID_THROW_BOMB));
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ThrowBombImpl::OnCommand, this, _1));
    m_charInfo->CreateTarget(boost::weak_ptr<CharInfo>(m_charInfo), 30.0f, 0);
    m_charInfo->SetName("ThrowBomb");
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_ZXY;
    m_charInfo->m_grabHandler = PickupCharInfo::SetGrabPositionHandler(
        boost::bind(&ThrowBombImpl::OnSetGrabPosition, this, _1));
    u32 flags = m_charInfo->m_target->m_flags;

    m_charInfo->m_target->SetFlagWord(flags | Target::Status::Vacuum);
    m_charInfo->m_target->ClearFlags(Target::Status::Enabled);
}

void ThrowBombImpl::CreateCollision() {
    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, s_radius, 0x80, CULLING_GROUP_GADGET, 0, g_zeroVector);

    if (m_colli) {
        boost::weak_ptr<CharaColliAttack> weakAttack =
            CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);

        if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback =
                AttackCallback(boost::bind(&ThrowBombImpl::OnDamage, this, _1));
        }
    }
}

void ThrowBombImpl::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_FLYING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_EXPLOSION) {
                param.m_result = ATTACK_RESULT_DESTROYED;
                Explode();
                Kill();
            }
        }
    }
    param.m_result = ATTACK_RESULT_BLOCKED;
}

void ThrowBombImpl::Explode() {
    if (!m_exploded) {
        m_exploded = true;
        if (!m_owner.expired()) {
            CreateCommonBomb(GetExternalOption(m_owner), &m_charInfo->m_position, m_explosionType,
                             COMMON_BOMB_HIT_ALL, m_damage);
        } else {
            CreateCommonBomb(&m_charInfo->m_position, m_explosionType, COMMON_BOMB_HIT_ALL,
                             m_damage);
        }
        const Vector3 &camera = CameraManager::Instance()->GetEye(0);

        if ((camera - m_charInfo->m_position).LengthSquared() < 40000.0f) {
            CameraManager::Instance()->StartShake(
                0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK, 0);
        }
        Vibration::StartWithPos(8, &m_charInfo->m_position, Vibration::PAD_ALL);
        AudioManager::Instance()->Play(SE_EN057_BOMB, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }
}

void ThrowBombImpl::Kill() {
    if (m_task) {
        m_task->Finish();
    }
}

const char *ThrowBomb::s_name = "ThrowBomb";

/* Not inline: with an inline definition the type records of ThrowBomb and
 * boost::detail::sp_counted_base (USA (GUPE8P) 0x805E9378 and 0x805E9370) change places. */
ThrowBomb::~ThrowBomb() {}

ThrowBombTask::ThrowBombTask(Task *parent, const boost::shared_ptr<ThrowBombImpl> &bomb)
    : Task(parent), m_bomb(bomb) {
    m_name = "ThrowBomb";
    m_bomb->SetTask(this);
}

ThrowBombTask::~ThrowBombTask() {
    m_bomb->SetTask(0);
}

void ThrowBombTask::Update(float dt) {
    m_bomb->Update(dt);
}

void SpawnThrowBomb(Task *parent, ThrowBomb::Kind kind, const ThrowBombParam *params) {
    boost::shared_ptr<ThrowBombImpl> bomb =
        boost::shared_ptr<ThrowBombImpl>(new ThrowBombImpl(kind));

    bomb->Launch(params);
    new ThrowBombTask(parent, bomb);
}

boost::weak_ptr<ThrowBomb> CreateThrowBomb(Task *parent, ThrowBomb::Kind kind) {
    boost::shared_ptr<ThrowBombImpl> bomb =
        boost::shared_ptr<ThrowBombImpl>(new ThrowBombImpl(kind));

    new ThrowBombTask(parent, bomb);
    return bomb;
}

/* Creates the VacuumThrowBomb that stands for bomb while command's vacuum pulls it in, places it at
 * the bomb's position and rotation, and creates its VacuumObjectTask (name inferred). Requires the
 * bomb to exist. */
static void CreateVacuumThrowBomb(VacuumCommand *command,
                                  const boost::weak_ptr<ThrowBombImpl> &bomb) {
    VacuumThrowBomb *vacuumBomb = new VacuumThrowBomb(command, bomb);
    boost::shared_ptr<VacuumObject> object = boost::shared_ptr<VacuumObject>(vacuumBomb);

    object->SetPosition(bomb.lock()->GetPosition());
    object->SetRotation(bomb.lock()->GetRotation());
    new VacuumObjectTask(object);
}

VacuumThrowBomb::VacuumThrowBomb(VacuumCommand *command, const boost::weak_ptr<ThrowBombImpl> &bomb)
    : VacuumObject(SelectHoldableVacuumKind(command), command) {
    m_bomb = bomb;
}

VacuumThrowBomb::~VacuumThrowBomb() {}

void VacuumThrowBomb::Update(float dt) {
    VacuumObject::Update(dt);

    if (boost::shared_ptr<ThrowBombImpl> bomb = m_bomb.lock()) {
        bomb->SetPosition(GetPosition());
        bomb->SetRotation(GetRotation());
        bomb->SetTransform(GetPosition(), GetRotation());
    }
}

void VacuumThrowBomb::Shoot(const Vector3 *velocity) {
    GetFlags()->Set(FLAG_SHOT);

    if (boost::shared_ptr<ThrowBombImpl> bomb = m_bomb.lock()) {
        bomb->Release(velocity);
    }
}

void VacuumThrowBomb::OnArrived() {
    if (boost::shared_ptr<ThrowBombImpl> bomb = m_bomb.lock()) {
        bomb->Finish();
    }
}

Matrix34 VacuumThrowBomb::GetTargetMatrix() {
    Matrix34 matrix = GetDefaultTargetMatrix();
    Vector3 offset(0.0f, 0.0f, s_radius);

    matrix.Translate(offset);
    return matrix;
}

bool VacuumThrowBomb::IsValid() {
    return VacuumObject::IsValid() && !m_bomb.expired();
}
