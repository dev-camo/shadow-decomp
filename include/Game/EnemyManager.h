#ifndef GAME_ENEMYMANAGER_H
#define GAME_ENEMYMANAGER_H

#include "Game/Singleton.h"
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
    enum CountFlag {
        COUNT_DEAD = 1,
        COUNT_REVIVED = 2,
        COUNT_BY_PLAYER = 4 /* passed with COUNT_DEAD */
    };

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
    int GetDeadCount(int group);
    /* For an owner with a counted com id, a death raises the group's dead count and lowers
     * the number left for the switch. A revival reverses those two counts but leaves the
     * player's kill count and the switch alone. */
    void UpdateCounts(SetAdapter *owner, int group, unsigned int flags);

  private:
    void Clear();
    int GetKindCategory(int kind);
    void CountEnemies();
    void CountRemaining();
    void CountDead(unsigned int flags, int group);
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

/* Index into the stage names used to load GunSoldierData_%s.one (name inferred). */
int GetGunSoldierDataIndex();

/* Whether the stage is one of 300, 402 and 403. There the points for Eggman's robots come from the
 * rows of ScoreData.bin whose labels end in "Specific": defeating them raises the dark score and
 * healing them the hero score, the other way round than in the other stages (name inferred from
 * those labels). */
bool IsEggSpecificStage();

#endif
