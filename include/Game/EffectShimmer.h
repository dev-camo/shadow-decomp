#ifndef GAME_EFFECTSHIMMER_H
#define GAME_EFFECTSHIMMER_H

#include "Game/EffectElement.h"
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectCommandExec;
struct EffectCommandData;
struct EffectShimmerDefinition;
struct EffectPool;
/* Serialized shimmer deformation kind in EffectShimmerParam::type (names inferred from
 * EffectShimmer and EffectShimmerRW3). */
enum EffectShimmerType { EFFECT_SHIMMER_WAVE = 0, EFFECT_SHIMMER_RADIAL = 1 };

/* Accessed payload prefix (type name inferred from EffectShimmer); complete extent is unknown. */
struct EffectShimmerParam {
    /* 0x00 */ int type; /* an EffectShimmerType */
};
CHECK_SIZEOF(EffectShimmerParam, 0x4);

/* Class and base names are recorded in RTTI; method and member names are inferred. */
class EffectShimmer : public EffectElement {
  public:
    EffectShimmer(EffectShimmerDefinition *definition, EffectLaunchInfo *info,
                  EffectManager *manager);
    virtual ~EffectShimmer();
    virtual void Update(float deltaTime);

    void ParseCommands();

    /* 0xFC */ unsigned int m_commandFlags;
    /* 0x100 */ unsigned int m_definitionFlags;
    /* 0x104 */ float m_duration;
    /* 0x108 */ int m_divisions[2];
    /* Horizontal and vertical extent of the shimmer grid. */
    /* 0x110 */ float m_dimensions[2];
    /* 0x118 */ Vector3 m_amplitude;
    /* 0x124 */ Vector3 m_cycle;
    /* 0x130 */ Vector3 m_waveLength;
    /* Radial wave cycle limit (EFFECT_SHIMMER_RADIAL only; 0 loops indefinitely). */
    /* 0x13C */ int m_repetitions;
    /* 0x140 */ int m_alpha;
    /* 0x144 */ EffectShimmerParam *m_parameters;
    /* 0x148 */ const EffectCommandData *m_command;
    /* 0x14C */ EffectCommandExec *m_commandHead;
    /* 0x150 */ EffectCommandExec *m_commandTail;
    /* 0x154 */ EffectPool *m_commandPool;

  private:
    /* Member function in the North American Xbox release (0x38ED10); name inferred. */
    void UpdateCommands(float deltaTime);
};
CHECK_SIZEOF(EffectShimmer, 0x158);

} // namespace System
} // namespace Effect

#endif
