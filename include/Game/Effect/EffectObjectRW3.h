#ifndef GAME_EFFECT_EFFECTOBJECTRW3_H
#define GAME_EFFECT_EFFECTOBJECTRW3_H

#include "Game/Effect/EffectObject.h"
#include "layout_check.h"

struct RpClump;
struct RpWorld;

namespace Effect {
namespace RW3 {

/* Class and base names come from RTTI; method and member names, signature types and qualifiers
 * are inferred. */
class EffectObjectRW3 : public System::EffectObject {
  public:
    EffectObjectRW3(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                    System::EffectManager *manager);
    virtual ~EffectObjectRW3();
    virtual void Update(float deltaTime);
    virtual void Render();

    /* 0x124 */ RpClump *m_clump;
    /* The model's file of UV animations (".uva"), which EffectObjectPJS takes from the resource
     * when the model's definition has hasUvAnim set; otherwise null. Not owned. */
    /* 0x128 */ void *m_uvAnimFile;
    /* 0x12C */ RpWorld *m_world;
    /* 0x130 */ bool m_inWorld;
};
CHECK_SIZEOF_GC(EffectObjectRW3, 0x134);

} // namespace RW3
} // namespace Effect

#endif
