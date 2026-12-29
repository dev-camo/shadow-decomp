/* TGameDefaultParam (class name from the boost::bind type name that its constructor records): the
 * reader of a parameter file (behaviour in the header; its caller reads two in turn). No string
 * in this unit names its source file, so it keeps a placeholder name. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 *
 * The handlers that read a word from the line copy the text after the colon into a 0x20-byte
 * buffer with strncpy and then search it with strstr: a value of 0x20 characters or more leaves
 * the buffer without a terminator, so the file's values must be shorter. */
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
    RegisterHandler(0, "ROM ", boost::bind(&TGameDefaultParam::HandleRom, this, _1));
    RegisterHandler(1, "DEBUGWHO ", boost::bind(&TGameDefaultParam::HandleDebugWho, this, _1));
    RegisterHandler(2, "PLAYER ", boost::bind(&TGameDefaultParam::HandlePlayer, this, _1));
    RegisterHandler(3, "PREDVDLIST ", boost::bind(&TGameDefaultParam::HandlePreDvdList, this, _1));
    RegisterHandler(4, "HEAPINFO ", boost::bind(&TGameDefaultParam::HandleHeapInfo, this, _1));
    RegisterHandler(5, "LOGFILE ", boost::bind(&TGameDefaultParam::HandleLogFile, this, _1));
    RegisterHandler(6, "LOGREPORT ", boost::bind(&TGameDefaultParam::HandleLogReport, this, _1));
    RegisterHandler(7, "STARTSPD ", boost::bind(&TGameDefaultParam::HandleStartSpd, this, _1));
    RegisterHandler(8, "STARTDEMO ", boost::bind(&TGameDefaultParam::HandleStartDemo, this, _1));
    RegisterHandler(9, "LANGUAGE ", boost::bind(&TGameDefaultParam::HandleLanguage, this, _1));
    RegisterHandler(10, "SPEECH ", boost::bind(&TGameDefaultParam::HandleSpeech, this, _1));
    RegisterHandler(11, "RANK_H ", boost::bind(&TGameDefaultParam::HandleRankH, this, _1));
    RegisterHandler(12, "RANK_N ", boost::bind(&TGameDefaultParam::HandleRankN, this, _1));
    RegisterHandler(13, "RANK_D ", boost::bind(&TGameDefaultParam::HandleRankD, this, _1));
    RegisterHandler(14, "GOALEVENTPOS_H ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosH, this, _1));
    RegisterHandler(15, "GOALEVENTPOS_N ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosN, this, _1));
    RegisterHandler(16, "GOALEVENTPOS_D ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosD, this, _1));
    RegisterHandler(17, "GOALEVENTPOS_X ",
                    boost::bind(&TGameDefaultParam::HandleGoalEventPosX, this, _1));
    RegisterHandler(18, "START2P ", boost::bind(&TGameDefaultParam::HandleStart2P, this, _1));
    RegisterHandler(19, "MISSIONCOUNT_H ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountH, this, _1));
    RegisterHandler(20, "MISSIONCOUNT_N ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountN, this, _1));
    RegisterHandler(21, "MISSIONCOUNT_D ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountD, this, _1));
    RegisterHandler(22, "CHECKSIZE ", boost::bind(&TGameDefaultParam::HandleCheckSize, this, _1));
    RegisterHandler(23, "MIPMAPK ", boost::bind(&TGameDefaultParam::HandleMipmapK, this, _1));
    RegisterHandler(24, "REGION ", boost::bind(&TGameDefaultParam::HandleRegion, this, _1));
    RegisterHandler(25, "AREA ", boost::bind(&TGameDefaultParam::HandleArea, this, _1));
    RegisterHandler(26, "MISSIONCOUNT_HARD ",
                    boost::bind(&TGameDefaultParam::HandleMissionCountHard, this, _1));
}

TGameDefaultParam::~TGameDefaultParam() {}

/* Gives key index the name and the handler (index is not checked: 0 to 26). */
void TGameDefaultParam::RegisterHandler(int index, const char *name,
                                        const GameParamHandler &function) {
    field_0x2C54[index].m_name = name;
    field_0x2C54[index].m_handler = function;
}

/* Clears the first 0x10 bytes and the records, then sets every record's field_0xA4 to
 * g_defaultMipmapK. */
void TGameDefaultParam::Reset() {
    memset(&m_rom, 0, 0x10);
    memset(field_0x10, 0, sizeof(field_0x10));

    for (int i = 0; i < 59; i++) {
        field_0x10[i].field_0xA4 = g_defaultMipmapK;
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

    field_0x2E04 = data;

    while (field_0x2E04 != 0) {
        field_0x2E04 = ParseLine();

        if (field_0x2E04 >= data + size) {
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
    char *line = field_0x2E04;
    char c;

    /* Each character is stored back in place (the original's stb at USA (GUPE8P) 0x801DFFD8). */
    for (p = line; (c = *p) != '\0' && c != '\n' && c != '\r'; p++) {
        *p = c;
        length++;
    }

    line[length] = '\0';
    char *next = &line[length + 1];

    if (field_0x2E04[0] == '[') {
        field_0x2C50 = -1;

        if (strcmp(field_0x2E04, "[ALL]") != 0) {
            for (p = field_0x2E04; (c = *p) != '\0'; p++) {
                if (c == ']') {
                    *p = '\0';
                    break;
                }
            }

            for (int i = 0; i < Stage::Count; i++) {
                const StageInfo *record =
                    StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(i));

                if (record != 0 && strcmp(field_0x2E04 + 1, record->name) == 0) {
                    field_0x2C50 = i;
                    return next;
                }
            }
        }
    } else {
        for (int i = 0; i < 27; i++) {
            if (field_0x2E04[0] != '#' && strstr(field_0x2E04, field_0x2C54[i].m_name) != 0) {
                field_0x2C54[i].m_handler(this);
                return next;
            }
        }

        /* The result is not used. */
        if (field_0x2E04[0] != '#') {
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

    if (ReadValue(field_0x2E04, text)) {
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
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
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
            field_0xC = false;
        } else if (value == 1) {
            field_0xC = true;
        }
    }
}

/* HEAPINFO */
void TGameDefaultParam::HandleHeapInfo(TGameDefaultParam *param) {
    int value;

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            field_0xD = false;
        } else if (value == 1) {
            field_0xD = true;
        }
    }
}

/* LOGFILE */
void TGameDefaultParam::HandleLogFile(TGameDefaultParam *param) {
    int value;

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            field_0xE = false;
        } else if (value == 1) {
            field_0xE = true;
        }
    }
}

/* LOGREPORT */
void TGameDefaultParam::HandleLogReport(TGameDefaultParam *param) {}

/* STARTSPD gives the player index and three speed components. */
void TGameDefaultParam::HandleStartSpd(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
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
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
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

    if (ReadValue(field_0x2E04, text)) {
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

    if (ReadValue(field_0x2E04, text)) {
        if (strstr(text, "JAPANESE") != 0) {
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_JAPANESE, true);
        } else if (strstr(text, "ENGLISH") != 0) {
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_ENGLISH, true);
        }
    }
}

/* Reads four numbers into field_0x0 of the element for missionType in the selected record's
 * field_0x50 (the second parameter is not read). */
void TGameDefaultParam::ReadRankScores(Mission::Type::Id missionType, int unused) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[4];

    if (record != 0 && ReadInts(values, 4)) {
        for (int i = 0; i < 4; i++) {
            record->field_0x50[missionType].field_0x0[i] = values[i];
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

/* Reads three numbers into the position of the element for missionType in the selected record's
 * field_0x50 (the second parameter is not read). */
void TGameDefaultParam::ReadGoalEventPos(Mission::Type::Id missionType, int unused) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[3];

    if (record != 0 && ReadInts(values, 3)) {
        record->field_0x50[missionType].position.x = values[0];
        record->field_0x50[missionType].position.y = values[1];
        record->field_0x50[missionType].position.z = values[2];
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
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[3];

    if (record != 0 && ReadInts(values, 3)) {
        record->field_0xA8.x = values[0];
        record->field_0xA8.y = values[1];
        record->field_0xA8.z = values[2];
    }
}

/* START2P */
void TGameDefaultParam::HandleStart2P(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[3];

    if (record != 0 && ReadInts(values, 3)) {
        record->field_0xB4.x = values[0];
        record->field_0xB4.y = values[1];
        record->field_0xB4.z = values[2];
    }
}

/* Reads the two numbers of a MISSIONCOUNT key into maxCount and failureCount of the MissionInfo
 * that MissionFactory has for one of the selected stage's missions, if it has one. missionType
 * picks the mission from the stage's record, except for the key 26 (MISSIONCOUNT_HARD), which means
 * the record's hardMissionId. */
void TGameDefaultParam::ReadMissionCount(Mission::Type::Id missionType, int key) {
    int values[2];

    if ((field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50]) != 0 && ReadInts(values, 2)) {
        int mission;
        const MissionInfo *info;

        if (key != 26) {
            mission = StageInfoTable::Instance()->GetMissionId(static_cast<Stage::Id>(field_0x2C50),
                                                               missionType);
            info = MissionManager::Instance()->m_factory.GetInfo(mission);
        } else {
            mission = StageInfoTable::Instance()
                          ->GetRecord(static_cast<Stage::Id>(field_0x2C50))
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
    ReadMissionCount(Mission::Type::Hero, 19);
}

/* MISSIONCOUNT_N */
void TGameDefaultParam::HandleMissionCountN(TGameDefaultParam *param) {
    ReadMissionCount(Mission::Type::Normal, 20);
}

/* MISSIONCOUNT_D */
void TGameDefaultParam::HandleMissionCountD(TGameDefaultParam *param) {
    ReadMissionCount(Mission::Type::Dark, 21);
}

/* MISSIONCOUNT_HARD */
void TGameDefaultParam::HandleMissionCountHard(TGameDefaultParam *param) {
    ReadMissionCount(Mission::Type::Normal, 26);
}

/* CHECKSIZE: only when no record is selected. */
void TGameDefaultParam::HandleCheckSize(TGameDefaultParam *param) {
    int value;

    if (field_0x2C50 == -1 && ReadInts(&value, 1)) {
        if (value == 0) {
            field_0xF = false;
        } else if (value == 1) {
            field_0xF = true;
        }
    }
}

/* MIPMAPK */
void TGameDefaultParam::HandleMipmapK(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int value;

    if (record != 0 && ReadInts(&value, 1)) {
        record->field_0xA4 = 0.1f * value;
    }
}

/* REGION */
void TGameDefaultParam::HandleRegion(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(field_0x2E04, text)) {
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

    if (ReadValue(field_0x2E04, text)) {
        if (strstr(text, "JP") != 0) {
            m_area = AREA_JP;
        } else if (strstr(text, "US") != 0) {
            m_area = AREA_US;
        } else if (strstr(text, "EU") != 0) {
            m_area = AREA_EU;
        }
    }
}
