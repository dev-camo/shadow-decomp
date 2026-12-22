/* UnkModel_8022F058, a vehicle model (placeholder names; the original file and class names are
 * unknown): the clumps of a descriptor, cloned from the resources under the model's resource key,
 * their motions and motion events, and the frames that it lists. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Member names are
 * inferred from behaviour. */
#include "Game/UnkModel_8022F058.h"

#include "Game/CharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/SetClumpWorld.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80038198.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_80169350.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_804157E8_motion_range.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_array.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace {

/* The sound and the effect of an event parameter value (placeholder names). */
struct UnkModelEventEffect {
    /* 0x0 */ s32 soundId;    /* negative: no sound */
    /* 0x4 */ s32 effectKind; /* -1: no effect */
};
CHECK_SIZEOF(UnkModelEventEffect, 0x8);

} // namespace

/* The sounds and effects of the motion events 0x5003 and 0xD004, indexed by the int that the
 * event's payload points to (placeholder name). Neither event checks the index, so a motion must
 * only pass 0 to 5. */
static const UnkModelEventEffect lbl_804F2458[6] = {
    {0x204F, -1}, {0x2050, 1}, {0x204C, -1}, {0x2051, -1}, {0x2056, -1}, {0x2057, -1},
};

/* A 12-byte holder of the model's motion event callback (placeholder names; the original type is
 * unknown). That the function is a member and not a base follows from the holder's destructor
 * (USA (GUPE8P) 0x80230330), which destroys it with the member flag -1. The special members are
 * implicit; their copies are at 0x80230484 (default constructor) and 0x80230330 (destructor). */
struct UnkMotionEventCallback_8022F96C {
    /* Copies callback (0x8022ED3C, which only forwards to boost::function1's assignment). */
    UnkMotionEventCallback_8022F96C &operator=(const Vehicle::MotionEventCallback &callback) {
        function = callback;
        return *this;
    }
    /* Empties the function (0x8022ECE4). */
    UnkMotionEventCallback_8022F96C &Clear() {
        function.clear();
        return *this;
    }
    /* Whether the function is set. The original has two levels here: the event loop calls the
     * copy at 0x8022F998, which only calls the one at 0x8022F9B8, which tests the function's
     * manager. */
    bool IsSet() const {
        return HasFunction();
    }
    bool HasFunction() const {
        return !function.empty();
    }
    /* Calls the function with event when it is set (0x8022F96C). */
    void Call(Vehicle::MotionEventArgs &event) const {
        if (!function.empty()) {
            function(event);
        }
    }

    /* 0x0 */ Vehicle::MotionEventCallback function;
};
CHECK_SIZEOF(UnkMotionEventCallback_8022F96C, 0xC);

/* The model's state (0x6C bytes; constructor USA (GUPE8P) 0x8023037C, destructor 0x802302BC). */
class UnkModel_8022F058::Impl {
  public:
    /* One motion of a clump: its motion id (0xFFFF for none) and the index of the motion that
     * follows it. */
    struct Motion {
        /* 0x0 */ u32 id;
        /* 0x4 */ s32 next;
    };

    /* One clump of the descriptor (0x20 bytes; constructor 0x8022F798, destructor 0x8022F748).
     * The constructor leaves nextMotion unset; CreateMotions sets it through SetMotion when the
     * clump has motions. */
    struct Part {
        Part() : frame(0), field_0x4(0), clump(0), anim(0), control(0), motionCount(0) {}

        /* 0x00 */ RwFrame *frame; /* the frame the clump follows */
        /* 0x04 */ s32 field_0x4;  /* only cleared */
        /* 0x08 */ RpClump *clump;
        /* 0x0C */ Unk80015A7C *anim;
        /* 0x10 */ _stMtnPlayWork *control;
        /* 0x14 */ s32 motionCount;
        /* 0x18 */ s32 nextMotion;
        /* 0x1C */ boost::scoped_array<Motion> motions;
    };

