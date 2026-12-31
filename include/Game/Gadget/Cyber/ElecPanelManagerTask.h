#ifndef GAME_GADGET_CYBER_ELECPANELMANAGERTASK_H
#define GAME_GADGET_CYBER_ELECPANELMANAGERTASK_H

#include <map>
#include <set>
#include <dolphin/types.h>
#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "layout_check.h"

class ElecPanel;
class ElecPanelManagerTask;
class SetAdapter;

/* The data that the ELEC_PANEL gadgets share (class, method and member names inferred; the class
 * has no RTTI record): the gadget owners by com id, the existing panels by owner, and the com ids
 * that the next update checks. The constructor (0x8025BEEC) constructs the three containers and
 * clears m_task. The third container is 0xC bytes (m_task follows it), so it is a set, not a
 * map. */
class ElecPanelManager {
  public:
    ElecPanelManager();

    /* For each group in m_pendingGroups: when every registered panel of the group has the same
     * colour, sets the group's com id state to 1 and plays SE_Z2054_COLORPANEL_ON. Then clears
     * m_pendingGroups (behaviour from the body). */
    void CheckGroups();
    /* Registers every gadget owner of type 0x7D2 (ELEC_PANEL) of com ids 1 to 255 in
     * m_ownersByGroup under its com id (behaviour from the body). */
    void CollectOwners();
    /* Registers panel in m_panelsByOwner under its owner (behaviour from the body). */
    void RegisterPanel(ElecPanel *panel);
    /* Removes panel from m_panelsByOwner (behaviour from the body). */
    void UnregisterPanel(ElecPanel *panel);
    /* Stand-in for a dead-stripped member (name unknown, see the definition). */
    void UnkDeadStripped_8025BD3C(SetAdapter *owner);
    /* Removes owner from m_ownersByGroup (behaviour from the body). */
    void RemoveOwner(SetAdapter *owner);
    /* Adds group to m_pendingGroups, the groups that the next update checks (behaviour from the
     * body). */
    void QueueGroupCheck(u8 group);

    /* Empties the three containers (name inferred). */
    void Clear();

    /* 0x00 */ std::multimap<u8, SetAdapter *> m_ownersByGroup;
    /* 0x10 */ std::map<SetAdapter *, ElecPanel *> m_panelsByOwner;
    /* 0x20 */ std::set<int> m_pendingGroups;
    /* 0x2C */ ElecPanelManagerTask *m_task;
};
CHECK_SIZEOF(ElecPanelManager, 0x30);

/* ElecPanelManagerTask (class name from RTTI): checks the panel groups every update.
 * ElecPanelManager::m_task points to it while it exists. */
class ElecPanelManagerTask : public Task {
  public:
    ElecPanelManagerTask(Task *parent);
    virtual ~ElecPanelManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(ElecPanelManagerTask, 0x28);

typedef Sonicteam::System::Singleton<ElecPanelManager,
                                     Sonicteam::System::CreateStatic<ElecPanelManager> >
    ElecPanelManagerSingleton;

#endif
