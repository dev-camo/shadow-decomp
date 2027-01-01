/* Effect::PJS::Launcher and its Loader task (classes described in EffectLauncherPJS.h). The file
 * name is inferred from the first class and its namespace: the North American Xbox release links
 * most files of this folder in alphabetical order, and this one (0xBF990) stands between
 * EffectKage.cpp and EffectManagerPJS.cpp there. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Effect/EffectLauncherPJS.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/System/OneFile.h"

using Effect::PJS::Launcher;
using Effect::PJS::Loader;
using Effect::System::EffectElement;

boost::weak_ptr<EffectElement> Launcher::LaunchFollowingMatrix(const Matrix34 *matrix, int id,
                                                               const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect) {
        effect->SetMatrixSource(matrix);
        effect->Resume();

        if (timeScale) {
            effect->SetTimeScaleSource(timeScale);
        }
    }

    return result;
}

boost::weak_ptr<EffectElement> Launcher::LaunchFollowingTransform(const Vector3 *translation,
                                                                  const Vector3 *rotation, int id,
                                                                  const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect) {
        effect->SetTranslationSource(translation);
        effect->SetRotationSource(rotation);
        effect->Resume();

        if (timeScale) {
            effect->SetTimeScaleSource(timeScale);
        }
    }

    return result;
}

boost::weak_ptr<EffectElement> Launcher::Launch(int id, const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect) {
        effect->Resume();

        if (timeScale) {
            effect->SetTimeScaleSource(timeScale);
        }
    }

    return result;
}

boost::weak_ptr<EffectElement> Launcher::LaunchAtMatrix(const Matrix34 *matrix, int id,
                                                        const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect) {
        effect->SetBaseMatrix(*matrix);
        effect->Resume();

        if (timeScale) {
            effect->SetTimeScaleSource(timeScale);
        }
    }

    return result;
}

boost::weak_ptr<EffectElement> Launcher::LaunchAtRotation(const Vector3 *position,
                                                          const Angle3 *rotation, int id,
                                                          const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect) {
        effect->SetBasePosition(*position);
        effect->SetBaseRotation(Vector3(rotation->x, rotation->y, 0.0f));
        effect->Resume();

        if (timeScale) {
            effect->SetTimeScaleSource(timeScale);
        }
    }

    return result;
}

boost::weak_ptr<EffectElement> Launcher::LaunchAtDirection(const Vector3 *position,
                                                           const Vector3 *direction, int id,
                                                           const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect) {
        Angle2 angles = ZAxisToAngles(-*direction);

        effect->SetBasePosition(*position);
        effect->SetBaseRotation(Vector3(angles.x, angles.y, 0.0f));
        effect->Resume();

        if (timeScale) {
            effect->SetTimeScaleSource(timeScale);
        }
    }

    return result;
}

Launcher::Launcher(int key, ResourceOneFile *resource)
    : EffectLaunchInfoUSA(0, resource), m_resourceKey(key), m_refCount(0) {}

Launcher::~Launcher() {}

bool Launcher::IsLoaded() const {
    return m_file != 0;
}

/* The deleter of the launchers' shared pointers (name inferred; file-scope static, cdecl at
 * 0xBF940 in the North American Xbox release): passes the launcher's key to
 * ResourceManager::Remove and then deletes the launcher (behaviour from the bodies).
 * Only when a resource is registered under the key does ResourceManager::Remove call
 * its virtual slot 0x10, delete it and remove its entry; for an absent key it branches past that
 * cleanup (0x80012838). */
static void DeleteLauncher(Launcher *launcher) {
    ResourceManager::Instance()->Remove(launcher->m_resourceKey);
    delete launcher;
}

Loader::Loader(const boost::shared_ptr<Launcher> &launcher)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene)), m_launcher(launcher) {
    m_name = "Launcher Loader";
}

Loader::~Loader() {}

void Loader::Update(float dt) {
    ResourceManager *manager = ResourceManager::Instance();

    if (manager->GetLoadState(m_launcher->m_resourceKey) == Resource::LOAD_FINISHED) {
        /* The first file of an effect archive is its .EFD file. */
        m_launcher->m_file = static_cast<Effect::System::EffectFileHeader *>(
            manager->GetData(m_launcher->m_resourceKey, TOneFile::FIRST_FILE));
        Finish();
    }
}

boost::shared_ptr<Launcher> Launcher::Create(const char *path) {
    ResourceManager *manager = ResourceManager::Instance();
    ResourceOneFile *resource = new ResourceOneFile(path, false);
    int key = manager->Register(resource);
    boost::shared_ptr<Launcher> launcher(new Launcher(key, resource), DeleteLauncher);

    /* The new task is not stored; its constructor creates it under the Scene root. */
    new Loader(launcher);

    return launcher;
}
