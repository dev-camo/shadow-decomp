#ifndef GAME_MISSION_MISSION_H
#define GAME_MISSION_MISSION_H

#include "Game/Mission/BasicMessage.h"
#include "Game/Mission/MissionKind.h"
#include "Game/Mission/MissionType.h"
#include "layout_check.h"

namespace Mission {

/* What a mission counts: the counter argument of its GetCount, AddCount, SetCount and SetMaxCount.
 * They test it against 0, so every value but Success means the failures. Failure is the North
 * American Xbox release's word (see CountMission::m_FailureCount); the other names are inferred.
 * The argument is an int: the PS2 release (SLUS-21261) tests the whole word (0x42797C). */
namespace Counter {
enum Id { Success, Failure };
} // namespace Counter

/* Mission::Mission (class name from RTTI): the base of the mission classes and itself the mission
 * of Kind::Basic, 0x40 bytes. MissionFactory creates the missions, MissionManager keeps those of
 * the current stage, and gadgets look them up with MissionManager::GetMission. CountMission and
 * TimerMission derive from it virtually; as a virtual base it is followed by a 4-byte word at 0x40
 * that the derived constructors and destructors set and the this-adjusting thunks read.
 *
 * AddCount, SetCount and SetMaxCount have their original names, which the North American Xbox
 * release prints in CountMission's versions of them (0x22D730, 0x22D7D0, 0x22D850). The other names
 * and the signatures are inferred. Where that release removes arguments from the stack, it shows
 * how many a function takes: one for OnUpdate and fn_8016B214, two for fn_8016B210. */
class Mission {
  public:
    /* Values of m_state (names inferred). The members stay int: the PS2 release stores words
     * (0x428164, 0x428188), where a small enumeration takes one byte. */
    enum State {
        STATE_OPEN = 0, /* neither completed nor failed */
        STATE_COMPLETED = 1,
        STATE_FAILED = 2
    };

    /* id selects the mission's messages (GetMessageRecords). */
    Mission(int id, Type::Id type);
    virtual ~Mission();

    /* The mission's kind, a Kind: Kind::Basic here, and each class that MissionFactory creates
     * returns its own. */
    virtual int GetKind();
    /* Whether the mission has a time limit: only a TimerMission has one. This and OnUpdate are
     * defined in the class: the linked copies (USA (GUPE8P) 0x8016AA90, 0x8016AA98) lie at the
     * start of CountMission's code, where that object emits them for its vtable. */
    virtual bool HasTimeLimit() {
        return false;
    }
    /* The time limit in seconds, 0 here. */
    virtual float GetTimeLimit();
    /* The number of successes or failures so far. Here a mission has one success once it is
     * completed and one failure once it has failed. */
    virtual int GetCount(int counter);
    /* The number of successes that completes the mission and the number of failures that ends it.
     * Both are 1 here. */
    virtual int GetMaxCount();
    virtual int GetFailureCount();
    /* Add value to a counter, set a counter to value, and set the number at which the counter
     * completes the mission or lets it fail. Only a CountMission has counters: these do nothing,
     * and in the North American Xbox release they print "class Mission :: This function is not
     * implemented." (0x22DDB0). */
    virtual void AddCount(int value, int counter);
    virtual void SetCount(int value, int counter);
    virtual void SetMaxCount(int value, int counter);
    /* Return 0 and do nothing. No class overrides them and nothing calls them; they print the same
     * text in the North American Xbox release (0x22DDD0, 0x22DDB0). */
    virtual int fn_8016B214(int);
    virtual void fn_8016B210(int, int);
    /* What a class adds to Save, Continue, Restart and Update: nothing here. No version of OnUpdate
     * reads dt. */
    virtual void OnSave();
    virtual void OnContinue();
    virtual void OnRestart();
    virtual void OnUpdate(float dt) {}

    /* Completes the mission: sets the state and calls OnComplete. */
    void Complete();
    /* Lets the mission fail unless it is completed: sets the state and calls OnFail. */
    void Fail();
    /* What follows a failure, unless the running stage action is StageAction::Dead. When the
     * mission is the selected one, the normal mission is selected instead. The mission is no longer
     * in progress, and its messages for EVENT_FAILED appear (BasicMessageManage::OnEvent). Unless
     * all missions of the stage have a time limit (MissionManager::m_allHaveTimeLimit), the scene
     * "mf" of the language's CsdFiles/MissionFailed plays its motion "Hero" for a hero mission or
     * "Dark" for a dark one (CreateCsdOneShot), and SE_CN40_FAILED is played. Last,
     * MissionManager::CheckAllFailed ends the stage when no mission is left. The E3 2005 prototype
     * (G9SJ8P) also prints "Mission Failed... MissionId:[%d]" (0x801B54F4). */
    void OnFail();
    /* What follows completion, unless the running stage action is StageAction::Dead: the messages
     * for EVENT_COMPLETED appear, and StageAction::Goal is requested. The E3 2005 prototype also
     * prints "Mission Complete!!! MissionId:[%d]" (0x801B5540). */
    void OnComplete();
    /* MissionManager calls these four for every mission of the stage. Restart puts the state, the
     * progress and the messages back to the beginning, Save keeps them at a save point, and
     * Continue brings back what Save kept (the beginning when nothing was saved). Update does
     * nothing once the mission is completed or has failed. */
    void Restart();
    void Continue();
    void Save();
    void Update(float dt);

    /* Matching workaround: these accessors (names inferred) are called through the smart pointer
     * that holds the mission. Its operator-> then stays a call, as in the original, while a plain
     * field access expands it in place. The USA release has 20 such calls, for example at
     * 0x800BC148 and 0x800BC15C, and the PS2 release has the same 20. Revisit when a release with a
     * copy of an accessor turns up. */
    bool IsCompleted() const {
        return m_state == STATE_COMPLETED;
    }

    bool IsFailed() const {
        return m_state == STATE_FAILED;
    }

    void SetInProgress(bool isInProgress) {
        m_isInProgress = isInProgress;
    }

    bool IsInProgress() const {
        return m_isInProgress;
    }

    int GetMissionId() const {
        return m_missionId;
    }

    /* Original name: OnComplete and OnFail print it in the E3 2005 prototype. */
    /* 0x04 */ int m_missionId;
    /* 0x08 */ Type::Id m_type;
    /* The state, and the one that Save keeps for Continue. */
    /* 0x0C */ int m_state;
    /* 0x10 */ int m_savedState;
    /* Whether the player has taken the mission on, which makes a dark or a hero mission selectable
     * (MissionManager::IsSelectable): set when the player meets the mission's partner (Npc), and
     * cleared when the mission fails or starts over. The name comes from an assertion of the North
     * American Xbox release: CountMission's SetMaxCount demands that the byte is clear and prints
     * "Mission in progress." otherwise (0x22D850). */
    /* 0x14 */ bool m_isInProgress;
    /* 0x15 */ bool m_savedIsInProgress;
    /* 0x18 */ BasicMessageManage m_basicMessages;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is unrecovered
     * (the destructor destroys the message manager). */
    Mission(const Mission &);
    Mission &operator=(const Mission &);
};
CHECK_SIZEOF(Mission, 0x40);

} // namespace Mission

#endif
