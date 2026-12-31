#ifndef GAME_PLAYER_NPC_NPCMANAGE_H
#define GAME_PLAYER_NPC_NPCMANAGE_H

#include "Game/Mission/MissionType.h"
#include "Game/System/Singleton.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Npc {
class Npc;

/* Player::Npc::NpcManageUnit (class name from RTTI): NpcManager's entry for an NPC. Its destructor
 * calls the NPC's Finalize. */
class NpcManageUnit {
  public:
    explicit NpcManageUnit(const boost::shared_ptr<Npc> &npc);
    ~NpcManageUnit();

    /* 0x0 */ boost::shared_ptr<Npc> m_npc; /* name inferred */
};
CHECK_SIZEOF(NpcManageUnit, 0x8);
} // namespace Npc
} // namespace Player

/* The list of the NPCs. The class has no RTTI: its name is inferred from the class of its entries,
 * and the names of its functions from what they do. In USA (GUPE8P) the accessor is at
 * 0x8006F754. */
class NpcManager : public Sonicteam::System::Singleton<NpcManager> {
  public:
    typedef std::vector<boost::shared_ptr<Player::Npc::NpcManageUnit> > UnitList;

    NpcManager();
    ~NpcManager();

    /* Returns the character of the NPC of this mission if the NPC has met the player, 0 if there is
     * none. */
    int GetMetCharacter(Mission::Type::Id type);
    /* Returns the character of the NPC that accompanies the player on the selected mission, 0 if
     * there is none. */
    int GetActiveCharacter();
    /* Returns the NPC that is this character (CharacterId), or an empty pointer if there is
     * none. */
    boost::weak_ptr<CharInfo> GetNpc(int character);
    /* Shows the NPCs of a mission if they have met the player, and hides the others. The mission
     * manager calls it when it selects another mission. */
    void ShowNpcs(Mission::Type::Id type);

    /* The SAVEPOINT gadget calls Save, and ContinueAction the other two, as it does with the
     * functions of SetManager: first FinishForContinue, which takes the NPCs off the list that are
     * not marked by Save, then Continue, which shows the NPCs of the selected mission. Save marks
     * all NPCs; in Japan (GUPJ8P) and PAL (GUPP8P) only those that accompany the player. */
    void Save();
    void Continue();
    void FinishForContinue();
    /* Empties the list. GoalAction and RestartAction call it. */
    void Clear();

    void Unregister(const boost::shared_ptr<Player::Npc::Npc> &npc);
    void Register(const boost::shared_ptr<Player::Npc::Npc> &npc);

    /* Matching workaround: an inferred inline member (name inferred). The PS2 release (SLUS-21261)
     * calls Instance() where it is used (see Singleton.h), in NpcSonicType::Update (0x4A09A4) and
     * in BlackBull0210CtrlUnit_MoveMotion::Update (0x4FA7E4). Revisit when a release with a copy
     * turns up. */
    void SetCanAttack(bool canAttack) {
        m_canAttack = canAttack;
    }

    /* The names of both members are inferred. */
    /* 0x00 */ UnitList m_units;
    /* Whether the NPCs may attack the enemies near them (inferred from NpcSonicType::UpdateTarget).
     * The Black Bull of stage 210 clears it in each frame in which it moves
     * (BlackBull0210CtrlUnit_MoveMotion::Update), and NpcSonicType::Update sets it again. */
    /* 0x0C */ bool m_canAttack;
};
CHECK_OFFSETOF(NpcManager, m_canAttack, 0xC);
CHECK_SIZEOF(NpcManager, 0x10);

#endif
