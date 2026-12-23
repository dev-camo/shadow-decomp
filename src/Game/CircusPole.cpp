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
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80037A80.h"
#include "Game/Render.h"
#include "Game/UnkString_8004F888.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CircusPole : public Gadget {
  public:
    CircusPole(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~CircusPole();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* Creates the gadget under task layer 11 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* Reads position, rotation and the y scale from the owner (name inferred). */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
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

CircusPole::CircusPole(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CB88(0x42, 4, "CircusPole");
    ReadOwner(owner);
    m_model = fn_8015F800(RESOURCE_STAGE_GADGET, "CIRCUSPOLE.BIN");
    m_model->fn_80162A68(0, 0);

    /* fn_80037A80 hands the .DMA resource to each atomic of the clump. The resource loader returns
     * the clump of the .DFF file as an opaque pointer (type inferred from its uses). */
    void *dmaResource = UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_STAGE_GADGET,
                                                                         "PR0302CIRCUSPOLETOP.DMA");

    m_clump = static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(
        RESOURCE_STAGE_GADGET, "PR0302CIRCUSPOLETOP.DFF"));
    fn_80037A80(m_clump, dmaResource);
    fn_801DE0EC(UnkRegistry_801DE414Singleton::Instance(), std::string("CircusPole"), m_clump);
    m_layer = fn_8004DFB0(UnkLayerManager_80046178::Instance()->GetLevel(2), "CircusPole");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&CircusPole::OnDraw, this, _1));
    UpdateModelMatrix();
}

CircusPole::~CircusPole() {
    fn_801DDFDC(UnkRegistry_801DE414Singleton::Instance(), std::string("CircusPole"));
}

void CircusPole::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->fn_80162FB0(dt);
    }
}

void CircusPole::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
}

void CircusPole::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9DBC(owner, &m_scaleY, sizeof(m_scaleY));
}

void CircusPole::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.Scale(1.0f, m_scaleY, 1.0f);
        m_model->fn_801633DC(&matrix);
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

        fn_800E9CEC(frame, rwCOMBINEREPLACE, m_charInfo->m_rotation.y);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_clump);
    }

    sphere.center.x = m_charInfo->m_position.x;
    sphere.center.y = m_charInfo->m_position.y - 25.0f * m_scaleY - 10.0f;
    sphere.center.z = m_charInfo->m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);

        fn_800E9CEC(frame, rwCOMBINEREPLACE, m_charInfo->m_rotation.y);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_clump);
    }
}

extern "C" void fn_801307D8(void) {
    fn_8006B474("CIRCUSPOLE.BIN", 1);
    fn_8006B474("PR0302CIRCUSPOLETOP.DFF", 0);
    fn_8006B474("PR0302CIRCUSPOLETOP.DMA", 0);
}

extern "C" void fn_801307D4(void) {}

void CircusPole::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new CircusPole(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "scale Y", 0, 0, 0, 1.0f, 0.1f, 1000.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_80528804 = {
    "CIRCUS_POLE", fn_801307D8, fn_801307D4, CircusPole::Create, 0, 0, 0xC87, 1, 0, 10, s_paramInfo,
};
