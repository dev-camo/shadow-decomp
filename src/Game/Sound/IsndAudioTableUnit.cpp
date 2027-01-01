/* The sound records of the audio data files. The file name is inferred from the class and the link
 * order: most files of this folder are linked in alphabetical order, and this one stands between
 * IsndADX.cpp and IsndCallSE.cpp. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/Sound/IsndAudioTableUnit.h"
#include "Game/System/RelocatableFile.h"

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

bool AudioTableUnit::LoadTable(const char *path, Group index) {
    if (index < 0 || index >= GROUP_COUNT) {
        return false;
    }

    AudioTableGroup *group = &m_groups[index];
    if (group->m_data) {
        ReleaseTable(index);
    }

    u32 size;
    void *data = FileManager::Instance()->Load(path, &size);
    if (!data) {
        return false;
    }

    group->m_data = data;
    group->m_relocatableFile = new RelocatableFile(data);
    AudioTableHeader *header = static_cast<AudioTableHeader *>(group->m_relocatableFile->m_data);
    group->m_entries = header->entries;
    group->m_count = header->count;
    return true;
}

bool AudioTableUnit::LoadGroup(Stage::Id stage, Group index) {
    switch (index) {
    case GROUP_SYSTEM:
        return LoadTable("sound/AudioDataSystem.bin", index);
    case GROUP_GADGET:
        return LoadTable("sound/AudioDataGadget.bin", index);
    case GROUP_WEAPON:
        return LoadTable("sound/AudioDataWeapon.bin", index);
    case GROUP_PLAYER:
        return LoadTable("sound/AudioDataPlayer.bin", index);
    case GROUP_PLAYER_HERO:
        return LoadTable("sound/AudioDataPlayerHero.bin", index);
    case GROUP_PLAYER_DARK:
        return LoadTable("sound/AudioDataPlayerDark.bin", index);
    case GROUP_ENEMY:
        return LoadTable("sound/AudioDataEnemy.bin", index);
    case GROUP_STAGE:
        for (int i = 0; s_stageSoundFiles[i].stage != Stage::None; i++) {
            if (s_stageSoundFiles[i].stage == stage) {
                return LoadTable(s_stageSoundFiles[i].path, index);
            }
        }
        break;
    }
    return false;
}

bool AudioTableUnit::ReleaseTable(Group index) {
    if (index < 0 || index >= GROUP_COUNT) {
        return false;
    }

    AudioTableGroup *group = &m_groups[index];
    if (group->m_data) {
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
    if (!group) {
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

    if (!entry) {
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
        return GROUP_SYSTEM;
    case 1:
        return GROUP_GADGET;
    case 2:
        return GROUP_WEAPON;
    case 3:
        return GROUP_PLAYER;
    case 4:
        return GROUP_PLAYER_HERO;
    case 5:
        return GROUP_PLAYER_DARK;
    case 6:
        return GROUP_ENEMY;
    case 7:
        return GROUP_STAGE;
    case 8:
        return GROUP_STAGE;
    case 9:
        return GROUP_STAGE;
    }
    return -1;
}

void AudioTableUnit::ClearUseCounts() {
    for (int i = 0; i < GROUP_COUNT; i++) {
        for (int j = 0; j < m_groups[i].m_count; j++) {
            m_groups[i].m_entries[j].useCount = 0;
        }
    }
}
