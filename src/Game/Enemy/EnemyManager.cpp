/* EnemyManager and the hooks of EnemyEntryStart and EnemyEntryEnd (names inferred).
 * The compiler emits the functions in reverse definition order with deferred inlining. */
#include "Game/Enemy/EnemyManager.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Enemy/GunSoldierStateData.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/Npc/NpcCommand.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Enemy/SBkLarvaStateData.h"
#include "Game/Set/SetAdapter.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Set/SetManager.h"
#include "Game/Resource/ResourceManager.h"
#include <cstring>

EnemyManager::EnemyManager() {
    Clear();
}

/* Leaves m_registrationCount alone. Initialize and Finalize reset it separately. */
void EnemyManager::Clear() {
    m_enemies.clear();
    m_remainingByComId.clear();
    m_total = 0;
    std::memset(m_totals, 0, sizeof m_totals);
    std::memset(m_deadCounts, 0, sizeof m_deadCounts);
    std::memset(m_savedDeadCounts, 0, sizeof m_savedDeadCounts);
    std::memset(m_playerKills, 0, sizeof m_playerKills);
    std::memset(m_savedPlayerKills, 0, sizeof m_savedPlayerKills);
}

int EnemyManager::Register(Enemy *enemy) {
    bool found = false;
    int count = m_registrationCount++;
    // Matching workaround: the map takes id by reference. The original stores zero twice
    // (USA 0x801A29DC and 0x801A29E0). Either initializer alone drops one store. Revisit if
    // another loop form accounts for both stores.
    int id = 0;
    for (id = 0; id < count; ++id) {
        if (!m_enemies[id]) {
            m_enemies[id] = enemy;
            found = true;
            break;
        }
    }
    if (!found) {
        // The incremented count gives the first enemy id 1, leaving id 0 for the next enemy.
        id = m_registrationCount;
        m_enemies[id] = enemy;
    }
    return id;
}

void EnemyManager::Unregister(int id) {
    m_enemies[id] = 0;
    --m_registrationCount;
}

void EnemyManager::Initialize() {
    m_registrationCount = 0;
    CountEnemies();
}

/* The Xbox beta has this method at 0xC20D0. Its UpdateCounts passes the manager and the
 * adapter's kind at 0xC3217 and 0xC324C. CountEnemies inlines it there and on GameCube.
 * The comparisons with 120 and 140 are signed even though GetKind returns an unsigned short. */
inline EnemyGroup EnemyManager::GetKindGroup(int kind) {
    if (kind < 120) {
        return ENEMY_GROUP_GUN;
    }
    if (kind < 140) {
        return ENEMY_GROUP_EGG;
    }
    return ENEMY_GROUP_BK;
}

void EnemyManager::CountEnemies() {
    Clear();
    for (int id = 0; id < 256; ++id) {
        SetAdapter *owner = SetManager::Instance()->GetAdapters(id);
        int count = 0;
        while (owner) {
            unsigned short kind = owner->GetKind();
            if (kind >= 100 && kind < 150) {
                if (kind == 100) {
                    SoldierSetData parameters;
                    owner->GetParams(&parameters, sizeof parameters);
                    if (parameters.appearType != 5) {
                        ++count;
                        ++m_totals[ENEMY_GROUP_GUN];
                    }
                } else if (kind == 145) {
                    BkLarvaSetData parameters;
                    owner->GetParams(&parameters, sizeof parameters);
                    m_totals[ENEMY_GROUP_BK] += parameters.num;
                    count += parameters.num;
                } else {
                    EnemyGroup group = GetKindGroup(kind);
                    ++count;
                    ++m_totals[group];
                }
            }
            owner = owner->m_next;
        }
        if (count != 0) {
            m_remainingByComId[id] = count;
            m_total += count;
        }
    }
}

/* After a continue the adapters can hold a soldier's new state or a reduced larva count. */
void EnemyManager::CountRemaining() {
    m_remainingByComId.clear();
    for (int id = 0; id < 256; ++id) {
        SetAdapter *owner = SetManager::Instance()->GetAdapters(id);
        int count = 0;
        while (owner) {
            unsigned short kind = owner->GetKind();
            if (kind >= 100 && kind < 150) {
                if (kind == 100) {
                    if (owner->m_adapterState != 0) {
                        GunSoldier::STemporaryData *data =
                            dynamic_cast<GunSoldier::STemporaryData *>(owner->m_adapterState);
                        if (data && data->state != GunSoldier::STemporaryData::HINSHI) {
                            ++count;
                        }
                    } else {
                        SoldierSetData parameters;
                        owner->GetParams(&parameters, sizeof parameters);
                        if (parameters.appearType != 5) {
                            ++count;
                        }
                    }
                } else if (kind == 145) {
                    if (owner->m_adapterState != 0) {
                        SBkLarvaStateData *data =
                            dynamic_cast<SBkLarvaStateData *>(owner->m_adapterState);
                        if (data) {
                            count += data->larvaCount;
                        }
                    } else {
                        BkLarvaSetData parameters;
                        owner->GetParams(&parameters, sizeof parameters);
                        count += parameters.num;
                    }
                } else {
                    ++count;
                }
            }
            owner = owner->m_next;
        }
        if (count != 0) {
            m_remainingByComId[id] = count;
        }
    }
}

void EnemyManager::CountDead(unsigned int flags, EnemyGroup group) {
    ++m_deadCounts[group];
    if ((flags & ENEMY_COUNT_BY_PLAYER) != 0) {
        ++m_playerKills[group];
        NpcManager *manager = NpcManager::Instance();
        boost::weak_ptr<CharInfo> target = manager->GetNpc(manager->GetActiveCharacter());
        boost::shared_ptr<CharInfo> info = target.lock();
        if (info) {
            info->ReceiveCommand(
                new Player::Npc::EnemyDeadByPlayerCommand(group, m_playerKills[group]));
        }
    }
}

