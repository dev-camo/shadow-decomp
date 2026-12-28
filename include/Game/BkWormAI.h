#ifndef GAME_BKWORMAI_H
#define GAME_BKWORMAI_H

#include "Game/EnemyBaseAI.h"
#include "layout_check.h"

class BkWormBase;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x38, 0x3C and 0x58 and the destructor. */
class BkWormAI : public EnemyBaseAI {
  public:
    virtual ~BkWormAI() {}
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019CCB4();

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
    /* When set, fn_8019D428 resumes with WaitAppear. Appear clears it to select WaitStanding. */
    /* 0x7C */ bool m_waitToAppear;

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (EnemyBaseAI's constructor passes it to fn_8019F16C at 0x8019EE7C-0x8019EE8C, which stores
    // it at 0x8019F180).
    BkWormAI(const BkWormAI &);
    BkWormAI &operator=(const BkWormAI &);
};
CHECK_SIZEOF(BkWormAI, 0x84);

#endif
