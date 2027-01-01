#ifndef GAME_ENEMY_AI_BKWORMAI_H
#define GAME_ENEMY_AI_BKWORMAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "layout_check.h"

class BkWormBase;

/* Original RTTI name. OnStart requests WaitAppear. OnWait can also select WaitStanding. */
class BkWormAI : public EnemyBaseAI {
  public:
    virtual ~BkWormAI() {}
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnDefeat();

    /* Chooses the point that Move turns toward before the worm disappears. If the horizontal
     * distance home is below GetMoveRange() minus 50, it can turn in any direction. Otherwise it
     * aims toward home with up to 45 degrees of variation. The step is 50 units except when
     * Normalize sets the direction home to zero (length below 1e-6 at USA (GUPE8P) 0x801833E4).
     * In that case out gets the current position. Name and behaviour inferred. */
    void ChooseMoveTarget(Vector3 *out);

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x801835B4), then loads it (0x801835E4) and dereferences
     * it without a null test (0x801835E8). The EnemyTemplate<BkWormBase, BkWormAI> composite
     * (0x801920F0) constructs its enemy part first (0x8019214C) and then this part in base mode
     * (0x80192158). */
    BkWormAI();

  public:
    // Names and bool type inferred. The constructor casts the display component to BkWormBase.
    /* 0x74 */ BkWormBase *m_worm;
    /* Set from the placement parameters' attackTimes by the WaitStanding state and lowered by one
     * after each attack (the AfterAttack state). */
    /* 0x78 */ int m_attacksLeft;
    /* When set, OnWait resumes with WaitAppear. Appear clears it to select WaitStanding. */
    /* 0x7C */ bool m_waitToAppear;

  private:
    // Copying is disabled for the same reason as in EnemyBaseAI.
    BkWormAI(const BkWormAI &);
    BkWormAI &operator=(const BkWormAI &);
};
CHECK_SIZEOF_GC(BkWormAI, 0x84);

#endif
