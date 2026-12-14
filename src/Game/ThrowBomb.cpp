/* The thrown bomb (ThrowBombImpl, the implementation of the ThrowBomb interface), the task that
 * updates it (ThrowBombTask), the object that stands for it while a character's vacuum pulls it in
 * (VacuumThrowBomb), and fn_80209908 and fn_80209B58, which create it. Class names from RTTI; the
 * file name is inferred from the interface. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The bomb's two character info handlers and its attack callback are boost::function objects
 * built with boost::bind(&ThrowBombImpl::method, this, _1); their managers, invokers and copy
 * functions come from the boost headers, and so do the shared pointer and enable_shared_from_this
 * functions.
 *
 * Data residuals: the string "ThrowBomb" comes after the RTTI names of VacuumThrowBomb and
 * VacuumObject in .rodata instead of before them (11 words at USA (GUPE8P) 0x804EDE58, and the two
 * references to the string, in ThrowBombTask's constructor and CreateCharInfo), and the type
 * records of ThrowBomb and boost::detail::sp_counted_base swap places in .sdata (the original has
 * sp_counted_base first, at 0x805E9370). That changes the name pointers of four type records
 * (0x805E9360-0x805E937C) and four type record references in .data (0x80544214, 0x80544234,
 * 0x80544258, 0x805442A0). */
#include "Game/ThrowBomb.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
/* Sweep's dynamic_cast to CharaColliBaseCharInfo needs this header. Its never-called stand-in
 * inline function (the Matching workaround described there) also keeps this unit's .rodata in the
 * original order: without it the cast still emits the base list at .data+0, but the
 * CharaColliBaseCharInfo name moves from .rodata+0 to +0x28. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CommonBomb.h"
#include "Game/EffectElement.h"
#include "Game/PickupCharInfo.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/SharedConstants.h"
#include "Game/Target.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/VacuumObject.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_8040C908.h"
#include "Game/fn_8040CAB4.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/enable_shared_from_this.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <cmath>
#include "layout_check.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The colour the model flashes to while the fuse runs out (red; the alpha scales the bomb's own
 * alpha; name inferred). */
static const RwRGBAReal s_flashColor = {1.0f, 0.0f, 0.0f, 0.2f};

/* The effect that each stage group (see GetStageGroup) attaches to kinds 1 and 2, and the model
 * node it follows (-1: the bomb's matrix). Names inferred. */
struct ThrowBombEffect {
    /* 0x0 */ int id;
    /* 0x4 */ int node;
};
static const ThrowBombEffect s_effects[3] = {{0x20D, 2000}, {0x20A, 3000}, {4, -1}};

/* The parts of kind 0's model (resource 8; names inferred). */
static const Unk801A35ACEntry s_parts[2] = {{7, -1}, {8, 2000}};

/* The radius of the bomb's collision sphere and its gravity, 0.32 and -32 metres in the game's
 * units (names inferred; set at startup from the folded products). */
static const float s_radius = fn_8005AE20(0.32f);
static const float s_gravity = fn_8005AE20(-32.0f);

/* The group of the current stage (lbl_8057D6A0.field_0xA8.field_0x0) for the effects above: 0 for
 * stages 300 and 301, 1 for 501 and 602, 2 for 612, 614 and 615, and -1 for the others (the
 * meaning of the groups is unknown; name inferred). */
static inline int GetStageGroup() {
    switch (lbl_8057D6A0.field_0xA8.field_0x0) {
    case 300:
    case 301:
        return 0;
    case 501:
    case 602:
        return 1;
    case 612:
    case 614:
    case 615:
        return 2;
    default:
        return -1;
    }
}

/* ThrowBombImpl (class name from RTTI, with ThrowBomb at offset 0 and
 * enable_shared_from_this<ThrowBombImpl> at 4 as its bases): a bomb that falls, bounces off the
 * collision and explodes when its fuse runs out or when an attack with bit 0x200 hits it while it
 * flies. Touching something does not explode it at once: after fn_8020BFBC with the record's flag
 * set, a throw (not a cast) or a vacuum's release, a sweep that hits sets the fuse to zero, and the
 * bomb explodes and ends its task on a later Update whose dt takes the fuse below zero (UpdateTimer
 * does not count while the stage's pause byte is set, and a zero dt leaves it at zero). A character
 * can pick it up, throw it, cast it or pull it in with a vacuum.
 *
 * Unchecked: CreateCollision keeps whatever fn_800C7DEC returns, which can be null, but Release and
 * the pickup, throw, cast and vacuum commands call m_colli's slots without a check, so they require
 * the collision object that fn_8020BFBC creates. The handlers and the attack callback bind the raw
 * this pointer: their owners must not call them after the bomb is destroyed. Member and method names
 * are inferred from the code. */
