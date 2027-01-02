/* TestNakazawa (class name from RTTI): a test task (by its class name), derived from Task directly,
 * that registers with an owner and probes the world below its character info. File name inferred
 * from the class. Method names marked "(name inferred)" are not original. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

class TestNakazawa : public Task {
  public:
    TestNakazawa(Task *parent, SetAdapter *owner);
    virtual ~TestNakazawa();
    virtual void Update(float dt);

    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the task under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    static const char *s_name;

    /* 0x28 */ SetAdapter *m_owner;
    /* 0x2C */ CharInfo *m_charInfo;
    /* 0x30 */ u32 field_0x30;
    /* 0x34 */ u32 field_0x34;
    /* 0x38 */ u32 field_0x38;
    /* 0x3C */ u32 field_0x3C;
};
CHECK_SIZEOF(TestNakazawa, 0x40);

const char *TestNakazawa::s_name = "TestNakazawa";

TestNakazawa::TestNakazawa(Task *parent, SetAdapter *owner) : Task(parent) {
    m_name = s_name;
    m_owner = owner;
    m_owner->AttachTask(this);
    m_charInfo = new CharInfo(CharInfo::ID_SPRING);
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
}

TestNakazawa::~TestNakazawa() {
    if (m_charInfo) {
        delete m_charInfo;
        m_charInfo = 0;
    }
    m_owner->DetachTask();
}

void TestNakazawa::Update(float dt) {
    /* Copies the owner's position and rotation again when its record has changed.
     * SetAdapter::IsEditing always returns false in this build, so this never runs. */
    if (m_owner->IsEditing() && m_owner->IsChanged()) {
        m_owner->GetPosition(&m_charInfo->m_position);
        m_owner->GetRotation(&m_charInfo->m_rotation);
        m_owner->ClearChanged();
    }

    /* The same two tests as in Gadget::IsFinished. */
    if (m_owner->MustFinish()) {
        Finish();
        return;
    }
    if (m_owner->IsOutOfRange()) {
        Finish();
        return;
    }

    /* Probes 1000 units straight down from the character info for objects whose weak pointer is
     * still alive. The hit point copied out of the first such object is not used. */
    Vector3 start = m_charInfo->m_position;
    Vector3 end = start;
    end.y -= 1000.0f;
    Vector3 lineEnd = start;

    Line probe(start, end);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &probe, COLLISION_QUERY_LAND, CULLING_GROUP_ALL, 0, 0);
    if (hits) {
        CollisionResultIterator iterator(hits->Begin());

        while (iterator != hits->End()) {
            CollisionResult *result = *iterator;

            if (result) {
                boost::shared_ptr<CharaColliBase> target = result->GetTarget().lock();

                if (target) {
                    CollisionDetail *detail = result->GetDetail();
                    Vector3 hitPoint = detail->GetPoint();
                    break;
                }
            }
            ++iterator;
        }
    }
    delete hits;

    /* The debug line runs from the position to a copy of it, so it has no length. */
    DrawDebugLine(Line(start, lineEnd), g_defaultDebugColor);
}

void TestNakazawa::Initialize() {}

void TestNakazawa::Finalize() {}

void TestNakazawa::Create(SetAdapter *owner) {
    new TestNakazawa(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_testNakazawaGadgetTypeInfo = {
    "TESTNAKAZAWA",
    TestNakazawa::Initialize,
    TestNakazawa::Finalize,
    TestNakazawa::Create,
    0,
    0,
    0x2587,
    1,
    0,
    10,
    0,
};
