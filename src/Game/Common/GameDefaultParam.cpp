/* TGameDefaultParam (class name from the boost::bind type name that its constructor records): the
 * reader of the parameter files (behaviour in the header). The file name is inferred from the
 * class, without its T (see VehicleCar.cpp). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The handlers that read a word from the line copy the text after the colon into a 0x20-byte buffer
 * with strncpy and then search it with strstr: a value of 0x20 characters or more leaves the buffer
 * without a terminator, so the file's values must be shorter. */
#include "Game/Common/GameDefaultParam.h"
#include <cstring>
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Sound/AudioManager.h"
#include "boost/bind.hpp"
#include <dolphin/os.h>

#ifdef PLATFORM_PS2
/* Sony's function for the language in the console's settings; its numbers are those of Language. It
 * is at 0x601AE0 in the PS2 release (SLUS-21261), and an unstripped PS2 binary of Sonic Heroes has
 * the same function under this name. */
extern "C" int sceScfGetLanguage(void);
#endif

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

/* Gives a key its name and its handler (key is not checked). */
void TGameDefaultParam::RegisterHandler(Key key, const char *name,
                                        const GameParamHandler &function) {
    m_keys[key].m_name = name;
    m_keys[key].m_handler = function;
}

/* Clears the parameters of the game and the records of the stages, then sets every record's mipmapK
 * to g_defaultMipmapK. */
void TGameDefaultParam::Reset() {
    memset(&m_game, 0, sizeof(m_game));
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

    if (!data) {
        return false;
    }

    m_line = data;

    while (m_line) {
        m_line = ParseLine();

        if (m_line >= data + size) {
            break;
        }
    }

    FreeMemory(data);

    /* Every kind has a case: the PS2 release (SLUS-21261) has a jump table of nine entries here
     * (0x7E82C0), of which only the one for TGS leads to the assignments. */
    switch (m_game.rom) {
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
        g_gameState.languageSettings.SetLanguage(LANGUAGE_JAPANESE);
        g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_JAPANESE, false);
        break;
    }

    return true;
}

/* Copies text into buffer up to its NUL or its first '\n' or '\r', ends the copy with a NUL and
 * returns the address after that. ParseLine passes its line as both arguments: it stores each
 * character back where it comes from (USA (GUPE8P) 0x801DFFD8, PS2 release (SLUS-21261) 0x2CA898).
 * Matching workaround: an inferred inline function (name inferred), of which no copy is known. In
 * ParseLine itself this loop with two pointers to the line gives only the PS2's code, one that
 * keeps the character in a local only the GameCube's, and one with an index or a single pointer
 * neither. Revisit this when a release with a copy turns up. */
inline char *CopyLine(char *buffer, const char *text) {
    int length = 0;

    while (text[length] != '\0' && text[length] != '\n' && text[length] != '\r') {
        buffer[length] = text[length];
        length++;
    }

    buffer[length] = '\0';
    return &buffer[length + 1];
}

/* Ends text at the first end in it, if there is one.
 * Matching workaround: an inferred inline function (name inferred), of which no copy is known. In
 * ParseLine itself this loop gives only the PS2's code, one that keeps the character in a local
 * only the GameCube's, and one with an index or strchr neither. Revisit this when a release with a
 * copy turns up. */
inline void CutText(char *text, char end) {
    while (*text != '\0') {
        if (*text == end) {
            *text = '\0';
            break;
        }

        text++;
    }
}

/* Ends the current line at its first '\n' or '\r' (or keeps its NUL) and returns the address after
 * that character. A line that starts with '[' selects the record: none for "[ALL]", otherwise that
 * of the stage whose name (StageInfo::name) equals the text between the '[' and the first ']' (none
 * when no name matches). Any other line that does not start with '#' calls the handler of the first
 * key whose name it contains. */
