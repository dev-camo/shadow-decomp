#ifndef GAME_SYSTEM_HANDLETABLE_H
#define GAME_SYSTEM_HANDLETABLE_H

#include "Game/System/HandleUser.h"
#include "Game/System/Singleton.h"
#include "Game/System/AllocateMemory.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* A slot of HandleTable (name inferred): the handle that the slot gives out and the HandleUser
 * registered in it, null while the slot is free. Method names are inferred from the bodies. */
struct HandleSlot {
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
    void Release(Handle *handle) {
        handle->m_serial = 0;
        handle->m_index = -1;
        m_user = 0;
    }
    /* The registered user when handle is the slot's current handle, otherwise null (0x80045CCC).
     * Inline (inferred): its copy stands right behind Find, its only caller, here and in the PS2
     * release (0x4672A0), and in front of the table's constructor in the Xbox release (NA
     * 0x1ACD0). */
    HandleUser *Get(Handle handle) {
        if (handle == m_handle) {
            return m_user;
        }
        return 0;
    }

    /* 0x0 */ Handle m_handle;
    /* 0x4 */ HandleUser *m_user;
};
CHECK_SIZEOF(HandleSlot, 0x8);

/* The table that every HandleUser registers in (name inferred; constructor at USA (GUPE8P)
 * 0x80045E58). Each slot keeps its index in its handle; registering a user copies the slot's
 * handle, with a new serial, into the user, so a handle stops finding the user once the slot is
 * given out again. RegisterHandleUser, UnregisterHandleUser and FindHandleUser reach the table
 * through HandleTableSingleton. Method names are inferred from the bodies. */
class HandleTable {
  public:
    enum { SLOT_COUNT = 0x1000 };

    /* Allocates the slots (AllocateMemory), numbers them and leaves them free. The allocation is
     * not checked. */
    HandleTable();
    /* Frees the slots (FreeMemory). */
    ~HandleTable();
    /* Registers user in the first free slot from the cursor on, trying at most SLOT_COUNT + 1
     * slots; the cursor advances past each used slot and wraps at SLOT_COUNT. Returns false when
     * no slot was free (0x80045D84). This function and Unregister return a byte in the Xbox
     * release (NA 0x1ADBF, 0x1ADF8). */
    bool Register(HandleUser *user);
    /* Frees the slot of *handle and resets *handle to its default (0, -1). Returns false when
     * *handle was already invalid (index -1). Requires 0 <= index < SLOT_COUNT otherwise
     * (0x80045D0C). The serial is not compared: a stale handle frees the slot's current
     * user. */
    bool Unregister(Handle *handle);
    /* The user that handle refers to, or null when handle is invalid (index -1) or its slot has
     * been given out again. Requires 0 <= index < SLOT_COUNT otherwise (0x80045C7C). */
    HandleUser *Find(Handle handle);

    /* 0x0 */ HandleSlot *m_slots;
    /* The slot that Register looks at first. */
    /* 0x4 */ s32 m_cursor;

  private:
    /* Copying is disabled in this reconstructed interface: the singleton creates the only table,
     * and a copy would share and later free its slots. Declared and not defined. */
    HandleTable(const HandleTable &);
    HandleTable &operator=(const HandleTable &);
};
CHECK_SIZEOF(HandleTable, 0x8);

/* The accessor, with the creating function expanded in it, is kept from HandleUser.cpp (USA
 * (GUPE8P) 0x80045A00): the constructor is out of line, as for the classes in Singleton.h. */
typedef Sonicteam::System::Singleton<HandleTable, Sonicteam::System::CreateStatic<HandleTable> >
    HandleTableSingleton;

/* A node of HandleListPool (name inferred): a handle and the links of a doubly linked list, as in
 * the game's other node pools. */
struct HandleListNode {
    /* 0x0 */ Handle m_value;
    /* 0x4 */ HandleListNode *m_prev;
    /* 0x8 */ HandleListNode *m_next;
    /* Not accessed by the pool. */
    /* 0xC */ u8 field_0xC[0x4];
};
CHECK_SIZEOF(HandleListNode, 0x10);

/* A pool of list nodes for handles (name inferred): the node array, the first free node, the number
 * of nodes and the number in use, the layout of SharedListPool. Nothing in the game takes nodes
 * from it: SystemModeManager.cpp only creates it at startup. The constructor and destructor are
 * inline (inferred): the original's creating function (USA (GUPE8P) 0x80045B04) calls out-of-line
 * copies of both, kept from HandleListPool.cpp (0x80045BBC and 0x80045B60), which Singleton.h's
 * pattern gives when the constructor is inline. */
class HandleListPool {
  public:
    /* Allocates capacity zeroed nodes (AllocateClearedMemory), resets their handles and links them
     * into the free list. Requires capacity >= 1; hangs in an infinite loop if the allocation
     * fails. AllocateClearedMemory allocates the product of its first two arguments, and the
     * original passes the node size first. The default argument is inferred: the creating function
     * constructs its static pool with 0x80 nodes, and a function-local static object takes no
     * arguments. */
    HandleListPool(s32 capacity = 0x80) {
        if ((m_nodes = static_cast<HandleListNode *>(
                 AllocateClearedMemory(sizeof(HandleListNode), capacity, HEAP_ETC))) == 0) {
            while (true) {
            }
        }
        m_capacity = capacity;
        m_used = 0;
        m_free = m_nodes;

        HandleListNode *node = m_free;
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
    ~HandleListPool() {
        if (m_nodes) {
            FreeMemory(m_nodes);
            m_nodes = 0;
        }
    }

    /* 0x0 */ HandleListNode *m_nodes;
    /* 0x4 */ HandleListNode *m_free;
    /* 0x8 */ s32 m_capacity;
    /* 0xC */ s32 m_used;

  private:
    /* Copying is disabled in this reconstructed interface: the singleton creates the only pool,
     * and a copy would share and later free its nodes. Declared and not defined. */
    HandleListPool(const HandleListPool &);
    HandleListPool &operator=(const HandleListPool &);
};
CHECK_SIZEOF(HandleListPool, 0x10);

/* The accessor (USA (GUPE8P) 0x80045AD0) and the creating function (0x80045B04) are kept from
 * HandleListPool.cpp. */
typedef Sonicteam::System::Singleton<HandleListPool,
                                     Sonicteam::System::CreateStatic<HandleListPool> >
    HandleListPoolSingleton;

#endif