    /* One frame of the descriptor's frame list with a copy of its matrix (0x34 bytes; the
     * constructor at 0x8022F2D8 is implicit). The array allocation passes a destructor
     * (0x8022F29C), although no member has one, so the class declares it.
     * Matching workaround: the empty destructor. Without it (control built for PAL) the
     * object has no Joint destructor copy (0x3C bytes at USA 0x8022F29C), CreateJoints is 0xB8
     * bytes instead of 0xBC and scoped_array<Joint>'s destructor 0x58 instead of 0x54. Revisit if
     * Joint turns out to have a member or base with a destructor. */
    struct Joint {
        ~Joint() {}

        /* 0x00 */ RwFrame *frame;
        /* 0x04 */ Fn8040Matrix34 matrix;
    };

    Impl(Vehicle::TVehicleBase *owner, int resourceKey, const UnkModelDesc_804CD5E4 *desc);
    ~Impl();

    void SetParameters(const Unk801A35ACParameters *parameters);
    bool IsMotionFinished();
    void fn_8022FBA4();
    void fn_8022FC24();
    float GetFrame() const;
    Fn8040Matrix34 *GetJointMatrix(int index);
    void SetMotion(int motion, float blend);
    void Update(float dt);
    void SetTransform(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    void UpdateJoints();
    void CreateJoints(const UnkModelDesc_804CD5E4 *desc);
    void CreateMotions(int resourceKey, Part *part, const UnkModelGroup_804CD5D0 *group);
    void DestroyParts();
    void CreateParts(int resourceKey, const UnkModelDesc_804CD5E4 *desc);
    void HandleEvents(_stMtnPlayWork *control);
    void SendMotionCommand();

    /* 0x00 */ s32 m_partCount;
    /* 0x04 */ s32 m_jointCount;
    /* 0x08 */ boost::scoped_array<Part> m_parts;
    /* 0x0C */ boost::scoped_array<Joint> m_joints;
    /* 0x10 */ UnkBitFlags_80014E04 m_flags;
    /* 0x14 */ s32 m_motion;
    /* 0x18 */ float m_blend;
    /* 0x1C */ const UnkModelCommand_804CD558 *m_commands; /* borrowed from the descriptor */
    /* 0x20 */ s32 m_commandMotion; /* the motion last sent in a command, or -1 */
    /* 0x24 */ s32 m_resourceOffset;
    /* 0x28 */ UnkMotionEventCallback_8022F96C m_callback;
    /* 0x34 */ RwFrame *m_frame;                                /* the root frame, owned */
    /* 0x38 */ Vehicle::TVehicleBase *m_owner;                  /* borrowed */
    /* 0x3C */ const Unk801A35ACParameters *m_sourceParameters; /* borrowed, may be null */
    /* 0x40 */ Unk801A35ACParameters m_parameters;
};
CHECK_SIZEOF(UnkModel_8022F058::Impl::Motion, 0x8);
CHECK_SIZEOF(UnkModel_8022F058::Impl::Part, 0x20);
CHECK_SIZEOF(UnkModel_8022F058::Impl::Joint, 0x34);
CHECK_SIZEOF(UnkModel_8022F058::Impl, 0x6C);

/* The resource offset is computed only when the descriptor has commands, and m_blend only by the
 * first SetMotion; the clumps get the address of m_parameters (fn_80038198), so it must live as
 * long as they do. */
UnkModel_8022F058::Impl::Impl(Vehicle::TVehicleBase *owner, int resourceKey,
                              const UnkModelDesc_804CD5E4 *desc)
    : m_parts(), m_joints(), m_owner(owner) {
    m_flags.Clear();
    m_motion = -1;
    m_commandMotion = -1;
    m_frame = fn_80486D00();
    CreateParts(resourceKey, desc);
    CreateJoints(desc);
    m_sourceParameters = 0;
    for (int i = 0; i < m_partCount; i++) {
        if (m_parts[i].clump != 0) {
            fn_80038198(m_parts[i].clump, &m_parameters);
        }
    }
    m_commands = desc->field_0x10;
    if (m_commands != 0) {
        m_resourceOffset =
            UnkResourceManager_800122D4::Instance()->GetMotionId(resourceKey, desc->field_0x14) -
            desc->field_0x18;
    }
}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<UnkModel_8022F058::Impl>
 * out of line in scoped_ptr::~scoped_ptr under -inline noauto (same pattern as
 * BirdModelBase.cpp). Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkModel_8022F058::Impl::~Impl() {
    DestroyParts();
    fn_80486E2C(m_frame);
}
#pragma auto_inline reset

/* Places the root frame at position with rotation (order 2), then moves each clump to its
 * frame: an animated clump through its motion, the others through their root frame. */
void UnkModel_8022F058::Impl::SetTransform(const Fn8040Vector3 *position,
                                           const UnkRotation3 *rotation) {
    RwFrame *frame = m_frame;
    Fn8040Matrix34 matrix(fn_8040FFBC(fn_8040B034(*position), rotation, 2));
    frame->modelling = fn_800591F0(matrix);
    fn_8048722C(m_frame);
    for (int i = 0; i < m_partCount; i++) {
        Part &part = m_parts[i];
        if (part.clump != 0) {
            if (part.control != 0) {
                Fn8040Matrix34 frameMatrix;
                const RwMatrix *ltm = RwFrameGetLTM(part.frame);
                fn_80016414(&frameMatrix, ltm);
                fn_804172D8(part.control, &frameMatrix);
            } else {
                RwFrame *root = fn_804872D8(static_cast<RwFrame *>(part.clump->object.parent));
                root->modelling = *RwFrameGetLTM(part.frame);
                fn_8048722C(root);
            }
        }
    }
}

/* Advances the motions at the speed of the owner's character (the global speed once it is
 * gone), follows each motion's next motion when it ends, handles the motion events, and copies
 * the source parameters when they are set. A live character's pointer at 0x60 must reach two
 * readable floats; the next motion must be valid for SetMotion. */
void UnkModel_8022F058::Impl::Update(float dt) {
    boost::shared_ptr<CharInfo> info = m_owner->fn_801B67C4().lock();
    float speed;
    if (info.get() != 0) {
        speed = info->field_0x60[1];
    } else {
        speed = lbl_8057D6A0.field_0xC.field_0x18;
    }
    for (int i = 0; i < m_partCount; i++) {
        Part &part = m_parts[i];
        if (part.control != 0) {
            stMtnRequestFrameSpeed(part.control, 0, speed);
            fn_80415EA4(part.control);
            if (part.anim != 0) {
                part.anim->fn_800159AC();
            }
            if (stMtnControlWorkFlag(part.control, 0, 3, 1) != 0) {
                SetMotion(part.nextMotion, 0.0f);
            }
            HandleEvents(part.control);
        } else if (part.clump != 0) {
            RwFrame *root = fn_804872D8(static_cast<RwFrame *>(part.clump->object.parent));
            root->modelling = *RwFrameGetLTM(part.frame);
            fn_8048722C(root);
        }
        if (part.clump != 0) {
            fn_80039B94(part.clump, dt, -1.0f);
        }
    }
    UpdateJoints();
    SendMotionCommand();
    if (m_sourceParameters != 0) {
        m_parameters = *m_sourceParameters;
    }
}

/* Starts motion on every animated clump, blending over blend frames when it is positive; when
 * motion is already the current motion, restarts it from its first frame instead. motion indexes
 * each animated clump's motion table unchecked: it must be nonnegative and below every animated
 * clump's motion count. */
void UnkModel_8022F058::Impl::SetMotion(int motion, float blend) {
    m_blend = blend;
    if (m_motion != motion) {
        m_motion = motion;
        for (int i = 0; i < m_partCount; i++) {
            Part &part = m_parts[i];
            if (part.control != 0) {
                if (m_blend > 0.0f) {
                    stMtnPrepareBlendWithTarget(part.control, 0, -1, -1);
                    stMtnRequestBlendFrame(part.control, 0, m_blend);
                }
                fn_80417568(part.control, part.motions[m_motion].id);
                stMtnControlWorkFlag(part.control, 0, 0xB, 0);
                part.nextMotion = part.motions[m_motion].next;
            }
        }
    } else {
        for (int i = 0; i < m_partCount; i++) {
            Part &part = m_parts[i];
            if (part.control != 0) {
                MotionRange range;
                if (fn_804125F4(&range, part.motions[m_motion].id) != 0) {
                    stMtnRequestCurrentFrame(part.control, 0, range.startFrame);
                }
            }
        }
    }
}

Fn8040Matrix34 *UnkModel_8022F058::Impl::GetJointMatrix(int index) {
    return &m_joints[index].matrix;
}

/* Reads part 0 unchecked: the descriptor must have at least one group. */
float UnkModel_8022F058::Impl::GetFrame() const {
    if (m_parts[0].control != 0) {
        MotionRange range;
        fn_80415D40(m_parts[0].control, 0, &range);
        return range.currentFrame;
    }
    return 0.0f;
}

void UnkModel_8022F058::Impl::fn_8022FC24() {
    if (!m_flags.Test(0)) {
        for (int i = 0; i < m_partCount; i++) {
            if (m_parts[i].clump != 0) {
                fn_80038FC0(m_parts[i].clump);
            }
        }
        m_flags.Set(0);
    }
}

void UnkModel_8022F058::Impl::fn_8022FBA4() {
    if (m_flags.Test(0)) {
        for (int i = 0; i < m_partCount; i++) {
            if (m_parts[i].clump != 0) {
                fn_80038F94(m_parts[i].clump);
            }
        }
        m_flags.Reset(0);
    }
}

/* Reads part 0 unchecked: the descriptor must have at least one group. */
bool UnkModel_8022F058::Impl::IsMotionFinished() {
    if (m_parts[0].control != 0 && stMtnControlWorkFlag(m_parts[0].control, 0, 3, 1) != 0) {
        return true;
    }
    return false;
}

void UnkModel_8022F058::Impl::SetParameters(const Unk801A35ACParameters *parameters) {
    m_sourceParameters = parameters;
    if (m_sourceParameters == 0) {
        m_parameters.ResetAlphaFactors();
    }
}

/* While the owner's character exists and bit 0 of the owner's field_0x70 is set, sends the
 * character a command with the current motion's entry when the motion has changed since the
 * last command; otherwise forgets the last motion, so that the next time the entry is sent
 * again. The entry is m_commands[m_motion]; the table must have one for every motion played. */
void UnkModel_8022F058::Impl::SendMotionCommand() {
    if (m_commands != 0) {
        boost::shared_ptr<CharInfo> info = m_owner->fn_801B67C4().lock();
        if (info.get() != 0 && m_owner->field_0x70.Test(0)) {
            if (m_commandMotion != m_motion) {
                m_commandMotion = m_motion;
                UnkModelCommand_804CD558 command = m_commands[m_commandMotion];
                if (command.field_0x0 >= 0) {
                    command.field_0x0 += m_resourceOffset;
                }
                if (command.field_0x4 >= 0) {
                    command.field_0x4 += m_resourceOffset;
                }
                if (command.field_0x8 >= 0) {
                    command.field_0x8 += m_resourceOffset;
                }
                info->fn_801DC980(new Player::SetExternalMotionCommand(command, m_blend, 4));
            }
        } else {
            m_commandMotion = -1;
        }
    }
}

/* Handles the events of control's motion: events 0x5003 and 0xD004 request the sound (0x5003 at
 * the owner's position, 0xD004 without a position) of the table entry that the payload selects,
 * and 0x5003 also requests its effect when the entry has one and the owner's character is still
 * alive; every event is then passed to the callback when it is set. For those two events the
 * payload must point at a readable int from 0 to 5 (the table has six entries; unchecked). The
 * callback gets the event on this function's stack and the payload as the motion data lends it,
 * both valid only during the call. */
void UnkModel_8022F058::Impl::HandleEvents(_stMtnPlayWork *control) {
    unsigned short eventId;
    void *payload;
    // Event 0x5003 uses the vehicle (m_owner) for position. For 0xD004 the sound
    // manager uses this model as the key to find an existing sound on later requests.
    // Matching workaround: passing this directly changes 21 words in the loop and
    // prologue. Revisit if the original event handler is recovered.
    const void *const soundOwner = this;
    while (fn_80415854(control, 0, &eventId, &payload, 0)) {
        control = 0;
        switch (eventId) {
        case 0x5003: {
            const int *index = static_cast<const int *>(payload);
            if (lbl_804F2458[*index].soundId >= 0) {
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(),
                            lbl_804F2458[*index].soundId, &m_owner->m_position, 0, 1);
            }
            if (lbl_804F2458[*index].effectKind != -1 && !m_owner->fn_801B67C4().expired()) {
                fn_8034DF48(lbl_804F2458[*index].effectKind,
                            m_owner->fn_801B67C4().lock()->field_0x54);
            }
            break;
        }
        case 0xD004: {
            const int *index = static_cast<const int *>(payload);
            if (lbl_804F2458[*index].soundId >= 0) {
                fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(),
                            lbl_804F2458[*index].soundId, 0, soundOwner, 2, 0, 5);
            }
            break;
        }
        }
        if (m_callback.IsSet()) {
            Vehicle::MotionEventArgs event(eventId, payload);
            m_callback.Call(event);
        }
    }
}

