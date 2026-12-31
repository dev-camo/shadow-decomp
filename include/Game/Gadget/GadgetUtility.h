#ifndef GAME_GADGET_GADGETUTILITY_H
#define GAME_GADGET_GADGETUTILITY_H

#include "Game/Math/Geometry.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class GadgetModelInfo;
struct GadgetModelPart;
struct RwFrame;

/* Functions that several gadgets share, and the class Watcher. The names of the class and of the
 * namespace are from the RTTI, all others are inferred. */
namespace GadgetUtility {

class WatcherImpl;

/* Lets a gadget deal with a character only once per second: it remembers the user ids of up to two
 * characters, each for one second (WatcherImpl). */
class Watcher {
  public:
    Watcher();
    ~Watcher();

    /* Counts the times down by dt. This and Check are members in the North American Xbox release
     * (0x181E80, 0x1823F0); the names are inferred. */
    void Update(float dt);
    /* Returns false, and remembers target, when the gadget may deal with it. Returns true while it
     * or two others are remembered, or when it is gone. */
    bool Check(const boost::weak_ptr<CharInfo> &target);

    /* 0x0 */ boost::scoped_ptr<WatcherImpl> m_impl;
};
CHECK_SIZEOF(Watcher, 0x4);

boost::shared_ptr<Watcher> CreateWatcher();
void ReleaseWatcher(boost::shared_ptr<Watcher> &watcher);

/* These make pads vibrate (see VibrationRequest.h). The first two take the character whose pad
 * should vibrate, but always pass the pad 0 on. The PS2 release (SLUS-21261, 0x3F4F60 and 0x3F4F40)
 * and the North American Xbox release (0x181ED0 and 0x181DF0) do the same. The other three pass
 * Vibration::PAD_ALL on. */
boost::weak_ptr<Vibration::RequestHandle> StartVibration(const boost::weak_ptr<CharInfo> &target,
                                                         int presetType);
boost::weak_ptr<Vibration::RequestHandle>
StartLoopVibration(const boost::weak_ptr<CharInfo> &target, int presetType);
boost::weak_ptr<Vibration::RequestHandle> StartVibrationWithPos(int presetType,
                                                                const Vector3 *position);
boost::weak_ptr<Vibration::RequestHandle> StartLoopVibrationWithPos(int presetType,
                                                                    const Vector3 *position);
boost::weak_ptr<Vibration::RequestHandle>
StartTimedVibrationWithPos(int presetType, float totalDuration, const Vector3 *position);

/* Returns false while the squared distance from position to the camera, or to one of the two in a
 * two-player stage, is below squaredDistance. */
bool IsFarFromCameras(const Vector3 *position, float squaredDistance);

/* Returns whether the running stage action is StageAction::Event. */
bool IsEventAction();

/* The user data of FindFrame: the id of the frame to look for, and the frame. */
struct FrameSearch {
    FrameSearch() : id(0), frame(0) {}

    /* 0x0 */ int id;
    /* 0x4 */ RwFrame *frame;
};
CHECK_SIZEOF(FrameSearch, 0x8);

/* A callback of GadgetModelInfo::ForAllParts, with a FrameSearch as its user data. It looks for the
 * frame in the part's clump and returns null, which ends the loop, when it has found it.
 * PartFrameSearch has the same members, but its id is that of a part. */
GadgetModelPart *FindFrame(GadgetModelPart *part, void *userData);

/* The callback of GadgetModelInfo::ForAllParts with which a gadget gives the clumps of its model to
 * its GadgetParticleCtrl. userData is a WeakGadgetParticleCtrl; when it is null or the
 * GadgetParticleCtrl is gone, nothing happens. Always returns part, so that every part is
 * visited. */
GadgetModelPart *AddPartToParticleCtrl(GadgetModelPart *part, void *userData);

/* Stores the world matrix of the frame frameId of the model's part partId in *matrix. Returns false
 * and leaves *matrix alone when the model has no such part or the part no such frame. */
bool GetPartFrameMatrix(Matrix34 *matrix, boost::shared_ptr<GadgetModelInfo> model, int partId,
                        int frameId);

} // namespace GadgetUtility

#endif
