/* The SET_CHARACTOR gadget. The file name and the class's unnamed namespace come from the RTTI
 * name "@unnamed@SetCharacter_cpp@::SetCharacterTask". Method names marked "(name inferred)" are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget.h"
#include "Game/CharInfo.h"
#include "Game/DebugMissionClearCollision.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Npc.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074470.h"
#include "Game/PlayerUtility.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/NpcManage.h"
#include "Game/NpcSpawn.h"
#include "Game/MissionManager.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Player::Npc::Npc;
using Player::Npc::ShowCommand;

namespace {

/* The gadget parameters in the order of the descriptor's table, whose entry names ("Characotr",
 * as spelt there, and "ContactRange(m)") give the member names. */
struct SetCharacterParams {
    /* 0x0 */ s32 character;
    /* 0x4 */ float contactRange;
};
CHECK_SIZEOF(SetCharacterParams, 0x8);

/* SetCharacterTask (class name from RTTI): in the first update in which the running stage action is
 * StageAction::Play, the gadget tries to place the character that its "Characotr" parameter selects
 * at its owner's position and rotation (SetCharacter), and then finishes the task whether or not it
 * placed it (behaviour inferred). It has no members of its own. */
class SetCharacterTask : public Gadget {
  public:
    SetCharacterTask(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {}
    /* Calls SetAdapter::DeactivateUntilOutOfRange on the owner when there is one. */
    virtual ~SetCharacterTask();
    /* When the running stage action is StageAction::Play, runs SetCharacter with the owner and
     * finishes the task; otherwise it does nothing. */
    virtual void UpdateBody(float dt);
    /* Does nothing. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* The first two hooks of the gadget type. They do nothing (names inferred from those of other
     * gadget types). */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the character from the owner's parameters (SetAdapter::GetParams copies them only when
     * the owner's parameter size is 8). It returns at once when the weak pointer that fn_800740E4
     * gives for the id that GetCharacterMission returns for the character has not expired and its
     * mission's word at 0xC is 2. Otherwise it takes the weak pointer that NpcManager::GetNpc
     * returns for the character, creates the NPC (Player::Npc::Spawn) when it has expired, and
     * passes it to PlaceCharacter unless that one has expired too (name and behaviour inferred). */
    void SetCharacter(SetAdapter *owner);
    /* Does nothing unless the character info is a live NPC that is not active. Warps the NPC to the
     * position and rotation of the owner, sets its contact range to the "ContactRange(m)"
     * parameter, in a boss stage its maximum distance too, and lets it appear (ShowCommand). The
     * parameters are only copied when the owner has 8 bytes of them (name and behaviour
     * inferred). */
    void PlaceCharacter(const boost::weak_ptr<CharInfo> &charInfo, SetAdapter *owner);
};
CHECK_SIZEOF(SetCharacterTask, 0x30);

SetCharacterTask::~SetCharacterTask() {
    if (m_owner != 0) {
        m_owner->DeactivateUntilOutOfRange();
    }
}

void SetCharacterTask::UpdateBody(float dt) {
    if (UnkManager_80074470::Instance()->field_0x8 == StageAction::Play) {
        SetCharacter(m_owner);
        Finish();
    }
}

void SetCharacterTask::ResetFromOwner(SetAdapter *owner) {}

void SetCharacterTask::SetCharacter(SetAdapter *owner) {
    SetCharacterParams params;

    owner->GetParams(&params, sizeof(params));

    int character = params.character;

    /* The weak pointer to the mission is released before the character info is looked up (its
     * destructor call at 0x80119C9C). */
    {
        boost::weak_ptr<Mission::Mission> mission =
            fn_800740E4(MissionManager::Instance(), GetCharacterMission(character));

        if (!mission.expired() && mission.lock()->field_0xC == 2) {
            return;
        }
    }

    boost::weak_ptr<CharInfo> charInfo = NpcManager::Instance()->GetNpc(character);

    if (charInfo.expired()) {
        charInfo = Player::Npc::Spawn(character);
    }

    if (!charInfo.expired()) {
        PlaceCharacter(charInfo, owner);
    }
}

void SetCharacterTask::PlaceCharacter(const boost::weak_ptr<CharInfo> &charInfo,
                                      SetAdapter *owner) {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(charInfo.lock());

    if (npc.get() == 0) {
        return;
    }

    if (!npc->IsActive()) {
        SetCharacterParams params;

        owner->GetParams(&params, sizeof(params));

        Vector3 position;
        UnkRotation3 rotation;

        owner->GetPosition(&position);
        owner->GetRotation(&rotation);
        WarpCharacter(charInfo, position, rotation);
        npc->SetContactRange(MetersToUnits(params.contactRange));

        if (g_gameState.currentStage.isBoss) {
            npc->SetMaxDistance(MetersToUnits(params.contactRange));
        }

        npc->ReceiveCommand(new ShowCommand(ShowCommand::REASON_PLACED, 4));
    }
}

} // namespace

void SetCharacterTask::Initialize() {}

void SetCharacterTask::Finalize() {}

void SetCharacterTask::Create(SetAdapter *owner) {
    new SetCharacterTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The label callback of the "Characotr" parameter: the name of the character with this number, from
 * GetCharacterName (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return GetCharacterName(cursor->m_value);
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Characotr", 1, 1, 19, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "ContactRange(m)", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "SET_CHARACTOR" gadget type (name inferred). */
GadgetTypeInfo g_setCharacterGadgetTypeInfo = {
    "SET_CHARACTOR",
    SetCharacterTask::Initialize,
    SetCharacterTask::Finalize,
    SetCharacterTask::Create,
    0,
    0,
    0x190,
    1,
    0,
    10,
    s_paramInfo,
};
