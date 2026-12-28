#ifndef GAME_MISSIONMANAGER_H
#define GAME_MISSIONMANAGER_H

#include "Game/Mission.h"
#include "Game/Singleton.h"
#include "Game/MissionFactory.h"
#include "Game/StageId.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Task;

namespace Mission {
class MissionManagerTask;
}

/* The mission manager. The North American Xbox release names the class and Initialize in a message
 * of the function at 0x22FD50; the class has no RTTI. It may stand in the namespace Mission, like
 * MissionManagerTask and CountMission (RTTI): the messages of CountMission leave the namespace out
 * too. Owns up to three active missions (dark, normal, hero at indices 0..2), tracks the selected
 * mission index, the one kept at a save point and the timer-mission flags, and holds the mission
 * table at 0x30. Its accessor is at USA (GUPE8P) 0x8006D6A8. */
class MissionManager : public Sonicteam::System::Singleton<MissionManager> {
  public:
    MissionManager();
    ~MissionManager();

    /* Sets m_stage to Stage::None, releases all three mission slots, clears the time limit
     * (GameClock::ClearTimeLimit) and clears field_0x0 (called by ~MissionManagerTask). */
    void fn_8016D89C();
    /* Updates each non-null mission slot via Mission::fn_8016B1D0(dt) (called by
     * MissionManagerTask::Update). */
    void fn_8016D974(float dt);
    /* Unless one of the missions in field_0x8[0..2] is non-null with field_0xC != 2, requests
     * StageAction::Timeup. */
    void fn_8016D9D8();
    /* Collects goal and timer-goal missions (fn_8016AF38() == 5 or 1), calls fn_8016B2A4 on the
     * first non-failed type-5 mission (field_0xC != 2) or else the first type-1 mission and
     * returns true, or returns false when none qualifies. */
    bool fn_8016DA34();
    /* Returns false when g_gameState.currentStage.isBoss is non-zero; otherwise returns true for
     * Mission::Type::Normal, or field_0x8[type]->GetField0x14() != 0 when that slot is non-null
     * (type must then be one of the three types). */
    u8 fn_8016DDC4(Mission::Type::Id type);
    /* Selects type and passes it to NpcManager::ShowNpcs with NpcManager; then, when field_0x28 is
     * set and field_0x29 is clear, sets g_gameState.displayFlags.isShown[2] to 1 when
     * field_0x8[type] is non-null and its fn_8016AA90() returns non-zero (low byte), or 0 otherwise
     * (type must then be one of the three types). */
    void fn_8016DE3C(Mission::Type::Id type);
    /* Resets each non-null mission via fn_8016B0AC, resets the timer at &g_gameState.clock to
     * field_0x2C when field_0x28 is set, selects Mission::Type::Normal via fn_8016DE3C, and runs
     * fn_8016E070(). */
    void fn_8016DEF4();
    /* Restores each non-null mission via fn_8016B110, restores the timer at
     * &g_gameState.clock when field_0x28 is set, and restores the saved slot via
     * fn_8016DE3C(m_savedSelected). */
    void fn_8016DF7C();
    /* Saves each non-null mission via fn_8016B170, saves the timer at &g_gameState.clock
     * when field_0x28 is set, and copies m_selected to m_savedSelected. */
    void fn_8016DFF8();
    /* For each non-null mission whose m_missionId == 0x1C, sets its field_0x14 and field_0x15 to 1
     * and selects that slot in m_selected, m_savedSelected, and fn_8016DE3C. */
    void fn_8016E070();
    /* Stores stage in m_stage, initializes the mission slots from the stage's record (which it
     * reads unchecked), configures timer flags/duration and the time limit of g_gameState.clock,
     * runs fn_8016E070(), and allocates a MissionManagerTask under parent stored in field_0x0.
     * Precondition: because Initialize overwrites field_0x0 and ~MissionManagerTask calls
     * fn_8016D89C() on this same manager (clearing m_stage, field_0x8[0..2], the time limit and
     * field_0x0), any previous MissionManagerTask must finish destruction before calling Initialize
     * again. */
    void Initialize(Task *parent, Stage::Id stage);

    /* 0x00 */ Mission::MissionManagerTask *field_0x0;
    /* 0x04 */ Stage::Id m_stage; /* name inferred */
    /* 0x08 */ boost::shared_ptr<Mission::Mission> field_0x8[3];
    /* The type of the selected mission and the copy of it that fn_8016DFF8 saves and fn_8016DF7C
     * restores (names inferred). */
    /* 0x20 */ Mission::Type::Id m_selected;
    /* 0x24 */ Mission::Type::Id m_savedSelected;
    /* 0x28 */ u8 field_0x28;
    /* Mission::Mission's fn_8016AF4C opens its failure display only while it is clear. */
    /* 0x29 */ u8 field_0x29;
    /* 0x2A */ u8 field_0x2A[2];
    /* 0x2C */ float field_0x2C;
    /* Creates the missions (TGameDefaultParam's MISSIONCOUNT keys replace entries in it). */
    /* 0x30 */ MissionFactory field_0x30;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered. */
    MissionManager(const MissionManager &);
    MissionManager &operator=(const MissionManager &);
};
CHECK_OFFSETOF(MissionManager, field_0x8, 0x8);
CHECK_OFFSETOF(MissionManager, m_selected, 0x20);
CHECK_OFFSETOF(MissionManager, field_0x29, 0x29);
CHECK_OFFSETOF(MissionManager, field_0x2C, 0x2C);
CHECK_OFFSETOF(MissionManager, field_0x30, 0x30);
CHECK_SIZEOF(MissionManager, 0x30 + sizeof(MissionFactory));

#endif
