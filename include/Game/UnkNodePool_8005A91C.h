#ifndef GAME_UNKNODEPOOL_8005A91C_H
#define GAME_UNKNODEPOOL_8005A91C_H

#include "Game/Singleton.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Node of UnkAttackList_8005A8C0 (placeholder name; 0x18 bytes, same layout as
 * UnkPtrListNode_80028B30 with a weak_ptr<CharaColliAttack> element). */
class UnkAttackListNode_800535A4 {
  public:
    UnkAttackListNode_800535A4() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* Returns a copy of m_value (name inferred; USA (GUPE8P) 0x80054DA0). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> GetValue() const {
        return m_value;
    }

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_value;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliAttack *m_ptr;
    /* 0x0C */ UnkAttackListNode_800535A4 *m_prev;
    /* 0x10 */ UnkAttackListNode_800535A4 *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(UnkAttackListNode_800535A4, 0x18);

class UnkPoolElement_80050B90;
class UnkWorldEntryNode_800C4D5C;

/* Generic weak_ptr pool node layout (0x18 bytes; matches UnkAttackListNode_800535A4). The pool's
 * own element type is unknown (the original DOL keeps both this node/weak_ptr ctor at USA (GUPE8P)
 * 0x80050B4C/0x80050B90 and BulletCannon's CharaColliAttack copies at 0x80053644/0x80053688). */
class UnkPoolNode_80050B4C {
  public:
    UnkPoolNode_80050B4C() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* 0x00 */ boost::weak_ptr<UnkPoolElement_80050B90> m_value;
    /* 0x08 */ UnkPoolElement_80050B90 *m_ptr;
    /* 0x0C */ UnkPoolNode_80050B4C *m_prev;
    /* 0x10 */ UnkPoolNode_80050B4C *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(UnkPoolNode_80050B4C, 0x18);

/* Shared pool of 0x200 UnkPoolNode_80050B4C nodes (placeholder name; constructor at USA (GUPE8P)
 * 0x80050A7C, destructor at 0x8005097C). Lists view pooled nodes with their own element type. */
class UnkNodePool_8005A91C {
  public:
    /* Allocates an array of capacity nodes and links them into the free list (USA (GUPE8P)
     * 0x80050A7C). Contract: requires capacity >= 1; hangs in an infinite loop if allocation
     * fails. */
    UnkNodePool_8005A91C(s32 capacity = 0x200);
    ~UnkNodePool_8005A91C();

    /* Returns a pooled node to the head of the free list and resets its weak_ptr (name inferred;
     * unchecked contract: assumes m_free is non-null, i.e. at least one free node remains). */
    void Free(UnkAttackListNode_800535A4 *node) {
        UnkPoolNode_80050B4C *poolNode = reinterpret_cast<UnkPoolNode_80050B4C *>(node);
        m_free->m_prev = poolNode;
        poolNode->m_next = m_free;
        poolNode->m_prev = 0;
        m_free = poolNode;
        node->m_value.reset();
        m_used--;
    }

    /* The same for the collision world's nodes (defined in Game/UnkWorldEntry_800C7768.h;
     * out-of-line copy at USA (GUPE8P) 0x800C4B34). */
    inline void Free(UnkWorldEntryNode_800C4D5C *node);

    /* 0x0 */ UnkPoolNode_80050B4C *m_nodes;
    /* 0x4 */ UnkPoolNode_80050B4C *m_free;
    /* 0x8 */ s32 m_capacity;
    /* 0xC */ s32 m_used;
};
CHECK_SIZEOF(UnkNodePool_8005A91C, 0x10);

/* The accessor at USA (GUPE8P) 0x8005A91C returns the pool used by the attack list. */
typedef Sonicteam::System::Singleton<UnkNodePool_8005A91C,
                                     Sonicteam::System::CreateStatic<UnkNodePool_8005A91C> >
    UnkAttackListPoolSingleton;

#endif
