#ifndef GAME_GADGET_COMMON_BLOCKCHANGE_H
#define GAME_GADGET_COMMON_BLOCKCHANGE_H

#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/Gadget.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the BlockChange descriptor's table, whose entry names give
 * the member names. ReadOwner (called by the constructor, and by Update in a branch that never
 * runs in this build) writes them, and only when the owner's parameter block is 0x1C bytes
 * (SetAdapter::GetParams compares the size at 0x800C9DD4). */
struct BlockChangeParams {
    /* "Type"; this file does not read it */
    /* 0x00 */ s32 type;
    /* "On/Off" */
    /* 0x04 */ s32 onOff;
    /* "Radius": the collision sphere's radius */
    /* 0x08 */ float radius;
    /* The four "BLOCK" entries; ProcessHits skips negative values. */
    /* 0x0C */ s32 blocks[4];
};
CHECK_SIZEOF(BlockChangeParams, 0x1C);

/* BlockChange (class name from RTTI, with Task as its only base; the descriptor's name is also
 * "BlockChange"): a task, derived from Task directly, that keeps a collision sphere of the "Radius"
 * parameter at the owner's position. For each hit whose collision object and owning character info
 * (CharaColliManager::GetOwner) both still exist, when that character info's category is
 * CATEGORY_PLAYER, it is a Player::Player and its m_userID is 0 or more (no upper bound is
 * checked), and TBlockManage has a manager in that slot, each "BLOCK" value that is not negative is
 * passed to the manager's RequestBlock, with REQUEST_INSIDE when "On/Off" is not 0 and
 * REQUEST_OUTSIDE when it is 0 (behaviour inferred). Method names marked "(name inferred)" and the
 * member names are not original. */
class BlockChange : public Task {
  public:
    BlockChange(Task *parent, SetAdapter *owner);
    /* When there is a collision object, passes it to CharaColliManager::Release; then releases the
     * owner as m_owner describes. */
    virtual ~BlockChange();
    /* With an owner: when SetAdapter::IsEditing and SetAdapter::IsChanged are both true, re-reads
     * the position and the parameters, moves m_colli to the position and sets its radius (m_colli
     * is not checked) and calls SetAdapter::ClearChanged (SetAdapter::IsEditing is always false in
     * this build, see Gadget.h, so this step never runs); then, when SetAdapter::MustFinish or else
     * SetAdapter::IsOutOfRange is true for the owner, finishes the task and returns without calling
     * ProcessHits. Otherwise, and always without an owner, it calls ProcessHits in the same
     * update. */
    virtual void Update(float dt);

    /* Creates the task under the Gadget root when its allocation succeeds (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position into m_position and its parameter block into m_params (see
     * BlockChangeParams) (name inferred). */
    void ReadOwner(SetAdapter *owner) {
        owner->GetPosition(&m_position);
        owner->GetParams(&m_params, sizeof(m_params));
    }
    /* Walks the hits of m_colli (which is not checked) and acts on the qualifying character infos
     * as the class comment describes (name inferred). The float is the time step that Update
     * passes; the function does not use it. */
    void ProcessHits(float dt);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* Set by the constructor only when its owner argument is not null; the constructor passes it to
     * ReadOwner either way. The destructor releases it (SetAdapter::DetachTask) and clears it when
     * it is set. */
    /* 0x34 */ SetAdapter *m_owner;
    /* 0x38 */ BlockChangeParams m_params;
    /* 0x54 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(BlockChange, 0x60);
CHECK_SIZEOF_PS2(BlockChange, 0x70);

#endif
