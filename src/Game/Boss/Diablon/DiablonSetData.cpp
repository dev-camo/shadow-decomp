/* The gadget that places the Diablon boss (descriptor name "Diablon"). Its task, the unnamed class
 * DiablonSet (class name from RTTI), waits until the boss resource file and Diablon's effect
 * launcher are ready, then creates the boss character and, when no character 13 exists, a BossSonic
 * NPC, which it stores in the boss's m_partner (not m_target at 0x70) and lets appear. The
 * descriptor's first hook registers "enemy/boss/diablon.one" under key RESOURCE_BOSS, takes a
 * reference to that launcher (LoadEffectLauncher creates it only when its entry is empty) and adds
 * a reference to CharacterResourceManager::KIND_SONIC. The second hook releases the resource key
 * and both references; the launcher stays live while other references remain (behaviour inferred).
 * The file name comes from the RTTI name "@unnamed@DiablonSetData_cpp@::DiablonSet". This file also
 * keeps the weak copies of the boost::weak_ptr<Boss::Diablon::Diablon> and
 * boost::shared_ptr<Boss::Diablon::Diablon> members it uses. Method names marked "(name inferred)"
 * are not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/BossSonic/BossSonic.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonController.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Player/Npc/NpcCommand.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/System/Task.h"
#include "Game/Set/SetAdapter.h"
#include "Game/GameState/GameState.h"
#include "Game/System/InitManager.h"
#include "Game/Player/PlayerResourceManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The gadget type's name, which the boss character also gets (name inferred). The descriptor
 * copies it in a static initializer. */
const char *g_diablonName = "Diablon";

namespace {

class DiablonSet : public Gadget {
  public:
    DiablonSet(Task *parent, SetAdapter *owner);
    virtual ~DiablonSet();
    /* In state 0, once IsResourceReady is true, creates the boss, then the BossSonic NPC when
     * it is needed, and moves to state 1, which does nothing. */
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* GadgetTypeInfo hooks (Initialize, Finalize and Create names inferred; fn_802D8BAC is the
     * empty function that this descriptor has in field_0x10, like those of the other bosses). */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static void fn_802D8BAC();
    /* True when ResourceManager::GetLoadState reports LOAD_FINISHED for RESOURCE_BOSS, which it
     * asks twice, and Diablon's effect launcher has its file data (name inferred). */
    static bool IsResourceReady();

    /* When the boss still exists, marks its Controller and Executer tasks finished (each only
     * when it is set) and forgets the boss (name inferred). */
    void FinishDiablon();
    /* When no boss exists yet, creates one under this task with resource key RESOURCE_BOSS and the
     * parameter table of the stage, names it, keeps it in m_diablon and, when the gadget has an
     * owner, gives it the owner's position and rotation. The factory's result is used without a
     * check (name inferred). */
    void CreateDiablon();
    /* When no character 13 exists, creates a BossSonic NPC for the boss, makes it the boss's
     * m_partner and lets it appear with a ShowCommand. The boss and the new NPC are dereferenced
     * without a check, so both must exist; the command is sent even when its allocation fails (name
     * inferred). */
    void CreateBossSonic();

    /* 0x30 */ s32 m_state;
    /* 0x34 */ boost::weak_ptr<Boss::Diablon::Diablon> m_diablon;
    /* Never accessed by this file; the factory allocates 0x40 bytes. */
    /* 0x3C */ u8 field_0x3C[0x40 - 0x3C];
};
CHECK_SIZEOF(DiablonSet, 0x40);

} // namespace

/* The registration request is freed again at once, so the task holds no record afterwards. */
DiablonSet::DiablonSet(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = "DiablonSet";
    m_state = 0;
    InitManagerSingleton::Instance()->Register(this, InitManager::KIND_0, "Diablon");
    InitManagerSingleton::Instance()->Unregister(this);
}

