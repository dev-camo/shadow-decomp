/* VehicleModel, a vehicle model: the clumps of a descriptor, cloned from the resources under the
 * model's resource key, their motions and motion events, and the frames that it lists. The file is
 * named after the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). Member names are inferred from behaviour. */
#include "Game/Vehicle/VehicleModel.h"

#include "Game/System/Callback.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/System/BitSet.h"
#include "Game/GameState/GameState.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/LandManager.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/UpdateClumpUVAnim.h"
#include "Game/Gadget/GadgetUserData.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Motion/MotionPack.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/scoped_array.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace {

/* The sound and vibration preset of an event parameter value (names inferred). */
struct EventFeedback {
    /* 0x0 */ s32 soundId;       /* negative: no sound */
    /* 0x4 */ s32 vibrationKind; /* -1: no vibration */
};
CHECK_SIZEOF(EventFeedback, 0x8);

} // namespace

/* The sounds and vibration presets of MOTION_EVENT_DISPLAY_FRAME and MOTION_EVENT_DISPLAY_WINDOW,
 * indexed by the int that the event's payload points to (name inferred). Neither event checks the
 * index, so a motion must only pass 0 to 5. */
static const EventFeedback s_eventFeedback[6] = {
    {SE_WV79_JVJUMP, -1},   {SE_WV80_JVLANDING, 1}, {SE_WV76_JVFOOTSTEP, -1},
    {SE_WV81_JVERNIER, -1}, {SE_WV86_AWFLYING, -1}, {SE_WV87_AWIND, -1},
};

/* The model's state (0x6C bytes; constructor USA (GUPE8P) 0x8023037C, destructor 0x802302BC). */
class VehicleModel::Impl {
  public:
    enum Flag { FLAG_HIDDEN = 0 };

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
        Part() : frame(0), field_0x4(0), clump(0), motionBinding(0), control(0), motionCount(0) {}

        /* 0x00 */ RwFrame *frame; /* the frame the clump follows */
        /* 0x04 */ s32 field_0x4;  /* only cleared */
        /* 0x08 */ RpClump *clump;
        /* 0x0C */ MotionBinding *motionBinding;
        /* 0x10 */ _stMtnPlayWork *control;
        /* 0x14 */ s32 motionCount;
        /* 0x18 */ s32 nextMotion;
        /* 0x1C */ boost::scoped_array<Motion> motions;
    };

    /* One frame of the descriptor's list with a copy of its matrix (0x34 bytes; the
     * constructor at 0x8022F2D8 is implicit). The array allocation passes a destructor
     * (0x8022F29C), although no member has one, so the class declares it.
     * Matching workaround: the empty destructor. Without it (control built for PAL) the
     * object has no Frame destructor copy (0x3C bytes at USA 0x8022F29C), CreateFrames is 0xB8
     * bytes instead of 0xBC and scoped_array<Frame>'s destructor 0x58 instead of 0x54. Revisit if
     * Frame turns out to have a member or base with a destructor. */
    struct Frame {
        ~Frame() {}

        /* 0x00 */ RwFrame *frame;
        /* 0x04 */ Matrix34 matrix;
    };

    Impl(Vehicle::TVehicleBase *owner, int resourceKey, const VehicleModelDesc *desc);
    ~Impl();

    void SetMaterialParam(const MaterialParam *parameters);
    bool IsMotionFinished();
    void Show();
    void Hide();
    float GetFrame() const;
    Matrix34 *GetFrameMatrix(int index);
    void SetMotion(int motion, float blend);
    void Update(float dt);
    void SetTransform(const Vector3 *position, const Angle3 *rotation);
    void UpdateFrames();
    void CreateFrames(const VehicleModelDesc *desc);
    void CreateMotions(int resourceKey, Part *part, const VehicleModelPartDesc *partDesc);
    void DestroyParts();
    void CreateParts(int resourceKey, const VehicleModelDesc *desc);
    void HandleEvents(_stMtnPlayWork *control);
    void SendMotionCommand();

    /* 0x00 */ s32 m_partCount;
    /* 0x04 */ s32 m_frameCount;
    /* 0x08 */ boost::scoped_array<Part> m_parts;
    /* 0x0C */ boost::scoped_array<Frame> m_frames;
    /* 0x10 */ BitSet32 m_flags;
    /* 0x14 */ s32 m_motion;
    /* 0x18 */ float m_blend;
    /* 0x1C */ const ExternalMotion *m_commands; /* borrowed from the descriptor */
    /* 0x20 */ s32 m_commandMotion;              /* the motion last sent in a command, or -1 */
    /* 0x24 */ s32 m_resourceOffset;
    /* 0x28 */ CallbackHolder<void, Vehicle::MotionEventArgs &> m_callback;
    /* 0x34 */ RwFrame *m_frame;                           /* the root frame, owned */
    /* 0x38 */ Vehicle::TVehicleBase *m_owner;             /* borrowed */
    /* 0x3C */ const MaterialParam *m_sourceMaterialParam; /* borrowed, may be null */
    /* 0x40 */ MaterialParam m_materialParam;
};
CHECK_SIZEOF(VehicleModel::Impl::Motion, 0x8);
CHECK_SIZEOF(VehicleModel::Impl::Part, 0x20);
CHECK_SIZEOF_GC(VehicleModel::Impl::Frame, 0x34);
CHECK_SIZEOF_PS2(VehicleModel::Impl::Frame, 0x50);
CHECK_SIZEOF(VehicleModel::Impl, 0x6C);

