#ifndef GAME_GAMESTATE_LANGUAGESETTINGS_H
#define GAME_GAMESTATE_LANGUAGESETTINGS_H

#include "Game/Sound/AudioManager.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The languages of the texts and of the voices, in the order of the suffixes in g_languageSuffixes.
 * The enumerators follow the values of TGameDefaultParam's LANGUAGE key (type and enumerator names
 * inferred). The original has an enum here: Mission::Mission's OnFail and ResultTask::Init keep the
 * language in a variable before they index the suffixes, and GC/2.7 leaves such a variable alone
 * for an enum, while it replaces an int by the value it was set from. The PS2 release (SLUS-21261)
 * keeps the languages in single bytes (SaveData::Init copies the two of g_gameState at 0x2D1AF0 and
 * 0x2D1B00). */
enum Language {
    LANGUAGE_JAPANESE,
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_SPANISH,
    LANGUAGE_GERMAN,
    LANGUAGE_ITALIAN,
    LANGUAGE_COUNT
};

/* The text language, which the LANGUAGE key of the default parameters also stores in
 * languageSettings (name inferred). TMessageDisp uses this index to load fonts and messages. */
extern Language g_textLanguage;

/* The languages at 0x58 of g_gameState (name inferred): every call of SetVoiceLanguage (USA
 * (GUPE8P) 0x801DF65C, 0x801DF68C, 0x801E023C and 0x802B8218) passes their address as this.
 *
 * Matching workaround: the record is inferred from those calls and its size from the member at
 * 0x60; SetVoiceLanguage stores only to 0x4 of it, and the original type may be larger. Revisit
 * when the original type is identified. */
struct LanguageSettings {
    /* Stores voice in voiceLanguage. When noReload is false, it first stops the sounds and deletes
     * the stream tasks (AudioManager::StopAll and DestroyADXTask) and afterwards creates the tasks
     * again (CreateADXTask). The names are inferred.
     *
     * Inline in the original too: the PS2 release (SLUS-21261) and the North American Xbox release
     * expand it in another file than GameDefaultParam.cpp, which has the copy (USA (GUPE8P)
     * 0x801DF6A0): in AdvReal::Option's ApplySettings (0x59B390 and 0x28EFA0). Because it calls the
     * sound manager's accessor, every file that includes this header has the manager's static
     * object, its flag, its pointer and the record of its destructor, also when it uses none of
     * them. Singleton.h says where the linker keeps such copies. */
    void SetVoiceLanguage(Language voice, bool noReload) {
        if (!noReload) {
            AudioManager::Instance()->StopAll();
            AudioManager::Instance()->DestroyADXTask();
            voiceLanguage = voice;
            AudioManager::Instance()->CreateADXTask();
        } else {
            voiceLanguage = voice;
        }
    }

    /* Stores the text language here and in g_textLanguage (name after SetVoiceLanguage).
     *
     * Matching workaround: an inferred inline member. This one body gives both orders of the two
     * stores: g_textLanguage first where the language is a constant (TGameDefaultParam's
     * HandleLanguage and LoadFile), this member first where it is loaded (SaveCycle's
     * ApplyLoadedOptions). The PS2 release loads the stored member again for g_textLanguage in
     * LoadFile (0x2CAB1C to 0x2CAB2C). Revisit when a release with a copy turns up. */
    void SetLanguage(Language text) {
        language = text;
        g_textLanguage = language;
    }

    /* The text language: TGameDefaultParam's LANGUAGE key and LoadFile set it, and the file
     * names of texts take their suffix by it (name inferred from those uses). */
    /* 0x0 */ Language language;
    /* The language of the voices, LANGUAGE_JAPANESE or LANGUAGE_ENGLISH (name inferred): the SPEECH
     * key of TGameDefaultParam and the options menu set it. IsndADX::CreateTask loads the voice
     * archive only when this differs from IsndADX::local_speach. */
    /* 0x4 */ Language voiceLanguage;
};
CHECK_SIZEOF_GC(LanguageSettings, 0x8);

/* Suffixes of localized files, in Language order (name inferred). The table and index belong to
 * MessageDisp.cpp by their position in all three releases. */
extern const char *g_languageSuffixes[6];

#endif
