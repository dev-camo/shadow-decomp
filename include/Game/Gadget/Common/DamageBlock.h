#ifndef GAME_GADGET_COMMON_DAMAGEBLOCK_H
#define GAME_GADGET_COMMON_DAMAGEBLOCK_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* DamageBlock (class name from RTTI; the gadget's descriptor is "DAMAGE BLOCK"): shows the
 * DAMAGEBLOCK.BIN model entry that the parameter "kind" selects and attaches its character info
 * to that entry (behaviour inferred). Member names and the names of the non-virtual methods are
 * inferred. */
class DamageBlock : public Gadget {
  public:
    DamageBlock(Task *parent, SetAdapter *owner);
    virtual ~DamageBlock();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests DAMAGEBLOCK.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and the parameter "kind" from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info, turned about the y axis by the character info's
     * rotation (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ s32 m_modelIndex; /* the entry identifier passed to the model lookup */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model; /* owned: the destructor deletes it */
    /* 0x40 */ s32 m_kind;               /* the parameter "kind" */
};
CHECK_SIZEOF(DamageBlock, 0x48);

#endif
