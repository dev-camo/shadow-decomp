/* Two small menu/system helpers (placeholder file name; original TU name unknown):
 * - AdvStoryCheckHolder (constructor 0x802C8390, Initialize, Finalize): holds an owned
 *   SavedataAnalyzer::StoryCheck pointer.
 * - AdvBgmSelector (constructor 0x802C8460, SelectBgm): selects the menu music ("sng_sys01.adx"
 *   to "sng_sys05.adx") and passes it to AudioManager::PlayBGM. The classes are declared in
 *   fn_802C8308.h. Definitions are in reverse address order (deferred inlining emits
 *   functions last-defined first). */
#include "Game/Advertise/fn_802C8308.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Common/SaveData.h"
#include "Game/Common/StoryCheck.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Entry in s_bgmEntries (struct and member names inferred). */
struct BgmEntry {
    /* 0x0 */ const char *tracks[2];
    /* 0x8 */ s32 index;
};
CHECK_SIZEOF(BgmEntry, 0xC);

/* System BGM table indexed by bgmId in [BGM_TITLE, BGM_BATTLE] (entry 0 is empty because BGM_NONE
 * stops BGM; name inferred). */
static BgmEntry s_bgmEntries[6] = {
    {{0, 0}, 0},
    {{"sng_sys01.adx", 0}, 0},
    {{"sng_sys02.adx", 0}, 0},
    {{"sng_sys03.adx", 0}, 0},
    {{"sng_sys04.adx", 0}, 0},
    {{"sng_sys05.adx", 0}, 0},
};

AdvBgmSelector::AdvBgmSelector() {
    m_currentBgm = BGM_NONE;
}

void AdvBgmSelector::SelectBgm(BgmId bgmId) {
    if (bgmId == BGM_NONE) {
        AudioManager::Instance()->StopBGM();
        m_currentBgm = BGM_NONE;
        return;
    }
    if (m_currentBgm != bgmId) {
        BgmEntry *entry = &s_bgmEntries[bgmId];
        if (entry->tracks[entry->index]) {
            AudioManager::Instance()->PlayBGM(entry->tracks[entry->index]);
        } else {
            entry->index = 0;
            AudioManager::Instance()->PlayBGM(entry->tracks[entry->index]);
        }
        entry->index++;
        if (entry->index >= 2) {
            entry->index = 0;
        }
        m_currentBgm = bgmId;
    }
}

AdvStoryCheckHolder::AdvStoryCheckHolder() {
    m_storyCheck = 0;
}

void AdvStoryCheckHolder::Initialize() {
    m_storyCheck = new SavedataAnalyzer::StoryCheck(SaveData::Instance());
    m_storyCheck->Analyze();
}

void AdvStoryCheckHolder::Finalize() {
    if (m_storyCheck) {
        delete m_storyCheck;
    }
}
