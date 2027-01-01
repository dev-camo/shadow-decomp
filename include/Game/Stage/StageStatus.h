#ifndef GAME_STAGE_STAGESTATUS_H
#define GAME_STAGE_STAGESTATUS_H

#include "Game/Stage/Status/ActionButtons.h"
#include "Game/Stage/Status/BulletCount.h"
#include "Game/Stage/Status/HeroDarkGauges.h"
#include "Game/Stage/Status/KeyCount.h"
#include "Game/Stage/Status/LifeCount.h"
#include "Game/Stage/Status/RingCount.h"
#include "Game/Stage/Status/SavePoints.h"
#include "Game/Stage/Status/ScoreCounters.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/Status/VehicleHealth.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The state of the stage that is being played: for each player the commands of the buttons, the
 * bullets, the lives, the rings, the scores and the vehicle's health, and for all players the save
 * points, the hero and dark gauges and the keys. No text or RTTI name of the game mentions these
 * classes. Their names and those of the members are inferred from what the functions do and from
 * the tasks that show the values. That the functions are members is not: the North American Xbox
 * release passes their object in ecx (0x22D060 to 0x22D6B0 and 0x173AF0 to 0x173CB0).
 *
 * Each of the nine parts has a header and a source file of its own. Three of them show it: the keys
 * stand apart from the others here, and in the PS2 release (SLUS-21261) the keys (0x63FF80), the
 * gauges (0x451880) and the vehicle's health (0x417A20) are at three different places, none of them
 * near the rest (0x329400 to 0x329B40). That the other six have files of their own is inferred. */

/* The values of one player. */
class PlayerStageStatus {
  public:
    /* Adds amount to the rings and gives a life for every 1000 that they reach. */
    void AddRings(int amount);

    /* 0x00 */ ActionButtons m_buttons;
    /* 0x1C */ BulletCount m_bullets;
    /* 0x20 */ LifeCount m_lives;
    /* 0x28 */ RingCount m_rings;
    /* 0x2C */ ScoreCounters m_scores;
    /* 0x44 */ VehicleHealth m_vehicle;
};
CHECK_OFFSETOF_GC(PlayerStageStatus, m_lives, 0x20);
CHECK_SIZEOF_GC(PlayerStageStatus, 0x4C);

/* The singleton with all of it (accessor USA (GUPE8P) 0x80079808). */
class StageStatus : public Sonicteam::System::Singleton<StageStatus> {
  public:
    StageStatus();

    /* Returns null for a negative index. The index has to be below 2, which is not checked. */
    PlayerStageStatus *GetPlayer(int index);
    /* Goes on from the last save point: puts the clock back, takes a life from player 0 if there is
     * one, and resets the gauges and the players' other values. */
    void Continue();
    /* Resets everything. A stage starts with true, which also resets the lives. A restart passes
     * false: it takes a life from player 0, or sets the count to 5 when there is none left. */
    void Reset(bool resetLives);

    /* Name inferred, as that it returns a reference and not a pointer. SavePoint::OnSelect calls
     * it: the PS2 release (SLUS-21261) keeps the copy (0x356940). */
    SavePoints &GetSavePoints() {
        return m_savePoints;
    }

    /* 0x000 */ SavePoints m_savePoints;
    /* 0x70C */ HeroDarkGauges m_gauges;
    /* 0x724 */ KeyCount m_keys;
    /* 0x728 */ PlayerStageStatus m_players[2];
    /* 0x7C0 */ u8 field_0x7C0[0x7C4 - 0x7C0];
};
CHECK_OFFSETOF_GC(StageStatus, m_gauges, 0x70C);
CHECK_OFFSETOF_GC(StageStatus, m_keys, 0x724);
CHECK_SIZEOF_GC(StageStatus, 0x7C4);

#endif
