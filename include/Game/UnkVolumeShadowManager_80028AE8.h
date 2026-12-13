#ifndef GAME_UNKVOLUMESHADOWMANAGER_80028AE8_H
#define GAME_UNKVOLUMESHADOWMANAGER_80028AE8_H

#include "Game/GeneralVolumeShadow.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/UnkRecord_8002893C.h"
#include "layout_check.h"

class ResourceOneFile;

namespace SonicteamUSA {
namespace System {
namespace Effect {

class EffectManagerUSA;

/* The volume shadows of EffectManagerUSA (placeholder name; the class has no RTTI): a list of
 * shadows, the drawing parameters and the shadow model resource. The retail builds keep only the
 * two parameter accessors; the rest is known from the RC1 prototype (disc ID GUPP8P), which keeps
 * the whole class next to them (its 0x800298C8 constructor, 0x8002976C destructor and 0x8002903C
 * drawing function). Member names are inferred. */
class UnkVolumeShadowManager_80028AE8 {
  public:
    /* Constructs the empty list, loads common/VolumeShadowModel.one and registers it with the
     * resource manager, and enables the drawing. The model resource is not checked: when its
     * allocation fails, the null pointer is registered. */
    UnkVolumeShadowManager_80028AE8(EffectManagerUSA *manager);
    /* Releases the shadows, then removes the model from the resource manager when it exists. */
    ~UnkVolumeShadowManager_80028AE8();

    /* Draws the shadows when the drawing is enabled and the effect system is the USA one with a
     * camera: removes the finished shadows, gives the others the grey colour of the parameters,
     * adds the camera to the render manager's world, draws every shadow in two camera updates
     * around the manager's volume-shadow steps, and composes the result. m_manager must be live. */
    void Render();
    UnkRecord_8002893C fn_80028AE8();
    void fn_80028B0C(const UnkRecord_8002893C &parameters);

    /* 0x00 */ EffectManagerUSA *m_manager;
    /* 0x04 */ UnkRecord_8002893C m_parameters;
    /* 0x10 */ UnkPtrList_80028B30<GeneralVolumeShadow> m_shadows;
    /* The key that the resource manager returned for m_model. */
    /* 0x20 */ int m_modelKey;
    /* 0x24 */ ResourceOneFile *m_model;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor releases the shadows and the model. Declared and not defined. */
    UnkVolumeShadowManager_80028AE8(const UnkVolumeShadowManager_80028AE8 &);
    UnkVolumeShadowManager_80028AE8 &operator=(const UnkVolumeShadowManager_80028AE8 &);
};
CHECK_SIZEOF(UnkVolumeShadowManager_80028AE8, 0x28);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
