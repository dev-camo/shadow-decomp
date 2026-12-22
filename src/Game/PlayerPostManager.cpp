/* The file name and the task's class name come from the RTTI name
 * @unnamed@PlayerPostManager_cpp@::PostManageTask. Function names other than Update are
 * placeholders. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerPostManager.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerManage.h"
#include "Game/TVehicleBase.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_80074194.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using PJSCamera::PJSCameraTargetInfo;
using Player::PlayerBase;

namespace {

/* Runs after the players every frame and hands each player's camera target to the camera
 * manager. */
class PostManageTask : public Task {
  public:
    PostManageTask(Task *parent) : Task(parent) {
        m_name = "PlayerPostManager";
    }
    virtual ~PostManageTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(PostManageTask, 0x28);

void fn_80297798();

PostManageTask::~PostManageTask() {}

void PostManageTask::Update(float dt) {
    fn_80297798();
}

/* Passes info to the target info of the camera manager's entry index (UnkSlot1 copies it).
 * Unchecked contract: the entry exists and its target info at 0xF4 is live. */
void fn_802979D0(UnkManager_80009548 *manager, int index, const PJSCameraTargetInfo *info) {
    fn_8000D0F0(manager, index)->field_0xF4->UnkSlot1(info);
}

/* For players 0 and 1 that are live, fills a camera target info from the player, or from the
 * vehicle the player drives (position and the vector at 0x18), and passes it to the camera
 * manager's entry with the index in the player's word at 0x54. The two-component vector at 0x4C
 * comes from fn_8006F8D0's object unless lbl_8057D6A0.field_0xA8.field_0x20 or bit 0x2A of the
 * player's bit set is set.
 * Unchecked contract: a live character info is a PlayerBase, and a driven vehicle is live. */
void fn_80297798() {
    UnkManager_80074194 *players = UnkManager_80074194::Instance();
    /* The original tests the player index with bne, as for i != 2 (i < 2 gives blt). */
    for (int i = 0; i != 2; i++) {
        boost::weak_ptr<CharInfo> weak = fn_800A8C54(players, i);
        if (!weak.expired()) {
            boost::shared_ptr<CharInfo> character = weak.lock();
            boost::shared_ptr<PlayerBase> player =
                boost::dynamic_pointer_cast<PlayerBase>(character);

            PJSCameraTargetInfo info;
            if (player->field_0x258.expired()) {
                info.field_0x0 = player->m_position;
                info.field_0xC = player->field_0x18;
            } else {
                boost::shared_ptr<Vehicle::TVehicleBase> vehicle = player->field_0x258.lock();
                info.field_0x0 = vehicle->m_position;
                info.field_0xC = vehicle->field_0x18;
            }
            info.field_0x18 = fn_80079698(player.get());
            info.field_0x24 = fn_800796DC(player.get());
            info.field_0x30 = player->field_0xE8;
            info.field_0x40 = player->field_0xA8;
            if (!lbl_8057D6A0.field_0xA8.field_0x20 &&
                !fn_8006CD78(player->field_0xA8.field_0x0, 0x2A)) {
                /* Matching workaround: operator->() is called explicitly because the original
                 * calls shared_ptr<PlayerBase>::operator-> out of line here (USA (GUPE8P)
                 * 0x80297954); player.get() calls the weak get() instead. Revisit if the
                 * original form of this call is found. */
                info.field_0x4C = fn_8006F8D0(player.operator->())->field_0x8;
            }
            /* Matching workaround: the manager is named before the call because the original
             * loads the player's word at 0x54 after Instance returns; with Instance() written in
             * the argument list the player pointer is kept in r23 across the call, and the
             * member-call form gives the same. Revisit if the original call form is found. */
            UnkManager_80009548 *cameras = UnkManager_80009548::Instance();
            fn_802979D0(cameras, player->field_0x54, &info);
        }
    }
}

} // namespace

Task *fn_8029773C(Task *parent) {
    return new PostManageTask(parent);
}
