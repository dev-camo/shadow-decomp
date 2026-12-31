#ifndef GAME_EVENT_PJSEVENTCENTER_H
#define GAME_EVENT_PJSEVENTCENTER_H

#include "rw/rwcore.h"
#include "layout_check.h"

class TOneFile;

/* ".CEN", the extension of the files that PjsEventCenter loads (name inferred). The scene tests
 * names against it too (TPjsEventActionScene::IsCenFile). */
extern const char g_cenExtension[];

/* The centers of an event scene's cuts, from the scene's .CEN file. The actors' motions in a cut
 * are relative to its center, and the center is relative to the place of the event. The file has a
 * line of four integers for each cut: the frame of the event at which the cut starts, then its
 * center. Another such line gives the frame at which the last cut ends, and "END" closes the file.
 * A scene without a file has a single cut with its center at the place of the event.
 *
 * "center" is the word of the North American Xbox release, which prints "... center loading" for
 * the file (0x22ADBA) and "Total Center" for the sum of the two positions (0x22C241). The names of
 * the class, which has no RTTI, and of its members are inferred. */
class PjsEventCenter {
  public:
    /* An enumeration in the original too: the scene compares the state as a word in the GameCube
     * releases (USA (GUPE8P) 0x80171064) and as a single byte in the PS2 release (SLUS-21261,
     * 0x2FEF48), as the enumerations of the two compilers are. The names are inferred. */
    enum LoadState { LOAD_STATE_NONE = 0, LOAD_STATE_LOADING = 1, LOAD_STATE_LOADED = 2 };
    /* The scene's next member leaves room for twelve keys. OnLoaded does not check their number;
     * the files on the discs of the GameCube releases have at most eleven. */
    enum { KEY_MAX = 12 };

    /* A line of the file. The type RwV3d is inferred from the member-by-member copy in Update. */
    struct Key {
        /* 0x0 */ int frame;
        /* 0x4 */ RwV3d position;
    };

    PjsEventCenter();
    ~PjsEventCenter();

    /* When entry index of the scene's archive is a .CEN file, keeps its name, requests it and
     * returns true; returns false for another file. The object has to live until the archive calls
     * OnLoaded. */
    bool Load(TOneFile *archive, int index);
    /* The archive's callback: reads the text of the file (data) into the keys of the object (user)
     * and frees it. It reads up to the first 'E', which is that of "END". A number counts once a
     * character that is neither a digit nor '-' nor the 'E' follows it. The archive passes null
     * when it could not read the file (OneFileCallback); there is no test for that. */
    static void OnLoaded(void *data, void *user);

    /* Finds the cut that runs at frame of the event and stores its number and its center in
     * TPjsEventActionData::s_cut and s_cutCenter. Then stores the place of the event in
     * s_basePosition and the sum of the two positions in s_totalCenter, and returns true. When no
     * cut runs at frame, it changes nothing and returns false.
     *
     * The place of the event:
     * - For the events that present the two players of a battle (950 and the even numbers from 970
     *   to 978), the START2P position of the current stage (TGameDefaultParam).
     * - While StageAction::Goal or StageAction::Result2P runs, one of the stage's GOALEVENTPOS
     *   positions: X in hard mode; N, which is Mission::Type::Normal's, in a stage for two players
     *   or of a boss; otherwise the one of the mission that was cleared.
     * - Otherwise the position that the event's script has for the running scene, or its first one
     *   before a scene runs. Without a script, s_basePosition keeps its value. */
    bool Update(float frame);

    /* 0x00 */ char m_fileName[0x40];
    /* 0x40 */ LoadState m_loadState;
    /* 0x44 */ int m_keyCount;
    /* 0x48 */ Key m_keys[KEY_MAX];
};
CHECK_SIZEOF(PjsEventCenter::Key, 0x10);
CHECK_SIZEOF(PjsEventCenter, 0x108);

#endif
