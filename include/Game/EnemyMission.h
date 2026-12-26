#ifndef GAME_ENEMYMISSION_H
#define GAME_ENEMYMISSION_H

#include "Game/CountMission.h"
#include "Game/EnemyGroup.h"
#include "layout_check.h"

namespace Mission {

/* Mission::EnemyMission (class name from RTTI, with Mission::CountMission as its base): 0xA0 bytes
 * with its Mission part (the mission factory allocates 0xA0 bytes for one). Its vtable (USA
 * 0x8053E4B0) replaces the destructor and fn_8016AF38, which returns 3, and adds a slot for its
 * fn_8016AA98 (all defined in EnemyMission.cpp). */
class EnemyMission : public CountMission {
  public:
    /* The constructor (USA 0x801F3A6C) passes id, index, arg3, 0, arg4 and 0 to
     * CountMission. The parameter types and the group member's name are inferred. */
    EnemyMission(int id, int index, EnemyGroup group, int arg3, int arg4);
    virtual ~EnemyMission();
    virtual int fn_8016AF38();
    virtual void fn_8016AA98();

    /* 0x58 */ EnemyGroup m_group;
};
CHECK_SIZEOF(EnemyMission, 0xA0);

} // namespace Mission

#endif