char *TGameDefaultParam::ParseLine() {
    char *next = CopyLine(m_line, m_line);

    if (m_line[0] == '[') {
        m_stage = -1;

        if (strcmp(m_line, "[ALL]") != 0) {
            CutText(m_line, ']');

            for (int i = 0; i < Stage::Count; i++) {
                const StageInfo *record =
                    StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(i));

                if (record && strcmp(m_line + 1, record->name) == 0) {
                    m_stage = i;
                    return next;
                }
            }
        }
    } else {
        for (int i = 0; i < KEY_COUNT; i++) {
            if (m_line[0] != '#' && strstr(m_line, m_keys[i].m_name)) {
                m_keys[i].m_handler(this);
                return next;
            }
        }

        /* The result is not used. */
        if (m_line[0] != '#') {
            strstr(m_line, ":");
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
    const char *text = strstr(m_line, ":");

    if (!text) {
        return false;
    }

    for (int i = 0; i < count; i++) {
        text = ParseInt(&values[i], text);

        if (!text) {
            return false;
        }
    }

    return true;
}

/* ROM */
void TGameDefaultParam::HandleRom(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
        if (strstr(text, "DEVELOP")) {
            m_game.rom = ROM_DEVELOP;
        } else if (strstr(text, "TEST")) {
            m_game.rom = ROM_TEST;
        } else if (strstr(text, "1ST")) {
            m_game.rom = ROM_1ST;
        } else if (strstr(text, "E3Media")) {
            m_game.rom = ROM_E3_MEDIA;
        } else if (strstr(text, "E3Title")) {
            m_game.rom = ROM_E3_TITLE;
        } else if (strstr(text, "TGS")) {
            m_game.rom = ROM_TGS;
        } else if (strstr(text, "ALPHA")) {
            m_game.rom = ROM_ALPHA;
        } else if (strstr(text, "BETA")) {
            m_game.rom = ROM_BETA;
        } else if (strstr(text, "FINAL")) {
            m_game.rom = ROM_FINAL;
        }
    }
}

/* DEBUGWHO */
void TGameDefaultParam::HandleDebugWho(TGameDefaultParam *param) {}

/* PLAYER gives the player index, position and rotation. The index must be 0 or 1. */
void TGameDefaultParam::HandlePlayer(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[7];

    if (!record) {
        return;
    }

    if (ReadInts(values, 7)) {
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
            m_game.usePreDvdList = false;
        } else if (value == 1) {
            m_game.usePreDvdList = true;
        }
    }
}

/* HEAPINFO */
void TGameDefaultParam::HandleHeapInfo(TGameDefaultParam *param) {
    int value;

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            m_game.showHeapInfo = false;
        } else if (value == 1) {
            m_game.showHeapInfo = true;
        }
    }
}

/* LOGFILE */
void TGameDefaultParam::HandleLogFile(TGameDefaultParam *param) {
    int value;

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            m_game.writeLogFile = false;
        } else if (value == 1) {
            m_game.writeLogFile = true;
        }
    }
}

/* LOGREPORT */
void TGameDefaultParam::HandleLogReport(TGameDefaultParam *param) {}

/* STARTSPD gives the player index and three speed components. */
void TGameDefaultParam::HandleStartSpd(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[4];

    if (!record) {
        return;
    }

    if (ReadInts(values, 4)) {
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

    if (!record) {
        return;
    }

    if (ReadInts(values, 2)) {
        record->starts[values[0]].startDemo = values[1] != 0;
    }
}

/* LANGUAGE: the text language, stored in g_textLanguage and in g_gameState.languageSettings. The
 * USA and Japan releases (USA (GUPE8P) 0x801DF6F8, Japan (GUPJ8P) 0x801DFA5C) take it from the
 * value: JAPANESE, ENGLISH, FRENCH, SPANISH, GERMAN or ITALIAN. The PAL release (GUPP8P,
 * 0x801DFA98) reads the value but takes the language from OSGetLanguage instead (ENGLISH for a
 * language it does not list), and the PS2 releases (SLUS-21261 0x2C9EEC) take it from
 * sceScfGetLanguage in the same way. */
void TGameDefaultParam::HandleLanguage(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
#if defined(PLATFORM_PS2)
        switch (sceScfGetLanguage()) {
        case LANGUAGE_JAPANESE:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_JAPANESE);
            break;
        case LANGUAGE_FRENCH:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_FRENCH);
            break;
        case LANGUAGE_SPANISH:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_SPANISH);
            break;
        case LANGUAGE_GERMAN:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_GERMAN);
            break;
        case LANGUAGE_ITALIAN:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_ITALIAN);
            break;
        case LANGUAGE_ENGLISH:
        default:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_ENGLISH);
            break;
        }
