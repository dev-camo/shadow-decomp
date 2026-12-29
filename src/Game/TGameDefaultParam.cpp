/* TGameDefaultParam (class name from the boost::bind type name that its constructor records): the
 * reader of the parameter files (behaviour in the header). The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The handlers that read a word from the line copy the text after the colon into a 0x20-byte buffer
 * with strncpy and then search it with strstr: a value of 0x20 characters or more leaves the buffer
 * without a terminator, so the file's values must be shorter. */
#include "Game/TGameDefaultParam.h"
#include <cstring>
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/MissionManager.h"
#include "Game/StageInfoTable.h"
#include "Game/AudioManager.h"
#include "boost/bind.hpp"
#include <dolphin/os.h>

/* Copies the value of the current line into buffer and returns true; returns false when the line
 * has no ':' or the character right after the first ':' is a NUL or '\n' (a line end after spaces
 * still gives true with that line end as the value). The value starts after the
 * character that follows the first ':' and any spaces after that character; strncpy copies at
 * most 0x20 characters of it (inferred helper: the handlers inline the same code). */
inline bool ReadValue(const char *text, char *buffer) {
    for (; *text != '\0'; text++) {
        if (*text == ':') {
            text++;

            for (;;) {
                if (*text == '\0') {
                    return false;
                }

                if (*text == '\n') {
                    return false;
                }

                if (*++text != ' ') {
                    break;
                }
            }

            strncpy(buffer, text, 0x20);
            return true;
        }
    }

    return false;
}