class ThrowBombImpl : public ThrowBomb, public boost::enable_shared_from_this<ThrowBombImpl> {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_IDLE = 0,     /* not started yet */
        STATE_FLYING = 1,   /* moves under gravity and bounces */
        STATE_PICKED = 2,   /* moves to the picker's hands */
        STATE_HELD = 3,     /* follows the grab matrix */
        STATE_VACUUMED = 4, /* replaced by a VacuumThrowBomb */
    };

    /* Kind 2 explodes with explosion type 3, the other kinds with type 0. Kind 0 loads the parts
     * of s_parts, kind 1 the model of resource 0x14, index 3; kinds 1 and 2 attach their stage
     * group's effect (SetupModel). */
    ThrowBombImpl(int kind);
    /* Stops the effect, removes the collision object from the world (fn_800C78B0) and deletes
     * the contact list. */
    virtual ~ThrowBombImpl();

    /* Places the model at matrix (node frame of m_model replaced by it) and moves the effect to
     * its node's position, or to matrix when the effect follows no node. */
    virtual void fn_8020C194(const Fn8040Matrix34 *matrix);
    /* Starts the bomb at the record's position with its velocity, fuse time (field_0x18) and
     * explosion radius (field_0x1C), creates the collision object and, when the record's flag is
     * set, makes the bomb explode on touch. Requires params non-null. */
    virtual void fn_8020BFBC(const UnkParams_80145B58 *params);
    virtual void fn_8020BF9C();
    virtual void fn_8020BF94(float alpha);
    virtual float fn_8020BF8C();

    /* Advances the bomb by dt: explodes it when the fuse runs out, otherwise updates the colour
     * and the state. */
    void Update(float dt);
    /* Sets the bit that ends the task (Task::m_flags bit 0) when the task still exists. */
    void Kill();
    /* Explodes the bomb once: the blast (fn_801DD040 with the owner's weak pointer while the owner
     * exists, otherwise fn_801DD0BC), a camera shake within 200 units of the camera, effect 8 and
     * sound 0x6039. */
    void Explode();
    /* The attack callback: while the bomb flies, an attack with bit 0x200 explodes it (result 3).
     * The result 5 is stored last in every case, so it replaces the 3. */
    void OnAttack(AttackCallbackParam &param);
    /* The character info handlers. Unchecked: the throw and cast commands turn their velocity with
     * m_grabMatrix, which only OnSetGrabPosition writes (the pickup command does not). They are
     * accepted in the picked, held and vacuumed states (m_state >= STATE_PICKED), and in each of them
     * they require the grab callback to have run first; the state test alone does not ensure it. */
    void OnCommand(CharCommand &command);
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* The vacuum's release: throws the bomb with velocity (non-null) and makes it explode on
     * touch. */
    void Release(const Fn8040Vector3 *velocity);

    void CreateCharInfo();
    void CreateCollision();
    void SetupModel(int kind);
    /* Counts the fuse down by dt (not while the stage's pause byte is set) once the bomb has
     * started; returns whether it has run out. */
    bool UpdateTimer(float dt);
    void UpdateColor();
    /* Moves the bomb under gravity, turns it by m_spin and sweeps it through the collision. */
    void UpdateFlying(float dt);
    void Sweep(float dt);
    /* Collects the collision records at the bomb's position into m_contacts. */
    void UpdateContacts();
    /* A random spin of up to 20 about x and y (fn_8040EC80; the object is not used). */
    Fn8040Vector3 RandomSpin();
    void SetPosition(const Fn8040Vector3 &position);
    void SetRotation(const UnkRotation3 &rotation);
    void SetTransform(const Fn8040Vector3 &position, const UnkRotation3 &rotation);
    const Fn8040Vector3 *GetPosition();
    const UnkRotation3 *GetRotation();
    /* Matching workaround: ThrowBombTask stores itself here through this inline member, which
     * keeps the smart pointer's operator-> out of line as the original does (USA (GUPE8P) copy at
     * 0x80209CA0); a plain member store expands the operator in place. The original accessor is
     * unknown (name inferred). Revisit when it is identified. */
    void SetTask(Task *task) {
        m_task = task;
    }
    Fn8040Vector3 GetGravity() {
        return m_gravityDirection * m_gravity;
    }

    /* 0x0C */ Task *m_task; /* ThrowBombTask stores itself here */
    /* 0x10 */ s32 m_state;
    /* 0x14 */ UnkBitFlags_80014E04 field_0x14;     /* cleared by the constructor only */
    /* 0x18 */ UnkBitFlags_80014E04 m_contactFlags; /* bit 0: the last sweep hit something */
    /* 0x1C */ Unk801A35AC m_model;
    /* 0x24 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x2C */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x34 */ boost::weak_ptr<CharInfo> m_owner; /* the picker or the thrower */
    /* 0x3C */ float m_gravity;
    /* 0x40 */ Fn8040Vector3 m_gravityDirection;
    /* 0x4C */ Fn8040Vector3 m_prevPosition;
    /* 0x58 */ Fn8040Vector3 m_pickStart;
    /* 0x64 */ Fn8040Vector3 m_pickTarget;
    /* 0x70 */ Fn8040Vector3 m_spin;
    /* 0x7C */ Fn8040Matrix34 m_grabMatrix; /* not initialised by the constructor; see OnCommand */
    /* 0xAC */ float m_timer;
    /* 0xB0 */ float m_explosionRadius;
    /* 0xB4 */ float m_pickTime;
    /* 0xB8 */ float m_pickDuration;
    /* 0xBC */ float m_alpha;
    /* 0xC0 */ boost::weak_ptr<EffectElement> m_effect;
    /* 0xC8 */ CollisionResultList *m_contacts;
    /* 0xCC */ s32 m_explosionType;
    /* 0xD0 */ bool m_exploded;
    /* 0xD1 */ bool m_explodeOnTouch;
};
CHECK_OFFSETOF(ThrowBombImpl, m_task, 0xC);
CHECK_OFFSETOF(ThrowBombImpl, m_model, 0x1C);
CHECK_OFFSETOF(ThrowBombImpl, m_grabMatrix, 0x7C);
CHECK_OFFSETOF(ThrowBombImpl, m_effect, 0xC0);
CHECK_SIZEOF(ThrowBombImpl, 0xD4);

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
    virtual void fn_80238184(const Fn8040Vector3 *velocity);
    virtual void fn_80238180();
    virtual bool fn_80238088();
    virtual Fn8040Matrix34 fn_80237EE4();

    /* 0x08 */ boost::weak_ptr<ThrowBombImpl> m_bomb;
};
CHECK_SIZEOF(VacuumThrowBomb, 0x10);

