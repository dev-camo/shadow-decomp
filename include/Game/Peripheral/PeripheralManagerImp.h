#ifndef GAME_PERIPHERAL_PERIPHERALMANAGERIMP_H
#define GAME_PERIPHERAL_PERIPHERALMANAGERIMP_H

#include "Game/Peripheral/PadState.h"
#include "Game/Peripheral/Pad2KeyboardBinding.h"
#include "layout_check.h"

/* The peripheral manager interfaces and the implementations that GamePeripheral::Initialize
 * installs (class names from RTTI). The interfaces have inline destructors and pure virtual
 * functions only: the original's copies of their destructors and vtables are weak copies in
 * GamePeripheralTask's range, and the empty slots of the vtables give the number of pure functions.
 * UnkSlot names and signatures are placeholders. */
namespace Sonicteam {
namespace System {
namespace Peripheral {

/* Inferred from the 16-byte stride in PadManager::Update and the stores in ManagerImpGc::Read.
 * Only SAMPLE_STATUS_OK supplies a fresh sample. */
struct PadSample {
    SampleStatus status;
    unsigned int buttons;
    short stick[2];
    short substick[2];
};
CHECK_SIZEOF(PadSample, 0x10);

/* ManagerImpGc::GetLimits supplies 15, 25 and the spans 57 - 15 and 64 - 25. The names
 * are inferred. The two calls to NormalizeStick divide by the spans and use one
 * column each (main stick, then substick). */
struct PadLimits {
    short deadZone[2];
    short range[2];
};
CHECK_SIZEOF(PadLimits, 0x8);

/* The pad manager interface, owned by PadManager (PadManager.h). Names and signatures inferred
 * from the calls at 0x8040D8DC and 0x8040D9EC and the GameCube slots at 0x80358AF0, 0x80358AE8,
 * 0x80358938 and 0x80358908 (USA). */
class IManagerImp {
  public:
    virtual ~IManagerImp() {}
    virtual void Recalibrate() = 0;
    virtual unsigned int GetCount() = 0;
    virtual bool Read(PadSample *samples, unsigned int count) = 0;
    virtual bool GetLimits(unsigned int index, PadLimits *limits) = 0;
};
CHECK_SIZEOF(IManagerImp, 0x4);

/* Inferred from the four word stores in Pad2MouseImplementor::Read and the E3 2005 prototype
 * (G9SJ8P) MouseManager::Update at 0x8034B814, which reads wheel from +0x8 at 0x8034B8F4, loads
 * MouseEntry::m_wheelScale at 0x8034B8F8, multiplies at 0x8034B90C, truncates toward zero at
 * 0x8034B910, and stores MouseEntry::m_wheel at 0x8034B91C. Retail keeps the writes in
 * Pad2MouseImplementor::Read (substick Y scaled by 4); no retail reader is known. */
struct MouseSample {
    /* 0x0 */ int x;
    /* 0x4 */ int y;
    /* 0x8 */ int wheel;
    /* 0xC */ unsigned int buttons;
};
CHECK_SIZEOF(MouseSample, 0x10);

/* The mouse manager interface, owned by MouseManager (MouseManager.h). */
class IMouseManagerImp {
  public:
    virtual ~IMouseManagerImp() {}
    virtual bool Read(MouseSample *sample) = 0;
};
CHECK_SIZEOF(IMouseManagerImp, 0x4);

/* Names inferred from the pad adapter. Toggle bits persist across successful reads. Only
 * SAMPLE_STATUS_OK supplies a fresh sample (PS2 SLUS-21261 KeyboardManager::Update reads status
 * with lbu at 0x66C770 and clears the entry on any nonzero value at 0x66C938). */
struct KeyboardSample {
    SampleStatus status;
    unsigned int toggles;
    unsigned int mask;
    unsigned short keys[8];
    unsigned int count;
};
CHECK_SIZEOF(KeyboardSample, 0x20);

/* The keyboard manager interface, owned by KeyboardManager (KeyboardManager.h). */
class IKeyboardManagerImp {
  public:
    virtual ~IKeyboardManagerImp() {}
    /* Read and its bool result are inferred. The adapter always writes the first sample. */
    virtual bool Read(KeyboardSample *samples, unsigned int count) = 0;
    virtual void UnkSlot1() = 0;
};
CHECK_SIZEOF(IKeyboardManagerImp, 0x4);

/* Mouse input from a pad (class name from RTTI). Read and the sample fields are
 * inferred from the slot at USA (GUPE8P) 0x8040DF10, which always returns 1. */
class Pad2MouseImplementor : public IMouseManagerImp {
  public:
    /* GamePeripheral::Initialize selects pad 3. The caller must supply an index from 0 to 3. */
    Pad2MouseImplementor(int pad) : m_pad(pad) {}
    virtual ~Pad2MouseImplementor();
    virtual bool Read(MouseSample *sample);

    /* 0x4 */ int m_pad;
};
CHECK_SIZEOF(Pad2MouseImplementor, 0x8);

namespace Pad2Keyboard {

/* Class name from RTTI. Binding method names and index types are inferred.
 * GamePeripheral::Initialize selects pad 3 and replaces three of the default bindings. */
class Implementor : public IKeyboardManagerImp {
  public:
    Implementor(int pad);
    virtual ~Implementor();
    virtual bool Read(KeyboardSample *samples, unsigned int count);
    virtual void UnkSlot1();

    void SetDefaults();
    void SetKey(int index, unsigned short value);
    void SetMask(int index, unsigned int value);

    /* 0x04 */ int m_pad;
    /* The key for each button of a pad, by the number of the button's bit in PadState::Button. */
    /* 0x08 */ Pad2KeyboardBinding m_keys[18];
    /* 0xE0 */ KeyboardSample m_sample;
};
CHECK_OFFSETOF(Implementor, m_sample, 0xE0);
CHECK_OFFSETOF(Implementor, m_keys, 0x8);
CHECK_SIZEOF(Implementor, 0x100);

} // namespace Pad2Keyboard
} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

namespace PJSPeripheral {

/* GameCube pad manager (class name from RTTI, member names inferred). The constructor
 * clears four halfwords at +4. Their purpose is unknown. */
class ManagerImpGc : public Sonicteam::System::Peripheral::IManagerImp {
  public:
    ManagerImpGc();
    virtual ~ManagerImpGc();
    virtual void Recalibrate();
    virtual unsigned int GetCount();
    virtual bool Read(Sonicteam::System::Peripheral::PadSample *samples, unsigned int count);
    virtual bool GetLimits(unsigned int index, Sonicteam::System::Peripheral::PadLimits *limits);

    /* 0x4 */ unsigned short field_0x4[4];
    /* 0xC */ signed char m_lastError[4];
};
CHECK_SIZEOF(ManagerImpGc, 0x10);
CHECK_OFFSETOF(ManagerImpGc, m_lastError, 0xC);

} // namespace PJSPeripheral

#endif
