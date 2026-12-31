#ifndef GAME_BOSS_BOSSFORCECLEAR_H
#define GAME_BOSS_BOSSFORCECLEAR_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* BossForceClear (class name from RTTI, with Task as its only base; task name "ForceClear"): a
 * task that BossCtrl's object creates for a boss with the boss task as its parent (0x8017A1E8).
 * Its constructor (0x802DFA64) keeps the parent in m_bossTask; Update does nothing in retail
 * builds, whereas in the Xbox beta (0xCE4D0) it tests the same debug controller combination as
 * IsTriggered and, when triggered, requests StageAction::Goal and finishes m_bossTask. Defined in
 * BossForceClear.cpp; member and static-method names are inferred. */
class BossForceClear : public Task {
  public:
    BossForceClear(Task *parent);
    virtual ~BossForceClear();
    virtual void Update(float dt);

    /* Returns false in retail builds (USA (GUPE8P) 0x802DFA00, Japan (GUPJ8P) 0x802DFF64, PAL
     * (GUPP8P) 0x802DFF58; name and static-member placement inferred: in the Xbox beta at 0xCE490,
     * it takes no arguments, reads no object, and tests a debug controller combination).
     * EggLastMech::Update, its only caller, sets the boss's health to 0 when it returns true. */
    static bool IsTriggered();

    /* 0x28 */ Task *m_bossTask;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: a memberwise copy would duplicate Task's tree links for a task that the tree
     * does not list. Declared and not defined. */
    BossForceClear(const BossForceClear &);
    BossForceClear &operator=(const BossForceClear &);
};
CHECK_SIZEOF(BossForceClear, 0x30);

#endif