static void fn_80209698(VacuumCommand *command, const boost::weak_ptr<ThrowBombImpl> &bomb);

/* The predicate of the bomb's collision tests (name inferred): rejects the bomb's own collision
 * object (the context) and the records with flags 0x140000. */
static bool IsBombTarget(const UnkProbeFilterRecord *record) {
    if (record->target != 0 && record->target == static_cast<CharaColliBase *>(record->context)) {
        return false;
    }
    if (record->flags & 0x140000) {
        return false;
    }
    return true;
}

ThrowBombImpl::ThrowBombImpl(int kind)
    : m_task(0), m_contacts(0), m_exploded(false), m_explodeOnTouch(false) {
    fn_8040CE60(&m_spin);
    m_state = STATE_IDLE;
    field_0x14.Clear();
    m_contactFlags.Clear();
    m_timer = 0.0f;
    m_explosionRadius = 4.0f;
    m_alpha = 1.0f;
    CreateCharInfo();
    fn_8040CE60(&m_gravityDirection);
    m_gravityDirection.y = 1.0f;
    m_gravity = s_gravity;
    if (kind == 2) {
        m_explosionType = 3;
    } else {
        m_explosionType = 0;
    }
    SetupModel(kind);
}

ThrowBombImpl::~ThrowBombImpl() {
    if (m_contacts != 0) {
        delete m_contacts;
        m_contacts = 0;
    }
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->RequestStop();
        m_effect.reset();
    }
    if (m_colli.get() != 0) {
        fn_800C78B0(WorldSingleton::Instance(), &m_colli);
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

            if (picker.get() != 0) {
                picker->fn_801DC980(new ReadyCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
            }
            m_state = STATE_HELD;
        } else {
            float t = m_pickTime / m_pickDuration;

            m_charInfo->m_position =
                fn_800930AC(m_pickStart, m_pickTarget, m_gravityDirection * -100.0f, t);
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

    m_charInfo->fn_801E413C(&m_charInfo->m_position);
}

void ThrowBombImpl::UpdateColor() {
    if (m_timer > 5.0f || m_state == STATE_IDLE) {
        m_model.fn_801A395C(1.0f, 1.0f, 1.0f, m_alpha);
    } else if (m_timer < 1.0f) {
        if (lbl_8057D6A0.field_0x90 & 1) {
            m_model.fn_801A395C(s_flashColor.red, s_flashColor.green, s_flashColor.blue,
                                s_flashColor.alpha * m_alpha);
        } else {
            m_model.fn_801A395C(s_flashColor.red, s_flashColor.green, s_flashColor.blue, m_alpha);
        }
    } else if (m_timer < 3.0f) {
        float wave = std::cos(2.0f * (3.0f - m_timer) * lbl_805FAD38);
        float alpha = 0.8f * (wave * wave) + 0.2f;

        alpha *= m_alpha;
        m_model.fn_801A395C(s_flashColor.red, s_flashColor.green, s_flashColor.blue, alpha);
    } else {
        float wave = std::cos((5.0f - m_timer) * lbl_805FAD38);
        float alpha = 0.8f * (wave * wave) + 0.2f;

        alpha *= m_alpha;
        m_model.fn_801A395C(s_flashColor.red, s_flashColor.green, s_flashColor.blue, alpha);
    }
}

void ThrowBombImpl::SetPosition(const Fn8040Vector3 &position) {
    m_charInfo->m_position = position;
}

void ThrowBombImpl::SetRotation(const UnkRotation3 &rotation) {
    m_charInfo->m_rotation = rotation;
}

void ThrowBombImpl::SetTransform(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
    Fn8040Matrix34 matrix;

    fn_8040C148(&matrix, &lbl_805E0720);
    fn_8040B59C(&matrix, position);
    fn_8040B848(&matrix, rotation.y);
    fn_8040B884(&matrix, rotation.x);
    fn_8040B80C(&matrix, rotation.z);
    fn_8020C194(&matrix);
}

/* Residual (stack slots only): the original keeps the world matrix of the effect node at r1+0x30
 * and the matrix converted by fn_800635A4 at r1+0x60; this source gives them each other's slot.
 * 4 of the 196 instruction words (0x310 bytes) differ, all in those stack offsets. */
void ThrowBombImpl::fn_8020C194(const Fn8040Matrix34 *matrix) {
    if (m_model.m_count > 0) {
        RwFrame *frame = m_model.fn_801A3750();

        if (frame != 0) {
            RwMatrix transform;

            transform.right.x = matrix->values[0][0];
            transform.right.y = matrix->values[1][0];
            transform.right.z = matrix->values[2][0];
            transform.up.x = matrix->values[0][1];
            transform.up.y = matrix->values[1][1];
            transform.up.z = matrix->values[2][1];
            transform.at.x = matrix->values[0][2];
            transform.at.y = matrix->values[1][2];
            transform.at.z = matrix->values[2][2];
            transform.pos.x = matrix->values[0][3];
            transform.pos.y = matrix->values[1][3];
            transform.pos.z = matrix->values[2][3];
            transform.pad3 = 0;
            transform.pad2 = 0;
            transform.pad1 = 0;
            transform.flags = 0;
            fn_8047EBA0(&transform);
            fn_804876E8(frame, &transform, rwCOMBINEREPLACE);
            fn_8048722C(frame);
        }
    }

    if (GetStageGroup() != -1) {
        if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
            if (s_effects[GetStageGroup()].node >= 0) {
                RwFrame *nodeFrame = m_model.fn_801A3704(s_effects[GetStageGroup()].node);

                if (nodeFrame != 0) {
                    RwMatrix *nodeMatrix = &nodeFrame->modelling;

                    if (nodeMatrix != 0) {
                        Fn8040Matrix34 local(fn_800635A4(nodeMatrix));
                        Fn8040Matrix34 world;

                        fn_8040B8FC(&world, matrix, &local);

                        Fn8040Vector3 position = fn_800496F8(&world);

                        fn_80425E4C(effect.get(), &position);
                    }
                }
            } else {
                fn_80425E68(effect.get(), *matrix);
            }
        }
    }
}

