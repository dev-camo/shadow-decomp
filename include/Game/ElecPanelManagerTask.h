#ifndef GAME_ELECPANELMANAGERTASK_H
#define GAME_ELECPANELMANAGERTASK_H

#include <map>
#include <set>
#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "layout_check.h"

class ElecPanel;
class ElecPanelManagerTask;
class UnkGadgetOwner_800C9CD0;

/* The data that the ELEC_PANEL gadgets share (placeholder name; the class has no RTTI record): the
 * gadget owners by com id, the existing panels by owner, and the com ids that the next update
 * checks. The constructor (0x8025BEEC) constructs the three containers and clears the word at
 * 0x2C. The third container is 0xC bytes (the word at 0x2C follows it), so it is a set, not a
 * map. */
class UnkObject_8025BEEC {
  public:
    UnkObject_8025BEEC();

    /* For each group in field_0x20: when every registered panel of the group has the same colour,
     * sets the group's com id state to 1 and plays sound 0x7236. Then clears field_0x20
     * (behaviour from the body). */
    void fn_8025B4DC();
    /* Registers every gadget owner of type 0x7D2 (ELEC_PANEL) of com ids 1 to 255 in field_0x0
     * under its com id (behaviour from the body). */
    void fn_8025BE54();
    /* Registers panel in field_0x10 under its owner (behaviour from the body). */
    void fn_8025BDE0(ElecPanel *panel);
    /* Removes panel from field_0x10 (behaviour from the body). */
    void fn_8025BD5C(ElecPanel *panel);
    /* Registers owner in field_0x0 under its com id (stand-in, see the definition). */
    void UnkDeadStripped_8025BD3C(UnkGadgetOwner_800C9CD0 *owner);
    /* Removes owner from field_0x0 (behaviour from the body). */
    void fn_8025BB94(UnkGadgetOwner_800C9CD0 *owner);
    /* Adds group to field_0x20, the groups that the next update checks (behaviour from the
     * body). */
    void fn_8025BAA8(u8 group);

    /* Empties the three containers (name inferred). */
    void Clear();

    /* 0x00 */ std::multimap<u8, UnkGadgetOwner_800C9CD0 *> field_0x0;
    /* 0x10 */ std::map<UnkGadgetOwner_800C9CD0 *, ElecPanel *> field_0x10;
    /* 0x20 */ std::set<int> field_0x20;
    /* 0x2C */ ElecPanelManagerTask *field_0x2C;
};
CHECK_SIZEOF(UnkObject_8025BEEC, 0x30);

/* ElecPanelManagerTask (class name from RTTI): checks the panel groups every update.
 * The data's field_0x2C points to it while it exists. */
class ElecPanelManagerTask : public Task {
  public:
    ElecPanelManagerTask(Task *parent);
    virtual ~ElecPanelManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(ElecPanelManagerTask, 0x28);

typedef Sonicteam::System::Singleton<UnkObject_8025BEEC,
                                     Sonicteam::System::CreateStatic<UnkObject_8025BEEC> >
    UnkObjectSingleton_8025BEEC;

#endif
