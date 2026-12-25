#ifndef GAME_DIABLONPARTSMODELBASE_H
#define GAME_DIABLONPARTSMODELBASE_H

#include "Game/DiablonPartsBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct _stMtnPlayWork;

namespace Boss {
namespace Diablon {
namespace Parts {

/* An entry of a model's motion table (type and member names inferred). The model code (USA
 * (GUPE8P) 0x802DA880, 0x802DB03C) plays motion plus the base index of the model's motion set, or
 * no motion when motion is negative. When it selects an entry it also copies field_0x4 into the
 * model object at 0x1C (0x802DA9CC-0x802DA9D0, 0x802DB184-0x802DB188); its purpose is unknown. */
struct UnkDiablonModelMotion_80501A2C {
    /* 0x0 */ s32 motion;
    /* 0x4 */ s32 field_0x4;
};
CHECK_SIZEOF(Boss::Diablon::Parts::UnkDiablonModelMotion_80501A2C, 0x8);

/* The description of a model that a ModelBase passes to its model object (type and member names
 * inferred; Body's is at USA 0x80501B38). field_0x0 is passed with the diablon's resource key to
 * UnkResourceManager_800122D4::GetData (0x802DB334); a negative field_0x4 leaves the model without
 * a motion player (0x802DAE9C). The model keeps motions and motionCount (0x802DAE90-0x802DAEA8),
 * and looks up each of the nodeCount ids in nodeIds with objClumpGetFrameFromNodeID (0x802DAC70).
 * The North American Xbox release prints an id that is not there as NodeID (0x10D0F0). */
struct UnkDiablonModelDesc_80501B38 {
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ const UnkDiablonModelMotion_80501A2C *motions;
    /* 0x0C */ s32 motionCount;
    /* 0x10 */ const s32 *nodeIds;
    /* 0x14 */ s32 nodeCount;
};
CHECK_SIZEOF(Boss::Diablon::Parts::UnkDiablonModelDesc_80501B38, 0x18);

/* The 0x38-byte model object that a ModelBase owns (constructor USA 0x802DB4D0, type name a
 * placeholder), defined in DiablonPartsModelBase.cpp. */
class UnkDiablonModel_802DB4D0;

/* Boss::Diablon::Parts::ModelBase (class name from RTTI, with PartsBase as its only base): a part
 * with a model, the base of Body, ChargeMeter, Head and Shoulder. The constructor (USA
 * 0x802DAB6C) creates the model object from desc and, when rootMatrix is not null, gives it
 * rootMatrix as the matrix it follows. Its vtable (0x80558D0C) replaces the destructor (0x802DAA94)
 * and Update (0x802DA9F8) and keeps PartsBase's OnAction. The methods below are defined in the
 * same file and keep placeholder names; their behaviour is from their bodies, and the pointer and
 * reference spellings are inferred. */
class ModelBase : public PartsBase {
  public:
    ModelBase(PartsBase *parent, const char *name, const boost::shared_ptr<Diablon> &diablon,
              const UnkDiablonModelDesc_80501B38 *desc, Matrix34 *rootMatrix);
    virtual ~ModelBase();
    /* Updates the model and its motion player and copies the player's work flags 0 to 15 into the
     * motion flags. */
    virtual void Update(float dt);

    /* The model's motion flags. */
    UnkBitFlags_80014E04 *fn_802DA7AC();
    /* The matrix of the frame with this index in the description's nodeIds. index is signed and not
     * checked (0x802DB3FC): it must be in [0, nodeCount). The function's counterpart in the North
     * American Xbox release (0x10CF90) names it in a message about a wrong index. */
    Matrix34 *GetFrameMatrix(int index);
    /* Sets the matrix the model follows (borrowed; it must outlive the model or be replaced). */
    void fn_802DA7DC(Matrix34 *rootMatrix);
    /* The matrix the model follows: the constructor's rootMatrix, which it stores through
     * fn_802DA7DC (0x802DABD0), or null when that was null. */
    Matrix34 *fn_802DA7E8();
    /* The model's current motion index (its word 0x18). fn_802DA880 plays a motion only when it
     * differs from this index and then stores it there; it also stores -1 there when it clears
     * motion flag 18 (0x802DA8E8). */
    int fn_802DA800();
    /* The model's motion player, null when the description has no motion set. */
    _stMtnPlayWork *fn_802DA7F4();
    /* Sets the blend ratio of player id 0 of the motion player to ratio (nothing without a motion
     * player). */
    void fn_802DA80C(float ratio);
    /* Plays motion as fn_802DA880 does, then, when a blend with target 1 can be prepared
     * (0x802DB19C), requests blendMotion's motion on player id 0 and sets motion flag 18. Without
     * a motion player the preparation fails and nothing more happens. blendMotion indexes the
     * motion table directly (0x802DB1A8): it must then be in [0, motionCount). */
    void fn_802DA838(int motion, int blendMotion, float frames);
    /* Unless motion flag 18 is set: prepares a blend with target 2, ignoring its result
     * (0x802DB264), requests motion on player id 0 (0x802DB284), passes arg to
     * stMtnRequestNodeBlendRatio, sets the frame speed and sets motion flag 17. Without a motion
     * player the motion calls do nothing, but flag 17 is still set. motion indexes the motion table
     * directly (0x802DB268): it must be in [0, motionCount). This path also reads the second float
     * behind the diablon's field_0x60 (0x802DB2CC-0x802DB2D4), which must point at live storage. */
    void fn_802DA85C(int motion, int arg);
    /* motion must not be negative: only its upper bound is checked.
     * When motion is below the description's motionCount and the model has a motion player:
     * clears motion flag 18 and forgets the current motion when flag 18 is set, aborts the
     * player's blend and clears flag 17 when flag 17 is set, then, unless motion is the current
     * one, requests it on player id 0, blended in over frames (a blend with target 0) when
     * frames is above 1. */
    void fn_802DA880(int motion, float frames);

    /* 0x24 */ boost::scoped_ptr<UnkDiablonModel_802DB4D0> m_model;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ModelBase, 0x28);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