TGameDefaultParam::TGameDefaultParam() {
    RegisterHandler(KEY_ROM, "ROM ", boost::bind(&TGameDefaultParam::HandleRom, this, _1));
    RegisterHandler(KEY_DEBUGWHO, "DEBUGWHO ",
                    boost::bind(&TGameDefaultParam::HandleDebugWho, this, _1));
    RegisterHandler(KEY_PLAYER, "PLAYER ", boost::bind(&TGameDefaultParam::HandlePlayer, this, _1));
    RegisterHandler(KEY_PREDVDLIST, "PREDVDLIST ",
                    boost::bind(&TGameDefaultParam::HandlePreDvdList, this, _1));
    RegisterHandler(KEY_HEAPINFO, "HEAPINFO ",
                    boost::bind(&TGameDefaultParam::HandleHeapInfo, this, _1));
    RegisterHandler(KEY_LOGFILE, "LOGFILE ",
                    boost::bind(&TGameDefaultParam::HandleLogFile, this, _1));
    RegisterHandler(KEY_LOGREPORT, "LOGREPORT ",
                    boost::bind(&TGameDefaultParam::HandleLogReport, this, _1));
    RegisterHandler(KEY_STARTSPD, "STARTSPD ",
                    boost::bind(&TGameDefaultParam::HandleStartSpd, this, _1));
    RegisterHandler(KEY_STARTDEMO, "STARTDEMO ",
                    boost::bind(&TGameDefaultParam::HandleStartDemo, this, _1));
    RegisterHandler(KEY_LANGUAGE, "LANGUAGE ",
                    boost::bind(&TGameDefaultParam::HandleLanguage, this, _1));
    RegisterHandler(KEY_SPEECH, "SPEECH ", boost::bind(&TGameDefaultParam::HandleSpeech, this, _1));
    RegisterHandler(KEY_RANK_H, "RANK_H ", boost::bind(&TGameDefaultParam::HandleRankH, this, _1));
    RegisterHandler(KEY_RANK_N, "RANK_N ", boost::bind(&TGameDefaultParam::HandleRankN, this, _1));
    RegisterHandler(KEY_RANK_D, "RANK_D ", boost::bind(&TGameDefaultParam::HandleRankD, this, _1));
    RegisterHandler(KEY_GOALEVENTPOS_H, "GOALEVENTPOS_H ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosH, this, _1));
    RegisterHandler(KEY_GOALEVENTPOS_N, "GOALEVENTPOS_N ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosN, this, _1));
    RegisterHandler(KEY_GOALEVENTPOS_D, "GOALEVENTPOS_D ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosD, this, _1));
    RegisterHandler(KEY_GOALEVENTPOS_X, "GOALEVENTPOS_X ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosX, this, _1));
    RegisterHandler(KEY_START2P, "START2P ",
                    boost::bind(&TGameDefaultParam::HandleStart2P, this, _1));
    RegisterHandler(KEY_MISSIONCOUNT_H, "MISSIONCOUNT_H ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountH, this, _1));
    RegisterHandler(KEY_MISSIONCOUNT_N, "MISSIONCOUNT_N ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountN, this, _1));
    RegisterHandler(KEY_MISSIONCOUNT_D, "MISSIONCOUNT_D ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountD, this, _1));
    RegisterHandler(KEY_CHECKSIZE, "CHECKSIZE ",
                    boost::bind(&TGameDefaultParam::HandleCheckSize, this, _1));
    RegisterHandler(KEY_MIPMAPK, "MIPMAPK ",
                    boost::bind(&TGameDefaultParam::HandleMipmapK, this, _1));
    RegisterHandler(KEY_REGION, "REGION ", boost::bind(&TGameDefaultParam::HandleRegion, this, _1));
    RegisterHandler(KEY_AREA, "AREA ", boost::bind(&TGameDefaultParam::HandleArea, this, _1));
    RegisterHandler(KEY_MISSIONCOUNT_HARD, "MISSIONCOUNT_HARD ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountHard, this, _1));
}

TGameDefaultParam::~TGameDefaultParam() {}

/* Gives key index, one of Key, the name and the handler (index is not checked). */
void TGameDefaultParam::RegisterHandler(int index, const char *name,
                                        const GameParamHandler &function) {
    m_keys[index].m_name = name;
    m_keys[index].m_handler = function;
}

/* Clears the first 0x10 bytes and the records of the stages, then sets every record's mipmapK to
 * g_defaultMipmapK. */
void TGameDefaultParam::Reset() {
    memset(&m_rom, 0, 0x10);
    memset(m_stages, 0, sizeof(m_stages));

    for (int i = 0; i < Stage::Count; i++) {
        m_stages[i].mipmapK = g_defaultMipmapK;
    }
}

/* Reads the file at path with the file manager's Load and returns false when that returns null.
 * Otherwise it passes the lines to ParseLine until the next line is at or past the end of the data,
 * releases the data with FreeMemory and returns true; when the ROM kind is TGS it also sets the
 * languages of the texts and the voices to Japanese (SetVoiceLanguage with noReload false). The
 * data is not terminated here, and the first line is scanned before the end is checked: a
 * successful read must return a nonempty, writable buffer whose last line ends within the data with
 * a NUL, '\n' or '\r', since ParseLine scans each line up to one of those and writes there. */
bool TGameDefaultParam::LoadFile(const char *path) {
    u32 size;
    char *data = (char *)FileManager::Instance()->Load(path, &size);

    if (data == 0) {
        return false;
    }

    m_line = data;

    while (m_line != 0) {
        m_line = ParseLine();

        if (m_line >= data + size) {
            break;
        }
    }

    FreeMemory(data);

    /* Every kind has a case: the PS2 release (SLUS-21261) has a jump table of nine entries here
     * (0x7E82C0), of which only the one for TGS leads to the assignments. */
    switch (m_rom) {
    case ROM_DEVELOP:
    case ROM_TEST:
    case ROM_1ST:
    case ROM_E3_MEDIA:
    case ROM_E3_TITLE:
    case ROM_ALPHA:
    case ROM_BETA:
    case ROM_FINAL:
        break;
    case ROM_TGS:
        g_textLanguage = LANGUAGE_JAPANESE;
        g_gameState.languageSettings.language = LANGUAGE_JAPANESE;
        g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_JAPANESE, false);
        break;
    }

    return true;
}

/* Ends the current line at its first '\n' or '\r' (or keeps its NUL) and returns the address after
 * that character. A line that starts with '[' selects the record: none for "[ALL]", otherwise that
 * of the stage whose name (StageInfo::name) equals the text between the '[' and the first ']' (none
 * when no name matches). Any other line that does not start with '#' calls the handler of the first
 * key whose name it contains. */
char *TGameDefaultParam::ParseLine() {
    char *p;
    int length = 0;
    char *line = m_line;
    char c;

    /* Each character is stored back in place (the original's stb at USA (GUPE8P) 0x801DFFD8). */
    for (p = line; (c = *p) != '\0' && c != '\n' && c != '\r'; p++) {
        *p = c;
        length++;
    }

    line[length] = '\0';
    char *next = &line[length + 1];

    if (m_line[0] == '[') {
        m_stage = -1;

        if (strcmp(m_line, "[ALL]") != 0) {
            for (p = m_line; (c = *p) != '\0'; p++) {
                if (c == ']') {
                    *p = '\0';
                    break;
                }
            }

            for (int i = 0; i < Stage::Count; i++) {
                const StageInfo *record =
                    StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(i));

                if (record != 0 && strcmp(m_line + 1, record->name) == 0) {
                    m_stage = i;
                    return next;
                }
            }
        }
    } else {
        for (int i = 0; i < KEY_COUNT; i++) {
            if (m_line[0] != '#' && strstr(m_line, m_keys[i].m_name) != 0) {
                m_keys[i].m_handler(this);
                return next;
            }
        }

        /* The result is not used. */
        if (m_line[0] != '#') {
            FindColon();
        }
    }

    return next;
}

/* Reads one decimal number from text into value and returns the address after it, or null when a
 * '\n' or a NUL comes before the first digit or '-'. A leading '-' negates the number; a number
 * that starts with "0x" is read in base 16, but only with the digits 0 to 9. The digits are
 * accumulated in the signed int before the sign is applied, so the magnitude must fit in an int
 * even for a negative number. */
const char *TGameDefaultParam::ParseInt(int *value, const char *text) {
    while (!(*text >= '0' && *text <= '9') && *text != '-') {
        if (*text == '\n') {
            return 0;
        }

        if (*text == '\0') {
            return 0;
        }

        text++;
    }

    bool negative = false;

    if (*text == '-') {
        negative = true;
        text++;
    }

    if (text[0] == '0' && text[1] == 'x') {
        text += 2;
        *value = 0;

        while (*text >= '0' && *text <= '9') {
            *value = *value * 16 + (*text - '0');
            text++;
        }

        if (negative) {
            *value *= -1;
        }

        return text;
    }

    *value = 0;

    while (*text >= '0' && *text <= '9') {
        *value = *value * 10 + (*text - '0');
        text++;
    }

    if (negative) {
        *value *= -1;
    }

    return text;
}

/* Reads count numbers after the first ':' of the current line into values; returns false when the
 * line has no ':' or fewer numbers (values then holds the ones read). */
bool TGameDefaultParam::ReadInts(int *values, int count) {
    const char *text = FindColon();

    if (text == 0) {
        return false;
    }

    for (int i = 0; i < count; i++) {
        text = ParseInt(&values[i], text);

        if (text == 0) {
            return false;
        }
    }

    return true;
}

/* ROM */
void TGameDefaultParam::HandleRom(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
        if (strstr(text, "DEVELOP") != 0) {
            m_rom = ROM_DEVELOP;
        } else if (strstr(text, "TEST") != 0) {
            m_rom = ROM_TEST;
        } else if (strstr(text, "1ST") != 0) {
            m_rom = ROM_1ST;
        } else if (strstr(text, "E3Media") != 0) {
            m_rom = ROM_E3_MEDIA;
        } else if (strstr(text, "E3Title") != 0) {
            m_rom = ROM_E3_TITLE;
        } else if (strstr(text, "TGS") != 0) {
            m_rom = ROM_TGS;
        } else if (strstr(text, "ALPHA") != 0) {
            m_rom = ROM_ALPHA;
        } else if (strstr(text, "BETA") != 0) {
            m_rom = ROM_BETA;
        } else if (strstr(text, "FINAL") != 0) {
            m_rom = ROM_FINAL;
        }
    }
}

/* DEBUGWHO */
void TGameDefaultParam::HandleDebugWho(TGameDefaultParam *param) {}

/* PLAYER gives the player index, position and rotation. The index must be 0 or 1. */
void TGameDefaultParam::HandlePlayer(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[7];

    if (record != 0 && ReadInts(values, 7)) {
        int index = values[0];

        record->starts[index].position.x = values[1];
        record->starts[index].position.y = values[2];
        record->starts[index].position.z = values[3];
        record->starts[index].rotation.x = values[4];
        record->starts[index].rotation.y = values[5];
        record->starts[index].rotation.z = values[6];
    }
}

/* PREDVDLIST */
void TGameDefaultParam::HandlePreDvdList(TGameDefaultParam *param) {
    int value;

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            m_usePreDvdList = false;
        } else if (value == 1) {
            m_usePreDvdList = true;
        }
    }
}

/* HEAPINFO */
void TGameDefaultParam::HandleHeapInfo(TGameDefaultParam *param) {
    int value;

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            m_showHeapInfo = false;
        } else if (value == 1) {
            m_showHeapInfo = true;
        }
    }
}

/* LOGFILE */
void TGameDefaultParam::HandleLogFile(TGameDefaultParam *param) {
    int value;

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            m_writeLogFile = false;
        } else if (value == 1) {
            m_writeLogFile = true;
        }
    }
}

