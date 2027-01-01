#ifndef GAME_GADGET_GADGETSWITCHMANAGER_H
#define GAME_GADGET_GADGETSWITCHMANAGER_H

#include "Game/System/Singleton.h"
#include "Game/System/BitSet.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The switches of the stage: a state for each of the 256 com ids that the objects of a set file can
 * have (SetAdapter::GetComId), 1 when the switch is on and 0 when it is off. Gadgets such as Switch
 * change the state of their com id, and others with the same com id (doors, cages, barriers) follow
 * it.
 *
 * All names are inferred: the class has no RTTI, and no release names it. SetState and
 * SetStateAndKeep ignore a com id outside 0 to 255. Apart from Initialize, the functions do nothing
 * when there is no table. */
class SwitchManager : public Sonicteam::System::Singleton<SwitchManager> {
  public:
    /* Matching workaround: this empty constructor is inferred. CreateStatic's Create (0x800CB6D0)
     * constructs the object with no code, and without a constructor the compiler expands Create in
     * the accessor. Revisit when a source for the original class is found. */
    SwitchManager() {}
    /* Does nothing (0x800CB71C): Finalize deletes the table. */
    ~SwitchManager() {}

    /* Create the table with all switches off, and delete it (GadgetCommonData.cpp). Initialize does
     * not delete an older table. */
    void Initialize();
    void Finalize();

    /* Turns all switches off (SetManager::Restart). */
    void Restart();
    /* Turns the switches off that are not saved (SetManager::Continue). */
    void Continue();
    /* Saves the switches that were set with SetStateAndKeep (SavePoint). */
    void Save();

    void SetState(int comId, u32 state);
    /* For something that stays as it is when the player continues from a later save point, for
     * example a bomb that has gone off. */
    void SetStateAndKeep(int comId, u32 state);
    /* Returns 0 for a com id outside 0 to 255 and when there is no table. */
    u32 GetState(int comId) const;

  private:
    struct Entry {
        enum Flag {
            FLAG_KEEP, /* set by SetStateAndKeep: Save sets FLAG_SAVED */
            FLAG_SAVED /* Continue leaves the switch as it is */
        };

        Entry() : state(0), flags(0) {}

        /* 0x0 */ u32 state;
        /* 0x4 */ BitSet32 flags;
    };

    CHECK_SIZEOF(Entry, 0x8);

    enum { ENTRY_MAX = 256 };

    /* 0x0 */ Entry *m_entries;
};
CHECK_SIZEOF(SwitchManager, 0x4);

#endif
