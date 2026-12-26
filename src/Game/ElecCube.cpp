/* ElecCube (class name from RTTI): a gadget of the electric circuit area that shows the
 * ROLLBLOCK.BIN model scaled by its "Scale" parameter and keeps turning it towards new random
 * rotations. File name inferred from the class. Method names marked "(name inferred)" are not
 * original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SharedConstants.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_random.h"
#include "Game/TaskManager.h"
#include "layout_check.h"

class ElecCube : public Gadget {
  public:
    ElecCube(Task *parent, SetAdapter *owner);
    virtual ~ElecCube();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "ROLLBLOCK.BIN"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the cube under task root 11 (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and scale into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's translation and rotation, scaled (name inferred). */
    void UpdateModelMatrix();
    /* Moves the character info's rotation from m_rotationFrom towards m_rotationTo and picks a
     * new target when the turn is over (name inferred). */
    void UpdateRotation(float dt);
    /* Passes the "Scale" parameter to the model (name inferred). */
    void ApplyScale();
    /* Picks a random new target rotation near m_rotationFrom, turned further about one random axis
     * (name inferred). */
    void PickNextRotation();

    static const char *s_name;

    /* 0x30 */ float m_scale; /* the "Scale" parameter */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ float m_timer;               /* time into the current turn (inferred) */
    /* 0x44 */ UnkRotation3 m_rotationFrom; /* names inferred */
    /* 0x50 */ UnkRotation3 m_rotationTo;
    /* 0x5C */ u32 field_0x5C;
};
CHECK_SIZEOF(ElecCube, 0x60);

const char *ElecCube::s_name = "ElecCube";

ElecCube::ElecCube(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_scale, sizeof(m_scale));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET, "ElecCube");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "ROLLBLOCK.BIN");
    m_model->CreateModel(0, 0);
    CopyFromOwner(m_owner);
    m_model->EnableCollisionSetting("col", m_charInfo);
    ApplyScale();

    switch (fn_8040EA90(3)) {
    case 0:
        m_charInfo->m_rotateOrder = ROTATE_ORDER_XYZ;
        break;
    case 1:
        m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
        break;
    case 2:
        m_charInfo->m_rotateOrder = ROTATE_ORDER_ZXY;
        break;
    }

    m_timer = 0.0f;
    m_rotationFrom.x = fn_8040EC80(-lbl_805FAD38, lbl_805FAD38);
    m_rotationFrom.y = fn_8040EC80(-lbl_805FAD38, lbl_805FAD38);
    m_rotationFrom.z = fn_8040EC80(-lbl_805FAD38, lbl_805FAD38);

    PickNextRotation();
    UpdateModelMatrix();
}

ElecCube::~ElecCube() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void ElecCube::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }
    UpdateRotation(dt);
    UpdateModelMatrix();
}

void ElecCube::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model != 0) {
        m_model->UpdateMotion();
        ApplyScale();
        m_model->DrawDebug();
    }
}

void ElecCube::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_scale, sizeof(m_scale));
}

void ElecCube::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(m_charInfo->m_position);
        RotateMatrix(&matrix, &m_charInfo->m_rotation, m_charInfo->m_rotateOrder);
        matrix.Scale(m_scale, m_scale, m_scale);
        m_model->SetMatrix(&matrix);
    }
}

void ElecCube::UpdateRotation(float dt) {
    float t;

    m_timer += dt;
    if (m_timer < 0.3f) {
        t = 0.7f * (m_timer / 0.3f);
    } else {
        t = 0.3f * ((m_timer - 0.3f) / 1.2f) + 0.7f;
        if (t > 1.0f) {
            t = 1.0f;
        }
    }

    m_charInfo->m_rotation.x = InterpolateByRatio(m_rotationFrom.x, m_rotationTo.x, t, 1.0f - t);
    m_charInfo->m_rotation.y = InterpolateByRatio(m_rotationFrom.y, m_rotationTo.y, t, 1.0f - t);
    m_charInfo->m_rotation.z = InterpolateByRatio(m_rotationFrom.z, m_rotationTo.z, t, 1.0f - t);

    if (m_timer > 1.5f) {
        m_timer = 0.0f;
        m_rotationFrom.x = m_rotationTo.x;
        m_rotationFrom.y = m_rotationTo.y;
        m_rotationFrom.z = m_rotationTo.z;

        PickNextRotation();
    }
}

void ElecCube::Initialize() {
    RequestResource("ROLLBLOCK.BIN", REQUEST_BIN);
}

void ElecCube::Finalize() {}

void ElecCube::Create(SetAdapter *owner) {
    new ElecCube(TaskManager::Instance()->GetTaskRoot(11), owner);
}

/* Picks the next target rotation, for the constructor and UpdateRotation (name inferred). The
 * compiler expands it there; the North American Xbox release has it as a function of its own
 * (0x1FAE40). Its place here is inferred from the order of the file's nine float literals, which
 * starts with those of this function and the next one. */
void ElecCube::PickNextRotation() {
    m_rotationTo.x = fn_8040EC80(0.1f * -lbl_805FAD38, 0.1f * lbl_805FAD38);
    m_rotationTo.y = fn_8040EC80(0.1f * -lbl_805FAD38, 0.1f * lbl_805FAD38);
    m_rotationTo.z = fn_8040EC80(0.1f * -lbl_805FAD38, 0.1f * lbl_805FAD38);
    switch (fn_8040EA90(3)) {
    case 0:
        m_rotationTo.x += m_rotationTo.x < 0.0f ? 0.6f * -lbl_805FAD38 : 0.6f * lbl_805FAD38;
        break;
    case 1:
        m_rotationTo.y += m_rotationTo.y < 0.0f ? 0.6f * -lbl_805FAD38 : 0.6f * lbl_805FAD38;
        break;
    case 2:
        m_rotationTo.z += m_rotationTo.z < 0.0f ? 0.6f * -lbl_805FAD38 : 0.6f * lbl_805FAD38;
        break;
    }
    m_rotationTo.x += m_rotationFrom.x;
    m_rotationTo.y += m_rotationFrom.y;
    m_rotationTo.z += m_rotationFrom.z;
}

/* Matching workaround: an inferred function (name included); its two callers have it expanded in
 * every release, and none has a copy. That it is a function, here, shows in the place of its float
 * literals, in front of those of the functions above it. Revisit if a build with a copy turns
 * up. */
void ElecCube::ApplyScale() {
    m_model->SetCollisionSize(0, -2, 70.0f * m_scale, 1.0f, 1.0f);
}

static GadgetParamInfo lbl_805458F0[] = {
    {4, "Scale", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo g_elecCubeGadgetTypeInfo = {
    "ELEC_CUBE", ElecCube::Initialize, ElecCube::Finalize, ElecCube::Create, 0, 0, 0x7E2, 1, 0,
    10,          lbl_805458F0,
};