void EnemyManager::Finalize() {
    Clear();
    m_registrationCount = 0;
}

void EnemyManager::Restart() {
    CountEnemies();
}

void EnemyManager::Continue() {
    Restore();
    CountRemaining();
}

void EnemyManager::Save() {
    for (int i = 0; i < 3; ++i) {
        m_savedDeadCounts[i] = m_deadCounts[i];
        m_savedPlayerKills[i] = m_playerKills[i];
    }
    for (int id = 0; id < 256; ++id) {
        SetAdapter *owner = SetManager::Instance()->GetAdapters(id);
        while (owner) {
            unsigned short kind = owner->GetKind();
            SetAdapterState *base = owner->m_adapterState;
            if (base) {
                if (kind == 100) {
                    GunSoldier::STemporaryData *data =
                        dynamic_cast<GunSoldier::STemporaryData *>(base);
                    if (data) {
                        data->savedState = data->state;
                    }
                } else if (kind == 145) {
                    SBkLarvaStateData *data = dynamic_cast<SBkLarvaStateData *>(base);
                    if (data) {
                        data->savedLarvaCount = data->larvaCount;
                    }
                }
            }
            owner = owner->m_next;
        }
    }
}

void EnemyManager::Restore() {
    for (int i = 0; i < 3; ++i) {
        m_deadCounts[i] = m_savedDeadCounts[i];
        m_playerKills[i] = m_savedPlayerKills[i];
    }
    for (int id = 0; id < 256; ++id) {
        SetAdapter *owner = SetManager::Instance()->GetAdapters(id);
        while (owner) {
            unsigned short kind = owner->GetKind();
            SetAdapterState *base = owner->m_adapterState;
            if (base) {
                if (kind == 100) {
                    GunSoldier::STemporaryData *data =
                        dynamic_cast<GunSoldier::STemporaryData *>(base);
                    if (data) {
                        data->state = data->savedState;
                    }
                } else if (kind == 145) {
                    SBkLarvaStateData *data = dynamic_cast<SBkLarvaStateData *>(base);
                    if (data) {
                        data->larvaCount = data->savedLarvaCount;
                    }
                }
            }
            owner = owner->m_next;
        }
    }
}

void EnemyManager::UpdateCounts(SetAdapter *owner, EnemyGroup group, unsigned int flags) {
    if (flags == 0) {
        return;
    }
    unsigned char comId = 0;
    if (!owner) {
        return;
    }
    owner->GetComId(&comId);
    CountMap::iterator it = m_remainingByComId.find(comId);
    if (it != m_remainingByComId.end()) {
        // The Xbox beta uses the kind to get the group here. This version takes the group
        // as an argument but still calls GetKind.
        owner->GetKind();
        if ((flags & ENEMY_COUNT_REVIVED) != 0) {
            --m_deadCounts[group];
            ++m_remainingByComId[comId];
        } else if ((flags & ENEMY_COUNT_DEAD) != 0) {
            CountDead(flags, group);
            if (--m_remainingByComId[comId] <= 0) {
                SwitchManager::Instance()->SetStateAndKeep(comId, 1);
            }
        }
    }
}

int EnemyManager::GetDeadCount(EnemyGroup group) {
    return m_deadCounts[group];
}

GunSoldierData GetGunSoldierDataIndex() {
    switch (g_gameState.currentStage.stageNumber) {
    case 500:
    case 503:
        return GUN_SOLDIER_DATA_ARK00;
    case 401:
    case 504:
        return GUN_SOLDIER_DATA_ARK50;
    case 100:
    case 202:
    case 400:
        return GUN_SOLDIER_DATA_CITII;
    case 404:
        return GUN_SOLDIER_DATA_ISEKI;
    case 501:
    case 600:
    case 800:
    case 801:
        return GUN_SOLDIER_DATA_KICHI;
    case 201:
        return GUN_SOLDIER_DATA_NAZCA;
    default:
        return GUN_SOLDIER_DATA_ARK00;
    }
}

bool IsEggSpecificStage() {
    if (g_gameState.currentStage.stageNumber == 300 ||
        g_gameState.currentStage.stageNumber == 402 ||
        g_gameState.currentStage.stageNumber == 403) {
        return true;
    }
    return false;
}

/* These entries bracket the enemies in the gadget table. The first manages EnemyPath.one.
 * The second has two empty hooks. The names follow the descriptor strings and hook slots. */
void InitializeEnemyEntryStart();
void FinalizeEnemyEntryStart();
void InitializeEnemyEntryEnd();
void FinalizeEnemyEntryEnd();

GadgetTypeInfo g_enemyEntryStartGadgetTypeInfo = {
    "EnemyEntryStart",
    InitializeEnemyEntryStart,
    FinalizeEnemyEntryStart,
    0,
    0,
    0x80,
    0x258E,
    2,
    0,
    0,
    0,
};
GadgetTypeInfo g_enemyEntryEndGadgetTypeInfo = {
    "EnemyEntryEnd", InitializeEnemyEntryEnd, FinalizeEnemyEntryEnd, 0, 0, 0x80, 0x258E, 2, 0, 0, 0,
};

void InitializeEnemyEntryStart() {
    ResourceManager *manager = ResourceManager::Instance();
    manager->Register(RESOURCE_ENEMY_PATH, new ResourceOneFile("enemy/EnemyPath.one", false));
}

void FinalizeEnemyEntryStart() {
    ResourceManager::Instance()->Remove(RESOURCE_ENEMY_PATH);
}

void InitializeEnemyEntryEnd() {}

void FinalizeEnemyEntryEnd() {}
