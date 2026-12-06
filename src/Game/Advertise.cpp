/* Advertise (base GameSystem; class and base names from RTTI; file name inferred from Advertise). */
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "layout_check.h"
#include <vector>

namespace AdvReal {

/* Class name from RTTI and m_name ("AdvReal::AdvFolder"); only the base and constructor called
 * from Advertise are represented here. */
class AdvFolder : public Task {
  public:
    AdvFolder(Task *parent);
};
CHECK_SIZEOF(AdvFolder, 0x28);

} // namespace AdvReal

/* Class name from RTTI. The constructor stores this in lbl_805EF9A8 and the destructor clears it;
 * virtual slot names are placeholders pending other GameSystem subclasses. */
class GameSystem {
  public:
    GameSystem();
    virtual ~GameSystem();
    virtual bool UnkSlot1() = 0;
    virtual bool UnkSlot2() = 0;
    virtual bool UnkSlot3() = 0;
};
CHECK_SIZEOF(GameSystem, 0x4);

/* Pointer to the active GameSystem instance (USA (GUPE8P) .sbss 0x805EF9A8; name unknown). */
extern GameSystem *g_unk805EF9A8;

/* 0xC-byte POD entry stored in UnkManager_801D3140's std::vector (element size 0xC from
 * vector::max_size() = 0x15555555 and the 3-word copy in allocator::construct; fields unknown). */
struct UnkEntry_801D3140 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
};
CHECK_SIZEOF(UnkEntry_801D3140, 0xC);

/* 0xC-byte singleton container holding a std::vector<UnkEntry_801D3140> reserved to 16 entries
 * (placeholder name; original class name unknown). */
class UnkManager_801D3140 {
  public:
    UnkManager_801D3140() {
        m_entries.reserve(0x10);
    }
    ~UnkManager_801D3140() {}

    /* 0x00 */ std::vector<UnkEntry_801D3140> m_entries;
};
CHECK_SIZEOF(UnkManager_801D3140, 0xC);

extern "C" {
void fn_801D615C(UnkSoundManager_80053164 *manager, int unk);
void fn_801D6340(UnkSoundManager_80053164 *manager, int unk1, int unk2, int unk3);
void fn_801EB314(UnkTaskManager_8001C4F8 *manager);
void fn_802062FC(void *record);
void fn_8025D6FC(UnkManager_801D3140 *manager);
void fn_802BEB90(void);
}

/* Class name and GameSystem base from RTTI; member names are inferred. Note that the constructor
 * leaves m_task and m_finished uninitialized; UnkSlot1 clears m_finished and assigns m_task only
 * when lbl_8057D6A0.field_0x38 is in 6..8. */
class Advertise : public GameSystem {
  public:
    Advertise();
    virtual ~Advertise();
    virtual bool UnkSlot1();
    virtual bool UnkSlot2();
    virtual bool UnkSlot3();
    virtual void UnkSlot4();

    /* 0x04 */ Task *m_task;
    /* 0x08 */ u8 m_finished;
};
CHECK_SIZEOF(Advertise, 0xC);

Advertise::Advertise() {
    fn_802BEB90();
}

Advertise::~Advertise() {}

bool Advertise::UnkSlot1() {
    m_finished = 0;
    fn_801D6340(fn_80053164(), -1, 0, 0);
    switch (lbl_8057D6A0.field_0x38) {
    case 6:
    case 7:
    case 8:
        m_task = new AdvReal::AdvFolder(fn_80046178()->m_levels[14]);
        fn_802062FC(&lbl_8057D6A0.field_0xCC);
        break;
    }
    fn_8025D6FC(Sonicteam::System::Singleton<
                UnkManager_801D3140,
                Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance());
    return true;
}

bool Advertise::UnkSlot2() {
    return m_finished != 0;
}

/* Lifecycle prerequisite (unresolved): the original loads m_task unconditionally at USA 0x801D3044
 * even though the constructor leaves m_task uninitialized and UnkSlot1 writes it only when
 * lbl_8057D6A0.field_0x38 is 6..8. What guarantees a valid pointer or null before UnkSlot3 runs
 * (e.g. caller zero-initialization or restricting entry to modes 6..8) is unresolved; native
 * behavior is preserved. */
bool Advertise::UnkSlot3() {
    if (m_task != 0) {
        m_task->m_flags |= 1;
    }
    fn_801D615C(fn_80053164(), 0);
    fn_801EB314(fn_8001C4F8());
    return true;
}

void Advertise::UnkSlot4() {
    m_finished = 1;
}

/* If the active GameSystem is an Advertise instance, invokes its slot 4 and returns true
 * (behaviour from its body; name unknown). */
extern "C" bool fn_801D2FD4(void) {
    Advertise *adv = dynamic_cast<Advertise *>(g_unk805EF9A8);
    if (adv != 0) {
        adv->UnkSlot4();
        return true;
    }
    return false;
}
