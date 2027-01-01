#ifndef GAME_EFFECT_EFFECTLAUNCHERPJS_H
#define GAME_EFFECT_EFFECTLAUNCHERPJS_H

#include "Game/Effect/EffectLaunchInfoUSA.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
} // namespace System

namespace PJS {

/* Class and base names come from RTTI. Launcher::Create creates each launcher for an effect file:
 * m_resourceKey (name inferred) is the key ResourceManager::Register returned when it registered
 * the file's ResourceOneFile with the resource manager. ResourceManager::Register returns -1 when
 * all 100 keys are taken (USA (GUPE8P) 0x80012970), and the result is stored without a test, so the
 * key can be -1. Loader fills m_file (see Loader). LoadEffectLauncher adds 1 to m_refCount (name
 * inferred) and ReleaseEffectLauncher subtracts 1 (EffectUtility.h), resetting the table slot when
 * it reaches 0; the constructor clears it. IsLoaded and the six Launch* functions are member
 * functions of Launcher (all seven take this in ecx in the North American Xbox release at 0xBF7E0
 * and 0xBFB30-0xC02DB; names inferred). Create is inferred as a static member function (cdecl at
 * 0xBF9E0 in the North American Xbox release, which does not distinguish a static member from a
 * free function; name inferred). */
class Launcher : public SonicteamUSA::System::Effect::EffectLaunchInfoUSA {
  public:
    Launcher(int key, ResourceOneFile *resource);
    virtual ~Launcher();

    /* Creates a launcher for the effect file at path: registers a new ResourceOneFile for it with
     * the resource manager (ResourceManager::Register), returns the launcher in a shared pointer
     * whose deleter passes the key to ResourceManager::Remove and deletes the launcher, and
     * creates a Loader for it. Each object is constructed only when its allocation succeeds
     * (behaviour from its body; the const spelling is inferred). */
    static boost::shared_ptr<Launcher> Create(const char *path);

    /* True when the launcher has its file data, that is when m_file is not null (behaviour from its
     * body; IsEffectLauncherLoaded returns it for set entries of s_launchers). */
    bool IsLoaded() const;

    /* Ask the effect manager (EffectManager::Create(EffectLaunchInfo *, int)) for an effect with id
     * and this launcher as its launch info and return it as a weak pointer, which may be empty.
     * Only when the returned effect locks, LaunchFollowingMatrix keeps matrix as the effect's
     * matrix source and LaunchAtMatrix copies the matrix into the effect (SetBaseMatrix); both then
     * clear the effect's ELEMENT_PAUSED and, when timeScale is not null, store it as the effect's
     * time-scale source (behaviour from their bodies; pointer spellings inferred). */
    boost::weak_ptr<System::EffectElement> LaunchFollowingMatrix(const Matrix34 *matrix, int id,
                                                                 const float *timeScale);
    boost::weak_ptr<System::EffectElement> LaunchAtMatrix(const Matrix34 *matrix, int id,
                                                          const float *timeScale);

    /* Ask for an effect in the same way without a matrix. Only when the returned effect locks, both
     * clear its ELEMENT_PAUSED and store timeScale as above; LaunchAtDirection first passes
     * position to SetBasePosition and the pitch and yaw that ZAxisToAngles gives for the negated
     * direction, with a zero roll, to SetBaseRotation (behaviour from their bodies; the pointer
     * spellings are inferred). */
    boost::weak_ptr<System::EffectElement> Launch(int id, const float *timeScale);
    boost::weak_ptr<System::EffectElement> LaunchAtDirection(const Vector3 *position,
                                                             const Vector3 *direction, int id,
                                                             const float *timeScale);

    /* Ask for an effect in the same way. Only when the returned effect locks, LaunchAtRotation
     * passes position to SetBasePosition and the x and y of rotation, with a zero z, to
     * SetBaseRotation, and LaunchFollowingTransform keeps translation and rotation as the effect's
     * translation and rotation sources; both then clear the effect's ELEMENT_PAUSED and store
     * timeScale as above (behaviour from their bodies; pointer spellings inferred). */
    boost::weak_ptr<System::EffectElement> LaunchAtRotation(const Vector3 *position,
                                                            const Angle3 *rotation, int id,
                                                            const float *timeScale);
    boost::weak_ptr<System::EffectElement> LaunchFollowingTransform(const Vector3 *translation,
                                                                    const Vector3 *rotation, int id,
                                                                    const float *timeScale);

    /* 0x0C */ int m_resourceKey;
    /* Signedness inferred: ReleaseEffectLauncher compares m_refCount == 0 with signed cmpwi r0, 0
     * (typing it u32 emits unsigned cmplwi r0, 0). */
    /* 0x10 */ int m_refCount;
};
CHECK_SIZEOF(Launcher, 0x14);

/* Class name from RTTI; its task name is "Launcher Loader". Launcher::Create creates one for each
 * launcher, under the Scene root. When ResourceManager::GetLoadState returns LOAD_FINISHED for the
 * launcher's key, Update stores what ResourceManager::GetData returns for that key and index 2 in
 * the launcher's m_file and finishes the task; otherwise it does nothing (behaviour from the
 * bodies). */
class Loader : public Task {
  public:
    Loader(const boost::shared_ptr<Launcher> &launcher);
    virtual ~Loader();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<Launcher> m_launcher;
};
CHECK_SIZEOF(Loader, 0x30);

} // namespace PJS
} // namespace Effect

#endif
