#ifndef GAME_GADGET_CIRCUS_MONSTERCHARINFO_H
#define GAME_GADGET_CIRCUS_MONSTERCHARINFO_H

#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/Circus/MonsterControl.h"
#include <dolphin/types.h>
#include "layout_check.h"

class Monster;

/* MonsterCharInfo (class name from RTTI, with CharInfo and GadgetCharInfo as its bases): the
 * 0x70-byte character info that the Monster gadget's constructor creates, with a pointer to the
 * gadget at 0x6C. Only that pointer is mapped. Its methods are defined in Monster.cpp. */
class MonsterCharInfo : public GadgetCharInfo {
  public:
    /* Only Monster's constructor calls this one. The GameCube expands it there, and its linker
     * removes the copy. The PS2 release (SLUS-21261) calls it with both arguments (0x42DC00). */
    MonsterCharInfo(Id id, Monster *monster);
    virtual ~MonsterCharInfo();

    /* Passes kind to the monster's OnControl, then calls control's DisableCollision (name
     * inferred). */
    void OnControl(MonsterControlParams::Kind kind, MonsterControl *control);

    /* 0x6C */ Monster *m_monster;
};
CHECK_SIZEOF_GC(MonsterCharInfo, 0x70);

#endif