/* Releases the owner without clearing m_owner, so Gadget's destructor releases it again. */
DiablonSet::~DiablonSet() {
    if (m_owner) {
        m_owner->DetachTask();
    }
    FinishDiablon();
}

void DiablonSet::UpdateBody(float) {
    switch (m_state) {
    case 0:
        if (IsResourceReady()) {
            CreateDiablon();
            CreateBossSonic();
            m_state++;
        }
        break;
    }
}

void DiablonSet::ResetFromOwner(SetAdapter *) {}

bool DiablonSet::IsResourceReady() {
    if (ResourceManager::Instance()->GetLoadState(RESOURCE_BOSS) != Resource::LOAD_FINISHED) {
        return false;
    }
    if (ResourceManager::Instance()->GetLoadState(RESOURCE_BOSS) != Resource::LOAD_FINISHED) {
        return false;
    }
    if (!IsEffectLauncherLoaded(EFFECT_LAUNCHER_DIABLON)) {
        return false;
    }
    return true;
}

void DiablonSet::CreateBossSonic() {
    boost::weak_ptr<CharInfo> character = NpcManager::Instance()->GetNpc(CHARACTER_BOSS_SONIC);

    if (character.expired()) {
        boost::shared_ptr<CharInfo> sonic = Player::Npc::BossSonic::Spawn(m_diablon.lock()).lock();
        m_diablon.lock()->m_partner = sonic;
        sonic->ReceiveCommand(
            new Player::Npc::ShowCommand(Player::Npc::ShowCommand::REASON_PLACED, 4));
    }
}

/* Stage 611 takes the first table, 613 the second and every other stage the third
 * (g_gameState.currentStage.stageNumber). */
void DiablonSet::CreateDiablon() {
    if (m_diablon.expired()) {
        const Boss::Diablon::DiablonParams *params;
        switch (g_gameState.currentStage.stageNumber) {
        case 611:
            params = &g_diablonStage611Params;
            break;
        case 613:
            params = &g_diablonStage613Params;
            break;
        default:
            params = &g_diablonDefaultParams;
            break;
        }

        /* Declared and then assigned: the original default-constructs the pointer and assigns
         * the factory's result to it, which initializing it with the result does not do. */
        boost::shared_ptr<Boss::Diablon::Diablon> diablon;
        diablon = Boss::Diablon::Diablon::Create(this, RESOURCE_BOSS, params);
        diablon->SetName(g_diablonName);
        m_diablon = diablon;

        if (m_owner) {
            Vector3 position;
            Angle3 rotation;
            m_owner->GetPosition(&position);
            m_owner->GetRotation(&rotation);
            diablon->m_position = position;
            diablon->m_rotation = rotation;
        }
    }
}

void DiablonSet::FinishDiablon() {
    if (!m_diablon.expired()) {
        boost::shared_ptr<Boss::Diablon::Diablon> diablon = m_diablon.lock();
        if (diablon->m_controller) {
            diablon->m_controller->Finish();
        }
        if (diablon->m_executer) {
            diablon->m_executer->Finish();
        }
        m_diablon.reset();
    }
}

void DiablonSet::Initialize() {
    ResourceManager::Instance()->Register(RESOURCE_BOSS,
                                          new ResourceOneFile("enemy/boss/diablon.one", false));
    LoadEffectLauncher(EFFECT_LAUNCHER_DIABLON);
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_SONIC);
}

void DiablonSet::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
    ReleaseEffectLauncher(EFFECT_LAUNCHER_DIABLON);
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_SONIC);
}

void DiablonSet::Create(SetAdapter *owner) {
    new DiablonSet(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

void DiablonSet::fn_802D8BAC() {}

GadgetTypeInfo g_diablonGadgetTypeInfo = {
    g_diablonName,
    DiablonSet::Initialize,
    DiablonSet::Finalize,
    DiablonSet::Create,
    DiablonSet::fn_802D8BAC,
    0,
    0xBC,
    2,
    0,
    10,
    0,
};
