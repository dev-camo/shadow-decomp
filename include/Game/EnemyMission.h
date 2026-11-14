#ifndef GAME_ENEMYMISSION_H
#define GAME_ENEMYMISSION_H

#include "Game/CountMission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::EnemyMission (class name from RTTI, with Mission::CountMission as its base): 0xA0 bytes
 * with its Mission part (the mission factory allocates 0xA0 bytes for one). Its vtable (USA
 * 0x8053E4B0) replaces the destructor and fn_8016AF38, which returns 3, and adds a slot for its
 * fn_8016AA98. Only the interface that the mission factory uses is declared here. */
class EnemyMission : public CountMission {
  public:
    /* fn_801F3A6C: stores arg2 at 0x58 and passes id, index, arg3, 0, arg4 and 0 to the
     * CountMission constructor (the parameter types are inferred). */
    EnemyMission(int id, int index, int arg2, int arg3, int arg4);
    virtual ~EnemyMission();
    virtual int fn_8016AF38();
    virtual void fn_8016AA98();

    /* 0x58 */ int field_0x58;
};
CHECK_SIZEOF(EnemyMission, 0xA0);

} // namespace Mission

#endif
