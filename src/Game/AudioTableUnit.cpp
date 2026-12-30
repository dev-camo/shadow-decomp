/* Game/AudioTableUnit.cpp (file name inferred from the class): the sound records of the audio data
 * files. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/AudioTableUnit.h"
#include "Game/RelocatableFile.h"

/* The sound file of a stage (names inferred). */
struct StageAudioTable {
    Stage::Id stage;
    const char *path;
};

static StageAudioTable s_stageSoundFiles[] = {
    {Stage::City1, "sound/AudioDataStageCity.bin"},
    {Stage::Highway, "sound/AudioDataStageCity.bin"},
    {Stage::City2, "sound/AudioDataStageCity.bin"},
    {Stage::Canyon1, "sound/AudioDataStageCanyon.bin"},
    {Stage::Canyon2, "sound/AudioDataStageCanyon.bin"},
    {Stage::PrisonIsland, "sound/AudioDataStageJungle.bin"},
    {Stage::Ruins, "sound/AudioDataStageJungle.bin"},
    {Stage::Jungle, "sound/AudioDataStageJungle.bin"},
    {Stage::HorrorCastle, "sound/AudioDataStagePark.bin"},
    {Stage::Circus, "sound/AudioDataStagePark.bin"},
    {Stage::Circuit, "sound/AudioDataStageElec.bin"},
    {Stage::EWorld, "sound/AudioDataStageElec.bin"},
    {Stage::ARKPast1, "sound/AudioDataStageArk2.bin"},
    {Stage::ARKPast2, "sound/AudioDataStageArk2.bin"},
    {Stage::ARKRuins1, "sound/AudioDataStageArk1.bin"},
    {Stage::Space, "sound/AudioDataStageArk1.bin"},
    {Stage::ARKRuins2, "sound/AudioDataStageArk1.bin"},
    {Stage::Sky, "sound/AudioDataStageBase.bin"},
    {Stage::GunsBase, "sound/AudioDataStageBase.bin"},
    {Stage::EggmansBase, "sound/AudioDataStageBase.bin"},
    {Stage::DoomsBase1, "sound/AudioDataStageDoom.bin"},
    {Stage::DoomsBase2, "sound/AudioDataStageDoom.bin"},
    {Stage::DoomsCore, "sound/AudioDataStageDoom.bin"},
    {Stage::BossBK1, "sound/AudioDataStageBKBoss.bin"},
    {Stage::BossBK2, "sound/AudioDataStageBKBoss.bin"},
    {Stage::BossGUN1, "sound/AudioDataStageGunBoss.bin"},
    {Stage::BossGUN2, "sound/AudioDataStageGunBoss.bin"},
    {Stage::BossEggMeka1, "sound/AudioDataStageEggBoss.bin"},
    {Stage::BossEggMeka2, "sound/AudioDataStageEggBoss.bin"},
    {Stage::BossEggMeka3, "sound/AudioDataStageEggBoss.bin"},
    {Stage::BossBlack_0610, "sound/AudioDataStageLastBKBoss.bin"},
    {Stage::BossBlack_0616, "sound/AudioDataStageLastBKBoss.bin"},
    {Stage::BossBlack_0617, "sound/AudioDataStageLastBKBoss.bin"},
    {Stage::BossSonic_0611, "sound/AudioDataStageLastGunBoss.bin"},
    {Stage::BossSonic_0613, "sound/AudioDataStageLastGunBoss.bin"},
    {Stage::BossSonic_0618, "sound/AudioDataStageLastGunBoss.bin"},
    {Stage::BossEggmanRobbo_0612, "sound/AudioDataStageLastEggBoss.bin"},
    {Stage::BossEggmanRobbo_0614, "sound/AudioDataStageLastEggBoss.bin"},
    {Stage::BossEggmanRobbo_0615, "sound/AudioDataStageLastEggBoss.bin"},
    {Stage::BossLast, "sound/AudioDataStageFinalBoss.bin"},
    {Stage::GUN2P_0800, "sound/AudioDataStageBase.bin"},
    {Stage::GUN2P_0801, "sound/AudioDataStageBase.bin"},
    {Stage::GUN2P_0802, "sound/AudioDataStageBase.bin"},
    {Stage::None, ""},
};

