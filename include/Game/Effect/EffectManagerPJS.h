#ifndef GAME_EFFECT_EFFECTMANAGERPJS_H
#define GAME_EFFECT_EFFECTMANAGERPJS_H

#include "Game/Effect/EffectManagerUSA.h"
#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace PJS {

/* Effect::PJS::EffectManagerPJS (class name and bases from RTTI): the game's effect manager, of
 * which its singleton base gives the one instance (the accessor, USA (GUPE8P) 0x800A31F0, is what
 * other files call to reach the manager). Its RTTI base list names the singleton base
 * Sonicteam::System::Singleton<Effect::PJS::EffectManagerPJS,
 * Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS>> first, at offset 0x58, and then
 * EffectManagerUSA's bases at 0: this compiler gives that list and offset for an empty base
 * declared after EffectManagerUSA (measured). The instance (USA 0x805768CC) reaches the end of
 * PlayerEffect.cpp's .bss at 0x80576928, 0x5C bytes on. The next object in .bss starts
 * there, on an 8-byte boundary, so the last four bytes may be alignment padding rather than part
 * of the class. They are kept as an unmapped member at 0x58, which the constructor does not
 * initialise. The constructor and destructor are inline (out-of-line copies at 0x800A32E4 and
 * 0x800A327C). Its vtable (0x8053C578, 0x1C bytes) has the same five slots as EffectManagerUSA's;
 * it overrides the destructor and CreateElement (0x801D0AFC) and adds none. */
class EffectManagerPJS
    : public SonicteamUSA::System::Effect::EffectManagerUSA,
      public Sonicteam::System::Singleton<EffectManagerPJS,
                                          Sonicteam::System::CreateStatic<EffectManagerPJS> > {
  public:
    EffectManagerPJS() {}
    virtual ~EffectManagerPJS() {}
    virtual System::EffectElement *CreateElement(System::EffectElementDefinition *definition,
                                                 System::EffectLaunchInfo *info);

    /* 0x58 */ u8 field_0x58[0x5C - 0x58];

  private:
    EffectManagerPJS(const EffectManagerPJS &);
    EffectManagerPJS &operator=(const EffectManagerPJS &);
};
CHECK_SIZEOF_GC(EffectManagerPJS, 0x5C);

} // namespace PJS
} // namespace Effect

#endif