/* The resource offset is computed only when the descriptor has commands, and m_blend only by the
 * first SetMotion; the clumps get the address of m_materialParam (SetClumpMaterialParam), so it
 * must live as long as they do. */
VehicleModel::Impl::Impl(Vehicle::TVehicleBase *owner, int resourceKey,
                         const VehicleModelDesc *desc)
    : m_parts(), m_frames(), m_owner(owner) {
    m_flags.Clear();
    m_motion = -1;
    m_commandMotion = -1;
    m_frame = RwFrameCreate();
    CreateParts(resourceKey, desc);
    CreateFrames(desc);
    m_sourceMaterialParam = 0;
    for (int i = 0; i < m_partCount; i++) {
        if (m_parts[i].clump) {
            SetClumpMaterialParam(m_parts[i].clump, &m_materialParam);
        }
    }
    m_commands = desc->commands;
    if (m_commands) {
        m_resourceOffset =
            ResourceManager::Instance()->GetMotionId(resourceKey, desc->commandResourceIndex) -
            desc->commandBaseId;
    }
}

VehicleModel::Impl::~Impl() {
    DestroyParts();
    RwFrameDestroy(m_frame);
}

/* Places the root frame at position with rotation (ROTATE_ORDER_ZXY), then moves each clump to its
 * frame: an animated clump through its motion, the others through their root frame. */
void VehicleModel::Impl::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    RwMatrix *modelling = &m_frame->modelling;
    Matrix34 matrix(GetRotatedMatrix(Matrix34::Translation(*position), rotation, ROTATE_ORDER_ZXY));
    *modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(m_frame);
    for (int i = 0; i < m_partCount; i++) {
        Part &part = m_parts[i];
        if (part.clump) {
            if (part.control) {
                Matrix34 frameMatrix;
                const RwMatrix *ltm = RwFrameGetLTM(part.frame);
                RwMatrixToMotionMatrix(&frameMatrix, ltm);
                stMtnSetMatrix(part.control, &frameMatrix);
            } else {
                RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(part.clump->object.parent));
                root->modelling = *RwFrameGetLTM(part.frame);
                RwFrameUpdateObjects(root);
            }
        }
    }
}

/* Advances the motions at the speed of the owner's character (the global speed once it is gone),
 * follows each motion's next motion when it ends, handles the motion events, and copies the source
 * parameters when they are set. A live character's m_frameTime must not be null; the next motion
 * must be valid for SetMotion. */
