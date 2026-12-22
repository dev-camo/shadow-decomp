/* ElecCircuitExit (class name from RTTI): the exit gadget of the electric circuit puzzle.
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order: game C++ is compiled with deferred inlining, which
 * emits a file's functions last-defined first. */
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SharedConstants.h"
#include "Game/UnkState_802C7FC0.h"
#include "Game/GadgetCharCollision.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <cstring>
#include "layout_check.h"

/* fn_802C8068 precedes the gadget in this unit; its owning class and real (C++) link name are
 * unknown, so it keeps its placeholder name through C linkage. */

class ElecCircuitExit : public Gadget {
  public:
    ElecCircuitExit(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~ElecCircuitExit();
    virtual void UpdateBody(float dt);
    virtual void fn_800CBC1C(float);
    /* Re-reads the owner's settings (name inferred). */
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* Creates the exit gadget under task layer 11 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* Copies the owner's position, rotation and byte setting into the gadget (name inferred). */
    void CopyFromOwner(UnkGadgetOwner_800C9CD0 *owner);
    void fn_802C8158();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ u8 field_0x38; /* copied from the owner */
    /* 0x3C */ boost::shared_ptr<GadgetCharCollision> field_0x3C;
    /* 0x44 */ boost::weak_ptr<CharInfo> field_0x44;
    /* 0x4C */ u32 field_0x4C;
};
CHECK_SIZEOF(ElecCircuitExit, 0x50);

const char *ElecCircuitExit::s_name = "ElecCircuitExit";

/* Three angles (in radians) built at startup; nothing in this unit reads them (purpose unknown). */
static Fn8040Vector3 lbl_80584590(0.5f * lbl_805FAD38, 0.0f, 0.0f);

ElecCircuitExit::ElecCircuitExit(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CB88(0x59, 4, "ElecCircuitExit");
    CopyFromOwner(m_owner);
}

ElecCircuitExit::~ElecCircuitExit() {}

void ElecCircuitExit::UpdateBody(float dt) {}

void ElecCircuitExit::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    CopyFromOwner(owner);
}

void ElecCircuitExit::fn_800CBC1C(float) {
    fn_802C8158();
}

void ElecCircuitExit::fn_802C8158() {
    if (field_0x3C.get() != 0) {
        fn_8015BE64(field_0x3C.get());
    }
}

void ElecCircuitExit::CopyFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9E60(owner, &field_0x38);
}

extern "C" void fn_802C8100(void) {}

extern "C" void fn_802C80FC(void) {}

void ElecCircuitExit::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new ElecCircuitExit(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

GadgetTypeInfo lbl_80557B00 = {
    "ELEC_EXIT", fn_802C8100, fn_802C80FC, ElecCircuitExit::Create, 0, 0, 0x7EA, 1, 0, 10, 0,
};

/* Returns the frame's world matrix as a Fn8040Matrix34. The return by value is inferred: its five
 * callers in USA (GUPE8P), in code that is not recovered yet, pass the address of a stack slot as
 * the first argument. */
extern "C" Fn8040Matrix34 fn_802C8068(RwFrame *frame) {
    RwMatrix *ltm = RwFrameGetLTM(frame);
    return fn_800635A4(ltm);
}

void UnkState_802C7FC0::fn_802C8034() {
    saved.field_0x0 = cur.field_0x0;
    saved.field_0x4 = cur.field_0x4;
    saved.field_0x8 = cur.field_0x8;
    saved.field_0xC = cur.field_0xC;
    saved.field_0x10 = cur.field_0x10;
    dirty = false;
}

void UnkState_802C7FC0::fn_802C7FF0() {
    memset(&cur, 0, sizeof(cur));
    fn_802C8034();
    index = -1;
}

UnkState_802C7FC0::UnkState_802C7FC0() {
    fn_802C7FF0();
}
