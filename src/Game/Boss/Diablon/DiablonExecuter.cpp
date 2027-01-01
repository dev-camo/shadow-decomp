/* Boss::Diablon::Executer (class name from RTTI): the task that runs the boss's behaviours and its
 * parts tree. Its state lives in a separately allocated object that only this file defines. Method
 * names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "Game/Boss/Diablon/DiablonPartsBody.h"
#include "Game/Boss/Diablon/DiablonPartsCameraControl.h"
#include "Game/Boss/Diablon/DiablonPartsHPGauge.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"

namespace Boss {
namespace Diablon {

/* The behaviour descriptors by id; Type::None has none (the entries for Type::Idle to Type::Event
 * are declared in DiablonBehaviorBase.h; name inferred). */
static const Behavior::BehaviorDesc *s_behaviorDescs[Behavior::Type::Max] = {
    0,
    &Behavior::g_idleBehaviorDesc,
    &Behavior::g_moveBehaviorDesc,
    &Behavior::g_bombBehaviorDesc,
    &Behavior::g_beamBehaviorDesc,
    &Behavior::g_wipeBehaviorDesc,
    &Behavior::g_eventBehaviorDesc,
};

/* The Executer's implementation (name inferred): the boss, the matrix that follows its position
 * and rotation, and the current behaviour. */
class Executer::Impl {
  public:
    Impl(const boost::shared_ptr<Diablon> &diablon);
    ~Impl();

    bool ChangeBehavior(const Behavior::InitializeArgs &args);        // name inferred
    void UpdateMatrix();                                              // name inferred
    boost::shared_ptr<Behavior::BehaviorBase> CreateBehavior(s32 id); // name inferred
    void CallConstructionHooks();                                     // inferred, see below
    void CallDestructionHooks();                                      // inferred, see below

    /* 0x00 */ boost::shared_ptr<Diablon> m_diablon;
    /* 0x08 */ Matrix34 m_matrix;
    /* 0x38 */ boost::shared_ptr<Behavior::BehaviorBase> m_behavior;
};
CHECK_SIZEOF_GC(Executer::Impl, 0x40);
CHECK_SIZEOF_PS2(Executer::Impl, 0x60);

/* Creates the behaviour with the given id from its descriptor, or returns an empty pointer when the
 * id has no descriptor or the descriptor no create function. The id indexes the table unchecked,
 * so it must be Type::None to Type::Event. */
boost::shared_ptr<Behavior::BehaviorBase> Executer::Impl::CreateBehavior(s32 id) {
    const Behavior::BehaviorDesc *desc = s_behaviorDescs[id];
    if (desc && desc->create) {
        return desc->create(m_diablon);
    }
    return boost::shared_ptr<Behavior::BehaviorBase>();
}

/* Calls the first hook of every behaviour that has one.
 * Matching workaround: this function and the next one are inferred, names included; every release
 * expands them and none has a copy. The original copies the counter's zero into the table offset
 * (mr r31,r29 at 0x802DA584 in the constructor and at 0x802DA404 in the destructor, USA (GUPE8P)).
 * With the loops written out there, the compiler loads the zero twice. That does not change with
 * the counter's type (u32, int, unsigned int, size_t, u8, u16), while and do-while loops, a sizeof
 * bound, nested tests or an inline getter for the table. Revisit if a build with a copy turns
 * up. */
inline void Executer::Impl::CallConstructionHooks() {
    for (u32 i = 0; i < Behavior::Type::Max; i++) {
        const Behavior::BehaviorDesc *desc = s_behaviorDescs[i];
        if (desc && desc->onExecuterCreate) {
            desc->onExecuterCreate(this);
        }
    }
}

/* Calls the second hook of every behaviour that has one. */
inline void Executer::Impl::CallDestructionHooks() {
    for (u32 i = 0; i < Behavior::Type::Max; i++) {
        const Behavior::BehaviorDesc *desc = s_behaviorDescs[i];
        if (desc && desc->onExecuterDestroy) {
            desc->onExecuterDestroy(this);
        }
    }
}

/* Requires a live diablon. The "Root" part's allocation is stored without a check, and the parts
 * tree is reached through it from then on. */
Executer::Impl::Impl(const boost::shared_ptr<Diablon> &diablon) : m_diablon(diablon) {
    m_diablon->m_partsRoot = new Parts::PartsBase(0, "Root", m_diablon);
    CallConstructionHooks();
}