#elif defined(VERSION_GUPP8P)
        /* OSGetLanguage's numbers: 0 English, 1 German, 2 French, 3 Spanish, 4 Italian. */
        switch (OSGetLanguage()) {
        case 0:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_ENGLISH);
            break;
        case 3:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_SPANISH);
            break;
        case 2:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_FRENCH);
            break;
        case 1:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_GERMAN);
            break;
        case 4:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_ITALIAN);
            break;
        default:
            g_gameState.languageSettings.SetLanguage(LANGUAGE_ENGLISH);
            break;
        }
#else
        if (strstr(text, "JAPANESE")) {
            g_gameState.languageSettings.SetLanguage(LANGUAGE_JAPANESE);
        } else if (strstr(text, "ENGLISH")) {
            g_gameState.languageSettings.SetLanguage(LANGUAGE_ENGLISH);
        } else if (strstr(text, "SPANISH")) {
            g_gameState.languageSettings.SetLanguage(LANGUAGE_SPANISH);
        } else if (strstr(text, "FRENCH")) {
            g_gameState.languageSettings.SetLanguage(LANGUAGE_FRENCH);
        } else if (strstr(text, "GERMAN")) {
            g_gameState.languageSettings.SetLanguage(LANGUAGE_GERMAN);
        } else if (strstr(text, "ITALIAN")) {
            g_gameState.languageSettings.SetLanguage(LANGUAGE_ITALIAN);
        }
#endif
    }
}

/* SPEECH: the voice language, JAPANESE or ENGLISH (SetVoiceLanguage with noReload true). The PS2
 * releases (SLUS-21261 0x2C9D8C) read the value, too, but take the console's language: the voices
 * are Japanese when that is, and English otherwise. */
void TGameDefaultParam::HandleSpeech(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
#ifdef PLATFORM_PS2
        switch (sceScfGetLanguage()) {
        case LANGUAGE_JAPANESE:
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_JAPANESE, true);
            break;
        default:
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_ENGLISH, true);
            break;
        }
#else
        if (strstr(text, "JAPANESE")) {
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_JAPANESE, true);
        } else if (strstr(text, "ENGLISH")) {
            g_gameState.languageSettings.SetVoiceLanguage(LANGUAGE_ENGLISH, true);
        }
#endif
    }
}

/* Reads the four scores for the ranks A to D of missionType into the selected record. key is not
 * read; the handlers pass keys of GOALEVENTPOS for it. */
void TGameDefaultParam::ReadRankScores(Mission::Type::Id missionType, Key key) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[4];

    if (!record) {
        return;
    }

    if (ReadInts(values, 4)) {
        for (int i = 0; i < 4; i++) {
            record->missions[missionType].rankScores[i] = values[i];
        }
    }
}

/* RANK_H */
void TGameDefaultParam::HandleRankH(TGameDefaultParam *param) {
    ReadRankScores(Mission::Type::Hero, KEY_GOALEVENTPOS_N);
}

/* RANK_N */
void TGameDefaultParam::HandleRankN(TGameDefaultParam *param) {
    ReadRankScores(Mission::Type::Normal, KEY_GOALEVENTPOS_N);
}

/* RANK_D */
void TGameDefaultParam::HandleRankD(TGameDefaultParam *param) {
    ReadRankScores(Mission::Type::Dark, KEY_GOALEVENTPOS_D);
}