/* LOGREPORT */
void TGameDefaultParam::HandleLogReport(TGameDefaultParam *param) {}

/* STARTSPD gives the player index and three speed components. */
void TGameDefaultParam::HandleStartSpd(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[4];

    if (record != 0 && ReadInts(values, 4)) {
        int index = values[0];

        record->starts[index].speed.x = values[1];
        record->starts[index].speed.y = values[2];
        record->starts[index].speed.z = values[3];
    }
}

/* STARTDEMO gives the player index and a flag. Any nonzero value sets the flag. */
void TGameDefaultParam::HandleStartDemo(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[2];

    if (record != 0 && ReadInts(values, 2)) {
        record->starts[values[0]].startDemo = values[1] != 0;
    }
}

/* LANGUAGE: the text language, stored in g_textLanguage and in g_gameState.languageSettings. The
 * USA and Japan releases (USA (GUPE8P) 0x801DF6F8, Japan (GUPJ8P) 0x801DFA5C) take it from the
 * value: JAPANESE, ENGLISH, FRENCH, SPANISH, GERMAN or ITALIAN. The PAL release (GUPP8P,
 * 0x801DFA98) reads the value but takes the language from OSGetLanguage instead (ENGLISH for a
 * language it does not list). */
void TGameDefaultParam::HandleLanguage(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
#if defined(VERSION_GUPP8P)
        /* OSGetLanguage's numbers: 0 English, 1 German, 2 French, 3 Spanish, 4 Italian. */
        switch (OSGetLanguage()) {
        case 0:
            g_textLanguage = LANGUAGE_ENGLISH;
            g_gameState.languageSettings.language = LANGUAGE_ENGLISH;
            break;
        case 3:
            g_textLanguage = LANGUAGE_SPANISH;
            g_gameState.languageSettings.language = LANGUAGE_SPANISH;
            break;
        case 2:
            g_textLanguage = LANGUAGE_FRENCH;
            g_gameState.languageSettings.language = LANGUAGE_FRENCH;
            break;
        case 1:
            g_textLanguage = LANGUAGE_GERMAN;
            g_gameState.languageSettings.language = LANGUAGE_GERMAN;
            break;
        case 4:
            g_textLanguage = LANGUAGE_ITALIAN;
            g_gameState.languageSettings.language = LANGUAGE_ITALIAN;
            break;
        default:
            g_textLanguage = LANGUAGE_ENGLISH;
            g_gameState.languageSettings.language = LANGUAGE_ENGLISH;
            break;
        }
#else
        if (strstr(text, "JAPANESE") != 0) {
            g_textLanguage = LANGUAGE_JAPANESE;
            g_gameState.languageSettings.language = LANGUAGE_JAPANESE;
        } else if (strstr(text, "ENGLISH") != 0) {
            g_textLanguage = LANGUAGE_ENGLISH;
            g_gameState.languageSettings.language = LANGUAGE_ENGLISH;
        } else if (strstr(text, "SPANISH") != 0) {
            g_textLanguage = LANGUAGE_SPANISH;
            g_gameState.languageSettings.language = LANGUAGE_SPANISH;
        } else if (strstr(text, "FRENCH") != 0) {
            g_textLanguage = LANGUAGE_FRENCH;
            g_gameState.languageSettings.language = LANGUAGE_FRENCH;
        } else if (strstr(text, "GERMAN") != 0) {
            g_textLanguage = LANGUAGE_GERMAN;
            g_gameState.languageSettings.language = LANGUAGE_GERMAN;
        } else if (strstr(text, "ITALIAN") != 0) {
            g_textLanguage = LANGUAGE_ITALIAN;
            g_gameState.languageSettings.language = LANGUAGE_ITALIAN;
        }
#endif
    }
}

