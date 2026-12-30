/* Effect::PJS::Launcher and its Loader task (classes described in Game/PJSLauncher.h). File name
 * inferred from the classes. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PJSLauncher.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManager.h"
#include "Game/TaskManager.h"
#include "Game/TOneFile.h"

using Effect::PJS::Launcher;
using Effect::PJS::Loader;
using Effect::System::EffectElement;

boost::weak_ptr<EffectElement> Launcher::LaunchFollowingMatrix(const Matrix34 *matrix, int id,
                                                               const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        effect->SetMatrixSource(matrix);
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);

        if (timeScale != 0) {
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

    if (effect.get() != 0) {
        effect->SetTranslationSource(translation);
        effect->SetRotationSource(rotation);
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);

        if (timeScale != 0) {
            effect->SetTimeScaleSource(timeScale);
        }
    }

    return result;
}

boost::weak_ptr<EffectElement> Launcher::Launch(int id, const float *timeScale) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(this, id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);

        if (timeScale != 0) {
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

    if (effect.get() != 0) {
        effect->SetBaseMatrix(*matrix);
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);

        if (timeScale != 0) {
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

    if (effect.get() != 0) {
        effect->SetBasePosition(*position);
        effect->SetBaseRotation(Vector3(rotation->x, rotation->y, 0.0f));
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);

        if (timeScale != 0) {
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

    if (effect.get() != 0) {
        Angle2 angles = ZAxisToAngles(-*direction);

        effect->SetBasePosition(*position);
        effect->SetBaseRotation(Vector3(angles.x, angles.y, 0.0f));
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);

        if (timeScale != 0) {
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
