#ifndef GAME_PLAYER_NPC_NPCCOMMAND_H
#define GAME_PLAYER_NPC_NPCCOMMAND_H

#include "Game/Common/CharCommand.h"
#include "Game/Enemy/EnemyGroup.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

/* The commands for NPCs (class names from RTTI, with Player::Npc::NpcCommand as their base), in
 * the order of their numbers. Their functions and vtables are in NpcCommand.cpp; the comment
 * after an override of one of CharCommand's virtual functions gives its address in
 * USA (GUPE8P). */
namespace Player {
namespace Npc {

/* Player::Npc::NpcCommand (class name from RTTI, with CharCommand as its only base). Its
 * constructor (0x800734E4) passes both arguments on to CharCommand's and sets its vtable. It passes
 * the type on without the clrlwi that a parameter of an enumeration or int type compiles to
 * (Player::PlayerCommand's constructor at 0x8006EE30 has one), so the parameter is u16 like
 * CharCommand's; the type of priority is inferred. */
class NpcCommand : public CharCommand {
  public:
    /* The types of these commands, with the names that their GetName returns. */
    enum Type { TYPE_HIDE = 0x401, TYPE_SHOW, TYPE_ENEMY_DEAD_BY_PLAYER };

    NpcCommand(u16 type, int priority);
    virtual ~NpcCommand();
};
CHECK_SIZEOF(NpcCommand, 0x14);

/* Player::Npc::HideCommand (class name from RTTI, with Player::Npc::NpcCommand as its base): lets
 * an active NPC disappear, and it is not active any more. NpcManager::ShowNpcs sends it when
 * another mission is selected. */
class HideCommand : public NpcCommand {
  public:
    HideCommand();
    virtual ~HideCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80073320 */
    virtual const char *GetName() const;                             /* 0x80073318 */
};
CHECK_SIZEOF(HideCommand, 0x14);

/* Player::Npc::ShowCommand (class name from RTTI, with Player::Npc::NpcCommand as its base): lets
 * an NPC appear. What it does depends on the reason (names inferred from the senders):
 * - REASON_PLACED (the gadgets that place an NPC): the NPC gets the control Npc and appears where
 *   it is.
 * - REASON_MISSION_SELECTED (NpcManager::ShowNpcs): when the NPC has met a player before and is not
 *   active, it becomes active. The control Restart places it beside the player that it follows, and
 *   CallMessageShowNpc requests a message.
 * - REASON_CONTINUED (NpcManager::Continue): the same without the message, and also when the NPC is
 *   active already. */
class ShowCommand : public NpcCommand {
  public:
    enum Reason { REASON_PLACED, REASON_MISSION_SELECTED, REASON_CONTINUED };

    ShowCommand(Reason reason, int priority);
    virtual ~ShowCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80073050 */
    virtual const char *GetName() const;                             /* 0x80073048 */

    /* 0x14 */ Reason m_reason;
};
CHECK_SIZEOF(ShowCommand, 0x18);

/* Player::Npc::EnemyDeadByPlayerCommand (class name from RTTI, with Player::Npc::NpcCommand as its
 * base): tells an NPC that the player has destroyed an enemy. The NPC says something about every
 * third one (CallMessageEnemyDeadByPlayer). count is the number of destroyed enemies of the group
 * so far; the command's own description calls the two numbers "Group" and "Count". */
class EnemyDeadByPlayerCommand : public NpcCommand {
  public:
    EnemyDeadByPlayerCommand(EnemyGroup group, int count);
    virtual ~EnemyDeadByPlayerCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80072EE4 */
    virtual std::string GetDescription() const;                      /* 0x80072E68 */
    virtual const char *GetName() const;                             /* 0x80072ED8 */
    /* 0x14 */ EnemyGroup m_group;
    /* 0x18 */ int m_count;
};
CHECK_SIZEOF(EnemyDeadByPlayerCommand, 0x1C);

} // namespace Npc
} // namespace Player

#endif