/* Clones the clump of each group into the stage's world and attaches it to the frame of the
 * first clump with the group's frame id (the root frame when there is none), then creates its
 * motions. A group whose clump resource is missing keeps a null clump and frame. Unchecked: the
 * part array allocation, the resource and world managers, the world index of each clone (it
 * must name an existing world), and the first clump, which must exist when a group has a
 * nonnegative frame id. */
void UnkModel_8022F058::Impl::CreateParts(int resourceKey, const UnkModelDesc_804CD5E4 *desc) {
    m_partCount = desc->field_0x04;
    m_parts.reset(new Part[m_partCount]);
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    UnkManager_8003A840 *worlds = UnkManager_8003A840::Instance();
    for (int i = 0; i < m_partCount; i++) {
        const UnkModelGroup_804CD5D0 &group = desc->field_0x00[i];
        Part &part = m_parts[i];
        RpClump *source = static_cast<RpClump *>(resources->GetData(resourceKey, group.field_0x04));
        if (source != 0) {
            part.clump = fn_80457090(source);
            fn_80038C84(part.clump);
            int worldIndex = fn_80169350(fn_80169364(part.clump));
            SetClumpWorld(worlds->GetWorld(worldIndex), part.clump);
            if (group.field_0x00 >= 0) {
                part.frame = fn_80038D24(m_parts[0].clump, group.field_0x00);
            }
            if (part.frame == 0) {
                part.frame = m_frame;
            }
        }
        CreateMotions(resourceKey, &part, &group);
    }
}

