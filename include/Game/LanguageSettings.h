#ifndef GAME_LANGUAGESETTINGS_H
#define GAME_LANGUAGESETTINGS_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The text languages, in the order of the suffixes in g_languageSuffixes. The enumerators follow
 * the values of TGameDefaultParam's LANGUAGE key (type and enumerator names inferred). The original
 * has an enum here: Mission::Mission's fn_8016AF4C and ResultTask::Init keep the language in a
 * variable before they index the suffixes, and GC/2.7 leaves such a variable alone for an enum,
 * while it replaces an int by the value it was set from. */
enum Language {
    LANGUAGE_JAPANESE,
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_SPANISH,
    LANGUAGE_GERMAN,
    LANGUAGE_ITALIAN
};

/* The languages at 0x58 of g_gameState (name inferred): every call of SetVoiceLanguage (USA
 * (GUPE8P) 0x801DF65C, 0x801DF68C, 0x801E023C and 0x802B8218) passes their address as this.
 *
 * Matching workaround: the record is inferred from those calls and its size from the member at
 * 0x60; SetVoiceLanguage stores only to 0x4 of it, and the original type may be larger. Revisit
 * when the original type is identified. */
struct LanguageSettings {
    /* Stores voice in voiceLanguage. When noReload is false, it first stops the sounds and deletes
     * the stream tasks (AudioManager::StopAll and DestroyADXTask) and afterwards creates the tasks
     * again (CreateADXTask). The names are inferred. */
    void SetVoiceLanguage(s32 voice, bool noReload);

    /* The text language: TGameDefaultParam's LANGUAGE key and fn_801E0194 set it, and the file
     * names of texts take their suffix by it (name inferred from those uses). */
    /* 0x0 */ Language language;
    /* The language of the voices, 0 for Japanese and 1 for English (name inferred): the SPEECH key
     * of TGameDefaultParam and the options menu set it. IsndADX::CreateTask loads the voice archive
     * only when this differs from the value it last recorded (this word after a successful load; 6
     * initially, after a failed load and after IsndADX::Initialize or IsndADX::Finalize). */
    /* 0x4 */ s32 voiceLanguage;
};
CHECK_SIZEOF(LanguageSettings, 0x8);

/* The text language, which the LANGUAGE key of the default parameters also stores in
 * languageSettings (name inferred). TMessageDisp uses this index to load fonts and messages. */
extern s32 g_textLanguage;

/* Suffixes of localized files, in Language order (name inferred). The table and index
 * belong to TMessageDisp.cpp by their position in all three releases. */
extern const char *g_languageSuffixes[6];

#endif