const Fn8040Vector3 *ThrowBombImpl::GetPosition() {
    return &m_charInfo->m_position;
}

const UnkRotation3 *ThrowBombImpl::GetRotation() {
    return &m_charInfo->m_rotation;
}

Fn8040Vector3 ThrowBombImpl::RandomSpin() {
    return Fn8040Vector3(fn_8040EC80(-20.0f, 20.0f), fn_8040EC80(-20.0f, 20.0f), 0.0f);
}

void ThrowBombImpl::UpdateContacts() {
    if (m_contacts != 0) {
        delete m_contacts;
        m_contacts = 0;
    }

    UnkSphere_80021C04 sphere(&m_charInfo->m_position, s_radius);

    m_contacts =
        fn_80021CA4(ProbeWorldSingleton::Instance(), &sphere, 2, 1, IsBombTarget, m_colli.get(), 0);
}

void ThrowBombImpl::fn_8020BFBC(const UnkParams_80145B58 *params) {
    Fn8040Matrix34 matrix;

    fn_8040B6F8(&matrix);
    fn_8040B59C(&matrix, params->field_0x0);
    fn_8020C194(&matrix);
    m_charInfo->m_position = params->field_0x0;
    m_charInfo->field_0x18 = params->field_0xC;
    m_timer = params->field_0x18;
    m_explosionRadius = params->field_0x1C;
    CreateCollision();
    if (params->field_0x20) {
        m_explodeOnTouch = true;
    }
    UpdateContacts();
    m_charInfo->m_target->SetFlags(1);
    m_state = STATE_FLYING;
    m_spin = RandomSpin();
}

