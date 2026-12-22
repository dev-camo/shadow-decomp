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

    /* Stores in out the enemy's position (fn_8017C690) plus a horizontal offset. When the
     * horizontal distance from the position to the enemy's field_0x48 is below fn_8018346C less
     * 50, the offset is (0, 0, 50) turned about the y axis by a random angle; otherwise it is the
     * horizontal vector from the position to field_0x48, normalised (Vector3::Normalize, USA
     * 0x801833E4) and scaled by 50 (Vector3::Scale, 0x801833F0), turned by a random angle of -45 to
     * 45 degrees. At field_0x48 itself, with fn_8018346C at 50 or less, that vector is zero,
     * Vector3::Normalize leaves it zero and out is the unchanged position (behaviour from its
     * body). */
    void fn_80183300(Vector3 *out);

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x801835B4), then loads it (0x801835E4) and dereferences
     * it without a null test (0x801835E8). The EnemyTemplate<BkWormBase, BkWormAI> composite
     * (0x801920F0) constructs its enemy part first (0x8019214C) and then this part in base mode
     * (0x80192158). */
    BkWormAI();

  public:
    // The constructor (0x8018358C) stores a dynamic_cast to BkWormBase here.
    /* 0x74 */ BkWormBase *field_0x74;
    /* Set from the placement parameters' attackTimes by the WaitStanding state and lowered by one
     * after each attack (the AfterAttack state). */
    /* 0x78 */ int field_0x78;
    /* 0x7C */ unsigned char field_0x7C; // the constructor stores 1

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (EnemyBaseAI's constructor passes it to fn_8019F16C at 0x8019EE7C-0x8019EE8C, which stores
    // it at 0x8019F180).
    BkWormAI(const BkWormAI &);
    BkWormAI &operator=(const BkWormAI &);
};
CHECK_SIZEOF(BkWormAI, 0x84);

#endif
