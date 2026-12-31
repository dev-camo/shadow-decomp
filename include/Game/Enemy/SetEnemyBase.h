#ifndef GAME_ENEMY_SETENEMYBASE_H
#define GAME_ENEMY_SETENEMYBASE_H

#include "Game/Gadget/Gadget.h"
#include "Game/System/Task.h"
#include "Game/System/FileManager.h"
#include "layout_check.h"

/* SetEnemyBase (class name from the name its constructor stores; the RTTI of the classes derived
 * from it lists it as their base): a task registered with a placement owner, laid out like Gadget
 * up to 0x2C. Its functions are ordinary ones of BkLarva's file, defined before BkLarva's: the
 * update (USA (GUPE8P) 0x8018C310) and the destructor (0x8018C3A4) stand behind BkLarva's
 * constructor, and the vtable (0x805308F0) stands behind BkLarva's and not among the weak ones
 * (0x80530878 to 0x805308D3). BkLarvaGenerator's constructor (0x80189F00) expands the constructor.
 * Method names are inferred. */
class SetEnemyBase : public Task {
  public:
    static const char *s_name;

    SetEnemyBase(Task *parent, SetAdapter *owner);
    virtual ~SetEnemyBase();

    /* Finishes the task when there is an owner and its MustFinish or IsOutOfRange returns true;
     * otherwise runs UpdateBody (as Gadget::Update does). */
    virtual void Update(float dt);
    virtual void UpdateBody(float dt) = 0;
    virtual void ResetFromOwner(SetAdapter *owner) = 0;

    /* 0x28 */ SetAdapter *m_owner;
    /* The blocks of the land that contain the owner's position, from TBlockManage::FindBlocks, and
     * their number, which the constructor does not set. BkLarvaGenerator waits until one of them is
     * loaded. The destructor frees the list (names inferred). */
    /* 0x2C */ s32 m_blockCount;
    /* 0x30 */ s16 *m_blocks;
    /* Not set by the constructor (unclassified). */
    /* 0x34 */ u32 field_0x34;
};
CHECK_SIZEOF(SetEnemyBase, 0x38);

#endif