void ThrowBombImpl::fn_8020BF9C() {
    Kill();
}

void ThrowBombImpl::fn_8020BF94(float alpha) {
    m_alpha = alpha;
}

float ThrowBombImpl::fn_8020BF8C() {
    return m_alpha;
}

void ThrowBombImpl::Release(const Fn8040Vector3 *velocity) {
    m_charInfo->field_0x18 = *velocity;
    m_spin = RandomSpin();
    m_explodeOnTouch = true;
    m_colli->UnkSlot1(-1);
    m_charInfo->m_target->SetFlags(1);
    UpdateContacts();
    m_state = STATE_FLYING;
}

void ThrowBombImpl::Sweep(float dt) {
    UnkSphere_80021C04 sphere(&m_prevPosition, s_radius);
    Fn8040Vector3 motion = m_charInfo->m_position - m_prevPosition;
    int hits = 0;
    CollisionResultList *list;
    bool bounced = true;
    /* Matching workaround: initialised from a local, as in fn_8033E828.cpp, to keep the guarded
     * startup of this function-local static (USA (GUPE8P) 0x805EFC7C, guard 0x805EFC80); a constant
     * initialiser folds it. The original initialiser is unknown. Revisit when it is found. */
    int maxSteps = 4;
    static int s_maxSteps = maxSteps;

    for (int i = 0; i < s_maxSteps; i++) {
        Fn8040Vector3 previousMotion = motion;
        list = fn_80021934(ProbeWorldSingleton::Instance(), &sphere, &motion, 3, 1, m_contacts,
                           IsBombTarget, m_colli.get(), true);

        if (list == 0) {
            break;
        }

        /* Unchecked: a returned list must have a first record. */
        CollisionResult *result = list->fn_8001EE04();
        UnkProbeHit_8001E9BC *hit = result->hit;

        if (hit != 0) {
            Fn8040Vector3 normal = *fn_8001E9C4(hit);
            Fn8040Vector3 point = *fn_8001E9BC(hit);

            sphere.m_center = point + normal * (0.001f + (0.001f + sphere.m_radius));

            Fn8040Vector3 travelled = previousMotion - motion;
            Fn8040Vector3 normalVelocity;
            Fn8040Vector3 tangentVelocity;

            fn_8040F990(&normalVelocity, &tangentVelocity, m_charInfo->field_0x18, normal);
            fn_8040CE38(&tangentVelocity, 0.95f);
            fn_8040CE38(&normalVelocity, 0.5f);

            Fn8040Vector3 normalTravel;
            Fn8040Vector3 tangentTravel;

            fn_8040F990(&normalTravel, &tangentTravel, travelled, normal);

            static const float s_restSpeed = fn_8005AE20(1.0f);
            float fall = fn_8040CF90(normal, GetGravity() * dt);

            if (fn_8040CF50(normalVelocity) < s_restSpeed - fall) {
                fn_8040CE60(&normalVelocity);
                fn_8040CE60(&normalTravel);
                bounced = false;
            }

            m_charInfo->field_0x18 = tangentVelocity + fn_80016284(normalVelocity);

            {
                boost::weak_ptr<CharaColliBase> other = fn_800587A0(&result->target);

                if (!other.expired()) {
                    CharaColliBaseCharInfo *colli =
                        dynamic_cast<CharaColliBaseCharInfo *>(other.lock().get());

                    if (colli != 0 && !fn_800586EC(colli).expired()) {
                        boost::shared_ptr<CharInfo> charInfo = fn_800586EC(colli).lock();

                        if (charInfo->field_0x50 == 0x98) {
                            charInfo->field_0x18.x -= m_charInfo->field_0x18.x;
                            charInfo->field_0x18.z -= m_charInfo->field_0x18.z;
                        }
                    }
                }
            }

            Fn8040Vector3 axis = fn_8040CFB8(tangentVelocity, fn_80016284(normal));

            m_spin = fn_8040F268(&m_spin, &axis, 0.6f);
            motion = tangentTravel + fn_80016284(normalTravel);
        }

        delete list;
        hits++;
    }

    if (hits != 0) {
        m_contactFlags.Set(0);
        if (m_explodeOnTouch) {
            m_timer = 0.0f;
        }
        if (m_contacts != 0) {
            delete m_contacts;
            m_contacts = 0;
        }
        m_charInfo->m_position = sphere.m_center + motion;
        if (bounced) {
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6038,
                        &m_charInfo->m_position, 0, 1);
        }
    }
}

