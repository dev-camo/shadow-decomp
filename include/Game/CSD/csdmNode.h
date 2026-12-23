#ifndef GAME_CSD_CSDMNODE_H
#define GAME_CSD_CSDMNODE_H

#include "Game/CSD/csdmScene.h"

/* The classes that only csdmNode.cpp and csdmScene.cpp use. CNode itself is in csdm.h, because
 * CMotionPattern needs it, too. The names CNodeCallback and NodeObjects are inferred. */
namespace Chao {
namespace CSD {

/* The callback interface held by the node's counted-reference list (name and signature inferred).
 * Invoke returns whether the callback remains in the list. Only this virtual interface is
 * recovered; this declaration is not used to allocate or copy callback objects. */
class CNodeCallback {
  public:
    virtual bool Invoke(CNode *node) = 0;
    virtual ~CNodeCallback();
};
CHECK_SIZEOF(Chao::CSD::CNodeCallback, 0x4);

/* What a node reports to its observers. Nothing in the game derives from it, so its destructor and
 * the body of its event are not known. */
class CNodeObserver : public CObserverBase<CNode>, public CBase {
  public:
    /* Called at the end of the update of the node's scene (see CNode::NotifyUpdate; name
     * inferred). */
    virtual void OnUpdate(CNode *node) = 0;
};
CHECK_SIZEOF(Chao::CSD::CNodeObserver, 0x10);

/* The two objects a node creates in the block it allocates for them: the pattern of its entry
 * and a copy of the fonts it was given (see CNode::SetFonts). */
struct NodeObjects {
    /* 0x00 */ CMotionPattern pattern;
    /* 0x18 */ CFontCollection fonts;
};
CHECK_SIZEOF(Chao::CSD::NodeObjects, 0x24);

} // namespace CSD
} // namespace Chao

#endif
