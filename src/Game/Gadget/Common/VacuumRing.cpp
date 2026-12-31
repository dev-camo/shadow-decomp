/* VacuumRing.cpp (file name from the RTTI name "@unnamed@VacuumRing_cpp@::Ring"): the ring pulled
 * in by a vacuum weapon or magnet barrier (Ring, a VacuumObject that draws the ring's clump).
 * Method names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Common/VacuumObject.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/System/Render.h"
#include "Game/System/CLIGHT.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/Common/VacuumRing.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "layout_check.h"

namespace {

/* The ring pulled in by a vacuum weapon or magnet barrier (class name from RTTI). It draws the
 * clump of RING.DFF through a draw layer of its own. */
class Ring : public VacuumObject {
  public:
    /* Takes the clump of RING.DFF, which must already be loaded: OnDraw uses it without a null
     * test. */
    Ring(VacuumCommand *command, bool givesScore);
    virtual ~Ring();
    /* Called by VacuumObjectTask when the ring reaches its target: when the collector's character
     * info is still alive, gives it one ring (SendGetItemCommand), plays the sound of
     * AudioManager::PlayRing and, when m_givesScore is set, passes it to AddScore with SCORE_RING
     * (behaviour from its body). */
    virtual void OnArrived();

    /* The draw layer's callback: draws the clump at the ring's position, turned by its rotation
     * about the y axis, when it is in view (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    /* 0x08 */ boost::shared_ptr<Render> m_layer;
    /* 0x10 */ RpClump *m_clump;
    /* Whether the ring gives the collector points besides the ring (name inferred). */
    /* 0x14 */ bool m_givesScore;
};
CHECK_SIZEOF(Ring, 0x18);

/* Creates a Ring for command at position and rotation, and the VacuumObjectTask that keeps it
 * (name inferred, behaviour from its body). */
void CreateRing(VacuumCommand *command, const Vector3 *position, const Angle3 *rotation,
                bool givesScore) {
    boost::shared_ptr<VacuumObject> object =
        boost::shared_ptr<VacuumObject>(new Ring(command, givesScore));
    object->SetPosition(position);
    object->SetRotation(rotation);
    new VacuumObjectTask(object);
}

Ring::Ring(VacuumCommand *command, bool givesScore) : VacuumObject(KIND_ABSORB_UNTRACKED, command) {
    m_clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, CommonGadgetFile::RING_DFF));
    m_layer =
        CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq), "VacuumRing");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Ring::OnDraw, this, _1));
    m_givesScore = givesScore;
}

Ring::~Ring() {}

void Ring::OnArrived() {
    boost::shared_ptr<CharInfo> collector = GetOwner().lock();
    if (collector) {
        SendGetItemCommand(collector, ITEM_RING, 1, false);
        AudioManager::Instance()->PlayRing();
        if (m_givesScore) {
            AddScore(collector, SCORE_RING);
        }
    }
}

void Ring::OnDraw(RednerDrawArgs &args) {
    CLIGHT::Instance()->SetCurrentNum(5);
    CLIGHT::Instance()->SetLightCurrent();

    Vector3 position = GetPosition();
    float angle = GetRotation().y;
    RwSphere sphere;

    sphere.radius = 5.0f;
    sphere.center.x = position.x;
    sphere.center.y = position.y;
    sphere.center.z = position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);

        RotateY(frame, rwCOMBINEREPLACE, angle);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_clump);
    }

    CLIGHT::Instance()->SetLightDefault();
}

} // namespace

/* The callers pass a VacuumCommand, so the downcast is unchecked. */
void CreateVacuumRing(CharCommand *command, const Vector3 *position, const Angle3 *rotation,
                      bool givesScore) {
    CreateRing(static_cast<VacuumCommand *>(command), position, rotation, givesScore);
}