/* Matching workaround: Fn8040Vector4 has no operators in the recovered headers; these three stand
 * in for the original's. The two products have out-of-line copies in this unit (USA (GUPE8P)
 * 0x8020B9F4 and 0x8020B9C8); the sum is inlined into UpdateFlying as a call of fn_8040CAB4 with
 * the orientation as its destination. Revisit when the original's vector header is recovered. */
inline Fn8040Vector4 operator*(const Fn8040Vector4 &left, const Fn8040Vector4 &right) {
    return fn_8040CA10(&left, &right);
}

inline Fn8040Vector4 operator*(const Fn8040Vector4 &vector, float scale) {
    return fn_8040C924(&vector, scale);
}

inline Fn8040Vector4 &operator+=(Fn8040Vector4 &left, const Fn8040Vector4 &right) {
    fn_8040CAB4(&left, &right);
    return left;
}

/* Residual (stack slots only): the four vectors after fn_8040CE38 take other stack slots than in
 * the original (USA (GUPE8P) 0x8020B868 keeps the rotation at r1+0x54 and the orientation at
 * r1+0x44). The original layout comes out when fn_804102F4 returns its vector by value instead of
 * through the out pointer that Game/fn_8040F364.cpp gives it; that shared signature is left for a
 * separate change. 14 of the 88 instruction words (0x160 bytes) differ, all in stack offsets. */
void ThrowBombImpl::UpdateFlying(float dt) {
    AddVector(&m_charInfo->field_0x24, GetGravity());
    m_prevPosition = m_charInfo->m_position;
    fn_804103E8(&m_charInfo->m_position, &m_charInfo->field_0x18, &m_charInfo->field_0x24, 1.0f,
                dt);
    fn_8040CE38(&m_spin, 0.98f);

    Fn8040Vector4 rotation;

    fn_804102F4(&rotation, &m_charInfo->m_rotation, 2);

    Fn8040Vector4 orientation;

    fn_801B1DD4(&orientation, rotation);

    Fn8040Vector4 spin(m_spin.x, m_spin.y, m_spin.z, 0.0f);

    orientation += spin * orientation * 0.5f * dt;
    fn_8040C958(&orientation);
    m_charInfo->m_rotation = fn_80410204(orientation, 2);
    m_contactFlags.Clear();
    Sweep(dt);
    fn_8040CE60(&m_charInfo->field_0x24);
}

void ThrowBombImpl::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x11: /* PickupCommand */
        if (m_state == STATE_FLYING) {
            PickupCommand &pickup = static_cast<PickupCommand &>(command);

            m_pickTime = 0.0f;
            m_gravityDirection = pickup.field_0x2C;
            m_gravity = s_gravity;
            m_pickDuration = pickup.field_0x20;
            m_pickStart = m_charInfo->m_position;
            m_pickTarget = pickup.field_0x14 + pickup.field_0x2C * s_radius;
            m_owner = pickup.m_picker;
            m_charInfo->m_target->ClearFlags(1);
            m_colli->UnkSlot2(-1);
            m_state = STATE_PICKED;
        }
        break;

    case 0x13: /* ThrowCommand */
        if (m_state >= STATE_PICKED) {
            m_gravityDirection = static_cast<ThrowCommand &>(command).field_0x1C;
            m_gravity = s_gravity;
            fn_8040CE60(&m_charInfo->field_0x24);
            Fn8040Vector3 velocity(0.0f, fn_8005AE20(10.0f), fn_8005AE20(-20.0f));

            m_charInfo->field_0x18 = fn_8040B618(m_grabMatrix, velocity);
            m_spin = RandomSpin();
            m_colli->UnkSlot1(-1);
            m_explodeOnTouch = true;
            UpdateContacts();
            m_state = STATE_FLYING;
        }
        break;

    case 0x12: /* CastCommand */
        if (m_state >= STATE_PICKED) {
            m_gravityDirection = static_cast<CastCommand &>(command).field_0x1C;
            m_gravity = s_gravity;
            m_owner.reset();
            fn_8040CE60(&m_charInfo->field_0x24);
            Fn8040Vector3 velocity(0.0f, fn_8005AE20(10.0f), fn_8005AE20(0.0f));

            m_charInfo->field_0x18 = fn_8040B618(m_grabMatrix, velocity);
            m_spin = RandomSpin();
            m_colli->UnkSlot1(-1);
            m_charInfo->m_target->SetFlags(1);
            UpdateContacts();
            m_state = STATE_FLYING;
        }
        break;

    case 0x14: /* VacuumCommand */
        if (m_state == STATE_FLYING) {
            fn_80209698(static_cast<VacuumCommand *>(&command),
                        boost::weak_ptr<ThrowBombImpl>(shared_from_this()));
            m_charInfo->m_target->ClearFlags(1);
            m_colli->UnkSlot2(-1);
            m_state = STATE_VACUUMED;
        }
        break;
    }

    command.m_flags |= 2;
}

