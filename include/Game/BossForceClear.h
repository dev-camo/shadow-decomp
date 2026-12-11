#ifndef GAME_BOSSFORCECLEAR_H
#define GAME_BOSSFORCECLEAR_H

#include "Game/Task.h"
#include "layout_check.h"

/* BossForceClear (class name from RTTI, with Task as its only base; task name "ForceClear"): a
 * task that BossCtrl's object creates for a boss with the boss task as its parent (0x8017A1E8).
 * Its constructor (0x802DFA64) also keeps the parent at 0x28, and its Update does nothing. Defined
 * in Game/BossForceClear.cpp. */
class BossForceClear : public Task {
  public:
    BossForceClear(Task *parent);
    virtual ~BossForceClear();
    virtual void Update(float dt);

    /* 0x28 */ Task *field_0x28;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: a memberwise copy would duplicate Task's tree links for a task that the tree
     * does not list. Declared and not defined. */
    BossForceClear(const BossForceClear &);
    BossForceClear &operator=(const BossForceClear &);
};
CHECK_SIZEOF(BossForceClear, 0x30);

/* Returns false (placeholder name, defined just before BossForceClear's code; the bool return
 * type is inferred from EggLastMech::Update, its only known caller, which tests the low byte of
 * the result and sets the boss's health to 0 when it is true). */
extern "C" bool fn_802DFA00(void);

#endif