Executer::Impl::~Impl() {
    if (m_behavior) {
        m_behavior->Exit(Behavior::Type::Max);
        m_behavior.reset();
    }
    CallDestructionHooks();
    if (m_diablon->m_partsRoot) {
        delete m_diablon->m_partsRoot;
    }
    m_diablon->m_partsRoot = 0;
}

/* Replaces the current behaviour with the one for args.m_behaviorId (see CreateBehavior for the
 * id's range): the old behaviour's Exit gets the new id and the new behaviour's Initialize the old
 * one, with Type::Max for no behaviour. Always returns true. For Type::Event, args must be an
 * InitializeArgsEvent whose m_eventId is an EventId (0..2): Event::Initialize downcasts the
 * reference without a check and indexes its three-entry event table with that field. */
bool Executer::Impl::ChangeBehavior(const Behavior::InitializeArgs &args) {
    boost::shared_ptr<Behavior::BehaviorBase> next = CreateBehavior(args.m_behaviorId);
    s32 previousId = m_behavior ? m_behavior->GetId() : Behavior::Type::Max;
    s32 nextId = next ? next->GetId() : Behavior::Type::Max;
    if (m_behavior) {
        m_behavior->Exit(nextId);
    }
    m_behavior = next;
    if (m_behavior) {
        m_behavior->Initialize(previousId, args);
    }
    return true;
}

/* Rebuilds m_matrix from the boss's position, then rotates it about z, y and x by its rotation. */
void Executer::Impl::UpdateMatrix() {
    m_matrix = Matrix34::Translation(m_diablon->m_position);
    m_matrix.RotateZ(m_diablon->m_rotation.z);
    m_matrix.RotateY(m_diablon->m_rotation.y);
    m_matrix.RotateX(m_diablon->m_rotation.x);
}

Executer::Executer(Task *parent, const boost::shared_ptr<Diablon> &diablon)
    : Task(parent), m_impl(new Impl(diablon)) {
    m_name = "Executer";
    m_impl->m_diablon->m_executer = this;
}

Executer::~Executer() {
    m_impl->m_diablon->m_executer = 0;
}

void Executer::CreateParts() {
    Parts::CreateBody(m_impl->m_diablon->m_partsRoot, m_impl->m_diablon, &m_impl->m_matrix);
    Parts::CreateHPGauge(m_impl->m_diablon->m_partsRoot, m_impl->m_diablon);
    Parts::CreateCameraControl(m_impl->m_diablon->m_partsRoot, m_impl->m_diablon);
}

/* Uses the boss's frame time (m_frameTime) instead of dt. Runs the behaviour through a copy of its
 * pointer, so a behaviour change during its Update keeps it alive until the call returns. */
void Executer::Update(float dt) {
    float frameTime = m_impl->m_diablon->GetFrameTime()->time;
    m_impl->m_diablon->m_target =
        PlayerManager::Instance()->GetNearestPlayer(&m_impl->m_diablon->m_position);
    if (m_impl->m_behavior) {
        boost::shared_ptr<Behavior::BehaviorBase> behavior = m_impl->m_behavior;
        behavior->Update(frameTime);
    }
    m_impl->UpdateMatrix();
    m_impl->m_diablon->m_partsRoot->UpdateChildren(frameTime);
}

void Executer::ChangeBehavior(const Behavior::InitializeArgs &args) {
    m_impl->ChangeBehavior(args);
}

/* Meant to return the current behaviour's id, or Type::Max when there is none: Desire::Event
 * compares the result with Type::Event. It always returns Type::Max. The original calls the smart
 * pointers' operator-> (0x802D9E90-0x802D9EAC), discards the behaviour pointer without loading
 * m_id and returns 7 at 0x802D9EB4. The discarded GetId() expression is a source inference: it
 * gives those retained calls, a direct m_id read does not, ChangeBehavior reads real ids through
 * it, and Desire::Event's comparisons with Type::Event show that an id was meant to be
 * returned. */
s32 Executer::GetBehaviorId() {
    if (m_impl->m_behavior) {
        //! @bug The id is not returned.
        m_impl->m_behavior->GetId();
    }
    return Behavior::Type::Max;
}

void Executer::SendAction(const Parts::Action &action) {
    m_impl->m_diablon->m_partsRoot->OnActionChildren(action);
}

} // namespace Diablon
} // namespace Boss
