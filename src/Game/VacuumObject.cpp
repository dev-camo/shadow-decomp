/* VacuumObject, the state object it keeps (UnkVacuumState_802389BC) and VacuumObjectTask (classes
 * described in Game/VacuumObject.h and below). File name inferred from the class name.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/VacuumObject.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/WeaponVacuumBase.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The state of an object that a character pulls in, kept by VacuumObject at 0x4 (placeholder
 * class name; it has no RTTI). It keeps the weapon that pulls the object and the character info
 * that owns it, and moves an offset (0x48) relative to a matrix (0x18) towards the matrix's origin
 * while spinning it (behaviour inferred from the functions below). Its functions keep placeholder
 * names. */
class UnkVacuumState_802389BC {
  public:
    UnkVacuumState_802389BC(int kind);
    ~UnkVacuumState_802389BC();
    /* Sets the offset to position in the space of the matrix at 0x18 (through its inverse),
     * clears the velocity at 0x54, stores the offset's length at 0x68 and restarts the spin
     * (behaviour inferred). */
    void fn_802388B8(const Fn8040Vector3 *position);
    /* Returns the object's position: the offset transformed by the matrix (behaviour from its
     * body). */
    Fn8040Vector3 fn_80238880();
    /* Spins the offset and velocity and pulls the offset towards the origin for dt seconds; sets
     * flag 0 at 0x78 when it gets there (behaviour inferred). */
    void fn_80238654(float dt);
    /* True while the weapon or the character info has not expired (behaviour from its body). */
    bool fn_80238600();
    /* Returns the character info at 0xC while it has not expired, otherwise the owner of the
     * weapon while that has not expired, otherwise an empty pointer (behaviour from its body). */
    boost::weak_ptr<CharInfo> fn_8023851C();

    /* 0x00 */ int m_kind; /* the kind VacuumObject's constructor receives (name inferred) */
    /* 0x04 */ boost::weak_ptr<Weapon::WeaponVacuumBase> m_weapon; /* VacuumCommand::m_weapon */
    /* 0x0C */ boost::weak_ptr<CharInfo> field_0xC;                /* VacuumCommand::field_0x24 */
    /* 0x14 */ int field_0x14; /* VacuumCommand::field_0x2C, passed on to the weapon */
    /* 0x18 */ Fn8040Matrix34 field_0x18;
    /* 0x48 */ Fn8040Vector3 field_0x48; /* the offset */
    /* 0x54 */ Fn8040Vector3 field_0x54; /* the offset's velocity */
    /* 0x60 */ float field_0x60;         /* spin rate in radians per second (inferred) */
    /* 0x64 */ float field_0x64;         /* change of the spin rate in degrees per second */
    /* 0x68 */ float field_0x68;         /* the offset's length when fn_802388B8 set it */
    /* 0x6C */ UnkRotation3 field_0x6C;
    /* 0x78 */ UnkBitFlags_80014E04 field_0x78;
    /* 0x7C */ boost::weak_ptr<Effect::System::EffectElement> field_0x7C;
};
CHECK_SIZEOF(UnkVacuumState_802389BC, 0x84);

/* The float 3.5 that the header describes. */
const float lbl_805F72B0 = 3.5f;
/* -1080 degrees in radians (see the header). */
const float lbl_805EFEE8 = DegreesToRadians(-1080.0f);
/* The magnitudes of the pull towards the origin in fn_80238654 while the character info is alive
 * and after it has expired (purpose inferred). The original's static initialiser (USA (GUPE8P)
 * 0x80238A4C) stores 1500 and 6000 to these .sbss words at startup, as fn_8005AE20 (ten times
 * its argument) gives for 150 and 600; the arguments are inferred from that factor. */
static const float lbl_805EFEEC = fn_8005AE20(150.0f);
static const float lbl_805EFEF0 = fn_8005AE20(600.0f);

UnkVacuumState_802389BC::UnkVacuumState_802389BC(int kind)
    : m_kind(kind), field_0x6C(0.0f, 0.0f, 0.0f) {
    //! @bug The direction of the spin is chosen from field_0x48.x before anything has written
    //! field_0x48; fn_802388B8 sets the offset and chooses again before the spin is used.
#ifndef SHADOW_MATCHING
    fn_8040CE60(&field_0x48);
#endif
    fn_8040CE60(&field_0x54);
    field_0x60 = 0.0f;
    field_0x64 = field_0x48.x >= 0.0f ? -1750.0f : 1750.0f;
}