void ThrowBombImpl::OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args) {
    fn_8040C148(&m_grabMatrix, args.m_matrix);
    fn_8040B52C(&m_grabMatrix, 0.0f, s_radius, 0.0f);

    if (m_state == STATE_HELD) {
        m_charInfo->m_position = fn_800496F8(&m_grabMatrix);

        Fn8040Matrix34 matrix;

        fn_8040B6F8(&matrix);
        fn_8040B848(&matrix, m_charInfo->m_rotation.y);
        fn_8040B884(&matrix, m_charInfo->m_rotation.x);
        fn_8040B80C(&matrix, m_charInfo->m_rotation.z);
        matrix = fn_8001E044(m_grabMatrix, matrix);
        fn_8020C194(&matrix);
    }
}

bool ThrowBombImpl::UpdateTimer(float dt) {
    if (m_state >= STATE_FLYING && !lbl_8057D6A0.field_0xA8.field_0x20) {
        if ((m_timer -= dt) < 0.0f) {
            return true;
        }
    }
    return false;
}

void ThrowBombImpl::SetupModel(int kind) {
    switch (kind) {
    case 0: {
        Unk801A35ACDescriptor parts;

        parts.m_entries = s_parts;
        parts.m_count = 2;

        m_model.fn_801A3CE4(8, parts, 0);
        break;
    }

    case 1:
        m_model.fn_801A3CA4(0x14, 3, 0);
        if (GetStageGroup() != -1) {
            m_effect = fn_801D2BB0(0, s_effects[GetStageGroup()].id, 0);
        }
        break;

    case 2:
        if (GetStageGroup() != -1) {
            m_effect = fn_801D2BB0(3, s_effects[GetStageGroup()].id, 0);
        }
        break;
    }
}

void ThrowBombImpl::CreateCharInfo() {
    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(0x98));
    m_charInfo->m_commandUnit->m_handler.field_0x0 =
        CharCommandHandler(boost::bind(&ThrowBombImpl::OnCommand, this, _1));
    m_charInfo->fn_801E4160(boost::weak_ptr<CharInfo>(m_charInfo), 0, 30.0f);
    m_charInfo->fn_801DC984("ThrowBomb");
    m_charInfo->SetField0x5C(4);
    m_charInfo->field_0x30 = 2;
    m_charInfo->m_grabHandler.m_function = PickupCharInfo::SetGrabPositionHandler(
        boost::bind(&ThrowBombImpl::OnSetGrabPosition, this, _1));
    u32 flags = m_charInfo->m_target->m_flags;

    m_charInfo->m_target->SetFlagWord(flags | 0x80);
    m_charInfo->m_target->ClearFlags(1);
}

void ThrowBombImpl::CreateCollision() {
    m_colli = fn_800C7DEC(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo), 0x80,
                          7, 0, &lbl_805E07A0, s_radius);

    if (m_colli.get() != 0) {
        boost::weak_ptr<CharaColliAttack> weakAttack =
            fn_800C4374(WorldSingleton::Instance(), m_colli);

        if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
            attack->field_0x54 = 0;
            attack->field_0x55 = 1;
            attack->field_0x1C = AttackCallback(boost::bind(&ThrowBombImpl::OnAttack, this, _1));
        }
    }
}

