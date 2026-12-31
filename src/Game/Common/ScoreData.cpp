/* The table of common/ScoreData.bin, which says how many points everything is worth, and the
 * function that gives them (file name inferred from the data file). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/ScoreData.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Math/SharedConstants.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/System/RelocatableFile.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The five numbers of a row, as SendScoreCommand takes them (names inferred, see ScoreRow). */
struct ScoreValues {
    ScoreValues(s32 dark, s32 normal, s32 hero, s32 darkEnergy, s32 heroEnergy)
        : darkScore(dark), normalScore(normal), heroScore(hero), darkGauge(darkEnergy),
          heroGauge(heroEnergy) {}

    /* 0x00 */ s32 darkScore;
    /* 0x04 */ s32 normalScore;
    /* 0x08 */ s32 heroScore;
    /* 0x0C */ s32 darkGauge;
    /* 0x10 */ s32 heroGauge;
};
CHECK_SIZEOF(ScoreValues, 0x14);

/* A row of common/ScoreData.bin (names inferred). What the numbers mean follows from where
 * Player::Executer adds them, and the labels agree: "EnergyCoreDark" has 200 and 30000 in the dark
 * columns, "EnergyCoreHero" in the hero columns, and "Ring" has only a normal score (10). */
struct ScoreRow {
    /* 0x00 */ s32 darkScore;
    /* 0x04 */ s32 normalScore;
    /* 0x08 */ s32 heroScore;
    /* 0x0C */ s32 darkGauge;
    /* 0x10 */ s32 heroGauge;
    /* 0x14 */ const char *label; /* ScoreId is named after it; not read by the game */
};
CHECK_SIZEOF(ScoreRow, 0x18);

/* The start of the file's data (names inferred; the file has 115 rows). */
struct ScoreTable {
    /* 0x0 */ ScoreRow *rows;
    /* 0x4 */ s32 count; /* not read by the game */
};
CHECK_SIZEOF(ScoreTable, 0x8);

/* USA 0x805EFC28; g_gaugeMax as an integer (name inferred). Nothing in this file uses it. */
static const s32 s_gaugeMax = g_gaugeMax;
static void *s_scoreDataBuf;         /* USA 0x805EFC2C */
static RelocatableFile *s_scoreFile; /* USA 0x805EFC30 */
static ScoreRow *s_scoreRows;        /* USA 0x805EFC34 */

/* Sends the character a ScoreCommand with the five numbers. Always returns true. When the
 * allocation fails, the character gets a null pointer. (Name inferred.) */
bool SendScoreCommand(const boost::shared_ptr<CharInfo> &charInfo, const ScoreValues &values);

void LoadScoreData() {
    u32 size = 0;
    s_scoreDataBuf = FileManager::Instance()->Load("common/ScoreData.bin", &size);
    if (s_scoreDataBuf) {
        s_scoreFile = new RelocatableFile(s_scoreDataBuf);
        s_scoreRows = static_cast<ScoreTable *>(s_scoreFile->m_data)->rows;
    }
}

void UnloadScoreData() {
    if (s_scoreFile) {
        delete s_scoreFile;
        s_scoreFile = 0;
    }
    if (s_scoreDataBuf) {
        FreeMemory(s_scoreDataBuf);
        s_scoreDataBuf = 0;
    }
}

bool AddScore(const boost::shared_ptr<CharInfo> &charInfo, ScoreId id) {
    if (id == SCORE_UNKNOWN) {
        return false;
    }
    return SendScoreCommand(charInfo,
                            ScoreValues(s_scoreRows[id].darkScore, s_scoreRows[id].normalScore,
                                        s_scoreRows[id].heroScore, s_scoreRows[id].darkGauge,
                                        s_scoreRows[id].heroGauge));
}

bool SendScoreCommand(const boost::shared_ptr<CharInfo> &charInfo, const ScoreValues &values) {
    ScoreCommand *command = new ScoreCommand(values.darkScore, values.normalScore, values.heroScore,
                                             values.darkGauge, values.heroGauge);
    charInfo->ReceiveCommand(command);
    return true;
}