void LanguageSettings::SetVoiceLanguage(Language voice, bool noReload) {
    if (!noReload) {
        AudioManager::Instance()->StopAll();
        AudioManager::Instance()->DestroyADXTask();
        voiceLanguage = voice;
        AudioManager::Instance()->CreateADXTask();
    } else {
        voiceLanguage = voice;
    }
}

/* SPEECH: the voice language, JAPANESE or ENGLISH (SetVoiceLanguage with noReload true). */
void TGameDefaultParam::HandleSpeech(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
        if (strstr(text, "JAPANESE") != 0) {
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_JAPANESE, true);
        } else if (strstr(text, "ENGLISH") != 0) {
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_ENGLISH, true);
        }
    }
}

/* Reads the four scores for the ranks A to D of missionType into the selected record (the second
 * parameter is not read). */
void TGameDefaultParam::ReadRankScores(Mission::Type::Id missionType, int unused) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[4];

    if (record != 0 && ReadInts(values, 4)) {
        for (int i = 0; i < 4; i++) {
            record->missions[missionType].rankScores[i] = values[i];
        }
    }
}

/* RANK_H */
void TGameDefaultParam::HandleRankH(TGameDefaultParam *param) {
    ReadRankScores(Mission::Type::Hero, 0xF);
}

/* RANK_N */
void TGameDefaultParam::HandleRankN(TGameDefaultParam *param) {
    ReadRankScores(Mission::Type::Normal, 0xF);
}

