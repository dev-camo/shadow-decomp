#ifndef GAME_PERIPHERAL_KEYBOARDMANAGER_H
#define GAME_PERIPHERAL_KEYBOARDMANAGER_H

#include <memory>

#include "Game/System/Singleton.h"
#include "layout_check.h"

namespace Sonicteam {
namespace System {
namespace Peripheral {

class IKeyboardManagerImp;
class KeyboardManager;

/* One 0x30-byte record of KeyboardManager (class, member names, and namespace inferred from
 * IKeyboardManagerImp, neighbouring Sonicteam::System::Peripheral units, and the PS2 release
 * SLUS-21261 update at 0x66C730 and key-repeat handler at 0x66CAD0). KeyboardManager's constructor
 * (USA (GUPE8P) 0x8040D594) passes the record constructor (0x8040D608) and destructor (0x8040D558)
 * to __construct_array with a count of two. Key codes are USB HID usage ids. */
struct KeyboardEntry {
    KeyboardEntry();
    ~KeyboardEntry();

    /* 0x00 */ unsigned char m_char;          /* mapped ASCII character (plain/shifted tables) */
    /* 0x01 */ unsigned char m_index;         /* record index (0 or 1) */
    /* 0x02 */ unsigned short m_pressedKey;   /* newly pressed or repeated key; 0 for none */
    /* 0x04 */ unsigned short m_lastKey;      /* last key pressed; 0xFFFF for none */
    /* 0x08 */ unsigned int m_modifiers;      /* modifier key mask (0x22 = Shift keys) */
    /* 0x0C */ unsigned int m_repeatInterval; /* updates between repeats (default 4) */
    /* 0x10 */ unsigned int m_repeatDelay;    /* updates before first repeat (default 30) */
    /* 0x14 */ unsigned int m_heldCount;      /* number of keys currently held */
    /* 0x18 */ unsigned int m_repeatTimer;    /* key-repeat countdown timer */
    /* 0x1C */ unsigned short m_heldKeys[8];  /* held USB HID key codes */
    /* 0x2C */ KeyboardManager *m_manager;    /* containing manager */
};
CHECK_SIZEOF(KeyboardEntry, 0x30);

/* Keyboard manager owning IKeyboardManagerImp (class name, member names, and namespace inferred).
 * Provisional layout through its owned interface pointer. */
class KeyboardManager {
  public:
    /* 0x8040D594: constructs the two records, clears m_manager and stores in each record its index
     * (+0x01) and the manager's address (+0x2C). */
    KeyboardManager();
    /* 0x8040D4B8: deletes m_manager through its vtable when it is not null and destroys the
     * records. */
    ~KeyboardManager();

    /* Takes ownership of the keyboard interface (name inferred; confirmed member function in the
     * North American Xbox release at 0x311420). */
    void SetManager(std::auto_ptr<IKeyboardManagerImp> manager);
    /* The caller supplies index 0 or 1; no bounds check (name inferred; confirmed member function
     * in the North American Xbox release at 0x311380). */
    KeyboardEntry *GetEntry(unsigned int index);

    /* 0x00 */ KeyboardEntry m_entries[2];
    /* 0x60 */ std::auto_ptr<IKeyboardManagerImp> m_manager;

  private:
    /* Reconstruction safeguard: the constructor stores the manager's address in each record (USA
     * 0x8040D5E8) and the destructor deletes m_manager (0x8040D4E0), so a copy would keep
     * back-pointers into the source and transfer the owned object. */
    KeyboardManager(const KeyboardManager &);
    KeyboardManager &operator=(const KeyboardManager &);
};
CHECK_SIZEOF(KeyboardManager, 0x64);
CHECK_OFFSETOF(KeyboardManager, m_entries, 0x00);
CHECK_OFFSETOF(KeyboardManager, m_manager, 0x60);

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

/* Returns the one KeyboardManager, which CreateStatic::Create (Singleton.h) constructs at the
 * first call (name inferred). Defined inline: in the North American Xbox release its callers, among
 * them TPauseManager::CheckStepKey (0x5A280) and GamePeripheral::Initialize (0x2A7B00), test the
 * pointer (0x5496B4) themselves and call only Create (0x5A110). Those of the GameCube releases call
 * the out-of-line copy (USA (GUPE8P) 0x80177D1C), which expands Create: it calls the constructor
 * (0x80177D48) and registers the destructor (0x80177D5C). The name of the pointer is inferred. */
inline Sonicteam::System::Peripheral::KeyboardManager *GetKeyboardManager() {
    static Sonicteam::System::Peripheral::KeyboardManager *s_instance;

    if (!s_instance) {
        s_instance = Sonicteam::System::CreateStatic<
            Sonicteam::System::Peripheral::KeyboardManager>::Create();
    }

    return s_instance;
}

#endif
