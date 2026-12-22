/* Game/fn_801D844C.cpp (placeholder file name): the sound records of the audio data files
 * (UnkSoundData_801D8890). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkSoundData_801D8890.h"
#include "Game/UnkTable_8040E61C.h"

/* The stage sound file of each stage number (the stage argument of fn_801D8680). Table name
 * inferred: fn_801D8680 searches it for the stage and loads the path; the entries are stage numbers
 * and sound/AudioDataStage*.bin paths. */
struct UnkStageSoundFile_801D8680 {
    s32 stage;
    const char *path;
};

static UnkStageSoundFile_801D8680 s_stageSoundFiles[] = {
    {5, "sound/AudioDataStageCity.bin"},         {8, "sound/AudioDataStageCity.bin"},
    {12, "sound/AudioDataStageCity.bin"},        {7, "sound/AudioDataStageCanyon.bin"},
    {14, "sound/AudioDataStageCanyon.bin"},      {10, "sound/AudioDataStageJungle.bin"},
    {16, "sound/AudioDataStageJungle.bin"},      {19, "sound/AudioDataStageJungle.bin"},
    {9, "sound/AudioDataStagePark.bin"},         {11, "sound/AudioDataStagePark.bin"},
    {6, "sound/AudioDataStageElec.bin"},         {15, "sound/AudioDataStageElec.bin"},
    {13, "sound/AudioDataStageArk2.bin"},        {21, "sound/AudioDataStageArk2.bin"},
    {17, "sound/AudioDataStageArk1.bin"},        {20, "sound/AudioDataStageArk1.bin"},
    {25, "sound/AudioDataStageArk1.bin"},        {18, "sound/AudioDataStageBase.bin"},
    {22, "sound/AudioDataStageBase.bin"},        {24, "sound/AudioDataStageBase.bin"},
    {23, "sound/AudioDataStageDoom.bin"},        {26, "sound/AudioDataStageDoom.bin"},
    {27, "sound/AudioDataStageDoom.bin"},        {28, "sound/AudioDataStageBKBoss.bin"},
    {32, "sound/AudioDataStageBKBoss.bin"},      {30, "sound/AudioDataStageGunBoss.bin"},
    {33, "sound/AudioDataStageGunBoss.bin"},     {29, "sound/AudioDataStageEggBoss.bin"},
    {31, "sound/AudioDataStageEggBoss.bin"},     {34, "sound/AudioDataStageEggBoss.bin"},
    {35, "sound/AudioDataStageLastBKBoss.bin"},  {41, "sound/AudioDataStageLastBKBoss.bin"},
    {42, "sound/AudioDataStageLastBKBoss.bin"},  {36, "sound/AudioDataStageLastGunBoss.bin"},
    {38, "sound/AudioDataStageLastGunBoss.bin"}, {43, "sound/AudioDataStageLastGunBoss.bin"},
    {37, "sound/AudioDataStageLastEggBoss.bin"}, {39, "sound/AudioDataStageLastEggBoss.bin"},
    {40, "sound/AudioDataStageLastEggBoss.bin"}, {44, "sound/AudioDataStageFinalBoss.bin"},
    {45, "sound/AudioDataStageBase.bin"},        {46, "sound/AudioDataStageBase.bin"},
    {47, "sound/AudioDataStageBase.bin"},        {-1, ""},
};

UnkSoundGroup_801D88D4::UnkSoundGroup_801D88D4() {
    m_count = 0;
    m_entries = 0;
    m_data = 0;
    m_table = 0;
}

UnkSoundData_801D8890::UnkSoundData_801D8890() {}

UnkSoundData_801D8890::~UnkSoundData_801D8890() {}

bool UnkSoundData_801D8890::fn_801D875C(const char *path, int index) {
    if (index < 0 || index >= 8) {
        return false;
    }

    UnkSoundGroup_801D88D4 *group = &m_groups[index];
    if (group->m_data != 0) {
        fn_801D8600(index);
    }

    u32 size;
    void *data = UnkFileManager_800371D8::Instance()->Load(path, &size);
    if (data == 0) {
        return false;
    }

    group->m_data = data;
    group->m_table = new UnkTable_8040E61C(data);
    UnkSoundFileHeader_801D875C *header =
        static_cast<UnkSoundFileHeader_801D875C *>(group->m_table->field_0x14);
    group->m_entries = header->entries;
    group->m_count = header->count;
    return true;
}

