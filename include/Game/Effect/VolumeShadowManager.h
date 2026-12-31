#ifndef GAME_EFFECT_VOLUMESHADOWMANAGER_H
#define GAME_EFFECT_VOLUMESHADOWMANAGER_H

#include "Game/Effect/GeneralVolumeShadow.h"
#include "Game/System/SharedList.h"
#include "Game/Effect/VolumeShadowParam.h"
#include "layout_check.h"

class ResourceOneFile;

namespace SonicteamUSA {
namespace System {
namespace Effect {

class EffectManagerUSA;

/* The volume shadows of EffectManagerUSA (name inferred; the class has no RTTI): a list of shadows,
 * the drawing parameters and the shadow model resource. The retail builds keep only the two
 * parameter accessors; the rest is known from the RC1 prototype (disc ID GUPP8P), which keeps the
 * whole class next to them (its 0x800298C8 constructor, 0x8002976C destructor and 0x8002903C
 * drawing function). Member names are inferred. */
class VolumeShadowManager {
  public:
    /* Constructs the empty list, loads common/VolumeShadowModel.one and registers it with the
     * resource manager, and enables the drawing. The model resource is not checked: when its
     * allocation fails, the null pointer is registered. */
    VolumeShadowManager(EffectManagerUSA *manager);
    /* Releases the shadows, then removes the model from the resource manager when it exists. */
    ~VolumeShadowManager();

    /* Draws the shadows when the drawing is enabled and the effect system is the USA one with a
     * camera: removes the finished shadows, gives the others the grey colour of the parameters,
     * adds the camera to CLIGHT's world, draws every shadow in two camera updates
     * around the manager's volume-shadow steps, and composes the result. m_manager must be live. */
    void Render();
    VolumeShadowParam GetParam();
    void SetParam(const VolumeShadowParam &parameters);

    /* 0x00 */ EffectManagerUSA *m_manager;
    /* 0x04 */ VolumeShadowParam m_parameters;
    /* 0x10 */ SharedList<GeneralVolumeShadow> m_shadows;
    /* The key that the resource manager returned for m_model. */
    /* 0x20 */ int m_modelKey;
    /* 0x24 */ ResourceOneFile *m_model;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor releases the shadows and the model. Declared and not defined. */
    VolumeShadowManager(const VolumeShadowManager &);
    VolumeShadowManager &operator=(const VolumeShadowManager &);
};
CHECK_SIZEOF(VolumeShadowManager, 0x28);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
