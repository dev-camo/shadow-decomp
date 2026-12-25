#ifndef GAME_UNKHANDLETABLE_80045E58_H
#define GAME_UNKHANDLETABLE_80045E58_H

#include "Game/HandleUser.h"
#include "Game/Singleton.h"
#include "Game/AllocateMemory.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* A slot of UnkHandleTable_80045E58 (placeholder name): the handle that the slot gives out and the
 * HandleUser registered in it, null while the slot is free. Method names are inferred from the
 * bodies. */
struct UnkHandleSlot_80045ED8 {
    /* Advances the handle's serial, copies the handle into user's and registers user in the slot
     * (USA (GUPE8P) 0x80045ED8). Requires a live user. */
    void Assign(HandleUser *user);
    /* Resets handle to the default, invalid one and frees the slot. Matching workaround: an
     * inferred inline member (name inferred). The table's Unregister uses the handle's GetIndex
     * twice. The first use is expanded, the second one is a call on the GameCube (0x80045D34) and
     * in the PS2 release (SLUS-21261, 0x4672FC). When a statement is one call of an inline
     * function, both compilers leave the calls in its object expression and in its arguments. The
     * two stores are written out because with a call of the handle's Reset this function stays a
     * call itself. Revisit when the slot's original members are known. */
    void Release(UnkHandle_80039ED4 *handle) {
        handle->m_serial = 0;
        handle->m_index = -1;
        m_user = 0;
    }
    /* The registered user when handle is the slot's current handle, otherwise null (0x80045CCC).
     * Inline (inferred): its copy stands right behind Find, its only caller, here and in the PS2
     * release (0x4672A0), and in front of the table's constructor in the Xbox release (NA
     * 0x1ACD0). */
    HandleUser *Get(UnkHandle_80039ED4 handle) {
        if (handle == m_handle) {
            return m_user;
        }
        return 0;
    }

    /* 0x0 */ UnkHandle_80039ED4 m_handle;
    /* 0x4 */ HandleUser *m_user;
};
CHECK_SIZEOF(UnkHandleSlot_80045ED8, 0x8);

/* The table that every HandleUser registers in (placeholder name; constructor at USA (GUPE8P)
 * 0x80045E58). Each slot keeps its index in its handle; registering a user copies the slot's
 * handle, with a new serial, into the user, so a handle stops finding the user once the slot is
 * given out again. fn_80045A64, fn_800459CC and fn_80045A98 reach the table through
 * UnkHandleTableSingleton_80045A00. Method names are inferred from the bodies. */
class UnkHandleTable_80045E58 {
  public:
    enum { SLOT_COUNT = 0x1000 };

    /* Allocates the slots (AllocateMemory), numbers them and leaves them free. The allocation is
     * not checked. */
    UnkHandleTable_80045E58();
    /* Frees the slots (FreeMemory). */
    ~UnkHandleTable_80045E58();
    /* Registers user in the first free slot from the cursor on, trying at most SLOT_COUNT + 1
     * slots; the cursor advances past each used slot and wraps at SLOT_COUNT. Returns false when
     * no slot was free (0x80045D84). This function and Unregister return a byte in the Xbox
     * release (NA 0x1ADBF, 0x1ADF8). */
    bool Register(HandleUser *user);
    /* Frees the slot of *handle and resets *handle to its default (0, -1). Returns false when
     * *handle was already invalid (index -1). Requires 0 <= index < SLOT_COUNT otherwise
     * (0x80045D0C). The serial is not compared: a stale handle frees the slot's current
     * user. */
    bool Unregister(UnkHandle_80039ED4 *handle);
    /* The user that handle refers to, or null when handle is invalid (index -1) or its slot has
     * been given out again. Requires 0 <= index < SLOT_COUNT otherwise (0x80045C7C). */
    HandleUser *Find(UnkHandle_80039ED4 handle);

    /* 0x0 */ UnkHandleSlot_80045ED8 *m_slots;
    /* The slot that Register looks at first. */
    /* 0x4 */ s32 m_cursor;

  private:
    /* Copying is disabled in this reconstructed interface: the singleton creates the only table,
     * and a copy would share and later free its slots. Declared and not defined. */
    UnkHandleTable_80045E58(const UnkHandleTable_80045E58 &);
    UnkHandleTable_80045E58 &operator=(const UnkHandleTable_80045E58 &);
};
CHECK_SIZEOF(UnkHandleTable_80045E58, 0x8);