/* Destroys the clumps' motions and removes the clumps from their worlds and destroys them. */
void UnkModel_8022F058::Impl::DestroyParts() {
    for (int i = 0; i < m_partCount; i++) {
        Part &part = m_parts[i];
        if (part.anim != 0) {
            delete part.anim;
        }
        if (part.control != 0) {
            fn_8041B884(part.control);
        }
        part.anim = 0;
        part.control = 0;
        if (part.clump != 0) {
            RpWorld *world = fn_8046256C(part.clump);
            if (world != 0) {
                fn_804623EC(world, part.clump);
            }
            fn_80457468(part.clump);
        }
    }
}

/* Resolves the group's motion ids and, when the group has a motion set, creates the motion
 * control and its frame binding for part's clump (which must then be set) and starts motion 0.
 * The motion set resource must exist and the allocations must succeed (unchecked). */
void UnkModel_8022F058::Impl::CreateMotions(int resourceKey, Part *part,
                                            const UnkModelGroup_804CD5D0 *group) {
    part->motionCount = group->field_0x10;
    part->motions.reset(new Motion[part->motionCount]);
    if (part->motionCount > 0) {
        UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
        for (int i = 0; i < part->motionCount; i++) {
            const UnkModelPart_804CD594 &entry = group->field_0x0C[i];
            if (entry.field_0x0 < 0) {
                part->motions[i].id = 0xFFFF;
            } else {
                part->motions[i].id =
                    entry.field_0x4 + resources->GetMotionId(resourceKey, entry.field_0x0);
            }
            part->motions[i].next = entry.field_0x8;
        }
        if (group->field_0x08 >= 0) {
            part->control = fn_8041B908(resources->GetPackId(resourceKey, group->field_0x08), 1);
            part->anim = new Unk80015A7C(part->clump, part->control);
        }
        m_motion = -1;
        SetMotion(0, 0.0f);
    }
}