void VehicleModel::Impl::Update(float dt) {
    boost::shared_ptr<CharInfo> info = m_owner->GetDriver().lock();
    float speed;
    if (info) {
        speed = info->GetFrameTime()->scale;
    } else {
        speed = g_gameState.frameTime.character.scale;
    }
    for (int i = 0; i < m_partCount; i++) {
        Part &part = m_parts[i];
        if (part.control) {
            stMtnRequestFrameSpeed(part.control, 0, speed);
            stMtnUpdatePlayWork(part.control);
            if (part.motionBinding) {
                part.motionBinding->Update();
            }
            if (stMtnControlWorkFlag(part.control, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
                SetMotion(part.nextMotion, 0.0f);
            }
            HandleEvents(part.control);
        } else if (part.clump) {
            RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(part.clump->object.parent));
            root->modelling = *RwFrameGetLTM(part.frame);
            RwFrameUpdateObjects(root);
        }
        if (part.clump) {
            UpdateClumpUVAnim(part.clump, dt, -1.0f);
        }
    }
    UpdateFrames();
    SendMotionCommand();
    if (m_sourceMaterialParam) {
        m_materialParam = *m_sourceMaterialParam;
    }
}

/* Starts motion on every animated clump, blending over blend frames when it is positive; when
 * motion is already the current motion, restarts it from its first frame instead. motion indexes
 * each animated clump's motion table unchecked: it must be nonnegative and below every animated
 * clump's motion count. */
