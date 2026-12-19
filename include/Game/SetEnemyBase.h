#ifndef GAME_SETENEMYBASE_H
#define GAME_SETENEMYBASE_H

#include "Game/Gadget.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "layout_check.h"

/* SetEnemyBase (class name from the name its constructor stores; the RTTI of the classes derived
 * from it lists it as their base): a task registered with a placement owner, laid out like Gadget
 * up to 0x2C. Its constructor and destructor are inline: BkLarvaGenerator's constructor
 * (0x80189F00, USA (GUPE8P)) expands the constructor, and BkLarva's file holds the destructor
 * (0x8018C3A4, USA) and the update (0x8018C310, USA). Method names are inferred. */
class SetEnemyBase : public Task {
  public:
    static const char *s_name;

    SetEnemyBase(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Task(parent) {
        m_name = s_name;
        m_owner = 0;
        m_buffer = 0;
        if (owner != 0) {
            m_owner = owner;
            fn_800C9CD0(m_owner, this);
        }
    }

    virtual ~SetEnemyBase() {
        if (m_buffer != 0) {
            fn_80049B34(m_buffer);
        }
        if (m_owner != 0) {
            fn_800C9BE8(m_owner);
            m_owner = 0;
        }
    }

    /* Marks the task finished (flag 0x01) when either owner query is true; otherwise runs
     * UpdateBody (as Gadget::Update does). */
    virtual void Update(float dt) {
        if (m_owner != 0) {
            if (fn_800C9A64(m_owner)) {
                m_flags |= 1;
                return;
            }
            if (fn_800C996C(m_owner)) {
                m_flags |= 1;
                return;
            }
        }
        UpdateBody(dt);
    }

    virtual void UpdateBody(float dt) = 0;
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) = 0;

    /* 0x28 */ UnkGadgetOwner_800C9CD0 *m_owner;
    /* Not set by the constructor (unclassified). */
    /* 0x2C */ u32 field_0x2C;
    /* Freed with fn_80049B34 by the destructor when set (contents unknown). */
    /* 0x30 */ void *m_buffer;
    /* Not set by the constructor (unclassified). */
    /* 0x34 */ u32 field_0x34;
};
CHECK_SIZEOF(SetEnemyBase, 0x38);

#endif
