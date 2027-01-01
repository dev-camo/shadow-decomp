/* GravitySignBoard (class name from RTTI): a signboard that shows the model GRAVITYSIGNBOARD.BIN
 * turned to the stage's current gravity direction and, when that direction changes, turns it to
 * the new one over half a second (behaviour inferred). It plays a sound while it exists. File name
 * inferred from the class. Method names marked "(name inferred)" are not original. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Common/Gravity.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;

class GravitySignBoard : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody and ReadOwner). */
    enum State { STATE_IDLE = 0, STATE_TURNING = 1 };

    /* m_flags bits (name inferred from UpdateBody). */
    enum Flag {
        /* Set when GetStageGravityDirection differs from m_gravityIndex; the turn that starts in
         * the same update clears it. */
        FLAG_GRAVITY_CHANGED = 0
    };

    GravitySignBoard(Task *parent, SetAdapter *owner);
    virtual ~GravitySignBoard();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Calls CreateStageGravityState and requests GRAVITYSIGNBOARD.BIN (name inferred). */
    static void Initialize();
    /* Calls DestroyStageGravityState (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info, stops any turn in progress
     * (STATE_IDLE), notes the current gravity direction and sets the turn to it (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Takes the owner's rotation, applies the turn after it, stores the angles of the product in
     * the character info and places the model at the character info's position with that
     * rotation (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The names of the members below are inferred. */
    /* 0x40 */ State m_state;
    /* 0x44 */ BitSet32 m_flags;   /* Flag bits */
    /* 0x48 */ s32 m_gravityIndex; /* the gravity direction that the model is turned to */
    /* 0x4C */ AudioLoopHandle m_sound;
    /* 0x68 */ float m_timer;       /* seconds into the current turn */
    /* 0x6C */ Matrix34 m_turn;     /* turn from g_defaultGravityDirection shown by the model */
    /* 0x9C */ Matrix34 m_turnFrom; /* the turn when the current turn started */
    /* 0xCC */ Matrix34 m_turnTo;   /* the turn to the new gravity direction */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment (0x150 bytes in the PS2
 * release (SLUS-21261), allocation at 0x5256D8). */
CHECK_SIZEOF_GC(GravitySignBoard, 0x100);
CHECK_SIZEOF_PS2(GravitySignBoard, 0x150);

const char *GravitySignBoard::s_name = "GravitySignBoard";

/* Builds the matrix that turns g_defaultGravityDirection onto direction: the identity when they
 * are near-equal, otherwise AxisAngleToMatrix about their unnormalized cross product by
 * AngleBetween (for -y the cross product is zero, so AxisAngleToMatrix returns -I, reflecting
 * through the origin rather than rotating by 180 degrees; behaviour inferred; name inferred). */
static void BuildTurnMatrix(Matrix34 *matrix, const Vector3 *direction) {
    if (!IsNearEqual(*direction, g_defaultGravityDirection)) {
        Vector3 axis = Cross(g_defaultGravityDirection, *direction);
        *matrix = AxisAngleToMatrix(axis, AngleBetween(&g_defaultGravityDirection, direction));
    } else {
        *matrix = g_identityMatrix;
    }
}

GravitySignBoard::GravitySignBoard(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_flags(0), m_timer(0.0f) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_GRAVITY_SIGN_BOARD, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GRAVITYSIGNBOARD.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    UpdateModelMatrix();
    m_sound = PlayLoopAt(SE_Z7071_PANEL, &m_charInfo->m_position, this);
}

GravitySignBoard::~GravitySignBoard() {
    m_sound.Stop();
}

void GravitySignBoard::Initialize() {
    CreateStageGravityState();
    RequestResource("GRAVITYSIGNBOARD.BIN", REQUEST_BIN);
}

void GravitySignBoard::Finalize() {
    DestroyStageGravityState();
}

void GravitySignBoard::Create(SetAdapter *owner) {
    new GravitySignBoard(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void GravitySignBoard::UpdateBody(float dt) {
    if (m_gravityIndex != GetStageGravityDirection()) {
        m_flags.Set(FLAG_GRAVITY_CHANGED);
    }

    /* The gravity direction changed: start turning from the current turn to the new direction. */
    if (m_flags.Test(FLAG_GRAVITY_CHANGED)) {
        m_turnFrom = m_turn;
        m_gravityIndex = GetStageGravityDirection();
        BuildTurnMatrix(&m_turnTo, Gravity::Utility::GetVector(m_gravityIndex));
        m_timer = 0.0f;
        m_state = STATE_TURNING;
        m_flags.Reset(FLAG_GRAVITY_CHANGED);
    }

    switch (m_state) {
    case STATE_TURNING:
        m_timer += dt;
        if (m_timer >= 0.5f) {
            BuildTurnMatrix(&m_turn, Gravity::Utility::GetVector(m_gravityIndex));
            m_state = STATE_IDLE;
        } else {
            m_turn = SlerpMatrix(&m_turnFrom, &m_turnTo, m_timer / 0.5f);
        }
        UpdateModelMatrix();
        break;
    }

    m_model->Update(dt);
}

void GravitySignBoard::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    /* Draws a debug line from the character info's position to position - 50 * the current
     * gravity direction vector. */

    Vector3 direction = *Gravity::Utility::GetVector(m_gravityIndex);
    direction *= -50.0f;
    Line segment(m_charInfo->m_position, m_charInfo->m_position + direction);

    DrawDebugLine(segment, 1.0f, ColorARGB(0xC0, 0xFF, 0xFF, 0));
}

void GravitySignBoard::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = STATE_IDLE;
    m_gravityIndex = GetStageGravityDirection();
    BuildTurnMatrix(&m_turn, Gravity::Utility::GetVector(m_gravityIndex));
}

void GravitySignBoard::UpdateModelMatrix() {
    Matrix34 rotation;
    Matrix34 placed;

    rotation = g_identityMatrix;
    m_owner->GetRotation(&m_charInfo->m_rotation);
    rotation.RotateY(m_charInfo->m_rotation.y);
    rotation.RotateX(m_charInfo->m_rotation.x);
    rotation.RotateZ(m_charInfo->m_rotation.z);
    rotation = m_turn * rotation;
    GetRotZXY(&m_charInfo->m_rotation, &rotation);

    placed = g_identityMatrix;
    placed.Translate(m_charInfo->m_position);
    placed = placed * rotation;
    m_model->SetMatrix(&placed);
}

GadgetTypeInfo g_gravitySignBoardGadgetTypeInfo = {
    "GravitySignBoard",
    GravitySignBoard::Initialize,
    GravitySignBoard::Finalize,
    GravitySignBoard::Create,
    0,
    0,
    0x14B7,
    1,
    0,
    10,
    0,
};
