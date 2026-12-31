#ifndef GAME_CAMERA_STAGECAMERAPOSTPROCESS_H
#define GAME_CAMERA_STAGECAMERAPOSTPROCESS_H

#include "Game/Common/CharInfo.h"
#include "Game/System/Task.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>
#include <vector>

namespace PJSCamera {

class StageCameraManager;

/* PJSCamera::StageCameraPostProcess (class name from RTTI, USA 0x804CF198): post-process task
 * owned by a StageCameraManager (size 0x48). Fades the player character when the camera comes
 * within the fade distance and fades any character intersecting the player-to-camera ray,
 * restoring transparency when no longer occluded (member and non-virtual method names inferred). */
class StageCameraPostProcess : public Task {
  public:
    StageCameraPostProcess(Task *parent, StageCameraManager *manager);
    virtual ~StageCameraPostProcess();
    /* Requires m_manager to be live when m_enabled is set (not checked); its index must be that of
     * a camera unit. */
    virtual void Update(float);

    /* Restores player and tracked-character transparency to 1.0f and clears m_fadedChars and
     * m_enabled (requires live m_manager when m_playerFaded or any tracked CharInfo is live). */
    void ResetTransparency();
    /* Returns true when entry has expired or is no longer in m_currentHits (restoring transparency
     * to 1.0f in the latter case; requires live m_manager). */
    bool RemoveIfNotOccluding(boost::weak_ptr<CharInfo> entry);

    /* 0x28 */ StageCameraManager *m_manager;
    /* 0x2C */ bool m_enabled;
    /* 0x2D */ bool m_playerFaded;
    /* 0x30 */ std::vector<boost::weak_ptr<CharInfo> > m_fadedChars;
    /* 0x3C */ std::vector<boost::shared_ptr<CharInfo> > m_currentHits;
};
CHECK_SIZEOF(StageCameraPostProcess, 0x48);
CHECK_OFFSETOF(StageCameraPostProcess, m_manager, 0x28);
CHECK_OFFSETOF(StageCameraPostProcess, m_enabled, 0x2C);
CHECK_OFFSETOF(StageCameraPostProcess, m_playerFaded, 0x2D);
CHECK_OFFSETOF(StageCameraPostProcess, m_fadedChars, 0x30);
CHECK_OFFSETOF(StageCameraPostProcess, m_currentHits, 0x3C);

} // namespace PJSCamera

#endif
