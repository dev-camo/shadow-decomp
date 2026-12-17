#ifndef GAME_BKGIANTAI_H
#define GAME_BKGIANTAI_H

#include "Game/EnemyBaseAI.h"
#include "layout_check.h"

namespace BkGiant {

class BkGiant;

/* Original RTTI name. Its file (from 0x8028CD0C, USA (GUPE8P)) is not decompiled yet; the
 * vtable (0x80551EC4, USA) replaces EnemyBaseAI slots 0x2C, 0x38, 0x3C, 0x48 and 0x50 and the
 * destructor (0x8028EC30). */
class BkGiantAI : public EnemyBaseAI {
  public:
    virtual ~BkGiantAI();
    virtual void fn_8019E798();
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D1C8();
    virtual void fn_8019CF6C();

  protected:
    /* 0x8028EC8C, USA. Like GunBigfootAI's constructor, it requires the enemy to be bound
     * already: it reads the virtual EnemyReferer's enemy to fill field_0x74. */
    BkGiantAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to BkGiant here.
    /* 0x74 */ BkGiant *field_0x74;

  private:
    // Reconstruction safeguard, as in GunBigfootAI: a copy would keep the state holder's
    // pointer to the original AI.
    BkGiantAI(const BkGiantAI &);
    BkGiantAI &operator=(const BkGiantAI &);
};
CHECK_SIZEOF(BkGiantAI, 0x7C);

} // namespace BkGiant

#endif
