/* VacuumRing.cpp (file name from the RTTI name "@unnamed@VacuumRing_cpp@::Ring"): the ring that a
 * vacuum weapon pulls in when it collects a ring (Ring, a VacuumObject that draws the ring's
 * clump). Method names marked "(name inferred)" are not original. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/VacuumObject.h"
#include "Game/CharInfo.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetCharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/Render.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80238A78.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "layout_check.h"

namespace {

/* The ring that a vacuum weapon pulls in (class name from RTTI). It draws the clump of resource
 * 0x7C through a draw layer of its own. */
class Ring : public VacuumObject {
  public:
    /* Takes the clump of resource 0x7C, which must already be loaded: OnDraw uses it without a
     * null test. */
    Ring(VacuumCommand *command, bool flag);
    virtual ~Ring();
    /* Called by VacuumObjectTask when the ring has reached the weapon: when the collector's
     * character info is still alive, passes it to fn_8015F6EC with 0, 1 and 0, plays the sound of
     * fn_801D5300 and, when field_0x14 is set, passes it to fn_8020642C with 0 (behaviour from
     * its body). */
    virtual void fn_80238180();

    /* The draw layer's callback: draws the clump at the ring's position, turned by its rotation
     * about the y axis, when it is in view (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    /* 0x08 */ boost::shared_ptr<Render> m_layer;
    /* 0x10 */ RpClump *m_clump;
    /* Passed by fn_80238A78's caller; fn_80238180 passes the collector to fn_8020642C when it is
     * set (meaning inferred). */
    /* 0x14 */ bool field_0x14;
};
CHECK_SIZEOF(Ring, 0x18);

/* Creates a Ring for command at position and rotation, and the VacuumObjectTask that keeps it
 * (name inferred, behaviour from its body). */
void CreateRing(VacuumCommand *command, const Vector3 *position, const UnkRotation3 *rotation,
                bool flag) {
    boost::shared_ptr<VacuumObject> object =
        boost::shared_ptr<VacuumObject>(new Ring(command, flag));
    object->fn_802382E0(position);
    object->fn_80238268(rotation);
    new VacuumObjectTask(object);
}

Ring::Ring(VacuumCommand *command, bool flag) : VacuumObject(0, command) {
    m_clump = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_COMMON_GADGET, 0x7C));
    m_layer = fn_8004DFB0(UnkLayerManager_80046178::Instance()->GetLevel(2), "VacuumRing");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Ring::OnDraw, this, _1));
    field_0x14 = flag;
}

Ring::~Ring() {}

void Ring::fn_80238180() {
    boost::shared_ptr<CharInfo> collector = fn_80238058().lock();
    if (collector) {
        fn_8015F6EC(collector, 0, 1, 0);
        fn_801D5300(UnkSoundManagerSingleton_80053164::Instance());
        if (field_0x14) {
            fn_8020642C(collector, 0);
        }
    }
}

void Ring::OnDraw(RednerDrawArgs &args) {
    UnkRenderManagerSingleton_800289B0::Instance()->SelectEntry(5);
    UnkRenderManagerSingleton_800289B0::Instance()->ApplySelectedEntry();

    Vector3 position = fn_802382B0();
    float angle = fn_80238248().y;
    RwSphere sphere;

    sphere.radius = 5.0f;
    sphere.center.x = position.x;
    sphere.center.y = position.y;
    sphere.center.z = position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);

        fn_800E9CEC(frame, rwCOMBINEREPLACE, angle);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_clump);
    }

    UnkRenderManagerSingleton_800289B0::Instance()->RestoreDefaultEntry();
}

} // namespace

/* The callers pass the command of a VacuumCommand (id 0x14), so the downcast is unchecked. */
extern "C" void fn_80238A78(CharCommand *command, const Vector3 *position,
                            const UnkRotation3 *rotation, bool arg3) {
    CreateRing(static_cast<VacuumCommand *>(command), position, rotation, arg3);
}