AudioTableGroup::AudioTableGroup() {
    m_count = 0;
    m_entries = 0;
    m_data = 0;
    m_relocatableFile = 0;
}

AudioTableUnit::AudioTableUnit() {}

AudioTableUnit::~AudioTableUnit() {}

bool AudioTableUnit::LoadTable(const char *path, int index) {
    if (index < 0 || index >= 8) {
        return false;
    }

    AudioTableGroup *group = &m_groups[index];
    if (group->m_data != 0) {
        ReleaseTable(index);
    }

    u32 size;
    void *data = FileManager::Instance()->Load(path, &size);
    if (data == 0) {
        return false;
    }

    group->m_data = data;
    group->m_relocatableFile = new RelocatableFile(data);
    AudioTableHeader *header = static_cast<AudioTableHeader *>(group->m_relocatableFile->m_data);
    group->m_entries = header->entries;
    group->m_count = header->count;
    return true;
}

bool AudioTableUnit::LoadGroup(Stage::Id stage, int index) {
    switch (index) {
    case 0:
        return LoadTable("sound/AudioDataSystem.bin", index);
    case 1:
        return LoadTable("sound/AudioDataGadget.bin", index);
    case 2:
        return LoadTable("sound/AudioDataWeapon.bin", index);
    case 3:
        return LoadTable("sound/AudioDataPlayer.bin", index);
    case 4:
        return LoadTable("sound/AudioDataPlayerHero.bin", index);
    case 5:
        return LoadTable("sound/AudioDataPlayerDark.bin", index);
    case 6:
        return LoadTable("sound/AudioDataEnemy.bin", index);
    case 7:
        for (int i = 0; s_stageSoundFiles[i].stage != Stage::None; i++) {
            if (s_stageSoundFiles[i].stage == stage) {
                return LoadTable(s_stageSoundFiles[i].path, index);
            }
        }
        break;
    }
    return false;
}

bool AudioTableUnit::ReleaseTable(int index) {
    if (index < 0 || index >= 8) {
        return false;
    }

    AudioTableGroup *group = &m_groups[index];
    if (group->m_data != 0) {
        delete group->m_relocatableFile;
        group->m_relocatableFile = 0;
        FreeMemory(group->m_data);
        group->m_data = 0;
        group->m_entries = 0;
        group->m_count = 0;
    }
    return true;
}

SE_TABLE *AudioTableUnit::GetDataFromID(u16 id) {
    AudioTableGroup *group = GetTblFromID(id);
    if (group == 0) {
        return 0;
    }

    /* Matching workaround: widen the ID to the record's type before declaring entry.
     * Comparing id directly swaps r5 and r6. Revisit when the original lookup is known. */
    const s32 soundId = id;
    SE_TABLE *entry = 0;
    for (int i = 0; i < group->m_count; i++) {
        if (soundId == group->m_entries[i].id) {
            entry = &group->m_entries[i];
            break;
        }
    }

    if (entry == 0) {
        return 0;
    }
    if (entry->number < 0) {
        return 0;
    }
    if (entry->useLimit != 0) {
        if (entry->useCount < entry->useLimit) {
            entry->useCount++;
            return entry;
        }
        return 0;
    }
    return entry;
}

AudioTableGroup *AudioTableUnit::GetTblFromID(u16 id) {
    int index = GetTblNumFromID(id);
    if (index < 0) {
        return 0;
    }
    return &m_groups[index];
}

int AudioTableUnit::GetTblNumFromID(u16 id) {
    /* The mask and the byte follow the copy in the PS2 release (SLUS-21261, 0x306204 to 0x30620C);
     * the GameCube compiler gives the same code for id >> 12. */
    u8 category = (id & 0xF000) >> 12;
    switch (category) {
    case 0xE:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    case 8:
        return 7;
    case 9:
        return 7;
    }
    return -1;
}

void AudioTableUnit::ClearUseCounts() {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < m_groups[i].m_count; j++) {
            m_groups[i].m_entries[j].useCount = 0;
        }
    }
}
