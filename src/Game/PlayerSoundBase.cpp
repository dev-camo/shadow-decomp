/* Player::SoundBase (class name from RTTI): the base of a character's sound task, which plays the
 * entries of a sound table. File name inferred from the class. The methods below are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SoundBase.h"
#include "Game/PlayerBase.h"
#include "Game/UnkSoundManager_80053164.h"

namespace Player {

/* player must hold a live player: the constructor registers the task in its word at 0x240 and the
 * destructor clears that word, so the player must outlive the task. */
SoundBase::SoundBase(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_name = "Sound";
    m_player->field_0x240 = this;
    field_0x30 = 0;
}

SoundBase::~SoundBase() {
    m_player->field_0x240 = 0;
}

/* index is not checked in either list: it must be within the list of the table that the caller
 * passes. */
void SoundBase::fn_802DBD4C(const UnkSoundTable_805F8F90 *table, int index, int idOffset) {
    fn_802DBBE0(&table->field_0x0[index], idOffset);
}

void SoundBase::fn_802DBD1C(const UnkSoundTable_805F8F90 *table, int index) {
    fn_802DBBE0(&table->field_0x4[index], 0);
}

UnkSoundHandle_801D3DC8 SoundBase::fn_802DBC8C(const UnkSoundTable_805F8F90 *table, int index,
                                               void *owner) {
    const UnkSoundEntry_805020F8 *entry = &table->field_0x4[index];
    if (entry->field_0x0 != 0 && entry->field_0x10 >= 0) {
        u16 id = entry->field_0x10;
        if (entry->field_0xC > 0) {
            id = id + (field_0x30++ & entry->field_0xC);
        }
        return fn_801D3EF0(id, owner);
    }
    return UnkSoundHandle_801D3DC8();
}

/* The sound id is truncated to 16 bits. For an entry with a positive field_0xC, field_0x30 is
 * incremented before the sound manager is called, so it counts attempts even when the manager
 * rejects the id; the signed remainder of its value before the increment (divw at USA (GUPE8P)
 * 0x802DBC28) is added to the id. The variant is in [0, field_0xC) only while the counter is not
 * negative, and the increment assumes the counter stays below INT_MAX. */
void SoundBase::fn_802DBBE0(const UnkSoundEntry_805020F8 *entry, int idOffset) {
    if (entry != 0 && entry->field_0x0 != 0) {
        if (entry->field_0x10 >= 0) {
            u16 id = entry->field_0x10 + idOffset;
            if (entry->field_0xC > 0) {
                id = id + field_0x30++ % entry->field_0xC;
            }
            UnkSoundManager_80053164 *manager = UnkSoundManagerSingleton_80053164::Instance();
            /* Matching workaround: the conversion of id, already a u16, stands in for an
             * unrecovered int-typed step (an inline parameter or another expression). The
             * original truncates id again after the manager call (clrlwi at USA (GUPE8P)
             * 0x802DBC48); passing id plainly gives mr there (measured), while fn_802DBC8C
             * passes its u16 id plainly (mr at 0x802DBCF0). Revisit when another caller of this
             * shape, or Player::Shadow::Sound's file, shows the original form. */
            fn_801D560C(manager, static_cast<u16>(id), 0, 0);
        }
        if (entry->field_0x14 >= 0) {
            UnkSoundManager_80053164 *manager = UnkSoundManagerSingleton_80053164::Instance();
            fn_801D51A0(manager, entry->field_0x14, -1, -1);
        }
    }
}

} // namespace Player