void VehicleModel::Impl::SetMotion(int motion, float blend) {
    m_blend = blend;
    if (m_motion != motion) {
        m_motion = motion;
        for (int i = 0; i < m_partCount; i++) {
            Part &part = m_parts[i];
            if (part.control) {
                if (m_blend > 0.0f) {
                    stMtnPrepareBlendWithTarget(part.control, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
                    stMtnRequestBlendFrame(part.control, 0, m_blend);
                }
                stMtnRequestSingleMotion(part.control, part.motions[m_motion].id);
                stMtnControlWorkFlag(part.control, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
                part.nextMotion = part.motions[m_motion].next;
            }
        }
    } else {
        for (int i = 0; i < m_partCount; i++) {
            Part &part = m_parts[i];
            if (part.control) {
                MotionRange range;
                if (MotionGetRange(&range, part.motions[m_motion].id) != 0) {
                    stMtnRequestCurrentFrame(part.control, 0, range.startFrame);
                }
            }
        }
    }
}

Matrix34 *VehicleModel::Impl::GetFrameMatrix(int index) {
    return &m_frames[index].matrix;
}

/* Reads part 0 unchecked: the descriptor must have at least one part. */
float VehicleModel::Impl::GetFrame() const {
    if (m_parts[0].control) {
        MotionRange range;
        stMtnGetRange(m_parts[0].control, 0, &range);
        return range.currentFrame;
    }
    return 0.0f;
}

void VehicleModel::Impl::Hide() {
    if (!m_flags.Test(FLAG_HIDDEN)) {
        for (int i = 0; i < m_partCount; i++) {
            if (m_parts[i].clump) {
                objRpClumpForAllAtomicsToHide(m_parts[i].clump);
            }
        }
        m_flags.Set(FLAG_HIDDEN);
    }
}

void VehicleModel::Impl::Show() {
    if (m_flags.Test(FLAG_HIDDEN)) {
        for (int i = 0; i < m_partCount; i++) {
            if (m_parts[i].clump) {
                objRpClumpForAllAtomicsToRender(m_parts[i].clump);
            }
        }
        m_flags.Reset(FLAG_HIDDEN);
    }
}

/* Reads part 0 unchecked: the descriptor must have at least one part. */
bool VehicleModel::Impl::IsMotionFinished() {
    if (m_parts[0].control &&
        stMtnControlWorkFlag(m_parts[0].control, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        return true;
    }
    return false;
}

void VehicleModel::Impl::SetMaterialParam(const MaterialParam *parameters) {
    m_sourceMaterialParam = parameters;
    if (!m_sourceMaterialParam) {
        m_materialParam.SetAlphaFactor(1.0f);
    }
}

/* While the vehicle is driven, sends the driver a command with the current motion's entry when the
 * motion has changed since the last command; otherwise forgets the last motion, so that the next
 * time the entry is sent again. The entry is m_commands[m_motion]; the table must have one for
 * every motion played. */
void VehicleModel::Impl::SendMotionCommand() {
    if (m_commands) {
        boost::shared_ptr<CharInfo> info = m_owner->GetDriver().lock();
        if (info && m_owner->m_vehicleFlags.Test(Vehicle::TVehicleBase::FLAG_DRIVEN)) {
            if (m_commandMotion != m_motion) {
                m_commandMotion = m_motion;
                ExternalMotion motion = m_commands[m_commandMotion];
                if (motion.body >= 0) {
                    motion.body += m_resourceOffset;
                }
                if (motion.leftHand >= 0) {
                    motion.leftHand += m_resourceOffset;
                }
                if (motion.rightHand >= 0) {
                    motion.rightHand += m_resourceOffset;
                }
                info->ReceiveCommand(new Player::SetExternalMotionCommand(motion, m_blend, 4));
            }
        } else {
            m_commandMotion = -1;
        }
    }
}

/* Handles the events of control's motion. MOTION_EVENT_DISPLAY_FRAME and
 * MOTION_EVENT_DISPLAY_WINDOW request the sound of the table entry that the payload selects, the
 * first one at the owner's position, the second one without a position. The first one also requests
 * the entry's vibration preset when it has one and the owner's character is still alive. Every
 * event is then passed to the callback when it is set. For those two events the payload must point
 * at a readable int from 0 to 5 (the table has six entries; unchecked). The callback gets the event
 * on this function's stack and the payload as the motion data lends it, both valid only during the
 * call. */
void VehicleModel::Impl::HandleEvents(_stMtnPlayWork *control) {
    unsigned short eventId;
    void *payload;
    // MOTION_EVENT_DISPLAY_FRAME uses the vehicle (m_owner) for position. For
    // MOTION_EVENT_DISPLAY_WINDOW the sound manager uses this model as the key to find an
    // existing sound on later requests.
    // Matching workaround: passing this directly changes 21 words in the loop and
    // prologue. Revisit if the original event handler is recovered.
    const void *const soundOwner = this;
    while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
        control = 0;
        switch (eventId) {
        case MOTION_EVENT_DISPLAY_FRAME: {
            const int *index = static_cast<const int *>(payload);
            if (s_eventFeedback[*index].soundId >= 0) {
                AudioManager::Instance()->Play(s_eventFeedback[*index].soundId,
                                               &m_owner->m_position, 0, SE_OPTION_POSITION);
            }
            if (s_eventFeedback[*index].vibrationKind != -1 && !m_owner->GetDriver().expired()) {
                Vibration::Start(s_eventFeedback[*index].vibrationKind,
                                 m_owner->GetDriver().lock()->GetUserID());
            }
            break;
        }
        case MOTION_EVENT_DISPLAY_WINDOW: {
            const int *index = static_cast<const int *>(payload);
            if (s_eventFeedback[*index].soundId >= 0) {
                AudioManager::Instance()->Play(s_eventFeedback[*index].soundId, 0, soundOwner,
                                               SE_OPTION_RENEW, 0, 5);
            }
            break;
        }
        }
        if (m_callback) {
            Vehicle::MotionEventArgs event(eventId, payload);
            m_callback(event);
        }
    }
}

/* Clones the clump of each part into the stage's world and attaches it to the frame of the
 * first clump with the part's frame id (the root frame when there is none), then creates its
 * motions. A part whose clump resource is missing keeps a null clump and frame. Unchecked: the
 * part array allocation, the resource and world managers, the world index of each clone (it
 * must name an existing world), and the first clump, which must exist when a part has a
 * nonnegative frame id. */
void VehicleModel::Impl::CreateParts(int resourceKey, const VehicleModelDesc *desc) {
    m_partCount = desc->partCount;
    m_parts.reset(new Part[m_partCount]);
    ResourceManager *resources = ResourceManager::Instance();
    LandManager *worlds = LandManager::Instance();
    for (int i = 0; i < m_partCount; i++) {
        const VehicleModelPartDesc &partDesc = desc->parts[i];
        Part &part = m_parts[i];
        RpClump *source =
            static_cast<RpClump *>(resources->GetData(resourceKey, partDesc.clumpResourceIndex));
        if (source) {
            part.clump = RpClumpClone(source);
            objClumpHierarchyAttach(part.clump);
            WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(part.clump));
            SetClumpWorld(worlds->GetWorld(worldIndex), part.clump);
            if (partDesc.parentNodeId >= 0) {
                part.frame = objClumpGetFrameFromNodeID(m_parts[0].clump, partDesc.parentNodeId);
            }
            if (!part.frame) {
                part.frame = m_frame;
            }
        }
        CreateMotions(resourceKey, &part, &partDesc);
    }
}

/* Destroys the clumps' motions and removes the clumps from their worlds and destroys them. */
void VehicleModel::Impl::DestroyParts() {
    for (int i = 0; i < m_partCount; i++) {
        Part &part = m_parts[i];
        if (part.motionBinding) {
            delete part.motionBinding;
        }
        if (part.control) {
            stMtnDestroyPlayWork(part.control);
        }
        part.motionBinding = 0;
        part.control = 0;
        if (part.clump) {
            RpWorld *world = RpClumpGetWorld(part.clump);
            if (world) {
                RpWorldRemoveClump(world, part.clump);
            }
            RpClumpDestroy(part.clump);
        }
    }
}

/* Resolves the part's motion ids and, when the part has bones, creates the motion control and
 * its motion binding for part's clump (which must then be set) and starts motion 0. The bone
 * resource must exist and the allocations must succeed (unchecked). */
void VehicleModel::Impl::CreateMotions(int resourceKey, Part *part,
                                       const VehicleModelPartDesc *partDesc) {
    part->motionCount = partDesc->motionCount;
    part->motions.reset(new Motion[part->motionCount]);
    if (part->motionCount > 0) {
        ResourceManager *resources = ResourceManager::Instance();
        for (int i = 0; i < part->motionCount; i++) {
            const VehicleModelMotionDesc &entry = partDesc->motions[i];
            if (entry.resourceIndex < 0) {
                part->motions[i].id = 0xFFFF;
            } else {
                part->motions[i].id =
                    entry.motionOffset + resources->GetMotionId(resourceKey, entry.resourceIndex);
            }
            part->motions[i].next = entry.nextMotion;
        }
        if (partDesc->boneResourceIndex >= 0) {
            part->control = stMtnCreatePlayWork(
                resources->GetBoneId(resourceKey, partDesc->boneResourceIndex), 1);
            part->motionBinding = new MotionBinding(part->clump, part->control);
        }
        m_motion = -1;
        SetMotion(0, 0.0f);
    }
}

/* Looks up the descriptor's node ids in the first clump, which must exist when there are
 * any. */
void VehicleModel::Impl::CreateFrames(const VehicleModelDesc *desc) {
    m_frameCount = desc->nodeCount;
    m_frames.reset(new Frame[m_frameCount]);
    if (m_frameCount > 0) {
        for (int i = 0; i < m_frameCount; i++) {
            m_frames[i].frame = objClumpGetFrameFromNodeID(m_parts[0].clump, desc->nodeIds[i]);
        }
    }
}

void VehicleModel::Impl::UpdateFrames() {
    for (int i = 0; i < m_frameCount; i++) {
        if (m_frames[i].frame) {
            m_frames[i].matrix = ToMatrix34(m_frames[i].frame);
        }
    }
}

VehicleModel::VehicleModel(Vehicle::TVehicleBase *owner, int resourceKey,
                           const VehicleModelDesc *desc)
    : m_impl(new Impl(owner, resourceKey, desc)) {}

VehicleModel::~VehicleModel() {}

void VehicleModel::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    m_impl->SetTransform(position, rotation);
}

void VehicleModel::Update(float dt) {
    m_impl->Update(dt);
}

void VehicleModel::SetMotion(int motion, float blend) {
    m_impl->SetMotion(motion, blend);
}

int VehicleModel::GetMotion() {
    return GetImpl()->m_motion;
}

Matrix34 *VehicleModel::GetFrameMatrix(int index) {
    return m_impl->GetFrameMatrix(index);
}

float VehicleModel::GetFrame() const {
    return m_impl->GetFrame();
}

void VehicleModel::SetMotionEventCallback(const Vehicle::MotionEventCallback &callback) {
    m_impl->m_callback = callback;
}

void VehicleModel::ClearMotionEventCallback() {
    m_impl->m_callback.Clear();
}

VehicleModel::Impl *VehicleModel::GetImpl() const {
    return m_impl.get();
}

void VehicleModel::Hide() {
    m_impl->Hide();
}

void VehicleModel::Show() {
    m_impl->Show();
}

bool VehicleModel::IsMotionFinished() {
    return m_impl->IsMotionFinished();
}

void VehicleModel::SetMaterialParam(const MaterialParam *parameters) {
    m_impl->SetMaterialParam(parameters);
}