/* Looks up the descriptor's frame ids in the first clump, which must exist when there are
 * any. */
void UnkModel_8022F058::Impl::CreateJoints(const UnkModelDesc_804CD5E4 *desc) {
    m_jointCount = desc->field_0x0C;
    m_joints.reset(new Joint[m_jointCount]);
    if (m_jointCount > 0) {
        for (int i = 0; i < m_jointCount; i++) {
            m_joints[i].frame = fn_80038D24(m_parts[0].clump, desc->field_0x08[i]);
        }
    }
}

void UnkModel_8022F058::Impl::UpdateJoints() {
    for (int i = 0; i < m_jointCount; i++) {
        if (m_joints[i].frame != 0) {
            m_joints[i].matrix = fn_802C8068(m_joints[i].frame);
        }
    }
}

UnkModel_8022F058::UnkModel_8022F058(Vehicle::TVehicleBase *owner, int resourceKey,
                                     const UnkModelDesc_804CD5E4 *desc)
    : m_impl(new Impl(owner, resourceKey, desc)) {}

UnkModel_8022F058::~UnkModel_8022F058() {}

void UnkModel_8022F058::fn_8022EF78(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    m_impl->SetTransform(position, rotation);
}

void UnkModel_8022F058::fn_8022EF54(float dt) {
    m_impl->Update(dt);
}

