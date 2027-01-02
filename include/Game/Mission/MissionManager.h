#ifndef GAME_MISSION_MISSIONMANAGER_H
#define GAME_MISSION_MISSIONMANAGER_H

#include "Game/Mission/Mission.h"
#include "Game/System/Singleton.h"
#include "Game/Mission/MissionFactory.h"
#include "Game/Stage/StageId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Task;

namespace Mission {
class MissionManagerTask;
}

/* The mission manager: holds the missions of the current stage (a dark, a normal and a hero one, or
 * only a normal one in the hard mode), the one that the player has selected and the time limit. The
 * North American Xbox release names the class and Initialize in an assertion (0x22FD50); the class
 * has no RTTI. It may stand in the namespace Mission, like MissionManagerTask and CountMission
 * (RTTI): the texts of CountMission leave the namespace out too. The other names are inferred. */
class MissionManager : public Sonicteam::System::Singleton<MissionManager> {
  public:
    MissionManager();
    ~MissionManager();

    /* Releases the missions and removes the time limit. MissionManagerTask's destructor calls
     * this. */
    void Finalize();
    /* Updates the missions (Mission::Update). MissionManagerTask calls this on every update. */
    void Update(float dt);
    /* Requests StageAction::Timeup when all missions of the stage have failed. */
    void CheckAllFailed();
    /* The player has reached the goal ring: completes the first mission of Kind::TimerGoal that has
     * not failed or, when there is none, the first one of Kind::Goal. Returns whether there was one
     * to complete. */
    bool CompleteGoalMission();
    /* Whether the player can select the mission of a type: none in a stage of a boss; otherwise
     * always the normal one, and another one while it is in progress. type is not checked. */
    bool IsSelectable(Mission::Type::Id type);
    /* Selects the mission of a type: NpcManager shows its partners, and when only some of the
     * missions have a time limit, the time is displayed (g_gameState.displayFlags.isShown[2]) while
     * one of those is selected. type is not checked. */
    void SelectMission(Mission::Type::Id type);
    /* These three do for all missions what the function of Mission with the same name does, and the
     * same for the clock (when there is a time limit) and the selection. Restart selects the normal
     * mission or the one that SelectStartMission finds. */
    void Restart();
    void Continue();
    void Save();
    /* Selects mission 28 when the stage has it and marks it as in progress, also for Continue. It
     * is the hero mission of Stage::Space (StageInfoTable). */
    void SelectStartMission();
    /* Creates the missions of stage from its record, which must exist, and starts the clock with
     * the longest of their time limits, less 0.001 seconds. Then creates a MissionManagerTask under
     * parent. The task of the stage before must be gone, since its destructor finalises the
     * manager; the Xbox release asserts this: "MissionManager::Initialize() Already
     * Initialized!". */
    void Initialize(Task *parent, Stage::Id stage);

    /* The mission of a type, empty when the stage does not have it. type is not checked. */
    boost::weak_ptr<Mission::Mission> GetMission(Mission::Type::Id type) {
        return m_missions[type];
    }

    /* Matching workaround: an inferred inline member (name inferred). The PS2 release (SLUS-21261)
     * calls Instance() where it is used (see Singleton.h), in SetHintCollision::OnCollision
     * (0x4C12CC) and HintController::UpdateBody (0x5E52A4). Revisit when a release with a copy
     * turns up. */
    Mission::Type::Id GetSelected() const {
        return m_selected;
    }

    /* Changes the kind and the counts of a mission in the factory (name inferred). Inline: the PS2
     * release (SLUS-21261) calls Instance() where TGameDefaultParam uses it (0x2C9688). */
    void SetMissionInfo(int id, const MissionInfo &info) {
        m_factory.SetInfo(id, info);
    }

    /* 0x00 */ Mission::MissionManagerTask *m_task;
    /* 0x04 */ Stage::Id m_stage;
    /* One for each Mission::Type, null when the stage does not have it. */
    /* 0x08 */ boost::shared_ptr<Mission::Mission> m_missions[Mission::Type::Count];
    /* The type of the selected mission, and the one that Save keeps for Continue. */
    /* 0x20 */ Mission::Type::Id m_selected;
    /* 0x24 */ Mission::Type::Id m_savedSelected;
    /* 0x28 */ bool m_hasTimeLimit; /* at least one mission has a time limit */
    /* Every mission has one. Mission::OnFail then does not show that a mission has failed. */
    /* 0x29 */ bool m_allHaveTimeLimit;
    /* 0x2C */ float m_timeLimit; /* in seconds, -1 without one */
    /* 0x30 */ MissionFactory m_factory;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered. */
    MissionManager(const MissionManager &);
    MissionManager &operator=(const MissionManager &);
};
CHECK_OFFSETOF(MissionManager, m_missions, 0x8);
CHECK_OFFSETOF(MissionManager, m_selected, 0x20);
CHECK_OFFSETOF(MissionManager, m_allHaveTimeLimit, 0x29);
CHECK_OFFSETOF(MissionManager, m_timeLimit, 0x2C);
CHECK_OFFSETOF(MissionManager, m_factory, 0x30);
CHECK_SIZEOF(MissionManager, 0x30 + sizeof(MissionFactory));

#endif
