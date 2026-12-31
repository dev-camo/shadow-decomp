#ifndef GAME_SET_SETMANAGER_H
#define GAME_SET_SETMANAGER_H

#include "Game/Gadget/Gadget.h"
#include "Game/System/Singleton.h"
#include "Game/Gadget/Common/SetControl.h"
#include "Game/Stage/StageId.h"
#include <dolphin/types.h>
#include "layout_check.h"

class SetDataControl;

/* The manager of the set data and of its adapters, the gadgets' owners. The class has no RTTI; its
 * name is inferred from that of the task that updates it, SetManagerTask, and the names of its
 * functions from what they do. In USA (GUPE8P) the accessor is at 0x800C9B84, the constructor and
 * the destructor are at 0x800CBA08 and 0x800CB9A0. Load and Unload need m_dataControl; the other
 * functions leave out their call on it when it is null. */
class SetManager : public Sonicteam::System::Singleton<SetManager> {
  public:
    /* Loads setid.bin and the set files of the stage with the number stageNumber (the common one,
     * the one of the normal or the hard mode, and stgXXXX_ds1.dat), initialises the gadget types
     * that setid.bin lists for stage and lets Update work. */
    void Load(int stageNumber, Stage::Id stage);
    /* Unloads the stage's set data. */
    void Unload();

    /* Creates the objects that are in range of the first camera, or of both cameras while
     * g_gameState.currentStage.isTwoPlayer is set. Does nothing while m_enabled is 0, the stage is
     * not ready to be played (IsStageInitialized) or a resource is loading. dt is not used. */
    void Update(float dt);

    /* RestartAction and ContinueAction first call the function that has all objects finish, which
     * also stops Update, and when the tasks are gone the one that starts again. Restart gives every
     * record its initial flags and turns all switches off (SwitchManager). Continue leaves the
     * saved records and the saved switches as they are. */
    void FinishForRestart();
    void Restart();
    void FinishForContinue();
    void Continue();
    /* Marks the records that Continue leaves as they are: those with SetAdapter::FLAG_KEEP_STATE.
     * The SAVEPOINT gadget calls it. */
    void Save();

    /* Stop and start the creation of objects, and with SuspendSetAdapters and ResumeSetAdapters the
     * objects themselves. The event manager calls them when an event starts and ends. */
    void Suspend();
    void Resume();

    /* Returns the first adapter with the com id, or null; the others follow through m_next. */
    SetAdapter *GetAdapters(int comId);
    /* Takes adapter out of the list of its com id, which comId has to be. */
    void RemoveAdapter(int comId, SetAdapter *adapter);
    /* Calls callback with args for the adapters that args selects (SetAdapterEventArgs::m_comId)
     * until callback returns null. */
    void ForEachAdapter(SetAdapterCallback callback, SetAdapterEventArgs *args);

    /* 0x0 */ SetDataControl *m_dataControl;
    /* Whether Update does its work: from Load, Restart and Continue on until one of the two
     * functions that have the objects finish. */
    /* 0x4 */ u8 m_enabled;

  private:
    /* Only CreateStatic::Create constructs the manager, once, and registers it for destruction at
     * exit. */
    friend class Sonicteam::System::CreateStatic<SetManager>;
    /* Allocates m_dataControl (0x42C bytes, constructed by 0x800CB08C) and sets m_enabled to 1. */
    SetManager();
    /* Deletes m_dataControl and clears it when it is set, then clears m_enabled. */
    ~SetManager();

    /* Safeguards: the destructor deletes m_dataControl, so a memberwise copy would share it and
     * both copies would delete it. */
    SetManager(const SetManager &);
    SetManager &operator=(const SetManager &);
};
CHECK_SIZEOF(SetManager, 0x8);

#endif