bool UnkSoundData_801D8890::fn_801D8680(int stage, int kind) {
    switch (kind) {
    case 0:
        return fn_801D875C("sound/AudioDataSystem.bin", kind);
    case 1:
        return fn_801D875C("sound/AudioDataGadget.bin", kind);
    case 2:
        return fn_801D875C("sound/AudioDataWeapon.bin", kind);
    case 3:
        return fn_801D875C("sound/AudioDataPlayer.bin", kind);
    case 4:
        return fn_801D875C("sound/AudioDataPlayerHero.bin", kind);
    case 5:
        return fn_801D875C("sound/AudioDataPlayerDark.bin", kind);
    case 6:
        return fn_801D875C("sound/AudioDataEnemy.bin", kind);
    case 7:
        for (int i = 0; s_stageSoundFiles[i].stage != -1; i++) {
            if (s_stageSoundFiles[i].stage == stage) {
                return fn_801D875C(s_stageSoundFiles[i].path, kind);
            }
        }
        break;
    }
    return false;
}

/* Matching workaround: auto_inline is switched on for this definition only. The original keeps
 * fn_801D8600's own copy but expands its body in fn_801D875C. Without the pragma fn_801D875C calls
 * it (47 words, the original has 62); with -inline auto for the whole file, fn_801D852C also
 * expands fn_801D8498 (76 words, the original has 53). Declaring fn_801D8600 inline gives the same
 * fn_801D875C but no out-of-line copy at all, while the original keeps the copy at its address for
 * the audio manager's eight calls. Revisit when the original inline settings of this file, or an
 * inline form of fn_801D8600 that also keeps the copy, are found. */
#pragma auto_inline on
bool UnkSoundData_801D8890::fn_801D8600(int index) {
    if (index < 0 || index >= 8) {
        return false;
    }

    UnkSoundGroup_801D88D4 *group = &m_groups[index];
    if (group->m_data != 0) {
        delete group->m_table;
        group->m_table = 0;
        fn_80049B34(group->m_data);
        group->m_data = 0;
        group->m_entries = 0;
        group->m_count = 0;
    }
    return true;
}
#pragma auto_inline reset

UnkSoundEntry_801D852C *UnkSoundData_801D8890::fn_801D852C(u16 id) {
    UnkSoundGroup_801D88D4 *group = fn_801D8498(id);
    if (group == 0) {
        return 0;
    }

    /* Matching workaround: widen the ID to the record's type before declaring entry.
     * Comparing id directly swaps r5 and r6. Revisit when the original lookup is known. */
    const s32 soundId = id;
    UnkSoundEntry_801D852C *entry = 0;
    for (int i = 0; i < group->m_count; i++) {
        if (soundId == group->m_entries[i].field_0x4) {
            entry = &group->m_entries[i];
            break;
        }
    }

    if (entry == 0) {
        return 0;
    }
    if (entry->field_0x9 < 0) {
        return 0;
    }
    if (entry->field_0x14 != 0) {
        if (entry->field_0x10 < entry->field_0x14) {
            entry->field_0x10++;
            return entry;
        }
        return 0;
    }
    return entry;
}

UnkSoundGroup_801D88D4 *UnkSoundData_801D8890::fn_801D8498(u16 id) {
    int index;
    switch (id >> 12) {
    case 0xE:
        index = 0;
        break;
    case 1:
        index = 1;
        break;
    case 2:
        index = 2;
        break;
    case 3:
        index = 3;
        break;
    case 4:
        index = 4;
        break;
    case 5:
        index = 5;
        break;
    case 6:
        index = 6;
        break;
    case 7:
        index = 7;
        break;
    case 8:
        index = 7;
        break;
    case 9:
        index = 7;
        break;
    default:
        index = -1;
        break;
    }

    if (index < 0) {
        return 0;
    }
    return &m_groups[index];
}

void UnkSoundData_801D8890::fn_801D844C() {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < m_groups[i].m_count; j++) {
            m_groups[i].m_entries[j].field_0x10 = 0;
        }
    }
}
