#ifndef GAME_NPCMOTION_H
#define GAME_NPCMOTION_H

#include "Game/Npc.h"
#include "Game/PlayerMotion.h"
#include "layout_check.h"

struct Unk80015A7C;

namespace Player {
namespace Npc {

/* Player::Npc::NpcMotion (class name from RTTI, base Player::PlayerMotion): 0x460 bytes.
 * Constructor, destructor, and non-virtual helpers are defined in an unrecovered translation unit;
 * placeholder names keep their USA (GUPE8P) addresses. */
class NpcMotion : public PlayerMotion {
  public:
    NpcMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~NpcMotion();
    virtual void fn_801ECD34() = 0;

    void fn_801FD348(const int *nodeIds);
    bool fn_801FD3F0();
    void fn_801FD4AC();
    void fn_801FD1C4(const Fn8040Vector3 &vec);
    void fn_801FD130(const Fn8040Vector3 &vec);

    /* Unrecovered helpers in NpcMotion's translation unit (signatures inferred from calls in
     * Player::Npc::DoomsEye::MotionImpl). */
    static void fn_801FCFD4(Unk80015A7C *model);
    static Unk80015A7C *fn_801FD030(boost::shared_ptr<PlayerBase> owner, _stMtnPlayWork *work,
                                    int resourceKey, int arg3);

    /* 0x458 */ boost::shared_ptr<Npc> m_npcOwner;
};
CHECK_SIZEOF(NpcMotion, 0x460);
CHECK_OFFSETOF(NpcMotion, m_npcOwner, 0x458);

} // namespace Npc
} // namespace Player

#endif
