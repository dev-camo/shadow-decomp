#ifndef GAME_GADGET_COMMON_CAGE_H
#define GAME_GADGET_COMMON_CAGE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the CAGE descriptor's table, whose entry names give the
 * member names. The constructor stores the defaults the gadget starts with. */
struct CageParams {
    /* The values of model, named after the model entries "bk" and "gun" of CASE.BIN. */
    enum Model { MODEL_BK = 0, MODEL_GUN = 1 };

    CageParams() : model(MODEL_BK), scaleX(1.0f), scaleY(1.0f), scaleZ(1.0f) {}

    /* 0x00 */ s32 model; /* Model */
    /* 0x04 */ float scaleX;
    /* 0x08 */ float scaleY;
    /* 0x0C */ float scaleZ;
};
CHECK_SIZEOF(CageParams, 0x10);

namespace Cage {

/* Cage::Cage (class name from RTTI; the gadget's descriptor is "CAGE"): a gadget of the CASE.BIN
 * model, scaled by the "scale" parameters (behaviour inferred). Member and method names are
 * inferred.
 *
 * The model's collision callback reads the switch of m_comId (SwitchManager) at each call: while it
 * is off, every gadget that touches the cage is sent a BindCommand with the cage's character info;
 * once it is on, a ReleaseCommand instead (BindOrRelease).
 *
 * Each update first advances the model when there is one (GadgetModelInfo::Update, which can run
 * the collision callback), then, in STATE_CLOSED only, once the switch is on: sets STATE_OPEN; when
 * there is a model, requests the motion of the loaded entry, calls the model's
 * DisableAllCollisionSettings, attempts to create the collision of the open cage for the character
 * info (EnableCollisionSetting, whose result is ignored), and passes its id with s_openSizes'
 * factors for the loaded entry times the scale parameters to the model's SetCollisionSize and with
 * the y product as an offset to its SetCollisionOffset (both do nothing when there is no such
 * collision); then requests SE_CN02_BKCAGE for MODEL_BK or SE_CN01_GUNCAGE for MODEL_GUN (any other
 * value requests none; AudioManager::Play plays nothing when its sound setup returns null), whether
 * or not there is a model. Every update ends by placing the model when there is one. CopyFromOwner
 * sets STATE_CLOSED; nothing else stores a state, so STATE_OPEN lasts until the next
 * ResetFromOwner. */
class Cage : public Gadget {
  public:
    /* The values of m_state (names inferred: the data of CASE.BIN calls the collisions that the
     * update creates for STATE_OPEN "bk_open" and "gun_open"). Nothing stores the unused ones. */
    enum State { STATE_CLOSED = 0, STATE_UNUSED_1 = 1, STATE_OPEN = 2, STATE_UNUSED_3 = 3 };

    Cage(Task *parent, SetAdapter *owner);
    virtual ~Cage();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CASE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation, parameters (SetAdapter::GetParams, only when the
     * owner's parameter block has their size) and com id, and sets STATE_CLOSED (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model, when there is one, at the character info's position, turned by its y, x
     * and z rotations in that order and scaled by the scale parameters (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback (name inferred; behaviour in the class comment). */
    void OnCollision(ColliDetectArgs &args);
    /* When there is a model, multiplies the bounding sphere radius of every atomic of its parts'
     * clumps by scale X, replaced by scale Y and then by scale Z when scale < that parameter (the
     * greatest of the three unless one is NaN) (name inferred). */
    void ScaleBoundingSpheres();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ CageParams m_params;
    /* 0x50 */ State m_state;
    /* 0x54 */ s32 m_loadedModel; /* the model entry the model was set up with */
    /* 0x58 */ u8 m_comId;        /* the owner's com id (SetAdapter::GetComId) */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(Cage, 0x60);

} // namespace Cage

#endif
