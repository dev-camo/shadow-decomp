#ifndef GAME_ENEMYDISPCOMMON_H
#define GAME_ENEMYDISPCOMMON_H

#include "Game/EnemyDispFunc.h"
#include "Game/EnemyReferer.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class GiHPGaugeEnemy;
class GiMissionTarget;

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

/* Original RTTI name. Its vtable replaces all 21 EnemyDispFunc slots, then adds one slot whose
 * parameter list is not recovered (0x5C), the virtual destructor (0x60) and a pure slot (0x64,
 * named after the first known implementation, BkWingSmallBase's). */
class EnemyDispCommon : public virtual EnemyReferer, public EnemyDispFunc {
  public:
    /* The original (0x801A1CB4) constructs the owning members and stores the flags and floats. */
    EnemyDispCommon();

    // Matching workaround: slots 0x5C and 0x60 are declared before the EnemyDispFunc overrides
    // and slot 0x64 after them. MWCC creates a derived class's adjustment thunks in this class's
    // declaration order: this order gives BkWorm's thunks (0x801933C4-0x801933F4, USA) their
    // original order, which declaring the added slots after the overrides does not. The slot
    // offsets are the same either way. Revisit if a later file shows a different order.
    virtual void fn_801A128C();
    virtual ~EnemyDispCommon();
    virtual void fn_8019B3A0();
    virtual void fn_8019B3A4(float);
    virtual void fn_8019B3A8(float);
    // Slots 0x14, 0x20 and 0x58 are defined in the class: the DOL keeps the EggPawn file's copies
    // (0x8017B5A8, 0x8017B5B0 and 0x8017B614, USA), among that file's copies for EggPawn's vtable.
    virtual const Fn8040Matrix34 *fn_8019B3AC() {
        return 0;
    }
    virtual Unk801A35AC *fn_8019B3B4();
    virtual Unk801A4430 *fn_8017CC74();
    virtual boost::shared_ptr<EnemyRender> fn_80181038() {
        return field_0x14;
    }
    virtual Fn8040Matrix34 *fn_8019448C(unsigned int);
    virtual Fn8040Vector3 fn_8019B3BC();
    virtual Fn8040Vector3 fn_8019B3DC();
    virtual void fn_80188E0C(float);
    virtual float fn_8019B3FC();
    virtual void fn_8019B404(const Fn8040Vector3 &, UnkRotation3);
    virtual void fn_8017F234(bool);
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_8019B414(const Fn8040Vector3 &position, const Fn8040Vector3 &direction);
    virtual void fn_801834D4();
    virtual void fn_801812C8();
    virtual void fn_8019B418();
    virtual void fn_8019B41C(bool flag) {
        field_0x22 = flag;
    }
    virtual void fn_801919C0() = 0;

    /* 0x14 */ boost::shared_ptr<EnemyRender> field_0x14;
    /* 0x1C */ float field_0x1C;
    // Flags (bool inferred); the constructor sets all three. 0x20 is set while the model is hidden
    // (slot 0x10). Slot 0x3C stores its argument in 0x21 (0x801A0B10, USA) and slot 0x58 in 0x22.
    /* 0x20 */ bool field_0x20;
    /* 0x21 */ bool field_0x21;
    /* 0x22 */ bool field_0x22;
    // The enemy's HP gauge: fn_8019B3A0 assigns it the result of the gauge factory fn_800BED6C
    // (0x801A182C-34), destroys the temporary as a shared_ptr<GiHPGaugeEnemy> (0x801A1840) and
    // calls the gauge's SetEnabled with the member's pointee (0x801A1854). Its default
    // constructor (0x801A1D54) and destructor (0x800BEE0C) are shared_ptr's.
    /* 0x24 */ boost::shared_ptr<GiHPGaugeEnemy> field_0x24;
    /* 0x2C */ boost::shared_ptr<GiMissionTarget> field_0x2C;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C; // slots 0x34 and 0x30 read and write it (0x801A0BAC, 0x801A0BB4)

  private:
    /* Updates the HP gauge and the mission target marker (0x801A102C, USA; called by slots 0x08
     * and 0x10). */
    void fn_801A102C();

    // Not copyable (declared only, as in C++03): the callback installed on the model at 0x14
    // (USA 0x801A1814) is bound to this instance (0x801A17A4), so a memberwise copy would share
    // the model while its callback still targets the original. The native copy contract is not
    // recovered.
    EnemyDispCommon(const EnemyDispCommon &);
    EnemyDispCommon &operator=(const EnemyDispCommon &);
};
CHECK_OFFSETOF(EnemyDispCommon, field_0x1C, 0x1C);
CHECK_OFFSETOF(EnemyDispCommon, field_0x22, 0x22);
CHECK_OFFSETOF(EnemyDispCommon, field_0x24, 0x24);
CHECK_OFFSETOF(EnemyDispCommon, field_0x2C, 0x2C);
CHECK_OFFSETOF(EnemyDispCommon, field_0x3C, 0x3C);
CHECK_SIZEOF(EnemyDispCommon, 0x44);

/* Effect launchers defined in Game/fn_801A1E48.cpp, after EnemyDispCommon's file (behaviour
 * inferred from their bodies): each passes 0, its arguments and the address 0x24 bytes into
 * lbl_8057D6A0 to an effect creator and returns the effect. fn_801A1E48 forwards a matrix and id
 * to fn_801D2C28, fn_801A1ED8 to fn_801D2B74, and fn_801A1F54 a position, a second vector and id
 * to fn_801D2AFC. The pointer spellings are inferred. */
extern "C" {
boost::weak_ptr<Effect::System::EffectElement> fn_801A1E48(const Fn8040Matrix34 *matrix, int id);
boost::weak_ptr<Effect::System::EffectElement> fn_801A1ED8(const Fn8040Matrix34 *matrix, int id);
/* As fn_801A1F54, through a different effect creator: passes position, vector and id to
 * fn_801D2BEC (behaviour from its body and BkWingLargeAirCutter's call, which passes its
 * position, angles and an effect id; pointer spelling inferred). */
boost::weak_ptr<Effect::System::EffectElement> fn_801A1E8C(const Fn8040Vector3 *position,
                                                           const Fn8040Vector3 *vector, int id);
boost::weak_ptr<Effect::System::EffectElement> fn_801A1F54(const Fn8040Vector3 *position,
                                                           const Fn8040Vector3 *vector, int id);
/* Passes position, the zero vector lbl_805E07A0 and id to fn_801A1F54 (behaviour from its body;
 * pointer spelling inferred). */
boost::weak_ptr<Effect::System::EffectElement> fn_801A1F1C(const Fn8040Vector3 *position, int id);
}

#endif