/* Reads the place of the event at the goal for missionType into the selected record. key is not
 * read; HandleGoalEventPosH passes the key of GOALEVENTPOS_N. */
void TGameDefaultParam::ReadGoalEventPos(Mission::Type::Id missionType, Key key) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[3];

    if (!record) {
        return;
    }

    if (ReadInts(values, 3)) {
        record->missions[missionType].goalEventPosition.x = values[0];
        record->missions[missionType].goalEventPosition.y = values[1];
        record->missions[missionType].goalEventPosition.z = values[2];
    }
}

/* GOALEVENTPOS_H */
void TGameDefaultParam::HandleGoalEventPosH(TGameDefaultParam *param) {
    ReadGoalEventPos(Mission::Type::Hero, KEY_GOALEVENTPOS_N);
}

/* GOALEVENTPOS_N */
void TGameDefaultParam::HandleGoalEventPosN(TGameDefaultParam *param) {
    ReadGoalEventPos(Mission::Type::Normal, KEY_GOALEVENTPOS_N);
}

/* GOALEVENTPOS_D */
void TGameDefaultParam::HandleGoalEventPosD(TGameDefaultParam *param) {
    ReadGoalEventPos(Mission::Type::Dark, KEY_GOALEVENTPOS_D);
}

/* GOALEVENTPOS_X */
void TGameDefaultParam::HandleGoalEventPosX(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[3];

    if (!record) {
        return;
    }

    if (ReadInts(values, 3)) {
        record->hardGoalEventPosition.x = values[0];
        record->hardGoalEventPosition.y = values[1];
        record->hardGoalEventPosition.z = values[2];
    }
}

/* START2P */
void TGameDefaultParam::HandleStart2P(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[3];

    if (!record) {
        return;
    }

    if (ReadInts(values, 3)) {
        record->start2PPosition.x = values[0];
        record->start2PPosition.y = values[1];
        record->start2PPosition.z = values[2];
    }
}

/* Reads the two numbers of a MISSIONCOUNT key into maxCount and failureCount of the MissionInfo
 * that MissionFactory has for one of the selected stage's missions, if it has one. missionType
 * picks the mission from the stage's record, except for KEY_MISSIONCOUNT_HARD, which means the
 * record's hardMissionId. */
void TGameDefaultParam::ReadMissionCount(Mission::Type::Id missionType, Key key) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int values[2];

    if (!record) {
        return;
    }

    if (ReadInts(values, 2)) {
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

        if (info) {
            MissionInfo newInfo = *info;

            newInfo.maxCount = values[0];
            newInfo.failureCount = values[1];
            MissionManager::Instance()->SetMissionInfo(mission, newInfo);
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

    if (m_stage != -1) {
        return;
    }

    if (ReadInts(&value, 1)) {
        if (value == 0) {
            m_game.checkSize = false;
        } else if (value == 1) {
            m_game.checkSize = true;
        }
    }
}

/* MIPMAPK */
void TGameDefaultParam::HandleMipmapK(TGameDefaultParam *param) {
    StageParam *record = m_stage == -1 ? 0 : &m_stages[m_stage];
    int value;

    if (!record) {
        return;
    }

    if (ReadInts(&value, 1)) {
        record->mipmapK = 0.1f * value;
    }
}

/* REGION */
void TGameDefaultParam::HandleRegion(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
        if (strstr(text, "NTSC")) {
            m_game.region = REGION_NTSC;
        } else if (strstr(text, "PAL60")) {
            m_game.region = REGION_PAL60;
        } else if (strstr(text, "PAL50")) {
            m_game.region = REGION_PAL50;
        }
    }
}

/* AREA */
void TGameDefaultParam::HandleArea(TGameDefaultParam *param) {
    char text[0x20];

    if (ReadValue(m_line, text)) {
        if (strstr(text, "JP")) {
            m_game.area = AREA_JP;
        } else if (strstr(text, "US")) {
            m_game.area = AREA_US;
        } else if (strstr(text, "EU")) {
            m_game.area = AREA_EU;
        }
    }
}
