#ifndef GAME_GADGET_COMMON_CONTAINERUNBREAK_H
#define GAME_GADGET_COMMON_CONTAINERUNBREAK_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Common/ContainerBehavior.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Container {

/* Container::ContainerUnbreak (class name from RTTI, with Task and Gadget as its bases; the
 * gadget's descriptor is "UNBRK_CONTAINER"): a container that is a plain Gadget, not a
 * GadgetPickup::PickupBase like ContainerNormal (see Container.h). It passes its "kind"
 * parameter to its model and moves the model with a ContainerBehavior (see
 * ContainerBehavior.h); its command handler only reacts to the SetTransparentCommand
 * (behaviour inferred from the code). Method, member and constant names are inferred. */
class ContainerUnbreak : public Gadget {
  public:
    /* The values of m_state (names inferred; the first two as in ContainerNormal). Only STATE_START
     * and STATE_WAITING are entered by this class's code; the update has nothing to do in
     * STATE_UNUSED_2. */
    enum State {
        /* Entered by the constructor and ReadOwner. */
        STATE_START = 0,
        /* Entered by the update in STATE_START. */
        STATE_WAITING = 1,
        STATE_UNUSED_2 = 2,
        /* The update calls SetAdapter::Deactivate on m_owner and finishes the task. */
        STATE_FINISHED = 3
    };

    /* Zeroes m_kind and copies the owner's parameter block into it (SetAdapter::GetParams with 4
     * bytes, which copies only when the block has that size); builds m_charInfo
     * (CreateGadgetCharInfo with ID_CONTAINER) and its command unit, installs OnCommand as the
     * command unit's handler, loads the model from CONTAINERUNBREAK.BIN (CreateGadgetModelInfo with
     * RESOURCE_COMMON_GADGET), copies m_kind to m_modelKind and passes it with 1 to the model's
     * CreateModel, tries to attach m_charInfo to the model's "col" node (EnableCollisionSetting;
     * its result, false for example when the weak pointer has expired or no node has that name, is
     * ignored), enters STATE_START and calls ReadOwner with m_owner and UpdateModelMatrix. */
    ContainerUnbreak(Task *parent, SetAdapter *owner);
    virtual ~ContainerUnbreak();
    /* Advances the model when there is one, then by state: STATE_START, when m_behavior is null,
     * allocates a ContainerBehavior and constructs it at m_charInfo's position (with a copy of the
     * model pointer) only when the allocation succeeds, storing the result (null on failure) in
     * m_behavior; when m_behavior exists it resets it to m_charInfo's position and rotation. Either
     * way STATE_START then enters STATE_WAITING unconditionally. STATE_WAITING, while there is a
     * behaviour, lowers m_charInfo's position y by 10, passes the position and rotation to the
     * behaviour, updates it, copies its position back and raises y by 10 again; STATE_FINISHED
     * calls SetAdapter::Deactivate on m_owner and finishes the task. Last it calls
     * UpdateModelMatrix. */
    virtual void UpdateBody(float dt);
    /* Calls ReadOwner. When there is a model: if m_kind differs from m_modelKind, stores the result
     * of the model's ChangeModel(m_kind, 0) in m_modelKind and in m_kind and passes m_kind to
     * SetAdapter::SetParams with 4 bytes, which writes it to the owner's parameter block only when
     * the block has that size (and otherwise flags the owner); the two fields are updated either
     * way. Then it calls UpdateModelMatrix and the model's DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* The descriptor's factory: creates the gadget under the Gadget root (only when the allocation
     * succeeds; the result is not kept). */
    static void Create(SetAdapter *owner);
    /* Requests CONTAINERUNBREAK.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation (SetAdapter::GetPosition, SetAdapter::GetRotation)
     * to m_charInfo and its parameter block into m_kind (SetAdapter::GetParams with 4 bytes, as in
     * the constructor), raises the position y by 10 and enters STATE_START. It does not test
     * m_charInfo for null. */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, places it at m_charInfo's position, turned about the y axis by the
     * rotation's y (x and z are not used). */
    void UpdateModelMatrix();
    /* m_charInfo's command handler. A SetTransparentCommand passes its alpha to the model's
     * SetOpacity when it is below 1 and calls the model's ResetOpacity otherwise (each only when
     * there is a model); every other command is ignored. It does not set a bit in the command's
     * flags. */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The gadget's one parameter, "kind" (name from its parameter table). The constructor passes it
     * to the model's CreateModel (a lookup by id; the result is not used) and ResetFromOwner to its
     * ChangeModel (an index; see there for the values that it accepts). */
    /* 0x40 */ s32 m_kind;
    /* The kind last passed to the model (in ResetFromOwner, the index that ChangeModel
     * returned). */
    /* 0x44 */ s32 m_modelKind;
    /* 0x48 */ boost::shared_ptr<ContainerBehavior> m_behavior;
    /* 0x50 */ State m_state;

  private:
    /* Reconstruction safeguard: Task's constructor links the task into its parent's children (when
     * it has a parent), and the constructor binds OnCommand to this object in m_charInfo's command
     * unit, so a member-wise copy would keep the original's tree links and share m_charInfo, whose
     * handler still calls the original. Declared and not defined. */
    ContainerUnbreak(const ContainerUnbreak &);
    ContainerUnbreak &operator=(const ContainerUnbreak &);
};
CHECK_SIZEOF(ContainerUnbreak, 0x58);

} // namespace Container

#endif
