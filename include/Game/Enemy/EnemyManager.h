#ifndef GAME_ENEMY_ENEMYMANAGER_H
#define GAME_ENEMY_ENEMYMANAGER_H

#include "Game/Enemy/EnemyCountFlag.h"
#include "Game/Enemy/EnemyGroup.h"
#include "Game/System/Singleton.h"
#include <map>
#include "layout_check.h"

class Enemy;
class SetAdapter;

/* The stage's enemy registry and counts. Enemy registers in its constructor and unregisters
 * in its destructor. The counts come from the set records, even for enemies not yet created.
 * The class, file and member names are inferred from these calls and the stage actions.
 * The singleton's object occupies 0x64 bytes in SavePoint.cpp (USA (GUPE8P) 0x8057FB18). */
class EnemyManager : public Sonicteam::System::Singleton<EnemyManager> {
  public:
    typedef std::map<int, Enemy *> EnemyMap;
    typedef std::map<short, short> CountMap;

    EnemyManager();

    void Initialize();
    void Finalize();
    int Register(Enemy *enemy);
    void Unregister(int id);

    void Restart();
    void Save();
    void Continue();

    /* EnemyMission reads the number of dead enemies in one group (0 to 2, unchecked). */
    int GetDeadCount(EnemyGroup group);
    /* For a counted com id, a death raises the group's dead count and lowers the number left for
     * that id. At zero or below, the switch for that id turns on. A revival reverses both counts
     * but leaves the player's kill count and the switch alone. flags are EnemyCountFlag bits. */
    void UpdateCounts(SetAdapter *owner, EnemyGroup group, unsigned int flags);

  private:
    void Clear();
    EnemyGroup GetKindGroup(int kind);
    void CountEnemies();
    void CountRemaining();
    void CountDead(unsigned int flags, EnemyGroup group);
    void Restore();

    /* 0x00 */ EnemyMap m_enemies;
    /* 0x10 */ CountMap m_remainingByComId;
    /* 0x20 */ int m_registrationCount;
    /* 0x24 */ int m_total;
    /* 0x28 */ int m_totals[3];
    /* 0x34 */ int m_deadCounts[3];
    /* 0x40 */ int m_playerKills[3];
    /* 0x4C */ int m_savedDeadCounts[3];
    /* 0x58 */ int m_savedPlayerKills[3];
};
CHECK_SIZEOF(EnemyManager::EnemyMap, 0x10);
CHECK_SIZEOF(EnemyManager::CountMap, 0x10);
CHECK_SIZEOF(EnemyManager, 0x64);

/* The data files of the GUN soldiers, by the stage's name in GunSoldierData_%s.one. The files of
 * densi and jungl are on the disc, but no stage selects them. */
enum GunSoldierData {
    GUN_SOLDIER_DATA_ARK00,
    GUN_SOLDIER_DATA_ARK50,
    GUN_SOLDIER_DATA_CITII,
    GUN_SOLDIER_DATA_DENSI,
    GUN_SOLDIER_DATA_ISEKI,
    GUN_SOLDIER_DATA_JUNGL,
    GUN_SOLDIER_DATA_KICHI,
    GUN_SOLDIER_DATA_NAZCA
};
/* Returns the data file for the current stage (name inferred). */
GunSoldierData GetGunSoldierDataIndex();

/* Whether the stage is one of 300, 402 and 403. There the points for Eggman's robots come from the
 * rows of ScoreData.bin whose labels end in "Specific": defeating them raises the dark score and
 * healing them the hero score, the other way round than in the other stages (name inferred from
 * those labels). */
bool IsEggSpecificStage();

#endif
