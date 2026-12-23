/* Boss::Diablon::Executer (class name from RTTI): the task that runs the boss's behaviours and its
 * parts tree. Its state lives in a separately allocated object that only this file defines. Method
 * names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/DiablonExecuter.h"
#include "Game/Diablon.h"
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonPartsBase.h"
#include "Game/DiablonPartsBody.h"
#include "Game/DiablonPartsCameraControl.h"
#include "Game/DiablonPartsHPGauge.h"
#include "Game/PlayerManage.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"

/* The behaviour descriptors by id; id 0 has none (the entries for 1 to 6 are declared in
 * DiablonBehaviorBase.h). */
UnkDiablonBehaviorDesc_80501798 const *lbl_80558CA8[7] = {
    0, &lbl_80501798, &lbl_8050CCF0, &lbl_80507140, &lbl_80507018, &lbl_80507268, &lbl_805015B4,
};

namespace Boss {
namespace Diablon {

/* The Executer's state (placeholder name): the boss, the matrix that follows its position and
 * rotation, and the current behaviour. */
struct UnkExecuterState_802DA530 {
    UnkExecuterState_802DA530(const boost::shared_ptr<Diablon> &diablon);
    ~UnkExecuterState_802DA530();

    bool ChangeBehavior(const Behavior::InitializeArgs &args);        // name inferred
    void UpdateMatrix();                                              // name inferred
    boost::shared_ptr<Behavior::BehaviorBase> CreateBehavior(s32 id); // name inferred
    void CallConstructionHooks();                                     // inferred, see below
    void CallDestructionHooks();                                      // inferred, see below