/* Matching workaround: #pragma auto_inline on/reset around this destructor keeps
 * boost::checked_delete<UnkVacuumState_802389BC> out of line (USA (GUPE8P) 0x80238400) under
 * -inline noauto, with the destructor emitted here as in the game, as in Game/AdvRealSynopsis.cpp.
 * Without it the file has no checked_delete<UnkVacuumState_802389BC> and
 * scoped_ptr<UnkVacuumState_802389BC>::~scoped_ptr (USA 0x802383B4) differs. A tooling constraint,
 * not a claim about the original source; revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkVacuumState_802389BC::~UnkVacuumState_802389BC() {}
#pragma auto_inline reset

void UnkVacuumState_802389BC::fn_802388B8(const Fn8040Vector3 *position) {
    Fn8040Matrix34 inverse = fn_8040BEF8(&field_0x18);
    field_0x48 = inverse * *position;
    fn_8040CE60(&field_0x54);
    field_0x68 = fn_8040CF50(field_0x48);
    field_0x60 = 0.0f;
    field_0x64 = field_0x48.x >= 0.0f ? -1750.0f : 1750.0f;
}

Fn8040Vector3 UnkVacuumState_802389BC::fn_80238880() {
    return field_0x18 * field_0x48;
}

void UnkVacuumState_802389BC::fn_80238654(float dt) {
    bool arrived = false;
    if (!field_0xC.expired()) {
        field_0x60 += DegreesToRadians(field_0x64 * dt);
        field_0x48 = fn_8040D0AC(field_0x48, field_0x60 * dt);
        field_0x54 = fn_8040D0AC(field_0x54, field_0x60 * dt);
        Fn8040Vector3 acceleration = fn_80016284(fn_8040CEE8(field_0x48)) * lbl_805EFEEC;
        fn_804103E8(&field_0x48, &field_0x54, &acceleration, 20.0f, dt);
        if (fn_8040CF2C(field_0x48) < 4.0f) {
            arrived = true;
        }
    } else {
        field_0x60 += DegreesToRadians(field_0x64 * dt);
        field_0x48 = fn_8040D044(field_0x48, field_0x60 * dt);
        field_0x54 = fn_8040D044(field_0x54, field_0x60 * dt);
        Fn8040Vector3 acceleration =
            fn_80016284(fn_8040CEE8(field_0x48 + Fn8040Vector3(field_0x48.x, field_0x48.y, 0.0f))) *
            lbl_805EFEF0;
        fn_804103E8(&field_0x48, &field_0x54, &acceleration, 20.0f, dt);
        if (field_0x48.z < 0.0f) {
            arrived = true;
        }
    }
    if (arrived) {
        fn_8040CE60(&field_0x48);
        fn_8040CE60(&field_0x54);
        field_0x78.Set(0);
    }
}

/* Matching workaround: order-only stand-in for a function the linker stripped from the shipped
 * binary (its body is unknown). The file's .sdata2 holds 0.0, -1750 and 1750 (USA (GUPE8P)
 * 0x805F72C0-0x805F72C8) ahead of fn_80238654's 180, 20 and 4, yet only fn_802388B8 and the
 * constructor, which follow fn_80238654, load them; this compiler creates a function's float
 * constants when it generates the function, so a function generated between fn_8023800C and
 * fn_80238654 used them first. Defining it here gives that order; the linker strips it again.
 * Revisit if the original function is found. */
void UnkDeadStripped_80238654(UnkVacuumState_802389BC *state) {
    state->field_0x60 = 0.0f;
    state->field_0x64 = state->field_0x48.x >= 0.0f ? -1750.0f : 1750.0f;
}

bool UnkVacuumState_802389BC::fn_80238600() {
    if (!m_weapon.expired()) {
        return true;
    } else if (!field_0xC.expired()) {
        return true;
    }
    return false;
}

boost::weak_ptr<CharInfo> UnkVacuumState_802389BC::fn_8023851C() {
    if (!field_0xC.expired()) {
        return field_0xC;
    } else if (!m_weapon.expired()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon = m_weapon.lock();
        return weapon->GetOwner();
    }
    return boost::weak_ptr<CharInfo>();
}

VacuumObject::VacuumObject(int kind, VacuumCommand *command)
    : field_0x4(new UnkVacuumState_802389BC(kind)) {
    field_0x4->m_weapon = command->m_weapon;
    field_0x4->field_0xC = command->field_0x24;
    field_0x4->field_0x14 = command->field_0x2C;
    field_0x4->field_0x18 = fn_80237EE4();
}

VacuumObject::~VacuumObject() {
    if (!field_0x4->field_0x7C.expired()) {
        field_0x4->field_0x7C.lock()->RequestStop();
    }
}

void VacuumObject::fn_802382E0(const Fn8040Vector3 *position) {
    field_0x4->fn_802388B8(position);
}

Fn8040Vector3 VacuumObject::fn_802382B0() {
    return field_0x4->fn_80238880();
}

void VacuumObject::fn_80238268(const UnkRotation3 *rotation) {
    field_0x4->field_0x6C = *rotation;
}

UnkRotation3 VacuumObject::fn_80238248() {
    return field_0x4->field_0x6C;
}

void VacuumObject::Update(float dt) {
    field_0x4->field_0x18 = fn_80237EE4();
    field_0x4->fn_80238654(dt);
    if (!field_0x4->field_0x7C.expired()) {
        fn_80425E4C(field_0x4->field_0x7C.lock().get(), fn_802382B0());
    }
}

