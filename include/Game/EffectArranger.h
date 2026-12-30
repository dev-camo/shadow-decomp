#ifndef GAME_EFFECTARRANGER_H
#define GAME_EFFECTARRANGER_H

#include "Game/EffectElement.h"
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectCommandExec;
struct EffectCommandData;
struct EffectArrangerDefinition;
struct EffectPool;

/* Class/base identity from RTTI; member and non-placeholder method names are inferred. */
class EffectArranger : public EffectElement {
  public:
    EffectArranger(EffectArrangerDefinition *definition, EffectLaunchInfo *info,
                   EffectManager *manager);
    virtual ~EffectArranger();
    virtual void Update(float deltaTime);
    virtual void Render() {}

    void ParseCommands();

    /* 0xFC */ unsigned int m_commandFlags;
    /* 0x100 */ unsigned int m_definitionFlags;
    /* 0x104 */ EffectLaunchInfo *m_launchInfo;
    /* 0x108 */ const EffectCommandData *m_command;
    /* 0x10C */ EffectCommandExec *m_commandHead;
    /* 0x110 */ EffectCommandExec *m_commandTail;
    /* 0x114 */ EffectPool *m_commandPool;
    /* 0x118 */ EffectPool *m_launchPool;

  private:
    /* Member functions in the North American Xbox release (0x3127D0, 0x312900, 0x3133C0);
     * names inferred. */
    void UpdateCommands(float deltaTime);
    void UpdateLaunchCommands(float deltaTime);
    bool HasLaunchCommand() const;
};
CHECK_SIZEOF(EffectArranger, 0x11C);

} // namespace System
} // namespace Effect

#endif