    /* 0x00 */ boost::shared_ptr<Diablon> m_diablon;
    /* 0x08 */ Matrix34 m_matrix;
    /* 0x38 */ boost::shared_ptr<Behavior::BehaviorBase> m_behavior;
};
CHECK_SIZEOF(UnkExecuterState_802DA530, 0x40);

/* Creates the behaviour with the given id from its descriptor, or returns an empty pointer when the
 * id has no descriptor or the descriptor no create function. The id indexes the table unchecked,
 * so it must be 0 to 6. */
boost::shared_ptr<Behavior::BehaviorBase> UnkExecuterState_802DA530::CreateBehavior(s32 id) {
    const UnkDiablonBehaviorDesc_80501798 *desc = lbl_80558CA8[id];
    if (desc != 0 && desc->create != 0) {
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
inline void UnkExecuterState_802DA530::CallConstructionHooks() {
    for (u32 i = 0; i < 7; i++) {
        const UnkDiablonBehaviorDesc_80501798 *desc = lbl_80558CA8[i];
        if (desc != 0 && desc->fn1 != 0) {
            desc->fn1(this);
        }
    }
}

/* Calls the second hook of every behaviour that has one. */
inline void UnkExecuterState_802DA530::CallDestructionHooks() {
    for (u32 i = 0; i < 7; i++) {
        const UnkDiablonBehaviorDesc_80501798 *desc = lbl_80558CA8[i];
        if (desc != 0 && desc->fn2 != 0) {
            desc->fn2(this);
        }
    }
}

/* Requires a live diablon. The "Root" part's allocation is stored without a check, and the parts
 * tree is reached through it from then on. */
UnkExecuterState_802DA530::UnkExecuterState_802DA530(const boost::shared_ptr<Diablon> &diablon)
    : m_diablon(diablon) {
    m_diablon->m_partsRoot = new Parts::PartsBase(0, "Root", m_diablon);
    CallConstructionHooks();
}

UnkExecuterState_802DA530::~UnkExecuterState_802DA530() {
    if (m_behavior) {
        m_behavior->Exit(7);
        m_behavior.reset();
    }
    CallDestructionHooks();
    if (m_diablon->m_partsRoot != 0) {
        delete m_diablon->m_partsRoot;
    }
    m_diablon->m_partsRoot = 0;
}

/* Replaces the current behaviour with the one for args.m_behaviorId (see CreateBehavior for the
 * id's range): the old behaviour's Exit gets the new id and the new behaviour's Initialize the old
 * one, with 7 for no behaviour. Always returns true. For id 6 (Event), args must be an
 * InitializeArgsEvent whose m_eventId is 0, 1 or 2: Event::Initialize downcasts the reference
 * without a check and indexes its three-entry event table with that field. */
bool UnkExecuterState_802DA530::ChangeBehavior(const Behavior::InitializeArgs &args) {
    boost::shared_ptr<Behavior::BehaviorBase> next = CreateBehavior(args.m_behaviorId);
    s32 previousId = m_behavior ? m_behavior->GetId() : 7;
    s32 nextId = next ? next->GetId() : 7;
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
void UnkExecuterState_802DA530::UpdateMatrix() {
    m_matrix = Matrix34::Translation(m_diablon->m_position);
    m_matrix.RotateZ(m_diablon->m_rotation.z);
    m_matrix.RotateY(m_diablon->m_rotation.y);
    m_matrix.RotateX(m_diablon->m_rotation.x);
}

Executer::Executer(Task *parent, const boost::shared_ptr<Diablon> &diablon)
    : Task(parent), field_0x28(new UnkExecuterState_802DA530(diablon)) {
    m_name = "Executer";
    field_0x28->m_diablon->field_0x68 = this;
}

Executer::~Executer() {
    field_0x28->m_diablon->field_0x68 = 0;
}

void Executer::fn_802DA06C() {
    fn_802D6214(field_0x28->m_diablon->m_partsRoot, field_0x28->m_diablon, &field_0x28->m_matrix);
    fn_802DA638(field_0x28->m_diablon->m_partsRoot, field_0x28->m_diablon);
    fn_80322590(field_0x28->m_diablon->m_partsRoot, field_0x28->m_diablon);
}

/* Uses the boss's frame time (the float that field_0x60 points to) instead of dt. Runs the
 * behaviour through a copy of its pointer, so a behaviour change during its Update keeps it alive
 * until the call returns. */
void Executer::Update(float dt) {
    float frameTime = *field_0x28->m_diablon->GetField0x60();
    field_0x28->m_diablon->m_target =
        fn_800A8A7C(UnkManager_80074194::Instance(), &field_0x28->m_diablon->m_position);
    if (field_0x28->m_behavior) {
        boost::shared_ptr<Behavior::BehaviorBase> behavior = field_0x28->m_behavior;
        behavior->Update(frameTime);
    }
    field_0x28->UpdateMatrix();
    field_0x28->m_diablon->m_partsRoot->UpdateChildren(frameTime);
}

} // namespace Diablon
} // namespace Boss

extern "C" void fn_802D9ED8(Boss::Diablon::Executer *ctrl,
                            const Boss::Diablon::Behavior::InitializeArgs &args) {
    ctrl->field_0x28->ChangeBehavior(args);
}

/* Meant to return the current behaviour's id, or 7 when there is none: Desire::Event compares the
 * result with 6 (Event). It always returns 7. The original calls the smart pointers' operator->
 * (0x802D9E90-0x802D9EAC), discards the behaviour pointer without loading m_id and returns 7 at
 * 0x802D9EB4. The discarded GetId() expression is a source inference: it gives those retained
 * calls, a direct m_id read does not, ChangeBehavior reads real ids through it, and Desire::Event's
 * comparisons with 6 show that an id was meant to be returned. */
extern "C" s32 fn_802D9E78(Boss::Diablon::Executer *ctrl) {
    if (ctrl->field_0x28->m_behavior) {
        //! @bug The id is not returned.
        ctrl->field_0x28->m_behavior->GetId();
    }
    return 7;
}

extern "C" void fn_802D9E4C(Boss::Diablon::Executer *ctrl,
                            const Boss::Diablon::Parts::Action &action) {
    ctrl->field_0x28->m_diablon->m_partsRoot->OnActionChildren(action);
}
