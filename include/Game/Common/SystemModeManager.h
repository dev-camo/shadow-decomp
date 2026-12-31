#ifndef GAME_COMMON_SYSTEMMODEMANAGER_H
#define GAME_COMMON_SYSTEMMODEMANAGER_H

#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* An 8-byte singleton whose constructor clears m_nextMode. ChangeMode creates the next GameSystem
 * from it, and ChangeToNextMode calls ChangeMode(m_nextMode). The name of the class is inferred
 * from ChangeMode and from the link order, which is alphabetical here: the North American Xbox
 * release links the class (0x5C5D0) between ScoreData.cpp (0x5C400) and Target.cpp (0x5F710), the
 * GameCube links it between SaveData.cpp and Target.cpp (USA (GUPE8P) 0x801E4F70, 0x801E7094). The
 * method names, m_nextMode and CreateSingletons are inferred from their implementations and
 * callers; the North American Xbox release supports ChangeMode with its "MODE CHANGED" print
 * (0x5C5E0). The Singleton base, whose static object is the only instance, is inferred from the
 * copy of its instance pointer in StageManager.cpp (USA (GUPE8P) 0x805EF338), which does not
 * call the accessor. */
class SystemModeManager : public Sonicteam::System::Singleton<SystemModeManager> {
  public:
    /* The modes of the game. The North American Xbox release prints the name of each new one
     * ("***** MODE CHANGED -> [%s] *****", 0x5C5E0, table at 0x4EB354). In the PS2 release
     * (SLUS-21261) the mode is one byte (SelectStartMode at 0x2D1FE0 and SetNextMode at 0x2D2000
     * store it with sb, ChangeToNextMode at 0x2D2010 loads it with lb, and ChangeMode at 0x2D20F0
     * masks its parameter with 0xFF); on the GameCube it is a word. The name of the type is
     * inferred. */
    enum Mode {
        MODE_NONE,
        MODE_WAITINIT,
        MODE_TESTSCREEN,
        MODE_TESTWORLD,
        MODE_ADVERTISE,
        MODE_STAGESEQUENCE,
        MODE_SAKAKI,
        MODE_NAITO,
        MODE_MOTION,
        MODE_OKADA,
        MODE_EFFECT,
        MODE_TAKESHIMA,
        MODE_FONTINSTANCE
    };

    SystemModeManager();

    /* Stores MODE_ADVERTISE in m_nextMode and returns it. */
    Mode SelectStartMode();
    /* Returns MODE_ADVERTISE and reads nothing (the parameter is inferred from the callers, which
     * pass 0). */
    Mode GetStartMode(int arg);
    /* Stores mode in m_nextMode as the next mode. */
    void SetNextMode(Mode mode);
    /* Calls ChangeMode(m_nextMode). The frame loop (UpdateGame) calls it after deleting the ended
     * GameSystem and uses the new current one on the next frame without a null test, so m_nextMode
     * must hold MODE_WAITINIT, MODE_ADVERTISE or MODE_STAGESEQUENCE by then. */
    void ChangeToNextMode();
    /* Creates the GameSystem that mode selects and clears m_nextMode. Only MODE_WAITINIT
     * (WaitInitialize), MODE_ADVERTISE (Advertise) and MODE_STAGESEQUENCE (StageSequence::Manager)
     * construct anything; any other mode, and the value 13 that has a case of its own, creates
     * nothing, and m_nextMode is cleared in every case. InitializeGame calls it with MODE_WAITINIT
     * to create the first GameSystem. */
    void ChangeMode(Mode mode);

    /* 0x0 */ Mode m_nextMode; /* the next mode */
    /* 0x4 */ u8 field_0x4[0x8 - 0x4];
};
CHECK_SIZEOF(SystemModeManager, 0x8);

/* Calls 85 different singleton accessors and other start-up functions in a fixed order, 104 calls
 * in all (InitializeGame calls it at start-up). Nineteen are called twice, among them the
 * LightColli manager's accessor and GadgetMultiTrigerManagerSingleton::Instance. Each accessor
 * creates its object on first use, so a repeated call returns the object the first call created. */
extern "C" void CreateSingletons(void);

#endif
