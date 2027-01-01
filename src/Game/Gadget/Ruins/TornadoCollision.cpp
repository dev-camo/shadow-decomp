/* TornadoCollision (class name from RTTI): a task, derived from Task directly, that keeps a
 * collision sphere (gadget parameter "Radius") at the owner's position and offers every character
 * it touches to the tornado character infos. File name inferred from the class. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/Ruins/TornadoCharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Common/TaskManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

class TornadoCollision : public Task {
  public:
    TornadoCollision(Task *parent, SetAdapter *owner);
    virtual ~TornadoCollision();
    virtual void Update(float dt);

    /* Creates the task under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Offers charInfo to the character info of each tornado (ID_TORNADO) until one accepts it for
     * this task's com id (name inferred). */
    bool AddToTornado(boost::shared_ptr<CharInfo> charInfo);
    /* Offers the characters that the collision object touches to the tornado (name inferred). The
     * float is the time step that Update passes; the function does not use it. */
    void ProcessHits(float dt);

    static const char *s_name;

    /* 0x28 */ SetAdapter *m_owner;
    /* 0x2C */ boost::shared_ptr<CharaColliBase> m_target;
    /* 0x34 */ float m_radius; /* the gadget parameter "Radius" */
    /* 0x38 */ Vector3 m_position;
    /* 0x44 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF_GC(TornadoCollision, 0x48);
CHECK_SIZEOF_PS2(TornadoCollision, 0x60);

const char *TornadoCollision::s_name = "TornadoCollision";

TornadoCollision::TornadoCollision(Task *parent, SetAdapter *owner) : Task(parent) {
    m_name = s_name;
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
        m_owner->GetPosition(&m_position);
        m_owner->GetParams(&m_radius, sizeof(m_radius));
        m_owner->GetComId(&m_comId);
        m_target = CharaColliManagerSingleton::Instance()->CreateSphere(
            m_position, m_radius, 0x40100, CULLING_GROUP_TRIGGER, 0, g_noOwner, g_zeroVector);
    }
}

TornadoCollision::~TornadoCollision() {
    if (m_owner) {
        m_owner->DetachTask();
        m_owner = 0;
    }
}

void TornadoCollision::Initialize() {}

void TornadoCollision::Finalize() {}

void TornadoCollision::Create(SetAdapter *owner) {
    new TornadoCollision(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void TornadoCollision::Update(float dt) {
    if (m_owner) {
        /* Reads the settings from the owner again when its record has changed (as in
         * TestNakazawa::Update; SetAdapter::IsEditing always returns false in this build). */
        if (m_owner->IsEditing() && m_owner->IsChanged()) {
            m_owner->GetPosition(&m_position);
            m_owner->GetParams(&m_radius, sizeof(m_radius));
            m_owner->GetComId(&m_comId);
            if (m_target) {
                m_target->SetPosition(m_position);
                m_target->SetSize(m_radius, 0.0f, 0.0f, -2);
            }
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
    }
    ProcessHits(dt);
}

void TornadoCollision::ProcessHits(float) {
    if (m_target) {
        CollisionResultList *hits = m_target->GetHits();

        if (hits) {
            for (CollisionResultIterator iterator(hits->Begin()); iterator != hits->End();
                 iterator++) {
                boost::shared_ptr<CharInfo> charInfo = CharaColliManagerSingleton::Instance()
                                                           ->GetOwner((*iterator)->GetTarget())
                                                           .lock();

                if (charInfo) {
                    /* Only players and NPCs are offered, not their options (these have other ids),
                     * and not while the status bit ChaosControl is set. */
                    if (charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER ||
                        charInfo->GetCategory() == CharInfo::CATEGORY_NPC) {
                        if (charInfo->GetId() == CharInfo::ID_PLAYER) {
                            /* The original checks the id a second time before casting to
                             * Player::Player (emitting two consecutive bne instructions on cr0,
                             * skipping AddToTornado on the first and jumping straight to it on the
                             * second). */
                            if (charInfo->GetId() == CharInfo::ID_PLAYER) {
                                boost::shared_ptr<Player::Player> player =
                                    boost::static_pointer_cast<Player::Player>(charInfo);

                                if (player->m_status.Test(Player::PlayerStatus::ChaosControl)) {
                                    continue;
                                }
                            }
                            AddToTornado(charInfo);
                        }
                    }
                }
            }
        }
    }
}

bool TornadoCollision::AddToTornado(boost::shared_ptr<CharInfo> charInfo) {
    CharInfoNode *node = CharInfoTableSingleton::Instance()->Find(CharInfo::ID_TORNADO);

    while (node) {
        boost::shared_ptr<TornadoCharInfo> tornadoInfo =
            boost::static_pointer_cast<TornadoCharInfo>(node->charInfo.lock());

        if (tornadoInfo) {
            if (tornadoInfo->AttachTarget(m_comId, charInfo)) {
                return true;
            }
        }
        node = node->next;
    }
    return false;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "Radius", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_tornadoCollisionGadgetTypeInfo = {
    "TORNADO_COLLI",
    TornadoCollision::Initialize,
    TornadoCollision::Finalize,
    TornadoCollision::Create,
    0,
    0,
    0x835,
    1,
    0,
    20,
    s_paramInfo,
};
