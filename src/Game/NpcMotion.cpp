/* Player::Npc::NpcMotion (class name from RTTI, base Player::PlayerMotion): the motion task base of
 * the NPCs whose motion files are DoomsEyeMotion.cpp and EggMonitorMotion.cpp. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). Its update helpers follow Player::Shadow::ShadowMotion's
 * (Game/PlayerShadowMotion.cpp) with the owner read from m_npcOwner. */
#include "Game/NpcMotion.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/ClumpUtility.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/MotionControl.h"

namespace Player {
namespace Npc {

NpcMotion::NpcMotion(Task *parent, const boost::shared_ptr<Npc> &owner)
    : PlayerMotion(parent, owner), m_npcOwner(owner) {}

NpcMotion::~NpcMotion() {}

/* Calls UnkSlot14 when the owner's fn_80073A20 is true, or when status bit 0x18 is set and
 * incrementing field_0x3EC gives an odd value; otherwise calls UnkSlot13. Returns true when it
 * called UnkSlot13 (behaviour from the code, as ShadowMotion's fn_800B4754). m_npcOwner must be
 * non-null. The increment reads field_0x3EC, which no constructor sets (see PlayerMotion.h), so
 * its value on the bit 0x18 path is an unresolved precondition. */
bool NpcMotion::UpdateVisibility() {
    bool slot13 = true;
    if (m_npcOwner->fn_80073A20()) {
        slot13 = false;
    }
    if (m_npcOwner->field_0xA8.Test(0x18)) {
        if (++field_0x3EC & 1) {
            slot13 = false;
        }
    }
    if (slot13) {
        UnkSlot13();
    } else {
        UnkSlot14();
    }
    return slot13;
}

/* Once UnkResourceManager_800122D4::GetLoadState gives 3 for the owner's resource key (loaded,
 * inferred), sets up the derived motion (Setup), sets bits 0x47 and 0x46 of the owner's
 * status bits, enters state 0x30 and returns true; returns false until then. m_npcOwner must be
 * non-null and UnkResourceManager_800122D4::Instance must return a live manager. Only when the
 * previous state is not 0x30 does it store 0x30 in field_0x42C and then call the virtual
 * fn_8006CB7C with the previous state; the DoomsEye and EggMonitor overrides then record 0x30 as
 * the previous state (field_0x428) and store the old state back into field_0x42C. */
bool NpcMotion::TrySetup() {
    UnkResourceManager_800122D4 *manager = UnkResourceManager_800122D4::Instance();
    if (manager->GetLoadState(m_npcOwner->fn_80078C4C()) == 3) {
        Setup();
        m_npcOwner->field_0xA8.Set(0x47);
        m_npcOwner->field_0xA8.Set(0x46);
        int state = field_0x42C;
        if (state != 0x30) {
            field_0x42C = 0x30;
            fn_8006CB7C(state, 0.0f);
        }
        return true;
    }
    return false;
}

/* Points the 14 motion records at their matrices: id -1 is field_0x70, id -2 is field_0xA0, and
 * any other id is the transform of that node of the motion work. For a node without a transform
 * the record gets a null matrix and is marked as not owned (the original stores the null result
 * of stMtnGetNodeTransform). Does nothing without motion work.
 * nodeIds must hold 14 ids. */
void NpcMotion::SetNodes(const int *nodeIds) {
    if (field_0x3E8 != 0) {
        for (int i = 0; i < 14; i++) {
            int id = nodeIds[i];
            bool owned = true;
            Matrix34 *matrix;
            switch (id) {
            case -1:
                matrix = &field_0x70;
                break;
            case -2:
                matrix = &field_0xA0;
                break;
            default: {
                MotionTransform *transform = stMtnGetNodeTransform(field_0x3E8, id);
                if (transform == 0) {
                    owned = false;
                }
                /* matrix is MotionTransform's first member (CHECK_OFFSETOF in its header), so
                 * the pointer converts directly and a null transform gives a null matrix. */
                matrix = reinterpret_cast<Matrix34 *>(transform);
                break;
            }
            }
            field_0xD0[i].field_0x0 = matrix;
            field_0xD0[i].field_0x34 = owned;
        }
    }
}

/* Places the motion at the owner: moves the motion root to the owner's position plus vec, builds
 * field_0xA0 from the owner's matrix at 0x198 and its rotation and copies it to field_0x70,
 * applies it to the motion work, places both matrices at the owner (field_0x70 at an offset of
 * (0, 1.2, -1.6) in its own frame) and requests the frame speed, and the current frame while
 * field_0x434 is not negative (then sets it to -1). Requires motion work (field_0x3E8) and a
 * non-null m_npcOwner. */
void NpcMotion::SyncBeforeStep(const Vector3 &vec) {
    fn_800AA404();
    Vector3 root;
    stMtnGetPosition(field_0x3E8, &root);
    root = m_npcOwner->m_position + vec - root;
    stMtnTranslate(field_0x3E8, &root);
    field_0xA0.SetIdentity();
    field_0xA0 *= m_npcOwner->field_0x198;
    field_0xA0.RotateY(m_npcOwner->m_rotation.y);
    field_0xA0.RotateX(m_npcOwner->m_rotation.x);
    field_0xA0.RotateZ(m_npcOwner->m_rotation.z);
    field_0x70 = field_0xA0;
    Matrix34 matrix;
    fn_800163F4(&matrix, &field_0xA0);
    stMtnSetRotationMatrix(field_0x3E8, &matrix);
    Vector3 head;
    head = field_0x70 * Vector3(0.0f, MetersToUnits(0.12f), -MetersToUnits(0.16f));
    fn_8040FA20(&field_0x70, m_npcOwner->m_position + head);
    fn_8040FA20(&field_0xA0, m_npcOwner->m_position);
    field_0x44C = fn_800A9EF8();
    stMtnRequestFrameSpeed(field_0x3E8, 0, field_0x44C);
    if (field_0x434 >= 0.0f) {
        stMtnRequestCurrentFrame(field_0x3E8, 0, field_0x434);
        field_0x434 = -1.0f;
    }
}

/* Moves the owner to the motion root minus vec and stores the move in its field_0xC4. Requires
 * motion work (field_0x3E8) and a non-null m_npcOwner. */
void NpcMotion::SyncAfterStep(const Vector3 &vec) {
    fn_800A9EA0();
    Vector3 position;
    stMtnGetPosition(field_0x3E8, &position);
    m_npcOwner->field_0xC4 = position - vec - m_npcOwner->m_position;
    m_npcOwner->m_position = position - vec;
    fn_800AA0D4();
}

/* Loads the clump that UnkResourceManager_800122D4::GetData gives for resourceKey and index, clones
 * it, wraps the clone with work, puts it in its world and, when the owner has a motion task at
 * 0x230, passes the clone and that task's parameters (PlayerMotion::GetMaterialParam) to
 * SetClumpMaterialParam. Returns the wrapper, or null when work or the resource is null. owner must
 * be non-null and UnkResourceManager_800122D4::Instance must return a live manager. On the attach
 * path the clone goes to the wrapper's constructor (which dereferences it), the world functions and
 * SetClumpMaterialParam without a check, although RpClumpClone can return null; and fn_80169350
 * must give a world index of 0 to 14, because GetWorld indexes its 15-entry world table without a
 * bounds check, and the indexed world must be live when SetClumpWorld adds the clone to it. */
Unk80015A7C *NpcMotion::CreateModel(boost::shared_ptr<PlayerBase> owner, _stMtnPlayWork *work,
                                    int resourceKey, int index) {
    RpClump *clump = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(resourceKey, index));
    Unk80015A7C *model = 0;
    if (work != 0 && clump != 0) {
        clump = RpClumpClone(clump);
        model = new Unk80015A7C(clump, work);
        UnkManager_8003A840 *worlds = UnkManager_8003A840::Instance();
        int worldIndex = fn_80169350(fn_80169364(clump));
        SetClumpWorld(worlds->GetWorld(worldIndex), clump);
        if (owner->field_0x230 != 0) {
            SetClumpMaterialParam(clump, owner->field_0x230->GetMaterialParam());
        }
    }
    return model;
}

/* Removes the model's clump from its world, destroys the model and then the clump. Accepts a null
 * model; a non-null model must hold a live clump. */
void NpcMotion::DestroyModel(Unk80015A7C *model) {
    if (model != 0) {
        RpClump *clump = model->field_0x0;
        RpWorld *world = RpClumpGetWorld(clump);
        if (world != 0) {
            RpWorldRemoveClump(world, clump);
        }
        delete model;
        RpClumpDestroy(clump);
    }
}

} // namespace Npc
} // namespace Player