void UnkModel_8022F058::fn_8022EF30(int motion, float blend) {
    m_impl->SetMotion(motion, blend);
}

int UnkModel_8022F058::fn_8022EF0C() {
    return fn_8022ECB4()->m_motion;
}

Fn8040Matrix34 *UnkModel_8022F058::fn_8022EEE8(int index) {
    return m_impl->GetJointMatrix(index);
}

float UnkModel_8022F058::fn_8022EEC4() const {
    return m_impl->GetFrame();
}

void UnkModel_8022F058::fn_8022ED14(const Vehicle::MotionEventCallback &callback) {
    m_impl->m_callback = callback;
}

void UnkModel_8022F058::fn_8022ECBC() {
    m_impl->m_callback.Clear();
}

UnkModel_8022F058::Impl *UnkModel_8022F058::fn_8022ECB4() const {
    return m_impl.get();
}

void UnkModel_8022F058::fn_8022EC90() {
    m_impl->fn_8022FC24();
}

void UnkModel_8022F058::fn_8022EC6C() {
    m_impl->fn_8022FBA4();
}

bool UnkModel_8022F058::fn_8022EC48() {
    return m_impl->IsMotionFinished();
}

void UnkModel_8022F058::fn_8022EC24(const Unk801A35ACParameters *parameters) {
    m_impl->SetParameters(parameters);
}
