/* CircusPole (class name from RTTI; the gadget's descriptor is "CIRCUS_POLE"): a pole of the
 * circus stage. It shows the model CIRCUSPOLE.BIN, registers the clump of PR0302CIRCUSPOLETOP.DFF
 * under the name "CircusPole" and, through the callback it hands to a draw layer, renders that
 * clump at both ends of the pole when it is in view (behaviour inferred). The parameter "scale Y"
 * stretches the model. File name inferred from the class. Method names marked "(name inferred)"
 * are not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* ToRwV3d.h and FrameRotationAxes.h come first and TNumEdit.h before CharaColliBaseCharInfo.h: the
 * unit's .rodata has the zero templates of the first, the axes, the TNumEdit names and the
 * CharaColliBase names, in that order (alphabetical order would give another).
 * Matching workaround: ToRwV3d.h is included only for its zero templates (USA (GUPE8P)
 * 0x804BEA90). Revisit when the header from which the original has them is found. */
#include "Game/ToRwV3d.h"
#include "Game/FrameRotationAxes.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "rw/rpworld.h"
#include "Game/UnkRegistry_801DE414.h"
#include "Game/ResourceManager.h"
#include "Game/RpAtomicMCC.h"
#include "Game/Render.h"
#include "Game/UnkString_8004F888.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CircusPole : public Gadget {
  public:
    CircusPole(Task *parent, SetAdapter *owner);
    virtual ~CircusPole();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CIRCUSPOLE.BIN, PR0302CIRCUSPOLETOP.DFF and PR0302CIRCUSPOLETOP.DMA (name
     * inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads position, rotation and the y scale from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info, stretched by the y scale (name inferred). */
    void UpdateModelMatrix();
    /* The draw layer's callback: draws the top clump at both ends of the pole when it is in view
     * (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ float m_scaleY;
    /* 0x44 */ boost::shared_ptr<Render> m_layer;
    /* 0x4C */ RpClump *m_clump;
};
CHECK_SIZEOF(CircusPole, 0x50);

const char *CircusPole::s_name = "CircusPole";

CircusPole::CircusPole(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_CIRCUS_POLE, CharInfo::CATEGORY_GADGET, "CircusPole");
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CIRCUSPOLE.BIN");
    m_model->CreateModel(0, 0);

    /* SetClumpDMorphAnimation hands the .DMA resource to each atomic of the clump. The resource
     * loader returns the clump of the .DFF file as an opaque pointer (type inferred from its
     * uses). */
    RpDMorphAnimation *animation = static_cast<RpDMorphAnimation *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "PR0302CIRCUSPOLETOP.DMA"));

    m_clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "PR0302CIRCUSPOLETOP.DFF"));
    SetClumpDMorphAnimation(m_clump, animation);
    fn_801DE0EC(UnkRegistry_801DE414Singleton::Instance(), std::string("CircusPole"), m_clump);
    m_layer =
        CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq), "CircusPole");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&CircusPole::OnDraw, this, _1));
    UpdateModelMatrix();
}

CircusPole::~CircusPole() {
    fn_801DDFDC(UnkRegistry_801DE414Singleton::Instance(), std::string("CircusPole"));
}

void CircusPole::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
}

void CircusPole::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
}

void CircusPole::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_scaleY, sizeof(m_scaleY));
}

void CircusPole::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.Scale(1.0f, m_scaleY, 1.0f);
        m_model->SetMatrix(&matrix);
    }
}

void CircusPole::OnDraw(RednerDrawArgs &args) {
    RwSphere sphere;

    sphere.radius = 20.0f;
    sphere.center.x = m_charInfo->m_position.x;
    sphere.center.y = m_charInfo->m_position.y + 25.0f * m_scaleY;
    sphere.center.z = m_charInfo->m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);

        RotateY(frame, rwCOMBINEREPLACE, m_charInfo->m_rotation.y);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_clump);
    }

    sphere.center.x = m_charInfo->m_position.x;
    sphere.center.y = m_charInfo->m_position.y - 25.0f * m_scaleY - 10.0f;
    sphere.center.z = m_charInfo->m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);

        RotateY(frame, rwCOMBINEREPLACE, m_charInfo->m_rotation.y);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_clump);
    }
}

void CircusPole::Initialize() {
    RequestResource("CIRCUSPOLE.BIN", REQUEST_BIN);
    RequestResource("PR0302CIRCUSPOLETOP.DFF", REQUEST_FILE);
    RequestResource("PR0302CIRCUSPOLETOP.DMA", REQUEST_FILE);
}

void CircusPole::Finalize() {}

void CircusPole::Create(SetAdapter *owner) {
    new CircusPole(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "scale Y", 0, 0, 0, 1.0f, 0.1f, 1000.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_circusPoleGadgetTypeInfo = {
    "CIRCUS_POLE",
    CircusPole::Initialize,
    CircusPole::Finalize,
    CircusPole::Create,
    0,
    0,
    0xC87,
    1,
    0,
    10,
    s_paramInfo,
};