/* RANK_D */
void TGameDefaultParam::HandleRankD(TGameDefaultParam *param) {
    ReadRankScores(Mission::Type::Dark, 0x10);
}

/* Reads the place of the event at the goal for missionType into the selected record (the second
 * parameter is not read). */
void TGameDefaultParam::ReadGoalEventPos(Mission::Type::Id missionType, int unused) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[3];

    if (record != 0 && ReadInts(values, 3)) {
        record->missions[missionType].goalEventPosition.x = values[0];
        record->missions[missionType].goalEventPosition.y = values[1];
        record->missions[missionType].goalEventPosition.z = values[2];
    }
}

/* GOALEVENTPOS_H */
void TGameDefaultParam::HandleGoalEventPosH(TGameDefaultParam *param) {
    ReadGoalEventPos(Mission::Type::Hero, 0xF);
}

/* GOALEVENTPOS_N */
void TGameDefaultParam::HandleGoalEventPosN(TGameDefaultParam *param) {
    ReadGoalEventPos(Mission::Type::Normal, 0xF);
}

/* GOALEVENTPOS_D */
void TGameDefaultParam::HandleGoalEventPosD(TGameDefaultParam *param) {
    ReadGoalEventPos(Mission::Type::Dark, 0x10);
}

/* GOALEVENTPOS_X */
void TGameDefaultParam::HandleGoalEventPosX(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[3];

    if (record != 0 && ReadInts(values, 3)) {
        record->hardGoalEventPosition.x = values[0];
        record->hardGoalEventPosition.y = values[1];
        record->hardGoalEventPosition.z = values[2];
    }
}

