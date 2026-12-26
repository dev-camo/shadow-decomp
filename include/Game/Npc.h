#ifndef GAME_NPC_H
#define GAME_NPC_H

#include "Game/PlayerBase.h"
#include "Game/MissionType.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* What an NPC has in addition to Player::PlayerBase, 0x24 bytes. Defined in Game/Npc.cpp (name
 * inferred: the RTTI calls the hidden parts of other classes MotionImpl and AttackImpl). */
class NpcImpl;

/* Player::Npc::Npc (class name from RTTI, with CharInfo, Player::PlayerObject and
 * Player::PlayerBase as its bases): a character that accompanies the player, 0x294 bytes. Each
 * character has a class of its own in its file, for example Player::Npc::Sonic::NpcSonic in
 * NpcSonic.cpp.
 *
 * An NPC belongs to a mission and waits at its place in the stage. When a player comes close, it
 * becomes active: it follows this player, and its mission is selected. It disappears when it gets
 * too far away and when another mission is selected, and then appears again beside the player
 * (Game/NpcControlRestartFollow.cpp). Boss Sonic is an NPC too, although it fights the player. The
 * names of the functions are inferred. */
class Npc : public PlayerBase {
  public:
    /* id is CharInfo's field_0x50: 2 for the NPCs, 3 for Boss Sonic. */
    Npc(int id, UnkCharacterId character, const char *name, MissionType type);
    virtual ~Npc();
    /* The overrides of CharInfo's flags in each NPC's vtable (USA (GUPE8P) 0x800735D0-0x800735F0):
     * the first three return true, the last two false. */
    virtual bool fn_80078B2C() {
        return true;
    }
    virtual bool fn_80078B34() {
        return true;
    }
    virtual bool fn_80078B3C() {
        return true;
    }
    virtual bool fn_80078B44() {
        return false;
    }
    virtual bool fn_80078B4C() {
        return false;
    }
    /* Show and Hide change a flag of the NPC. IsHidden also returns true once the NPC has
     * disappeared. */
    virtual void Show();
    virtual void Hide();
    virtual bool IsHidden();

    /* The NPC's executer calls it in each update.
     * - The behaviour changes to Hide when the NPC is hidden, and to Idle when it is not hidden any
     *   more or has no behaviour.
     * - An NPC that is disappearing or appearing gets a step further. While it is disappearing,
     *   nothing else happens.
     * - An NPC that is not active and can meet the nearest player (NpcImpl::CanMeet) becomes active
     *   and follows this player. Its mission is selected, and CallMessageChangeNpc announces it.
     *   The first time (SequenceState::metCharacters), the behaviour changes to FirstMeet, except
     *   in a boss stage. */
    void Update();

    /* An active NPC accompanies the player. */
    void SetActive(bool active);
    bool IsActive();
    /* How often the NPC has become active because it met a player. */
    int GetMeetCount();
    bool HasMetPlayer();
    /* The mission that the NPC belongs to. */
    void SetMissionType(MissionType type);
    MissionType GetMissionType();
    /* The player that the NPC follows while it is active. */
    void SetFollowTarget(const boost::weak_ptr<PlayerBase> &target);
    boost::weak_ptr<PlayerBase> GetFollowTarget();
    /* A saved NPC still exists after the player has continued from a save point (see
     * NpcManager::FinishForContinue). */
    void Save();
    bool IsSaved();

    /* The NPC disappears and appears within 0.1 seconds (see Update), or at once with
     * DisappearAtOnce. IsDisappearing returns true from Disappear until Appear, so also when the
     * NPC is already gone. */
    void Disappear();
    void DisappearAtOnce();
    void Appear();
    bool IsDisappearing();
    /* 0 for an NPC that is shown in full, 1 for one that is gone. */
    float GetDisappearRatio();
    /* The matrix through which the NPC and what it wears are drawn: with a growing ratio they get
     * flatter and wider about the NPC's position. */
    Matrix34 GetDisappearMatrix();

    /* The greatest distance at which the NPC is shown (see HideDistantNpc), 400 at first: the
     * distance to the player that it follows or, while it is not active, to the camera. */
    void SetMaxDistance(float distance);
    float GetMaxDistance();
    /* The distance within which the NPC meets a player, 100 at first. Boss Sonic gets 0 whatever
     * range is. */
    void SetContactRange(float range);
    /* The height of the NPC's position, which is the centre of its collision sphere, above the
     * origin of its model. */
    void SetCenterHeight(float height);
    float GetCenterHeight();
    /* The way from the NPC's position to the origin of its model. */
    Vector3 GetModelOffset();

    /* 0x290 */ boost::scoped_ptr<NpcImpl> m_impl;
};
CHECK_SIZEOF(Npc, 0x294);

} // namespace Npc
} // namespace Player

/* Creates a Player::Npc::BossSonic::BossSonic (0x29C bytes, through fn_802944D4) for character.
 * When that succeeds it registers the NPC with NpcManager (NpcManager::Register), passes an
 * InitializeArgs of type 2 to the controller and gives its input the second user's pad. Returns the
 * NPC as a weak character pointer (behaviour inferred from 0x80293C98). The parameter type is
 * inferred from the only caller, in DiablonSetData.cpp; a const reference and a by-value parameter
 * look the same there. */
extern "C" boost::weak_ptr<CharInfo> fn_80293C98(const boost::shared_ptr<CharInfo> &character);

#endif
