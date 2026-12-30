#ifndef GAME_EFFECTOBJECT_H
#define GAME_EFFECTOBJECT_H

#include "Game/EffectElement.h"
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectCommandExec;
struct EffectCommandData;
struct EffectPool;
struct EffectObjectDefinition;

/* Class and base names come from RTTI; member names and the constructor signature, including
 * parameter types and qualifiers, are inferred. */
class EffectObject : public EffectElement {
  public:
    EffectObject(EffectObjectDefinition *definition, EffectLaunchInfo *info,
                 EffectManager *manager);
    virtual ~EffectObject();
    virtual void Update(float deltaTime);

    /* Dispatcher signature is inferred from its caller. */
    void ParseCommands();

    /* 0xFC */ unsigned int m_commandFlags;
    /* 0x100 */ unsigned int m_definitionFlags;
    /* 0x104 */ int m_color[3];
    /* 0x110 */ int m_alpha;
    /* 0x114 */ const EffectCommandData *m_command;
    /* 0x118 */ EffectCommandExec *m_commandHead;
    /* 0x11C */ EffectCommandExec *m_commandTail;
    /* 0x120 */ EffectPool *m_pool;

  private:
    /* Member function in the North American Xbox release (0x38FB40); name inferred. */
    void UpdateCommands(float deltaTime);
};
CHECK_SIZEOF(EffectObject, 0x124);

} // namespace System
} // namespace Effect

#endif