/* The accessor, with the creating function expanded in it, is kept from Game/fn_800459CC.cpp
 * (USA (GUPE8P) 0x80045A00): the constructor is out of line, as for the classes in
 * Game/Singleton.h. */
typedef Sonicteam::System::Singleton<UnkHandleTable_80045E58,
                                     Sonicteam::System::CreateStatic<UnkHandleTable_80045E58> >
    UnkHandleTableSingleton_80045A00;

/* A node of UnkHandleListPool_80045BBC (placeholder name): a handle and the links of a doubly
 * linked list, as in the game's other node pools. */
struct UnkHandleListNode_80045BBC {
    /* 0x0 */ UnkHandle_80039ED4 m_value;
    /* 0x4 */ UnkHandleListNode_80045BBC *m_prev;
    /* 0x8 */ UnkHandleListNode_80045BBC *m_next;
    /* Not accessed by the pool. */
    /* 0xC */ u8 field_0xC[0x4];
};
CHECK_SIZEOF(UnkHandleListNode_80045BBC, 0x10);

/* A pool of list nodes for handles (placeholder name): the node array, the first free node, the
 * number of nodes and the number in use, the layout of UnkPtrListPool_80028B30. Nothing in the
 * game takes nodes from it: Game/fn_801E5840.cpp only creates it at startup. The constructor and
 * destructor are inline (inferred): the original's creating function (USA (GUPE8P) 0x80045B04)
 * calls out-of-line copies of both, kept from Game/fn_80045AD0.cpp (0x80045BBC and 0x80045B60),
 * which Game/Singleton.h's pattern gives when the constructor is inline. */
class UnkHandleListPool_80045BBC {
  public:
    /* Allocates capacity zeroed nodes (AllocateClearedMemory), resets their handles and links them
     * into the free list. Requires capacity >= 1; hangs in an infinite loop if the allocation
     * fails. AllocateClearedMemory allocates the product of its first two arguments, and the
     * original passes the node size first. The default argument is inferred: the creating function
     * constructs its static pool with 0x80 nodes, and a function-local static object takes no
     * arguments. */
    UnkHandleListPool_80045BBC(s32 capacity = 0x80) {
        if ((m_nodes = static_cast<UnkHandleListNode_80045BBC *>(AllocateClearedMemory(
                 sizeof(UnkHandleListNode_80045BBC), capacity, HEAP_ETC))) == 0) {
            while (true) {
            }
        }
        m_capacity = capacity;
        m_used = 0;
        m_free = m_nodes;

        UnkHandleListNode_80045BBC *node = m_free;
        for (s32 i = 0; i < capacity; i++, node++) {
            node->m_value.Reset();
            if (i == 0) {
                node->m_prev = 0;
            } else {
                node->m_prev = node - 1;
            }
            if (i == capacity - 1) {
                node->m_next = 0;
            } else {
                node->m_next = node + 1;
            }
        }
    }

    /* Frees the node array (FreeMemory). */
    ~UnkHandleListPool_80045BBC() {
        if (m_nodes != 0) {
            FreeMemory(m_nodes);
            m_nodes = 0;
        }
    }

    /* 0x0 */ UnkHandleListNode_80045BBC *m_nodes;
    /* 0x4 */ UnkHandleListNode_80045BBC *m_free;
    /* 0x8 */ s32 m_capacity;
    /* 0xC */ s32 m_used;

  private:
    /* Copying is disabled in this reconstructed interface: the singleton creates the only pool,
     * and a copy would share and later free its nodes. Declared and not defined. */
    UnkHandleListPool_80045BBC(const UnkHandleListPool_80045BBC &);
    UnkHandleListPool_80045BBC &operator=(const UnkHandleListPool_80045BBC &);
};
CHECK_SIZEOF(UnkHandleListPool_80045BBC, 0x10);

/* The accessor (USA (GUPE8P) 0x80045AD0) and the creating function (0x80045B04) are kept from
 * Game/fn_80045AD0.cpp. */
typedef Sonicteam::System::Singleton<UnkHandleListPool_80045BBC,
                                     Sonicteam::System::CreateStatic<UnkHandleListPool_80045BBC> >
    UnkHandleListPoolSingleton_80045AD0;

#endif