void ThrowBombImpl::OnAttack(AttackCallbackParam &param) {
    if (m_state == STATE_FLYING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock()) {
            if (attack->field_0x40 & 0x200) {
                param.field_0x54 = 3;
                Explode();
                Kill();
            }
        }
    }
    param.field_0x54 = 5;
}

void ThrowBombImpl::Explode() {
    if (!m_exploded) {
        m_exploded = true;
        if (!m_owner.expired()) {
            fn_801DD040(fn_800B75DC(m_owner), &m_charInfo->m_position, m_explosionType, 7,
                        m_explosionRadius);
        } else {
            fn_801DD0BC(&m_charInfo->m_position, m_explosionType, 7, m_explosionRadius);
        }
        const Fn8040Vector3 *camera = fn_80010244(fn_80009548(), 0);

        if (fn_8040CF2C(*camera - m_charInfo->m_position) < 40000.0f) {
            fn_8000D8EC(fn_80009548(), 0.5f, 0, 0);
        }
        fn_8034DE08(8, &m_charInfo->m_position, -2);
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6039, &m_charInfo->m_position,
                    0, 1);
    }
}

void ThrowBombImpl::Kill() {
    if (m_task != 0) {
        m_task->m_flags |= 1;
    }
}

ThrowBombTask::ThrowBombTask(Task *parent, const boost::shared_ptr<ThrowBombImpl> &bomb)
    : Task(parent), m_bomb(bomb) {
    m_name = "ThrowBomb";
    m_bomb->SetTask(this);
}

ThrowBombTask::~ThrowBombTask() {
    m_bomb->SetTask(0);
}

void ThrowBombTask::Update(float dt) {
    m_bomb.get()->Update(dt);
}

void fn_80209B58(Task *parent, int kind, const UnkParams_80145B58 *params) {
    boost::shared_ptr<ThrowBombImpl> bomb =
        boost::shared_ptr<ThrowBombImpl>(new ThrowBombImpl(kind));

    bomb->fn_8020BFBC(params);
    new ThrowBombTask(parent, bomb);
}

boost::weak_ptr<ThrowBomb> fn_80209908(Task *parent, int kind) {
    boost::shared_ptr<ThrowBombImpl> bomb =
        boost::shared_ptr<ThrowBombImpl>(new ThrowBombImpl(kind));

    new ThrowBombTask(parent, bomb);
    return bomb;
}

/* Creates the VacuumThrowBomb that stands for bomb while command's vacuum pulls it in, places it at
 * the bomb's position and rotation, and creates its VacuumObjectTask (name inferred). Requires the
 * bomb to exist. */
static void fn_80209698(VacuumCommand *command, const boost::weak_ptr<ThrowBombImpl> &bomb) {
    VacuumThrowBomb *vacuumBomb = new VacuumThrowBomb(command, bomb);
    boost::shared_ptr<VacuumObject> object = boost::shared_ptr<VacuumObject>(vacuumBomb);

    object->fn_802382E0(bomb.lock()->GetPosition());
    object->fn_80238268(bomb.lock()->GetRotation());
    new VacuumObjectTask(object);
}

VacuumThrowBomb::VacuumThrowBomb(VacuumCommand *command, const boost::weak_ptr<ThrowBombImpl> &bomb)
    : VacuumObject(fn_80237E34(command), command) {
    m_bomb = bomb;
}

VacuumThrowBomb::~VacuumThrowBomb() {}

void VacuumThrowBomb::Update(float dt) {
    VacuumObject::Update(dt);

    if (boost::shared_ptr<ThrowBombImpl> bomb = m_bomb.lock()) {
        bomb->SetPosition(fn_802382B0());
        bomb->SetRotation(fn_80238248());
        bomb->SetTransform(fn_802382B0(), fn_80238248());
    }
}

void VacuumThrowBomb::fn_80238184(const Fn8040Vector3 *velocity) {
    fn_802380B8()->Set(1);

    if (boost::shared_ptr<ThrowBombImpl> bomb = m_bomb.lock()) {
        bomb->Release(velocity);
    }
}

void VacuumThrowBomb::fn_80238180() {
    if (boost::shared_ptr<ThrowBombImpl> bomb = m_bomb.lock()) {
        bomb->fn_8020BF9C();
    }
}

Fn8040Matrix34 VacuumThrowBomb::fn_80237EE4() {
    Fn8040Matrix34 matrix = fn_80237F10();
    Fn8040Vector3 offset(0.0f, 0.0f, s_radius);

    fn_8040B59C(&matrix, offset);
    return matrix;
}

bool VacuumThrowBomb::fn_80238088() {
    return VacuumObject::fn_80238088() && !m_bomb.expired();
}
