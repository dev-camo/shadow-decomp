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
#include "Game/UnkActor_800740E4.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/MissionManager.h"
#include "Game/UnkObject_800B74B4.h"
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
    typedef UnkHandler_801E19E0::Function Function;

    fn_801E02BC(0, "ROM ", Function(boost::bind(&TGameDefaultParam::fn_801DFC2C, this, _1)));
    fn_801E02BC(1, "DEBUGWHO ", Function(boost::bind(&TGameDefaultParam::fn_801DFC28, this, _1)));
    fn_801E02BC(2, "PLAYER ", Function(boost::bind(&TGameDefaultParam::fn_801DFB0C, this, _1)));
    fn_801E02BC(3, "PREDVDLIST ", Function(boost::bind(&TGameDefaultParam::fn_801DFAA8, this, _1)));
    fn_801E02BC(4, "HEAPINFO ", Function(boost::bind(&TGameDefaultParam::fn_801DFA44, this, _1)));
    fn_801E02BC(5, "LOGFILE ", Function(boost::bind(&TGameDefaultParam::fn_801DF9E0, this, _1)));
    fn_801E02BC(6, "LOGREPORT ", Function(boost::bind(&TGameDefaultParam::fn_801DF9DC, this, _1)));
    fn_801E02BC(7, "STARTSPD ", Function(boost::bind(&TGameDefaultParam::fn_801DF914, this, _1)));
    fn_801E02BC(8, "STARTDEMO ", Function(boost::bind(&TGameDefaultParam::fn_801DF898, this, _1)));
    fn_801E02BC(9, "LANGUAGE ", Function(boost::bind(&TGameDefaultParam::fn_801DF6F8, this, _1)));
    fn_801E02BC(10, "SPEECH ", Function(boost::bind(&TGameDefaultParam::fn_801DF5A8, this, _1)));
    fn_801E02BC(11, "RANK_H ", Function(boost::bind(&TGameDefaultParam::fn_801DF4F0, this, _1)));
    fn_801E02BC(12, "RANK_N ", Function(boost::bind(&TGameDefaultParam::fn_801DF4C8, this, _1)));
    fn_801E02BC(13, "RANK_D ", Function(boost::bind(&TGameDefaultParam::fn_801DF4A0, this, _1)));
    fn_801E02BC(14, "GOALEVENTPOS_H ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF3B0, this, _1)));
    fn_801E02BC(15, "GOALEVENTPOS_N ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF388, this, _1)));
    fn_801E02BC(16, "GOALEVENTPOS_D ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF360, this, _1)));
    fn_801E02BC(17, "GOALEVENTPOS_X ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF2A4, this, _1)));
    fn_801E02BC(18, "START2P ", Function(boost::bind(&TGameDefaultParam::fn_801DF1E8, this, _1)));
    fn_801E02BC(19, "MISSIONCOUNT_H ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF0A8, this, _1)));
    fn_801E02BC(20, "MISSIONCOUNT_N ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF080, this, _1)));
    fn_801E02BC(21, "MISSIONCOUNT_D ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF058, this, _1)));
    fn_801E02BC(22, "CHECKSIZE ", Function(boost::bind(&TGameDefaultParam::fn_801DEFC0, this, _1)));
    fn_801E02BC(23, "MIPMAPK ", Function(boost::bind(&TGameDefaultParam::fn_801DEF34, this, _1)));
    fn_801E02BC(24, "REGION ", Function(boost::bind(&TGameDefaultParam::fn_801DEE34, this, _1)));
    fn_801E02BC(25, "AREA ", Function(boost::bind(&TGameDefaultParam::fn_801DED34, this, _1)));
    fn_801E02BC(26, "MISSIONCOUNT_HARD ",
                Function(boost::bind(&TGameDefaultParam::fn_801DF030, this, _1)));
}

TGameDefaultParam::~TGameDefaultParam() {}

/* Gives key index the name and the handler (index is not checked: 0 to 26). */
void TGameDefaultParam::fn_801E02BC(int index, const char *name,
                                    const UnkHandler_801E19E0::Function &function) {
    field_0x2C54[index].m_name = name;
    field_0x2C54[index].m_handler = function;
}

/* Clears the first 0x10 bytes and the records, then sets every record's field_0xA4 to
 * g_defaultMipmapK. */
void TGameDefaultParam::fn_801E0258() {
    memset(&m_rom, 0, 0x10);
    memset(field_0x10, 0, sizeof(field_0x10));

    for (int i = 0; i < 59; i++) {
        field_0x10[i].field_0xA4 = g_defaultMipmapK;
    }
}

/* Reads the file at path with the file manager's Load and returns false when that returns null.
 * Otherwise it passes the lines to fn_801DFFB4 until the next line is at or past the end of the
 * data, releases the data with FreeMemory and returns true; when the ROM kind is TGS it also sets
 * the text language to Japanese and passes 0 and false to SetVoiceLanguage. The data is not
 * terminated here, and the first line is scanned before the end is checked: a successful read must
 * return a nonempty, writable buffer whose last line ends within the data with a NUL, '\n' or '\r',
 * since fn_801DFFB4 scans each line up to one of those and writes there. */
bool TGameDefaultParam::fn_801E0194(const char *path) {
    u32 size;
    char *data = (char *)FileManager::Instance()->Load(path, &size);

    if (data == 0) {
        return false;
    }

    field_0x2E04 = data;

    while (field_0x2E04 != 0) {
        field_0x2E04 = fn_801DFFB4();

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
        g_gameState.languageSettings.SetVoiceLanguage(0, false);
        break;
    }

    return true;
}

/* Ends the current line at its first '\n' or '\r' (or keeps its NUL) and returns the address after
 * that character. A line that starts with '[' selects the record: none for "[ALL]", otherwise the
 * record whose stage name in the stage table equals the text between the '[' and the first ']'
 * (none when no name matches). Any other line that does not start with '#' calls the handler of the
 * first key whose name it contains. */
char *TGameDefaultParam::fn_801DFFB4() {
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

            for (int i = 0; i < 0x3B; i++) {
                const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->GetRecord(i);

                if (record != 0 && strcmp(field_0x2E04 + 1, record->field_0x4) == 0) {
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
const char *TGameDefaultParam::fn_801DFE78(int *value, const char *text) {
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
bool TGameDefaultParam::fn_801DFDEC(int *values, int count) {
    const char *text = FindColon();

    if (text == 0) {
        return false;
    }

    for (int i = 0; i < count; i++) {
        text = fn_801DFE78(&values[i], text);

        if (text == 0) {
            return false;
        }
    }

    return true;
}

/* ROM */
void TGameDefaultParam::fn_801DFC2C(TGameDefaultParam *param) {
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
void TGameDefaultParam::fn_801DFC28(TGameDefaultParam *param) {}

/* PLAYER gives the player index, position and rotation. The index must be 0 or 1. */
void TGameDefaultParam::fn_801DFB0C(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[7];

    if (record != 0 && fn_801DFDEC(values, 7)) {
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
void TGameDefaultParam::fn_801DFAA8(TGameDefaultParam *param) {
    int value;

    if (fn_801DFDEC(&value, 1)) {
        if (value == 0) {
            field_0xC = false;
        } else if (value == 1) {
            field_0xC = true;
        }
    }
}

/* HEAPINFO */
void TGameDefaultParam::fn_801DFA44(TGameDefaultParam *param) {
    int value;

    if (fn_801DFDEC(&value, 1)) {
        if (value == 0) {
            field_0xD = false;
        } else if (value == 1) {
            field_0xD = true;
        }
    }
}

/* LOGFILE */
void TGameDefaultParam::fn_801DF9E0(TGameDefaultParam *param) {
    int value;

    if (fn_801DFDEC(&value, 1)) {
        if (value == 0) {
            field_0xE = false;
        } else if (value == 1) {
            field_0xE = true;
        }
    }
}

/* LOGREPORT */
void TGameDefaultParam::fn_801DF9DC(TGameDefaultParam *param) {}

/* STARTSPD gives the player index and three speed components. */
void TGameDefaultParam::fn_801DF914(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[4];

    if (record != 0 && fn_801DFDEC(values, 4)) {
        int index = values[0];

        record->starts[index].speed.x = values[1];
        record->starts[index].speed.y = values[2];
        record->starts[index].speed.z = values[3];
    }
}

/* STARTDEMO gives the player index and a flag. Any nonzero value sets the flag. */
void TGameDefaultParam::fn_801DF898(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[2];

    if (record != 0 && fn_801DFDEC(values, 2)) {
        record->starts[values[0]].startDemo = values[1] != 0;
    }
}

/* LANGUAGE: the text language, stored in g_textLanguage and in g_gameState.languageSettings. The
 * USA and Japan releases (USA (GUPE8P) 0x801DF6F8, Japan (GUPJ8P) 0x801DFA5C) take it from the
 * value: JAPANESE, ENGLISH, FRENCH, SPANISH, GERMAN or ITALIAN. The PAL release (GUPP8P,
 * 0x801DFA98) reads the value but takes the language from OSGetLanguage instead (ENGLISH for a
 * language it does not list). */
void TGameDefaultParam::fn_801DF6F8(TGameDefaultParam *param) {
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

void LanguageSettings::SetVoiceLanguage(s32 voice, bool noReload) {
    if (!noReload) {
        AudioManager::Instance()->StopAll();
        AudioManager::Instance()->DestroyADXTask();
        voiceLanguage = voice;
        AudioManager::Instance()->CreateADXTask();
    } else {
        voiceLanguage = voice;
    }
}

/* SPEECH: the voice language, 0 for JAPANESE and 1 for ENGLISH (SetVoiceLanguage with noReload
 * true). */
void TGameDefaultParam::fn_801DF5A8(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(field_0x2E04, text)) {
        if (strstr(text, "JAPANESE") != 0) {
            g_gameState.languageSettings.SetVoiceLanguage(0, true);
        } else if (strstr(text, "ENGLISH") != 0) {
            g_gameState.languageSettings.SetVoiceLanguage(1, true);
        }
    }
}

/* Reads four numbers into field_0x0 of element index of the selected record's field_0x50 (index
 * 0 to 2; the second parameter is not read). */
void TGameDefaultParam::fn_801DF518(int index, int unused) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[4];

    if (record != 0 && fn_801DFDEC(values, 4)) {
        for (int i = 0; i < 4; i++) {
            record->field_0x50[index].field_0x0[i] = values[i];
        }
    }
}

/* RANK_H */
void TGameDefaultParam::fn_801DF4F0(TGameDefaultParam *param) {
    fn_801DF518(MISSION_HERO, 0xF);
}

/* RANK_N */
void TGameDefaultParam::fn_801DF4C8(TGameDefaultParam *param) {
    fn_801DF518(MISSION_NORMAL, 0xF);
}

/* RANK_D */
void TGameDefaultParam::fn_801DF4A0(TGameDefaultParam *param) {
    fn_801DF518(MISSION_DARK, 0x10);
}

/* Reads three numbers into the position of element index of the selected record's field_0x50
 * (index 0 to 2; the second parameter is not read). */
void TGameDefaultParam::fn_801DF3D8(int index, int unused) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[3];

    if (record != 0 && fn_801DFDEC(values, 3)) {
        record->field_0x50[index].position.x = values[0];
        record->field_0x50[index].position.y = values[1];
        record->field_0x50[index].position.z = values[2];
    }
}

/* GOALEVENTPOS_H */
void TGameDefaultParam::fn_801DF3B0(TGameDefaultParam *param) {
    fn_801DF3D8(MISSION_HERO, 0xF);
}

/* GOALEVENTPOS_N */
void TGameDefaultParam::fn_801DF388(TGameDefaultParam *param) {
    fn_801DF3D8(MISSION_NORMAL, 0xF);
}

/* GOALEVENTPOS_D */
void TGameDefaultParam::fn_801DF360(TGameDefaultParam *param) {
    fn_801DF3D8(MISSION_DARK, 0x10);
}

/* GOALEVENTPOS_X */
void TGameDefaultParam::fn_801DF2A4(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[3];

    if (record != 0 && fn_801DFDEC(values, 3)) {
        record->field_0xA8.x = values[0];
        record->field_0xA8.y = values[1];
        record->field_0xA8.z = values[2];
    }
}

/* START2P */
void TGameDefaultParam::fn_801DF1E8(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int values[3];

    if (record != 0 && fn_801DFDEC(values, 3)) {
        record->field_0xB4.x = values[0];
        record->field_0xB4.y = values[1];
        record->field_0xB4.z = values[2];
    }
}

/* Reads two numbers into the words at 0x8 and 0xC of an entry of MissionManager's mission
 * table, when it has the entry. The mission id is the selected stage record's field_0x40 when id is
 * 0x1A, otherwise the one that GetMission returns for level (0 to 2) of that record. */
void TGameDefaultParam::fn_801DF0D0(int level, int id) {
    int values[2];

    if ((field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50]) != 0 && fn_801DFDEC(values, 2)) {
        int mission;
        const UnkRecord_8016C508 *entry;

        if (id != 0x1A) {
            mission = UnkObject_800B74B4::Instance()->GetMission(field_0x2C50, level);
            entry = MissionManager::Instance()->field_0x30.fn_8016C3D8(mission);
        } else {
            mission = UnkObject_800B74B4::Instance()->GetRecord(field_0x2C50)->field_0x40;
            entry = MissionManager::Instance()->field_0x30.fn_8016C3D8(mission);
        }

        if (entry != 0) {
            UnkRecord_8016C508 record = *entry;

            record.field_0x8 = values[0];
            record.field_0xC = values[1];
            MissionManager::Instance()->field_0x30.fn_8016C2AC(mission, record);
        }
    }
}

/* MISSIONCOUNT_H */
void TGameDefaultParam::fn_801DF0A8(TGameDefaultParam *param) {
    fn_801DF0D0(2, 0x13);
}

/* MISSIONCOUNT_N */
void TGameDefaultParam::fn_801DF080(TGameDefaultParam *param) {
    fn_801DF0D0(1, 0x14);
}

/* MISSIONCOUNT_D */
void TGameDefaultParam::fn_801DF058(TGameDefaultParam *param) {
    fn_801DF0D0(0, 0x15);
}

/* MISSIONCOUNT_HARD */
void TGameDefaultParam::fn_801DF030(TGameDefaultParam *param) {
    fn_801DF0D0(1, 0x1A);
}

/* CHECKSIZE: only when no record is selected. */
void TGameDefaultParam::fn_801DEFC0(TGameDefaultParam *param) {
    int value;

    if (field_0x2C50 == -1 && fn_801DFDEC(&value, 1)) {
        if (value == 0) {
            field_0xF = false;
        } else if (value == 1) {
            field_0xF = true;
        }
    }
}

/* MIPMAPK */
void TGameDefaultParam::fn_801DEF34(TGameDefaultParam *param) {
    UnkRecord_801E1A24 *record = field_0x2C50 == -1 ? 0 : &field_0x10[field_0x2C50];
    int value;

    if (record != 0 && fn_801DFDEC(&value, 1)) {
        record->field_0xA4 = 0.1f * value;
    }
}

/* REGION */
void TGameDefaultParam::fn_801DEE34(TGameDefaultParam *param) {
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
void TGameDefaultParam::fn_801DED34(TGameDefaultParam *param) {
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
