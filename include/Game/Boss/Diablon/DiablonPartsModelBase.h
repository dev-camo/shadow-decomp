#ifndef GAME_BOSS_DIABLON_DIABLONPARTSMODELBASE_H
#define GAME_BOSS_DIABLON_DIABLONPARTSMODELBASE_H

#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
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
struct ModelMotion {
    /* 0x0 */ s32 motion;
    /* 0x4 */ s32 field_0x4;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ModelMotion, 0x8);

/* The description of a model that a ModelBase passes to its Model (type and member names inferred;
 * Body's is at USA 0x80501B38). clumpResourceId is passed with the diablon's resource key to
 * ResourceManager::GetData (0x802DB334); a negative boneResourceId leaves the model without a
 * motion player (0x802DAE9C). The model keeps motions and motionCount (0x802DAE90-0x802DAEA8), and
 * looks up each of the nodeCount ids in nodeIds with objClumpGetFrameFromNodeID (0x802DAC70). The
 * North American Xbox release prints a missing id in "Model initialize_frame()" (0x10D0F0). */
struct ModelDesc {
    /* 0x00 */ s32 clumpResourceId;
    /* 0x04 */ s32 boneResourceId;
    /* 0x08 */ const ModelMotion *motions;
    /* 0x0C */ s32 motionCount;
    /* 0x10 */ const s32 *nodeIds;
    /* 0x14 */ s32 nodeCount;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ModelDesc, 0x18);

/* The 0x38-byte model object that a ModelBase owns (constructor USA 0x802DB4D0; class name from
 * the North American Xbox release message "Model initialize_frame()", 0x10D0F0), defined in
 * DiablonPartsModelBase.cpp. */
class Model;

/* Boss::Diablon::Parts::ModelBase (class name from RTTI, with PartsBase as its only base): a part
 * with a model, the base of Body, ChargeMeter, Head and Shoulder. The constructor (USA 0x802DAB6C)
 * creates the Model from desc and, when rootMatrix is not null, gives it rootMatrix as the matrix
 * it follows. Its vtable (0x80558D0C) replaces the destructor (0x802DAA94) and Update (0x802DA9F8)
 * and keeps PartsBase's OnAction. Method names other than GetFrameMatrix are inferred from their
 * bodies and callers; parameter and return spellings are inferred. */
class ModelBase : public PartsBase {
  public:
    ModelBase(PartsBase *parent, const char *name, const boost::shared_ptr<Diablon> &diablon,
              const ModelDesc *desc, Matrix34 *rootMatrix);
    virtual ~ModelBase();
    /* Updates the model and its motion player and copies the player's work flags 0 to 15 into the
     * motion flags. */
    virtual void Update(float dt);

    /* The model's motion flags (name inferred). */
    BitSet32 *GetFlags();
    /* The matrix of the frame with this index in the description's nodeIds. index is signed and not
     * checked (0x802DB3FC): it must be in [0, nodeCount). The function's counterpart in the North
     * American Xbox release (0x10CF90) names it in a message about a wrong index. */
    Matrix34 *GetFrameMatrix(int index);
    /* Sets the matrix the model follows (borrowed; it must outlive the model or be replaced; name
     * inferred). */
    void SetRootMatrix(Matrix34 *rootMatrix);
    /* The matrix the model follows: the constructor's rootMatrix, which it stores through
     * SetRootMatrix (0x802DABD0), or null when that was null (name inferred). */
    Matrix34 *GetRootMatrix();
    /* The model's current motion index (its word 0x18; name inferred). PlayMotion plays a motion
     * only when it differs from this index and then stores it there; it also stores -1 there when
     * it clears Model::FLAG_SYNC_BLEND (0x802DA8E8). */
    int GetMotion();
    /* The model's motion player, null when the description has no motion set (name inferred). */
    _stMtnPlayWork *GetPlayWork();
    /* Sets the blend ratio of player id 0 of the motion player to ratio (nothing without a motion
     * player; name inferred). */
    void SetBlendRatio(float ratio);
    /* Plays motion as PlayMotion does, then, when a ST_MTN_BLEND_TYPE_SYNC blend can be prepared
     * (0x802DB19C), requests blendMotion's motion on player id 0 and sets Model::FLAG_SYNC_BLEND
     * (name inferred). Without a motion player the preparation fails and nothing more happens.
     * blendMotion indexes the motion table directly (0x802DB1A8): it must then be in
     * [0, motionCount). */
    void PlayBlend(int motion, int blendMotion, float frames);
    /* Unless Model::FLAG_SYNC_BLEND is set: prepares a ST_MTN_BLEND_TYPE_PARA blend, ignoring its
     * result (0x802DB264), requests motion on player id 0 (0x802DB284), passes nodeId to
     * stMtnRequestNodeBlendRatio, sets the frame speed and sets Model::FLAG_NODE_BLEND (name
     * inferred). Without a motion player the motion calls do nothing, but Model::FLAG_NODE_BLEND
     * is still set. motion indexes the motion table directly (0x802DB268): it must be in
     * [0, motionCount). This path also reads the scale of the diablon's m_frameTime
     * (0x802DB2CC-0x802DB2D4), which must point at live storage. */
    void PlayNodeBlend(int motion, int nodeId);
    /* motion must not be negative: only its upper bound is checked (name inferred).
     * When motion is below the description's motionCount and the model has a motion player:
     * clears Model::FLAG_SYNC_BLEND and forgets the current motion when it is set, aborts the
     * player's blend and clears Model::FLAG_NODE_BLEND when it is set, then, unless motion is the
     * current one, requests it on player id 0, blended in over frames (ST_MTN_BLEND_TYPE_TRANS)
     * when frames is above 1. */
    void PlayMotion(int motion, float frames);

    /* 0x24 */ boost::scoped_ptr<Model> m_model;
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::ModelBase, 0x28);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