void VacuumObject::fn_80238184(const Fn8040Vector3 *target) {}

void VacuumObject::fn_80238180() {}

void VacuumObject::fn_802380C4(int effect) {
    if (!field_0x4->field_0x7C.expired()) {
        field_0x4->field_0x7C.lock()->RequestStop();
        field_0x4->field_0x7C.reset();
    }
    field_0x4->field_0x7C = fn_801D2BB0(0, effect, 0);
}

UnkBitFlags_80014E04 *VacuumObject::fn_802380B8() {
    return &field_0x4->field_0x78;
}

int VacuumObject::fn_802380AC() {
    return field_0x4->m_kind;
}

bool VacuumObject::fn_80238088() {
    return field_0x4->fn_80238600();
}

boost::weak_ptr<CharInfo> VacuumObject::fn_80238058() {
    return field_0x4->fn_8023851C();
}

const boost::weak_ptr<Weapon::WeaponVacuumBase> &VacuumObject::fn_8023804C() {
    return field_0x4->m_weapon;
}

float VacuumObject::fn_8023800C() {
    return 1.0f - fn_8040CF50(field_0x4->field_0x48) / field_0x4->field_0x68;
}

Fn8040Matrix34 *VacuumObject::fn_80238000() {
    return &field_0x4->field_0x18;
}

Fn8040Matrix34 VacuumObject::fn_80237F10() {
    if (!field_0x4->m_weapon.expired()) {
        return *field_0x4->m_weapon.lock()->fn_80277620();
    } else if (!field_0x4->field_0xC.expired()) {
        boost::shared_ptr<CharInfo> charInfo = field_0x4->field_0xC.lock();
        return fn_8040FFBC(fn_8040B034(charInfo->m_position), &charInfo->m_rotation,
                           charInfo->field_0x30);
    }
    //! @bug When both the weapon and the character info have expired, the function returns
    //! without writing its result, and the callers copy whatever the result holds.
#ifndef SHADOW_MATCHING
    return lbl_805E0720;
#endif
}

Fn8040Matrix34 VacuumObject::fn_80237EE4() {
    return fn_80237F10();
}

extern "C" int fn_80237EDC(VacuumCommand *command) {
    return 1;
}

extern "C" int fn_80237E34(VacuumCommand *command) {
    if (!command->m_weapon.expired()) {
        boost::shared_ptr<Weapon::WeaponVacuumBase> weapon = command->m_weapon.lock();
        switch (weapon->GetField0x14()) {
        case 0x3D:
        case 0x3E:
            return 1;
        }
    }
    return 2;
}

VacuumObjectTask::VacuumObjectTask(const boost::shared_ptr<VacuumObject> &object)
    : Task(UnkTaskManager_8001C4F8::Instance()->GetLayer(13)), m_object(object) {
    m_name = "VacuumObject";
    boost::weak_ptr<Weapon::WeaponVacuumBase> weak = m_object->fn_8023804C();
    if (!weak.expired()) {
        boost::shared_ptr<Weapon::WeaponVacuumBase> weapon = weak.lock();
        switch (m_object->fn_802380AC()) {
        case 0:
            break;
        case 1:
            weapon->fn_80239E94(1);
            weapon->fn_80239C9C(m_object->field_0x4->field_0x14);
            break;
        case 2:
            weapon->fn_80239C28(m_object);
            weapon->fn_80239C9C(m_object->field_0x4->field_0x14);
            break;
        }
    }
}

VacuumObjectTask::~VacuumObjectTask() {
    boost::weak_ptr<Weapon::WeaponVacuumBase> weak = m_object->fn_8023804C();
    if (!weak.expired()) {
        boost::shared_ptr<Weapon::WeaponVacuumBase> weapon = weak.lock();
        switch (m_object->fn_802380AC()) {
        case 0:
            break;
        case 1:
            weapon->fn_80239E94(-1);
            weapon->fn_80239C8C(m_object->field_0x4->field_0x14);
            break;
        case 2:
            weapon->fn_80239C28(boost::weak_ptr<VacuumObject>());
            weapon->fn_80239C8C(m_object->field_0x4->field_0x14);
            break;
        }
    }
}

void VacuumObjectTask::Update(float dt) {
    if (!m_object->fn_80238088()) {
        Finish();
        return;
    }
    switch (m_object->fn_802380AC()) {
    case 0:
    case 1:
        if (m_object->fn_802380B8()->Test(0)) {
            m_object->fn_80238180();
            Finish();
            return;
        }
        break;
    case 2:
        if (m_object->fn_802380B8()->Test(0) && !m_object->fn_802380B8()->Test(2)) {
            m_object->fn_802380B8()->Set(2);
            Fn8040Vector3 position = m_object->fn_802382B0();
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x2026, &position, 0, 1);
        }
        if (m_object->fn_802380B8()->Test(1)) {
            Finish();
            return;
        }
        break;
    }
    m_object->Update(dt);
}