/* START2P */
void TGameDefaultParam::HandleStart2P(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[3];

    if (record != 0 && ReadInts(values, 3)) {
        record->start2PPosition.x = values[0];
        record->start2PPosition.y = values[1];
        record->start2PPosition.z = values[2];
    }
}

/* Reads the two numbers of a MISSIONCOUNT key into maxCount and failureCount of the MissionInfo
 * that MissionFactory has for one of the selected stage's missions, if it has one. missionType
 * picks the mission from the stage's record, except for KEY_MISSIONCOUNT_HARD, which means the
 * record's hardMissionId. */
void TGameDefaultParam::ReadMissionCount(Mission::Type::Id missionType, int key) {
    int values[2];

    if ((m_stage == -1 ? 0 : &m_stages[m_stage]) != 0 && ReadInts(values, 2)) {
        int mission;
        const MissionInfo *info;

        if (key != KEY_MISSIONCOUNT_HARD) {
            mission = StageInfoTable::Instance()->GetMissionId(static_cast<Stage::Id>(m_stage),
                                                               missionType);
            info = MissionManager::Instance()->m_factory.GetInfo(mission);
        } else {
            mission = StageInfoTable::Instance()
                          ->GetRecord(static_cast<Stage::Id>(m_stage))
                          ->hardMissionId;
            info = MissionManager::Instance()->m_factory.GetInfo(mission);
        }

        if (info != 0) {
            MissionInfo newInfo = *info;

            newInfo.maxCount = values[0];
            newInfo.failureCount = values[1];
            MissionManager::Instance()->m_factory.SetInfo(mission, newInfo);
        }
    }
}

/* MISSIONCOUNT_H */
void TGameDefaultParam::HandleMissionCountH(TGameDefaultParam *param) {
    ReadMissionCount(Mission::Type::Hero, KEY_MISSIONCOUNT_H);
}

/* MISSIONCOUNT_N */
void TGameDefaultParam::HandleMissionCountN(TGameDefaultParam *param) {
    ReadMissionCount(Mission::Type::Normal, KEY_MISSIONCOUNT_N);
}

/* MISSIONCOUNT_D */
void TGameDefaultParam::HandleMissionCountD(TGameDefaultParam *param) {
    ReadMissionCount(Mission::Type::Dark, KEY_MISSIONCOUNT_D);
}

/* MISSIONCOUNT_HARD */
void TGameDefaultParam::HandleMissionCountHard(TGameDefaultParam *param) {
    ReadMissionCount(Mission::Type::Normal, KEY_MISSIONCOUNT_HARD);
}

/* CHECKSIZE: only when no record is selected. */
void TGameDefaultParam::HandleCheckSize(TGameDefaultParam *param) {
    int value;

    if (m_stage == -1 && ReadInts(&value, 1)) {
        if (value == 0) {
            m_checkSize = false;
        } else if (value == 1) {
            m_checkSize = true;
        }
    }
}

/* MIPMAPK */
void TGameDefaultParam::HandleMipmapK(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int value;

    if (record != 0 && ReadInts(&value, 1)) {
        record->mipmapK = 0.1f * value;
    }
}

/* REGION */
void TGameDefaultParam::HandleRegion(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
        if (strstr(text, "NTSC") != 0) {
            m_region = REGION_NTSC;
        } else if (strstr(text, "PAL60") != 0) {
            m_region = REGION_PAL60;
        } else if (strstr(text, "PAL50") != 0) {
            m_region = REGION_PAL50;
        }
    }
}

/* AREA */
void TGameDefaultParam::HandleArea(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
        if (strstr(text, "JP") != 0) {
            m_area = AREA_JP;
        } else if (strstr(text, "US") != 0) {
            m_area = AREA_US;
        } else if (strstr(text, "EU") != 0) {
            m_area = AREA_EU;
        }
    }
}
