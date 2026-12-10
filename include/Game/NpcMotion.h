#ifndef GAME_NPCMOTION_H
#define GAME_NPCMOTION_H

#include "Game/Npc.h"
#include "Game/PlayerMotion.h"
#include "layout_check.h"

struct Unk80015A7C;

namespace Player {
namespace Npc {

/* Player::Npc::NpcMotion (class name from RTTI, base Player::PlayerMotion): 0x460 bytes, defined
 * in Game/NpcMotion.cpp. Placeholder names keep their USA (GUPE8P) addresses. */
class NpcMotion : public PlayerMotion {
  public:
    NpcMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~NpcMotion();
    virtual void fn_801ECD34() = 0;

    void fn_801FD348(const int *nodeIds);
    bool fn_801FD3F0();
    bool fn_801FD4AC();
    void fn_801FD1C4(const Fn8040Vector3 &vec);
    void fn_801FD130(const Fn8040Vector3 &vec);

    /* Model helpers used by the derived motions (signatures from their bodies). */
    static void fn_801FCFD4(Unk80015A7C *model);
    static Unk80015A7C *fn_801FD030(boost::shared_ptr<PlayerBase> owner, _stMtnPlayWork *work,
                                    int resourceKey, int index);

    /* 0x458 */ boost::shared_ptr<Npc> m_npcOwner;
};
CHECK_SIZEOF(NpcMotion, 0x460);
CHECK_OFFSETOF(NpcMotion, m_npcOwner, 0x458);

} // namespace Npc
} // namespace Player

extern "C" {
/* Creates Knuckles's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name; a 0x488-byte class derived from NpcMotion, whose vtable at
 * USA (GUPE8P) 0x805443DC the inlined constructor stores; result type inferred, NpcKnuckles
 * ignores it). */
Player::Npc::NpcMotion *fn_8020D394(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Sonic's motion task (placeholder name; a 0x488-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x8051FBB8; result type inferred, NpcSonic ignores it). */
Player::Npc::NpcMotion *fn_8006C0B0(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Maria's motion task (placeholder name; a 0x488-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x80544984; result type inferred, NpcMaria ignores it). */
Player::Npc::NpcMotion *fn_80211AA4(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Tails's motion task (placeholder name; a 0x488-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x80544BA4; result type inferred, NpcTails ignores it). */
Player::Npc::NpcMotion *fn_80212E0C(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Omega's motion task (placeholder name; a 0x480-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x80544DC4; result type inferred, NpcOmega ignores it). */
Player::Npc::NpcMotion *fn_802142A4(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Espio's motion task (placeholder name; a 0x488-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x80544FE4; result type inferred, NpcEspio ignores it). */
Player::Npc::NpcMotion *fn_8021559C(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Vector's motion task (placeholder name; a 0x488-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x80545204; result type inferred, NpcVector ignores it). */
Player::Npc::NpcMotion *fn_80216934(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Rouge's motion task (placeholder name; a 0x480-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x80545424; result type inferred, NpcRouge ignores it). */
Player::Npc::NpcMotion *fn_80217CCC(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Amy's motion task (placeholder name; a 0x488-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x8054581C; result type inferred, NpcAmy ignores it). */
Player::Npc::NpcMotion *fn_8021A184(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
/* The same for Bee's motion task (placeholder name; a 0x488-byte class derived from NpcMotion,
 * vtable at USA (GUPE8P) 0x805455FC; result type inferred, NpcBee ignores it). */
Player::Npc::NpcMotion *fn_80218FD0(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
