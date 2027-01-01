#ifndef GAME_EVENT_PJSEVENTPLAYERLIST_H
#define GAME_EVENT_PJSEVENTPLAYERLIST_H

#include "Game/Event/PjsEventActionModelMotion.h"
#include "Game/System/WorldIndex.h"
#include "layout_check.h"

class TOneFile;
class TPjsEventActionScene;

/* The players of the event scenes: the characters of g_eventPlayers. "player" is the word of the
 * North American Xbox release, which prints "... player loading" for the files that
 * LoadSceneEntries gives to the list below (0x22AE36).
 *
 * The number of a player, an index into g_eventPlayers. The PS2 release (SLUS-21261) reads and
 * returns it as a signed byte (0x3008B4, 0x300F04), its compiler's type for an enumeration with a
 * negative enumerator. The names are inferred. */
enum PjsEventPlayerId { EVENT_PLAYER_NONE = -1, EVENT_PLAYER_COUNT = 56 };

/* A player's row in g_eventPlayers (names inferred). */
struct PjsEventPlayer {
    /* The word that the names of the player's files contain. */
    /* 0x0 */ const char *name;
    /* The world that the player's model is put in, and the model's opacity. */
    /* 0x4 */ WorldIndex worldIndex;
    /* 0x8 */ float opacity;
};
CHECK_SIZEOF(PjsEventPlayer, 0xC);
extern const PjsEventPlayer g_eventPlayers[EVENT_PLAYER_COUNT];

/* The first player of g_eventPlayers whose word fileName contains, or EVENT_PLAYER_NONE (name
 * inferred). */
PjsEventPlayerId GetEventPlayerId(const char *fileName);
/* Whether the file belongs to a player (name inferred). */
bool IsEventPlayer(const char *fileName);

/* The part of a face that a player's file is for, an index into g_eventFacePartTags. The PS2
 * release reads and returns it as an unsigned byte (0x3008C4, 0x300DE4). The names are inferred
 * from the tags. */
enum PjsEventFacePart {
    FACE_PART_NONE,
    FACE_PART_CHEEK,
    FACE_PART_EYELID,
    FACE_PART_HEAD,
    FACE_PART_COUNT
};

/* The tags of the face parts in file names: none, "CHEEK", "EYEL" and "HEAD" (name inferred). */
extern const char *g_eventFacePartTags[FACE_PART_COUNT];
/* "CLONE", the tag in a file name that a two-digit clone number follows (name inferred). */
extern const char *g_eventCloneTag;

/* The players of an event scene and the parts of their faces, each with its actor (class and member
 * names inferred). The parts of a face are models of their own: event 2001 has SHADOW!LOCATOR.DFF
 * for the body, and SHADOW!CHEEK.DFF and SHADOW!EYEL.DFF for the cheeks and the eyelids. */
class PjsEventPlayerList {
  public:
    enum { ENTRY_MAX = 64 };

    struct Entry {
        /* The name that all files of the actor have in common (FindOrCreateEntry); empty in a free
         * entry. */
        /* 0x00 */ char name[0x2C];
        /* 0x2C */ PjsEventPlayerId playerId;
        /* 0x30 */ PjsEventFacePart facePart;
        /* 0x34 */ TPjsEventActionModelMotion *actor;
    };

    /* Empties the entries and clears the frames; the scene sets m_scene. */
    PjsEventPlayerList();
    ~PjsEventPlayerList();

    /* Gives entry index of the scene's archive to the actor that its name belongs to: a .DFF file
     * is the model (LoadClump), whose world and opacity come from g_eventPlayers, a .MTN file the
     * motion of the actor or of a clone in a cut (LoadMotion), a .BON file the skeleton (LoadBone)
     * and a .DMA file the morph animation (LoadDMorph). Returns false for other files. */
    bool Load(TOneFile *archive, int index);
    /* Whether an actor is still loading (TPjsEventActionModelMotion::IsLoading). */
    bool IsLoading();
    /* Destroys the actors and empties their entries. */
    void Release();

    /* Attaches the parts of the faces to node 0x1E, the head, of their player's body. It does so
     * for every actor for which FindBodyActor finds another one, so two bodies of the same player
     * are attached to each other as well. In the game's data that happens in two scenes, because an
     * actor belongs to the first player whose word its name contains: with two beetles in event
     * 5021 ("BEETLE" contains "BEE", the word of Charmy) and with Shadow and a robot in event 5201
     * ("ROBOTSHADOW"). */
    void AttachFaceParts();
    /* Shows or hides the actors. */
    void SetVisible(bool visible);
    /* Moves the actors on to frame of the event, the parts of the faces after the others. */
    void Update(float frame);

    /* Returns the entry of the actor that the file belongs to. Without one, it creates the actor in
     * the first free entry; returns null when all are in use. The actor's name is the file's name
     * without its prefix (EventPackList::SkipEbn), its extension and everything from "!LOCATOR",
     * "CLONE" or "_CT" on. */
    Entry *FindOrCreateEntry(const char *fileName);
    /* The first part of a face whose tag fileName contains, or FACE_PART_NONE. */
    PjsEventFacePart GetFacePart(const char *fileName);
    /* The two-digit number behind "CLONE" in the file's name, or 0 without the tag. */
    int GetCloneNumber(const char *fileName);
    /* The actor of another entry of the same player that is no part of a face, or null. The North
     * American Xbox release has it as a function of its own (0x22CAB0), which AttachFaceParts calls
     * there (0x22CB1C). */
    TPjsEventActionModelMotion *FindBodyActor(const Entry *entry) {
        for (int i = 0; i < ENTRY_MAX; i++) {
            if (m_entries[i].name[0] != 0 && &m_entries[i] != entry &&
                entry->playerId == m_entries[i].playerId &&
                m_entries[i].facePart == FACE_PART_NONE) {
                return m_entries[i].actor;
            }
        }
        return 0;
    }
    /* Destroys the actor of entry index and empties the entry, if it is in use.
     *
     * Matching workaround: an inferred inline member, of which no copy is known. Release, the loop
     * over the entries, stays a call in the destructor (USA (GUPE8P) 0x80172D20), which the
     * compiler does only to a function that contains a call that could be expanded as well. The
     * North American Xbox release expands this one too, but begins it with a check of the index
     * against 64 (0x22CB50). Inside the loop that check is pointless, so it is that of a function
     * that takes the index. Revisit when a release with a copy turns up. */
    void ReleaseEntry(int index) {
        if (m_entries[index].name[0] != 0) {
            delete m_entries[index].actor;
            m_entries[index].actor = 0;
            m_entries[index].name[0] = '\0';
        }
    }

    /* 0x000 */ Entry m_entries[ENTRY_MAX];
    /* The frame of the update before and the current one. */
    /* 0xE00 */ float m_previousFrame;
    /* 0xE04 */ float m_frame;
    /* The scene that has the list; the actors get it when they are created. */
    /* 0xE08 */ TPjsEventActionScene *m_scene;
};
CHECK_SIZEOF_GC(PjsEventPlayerList::Entry, 0x38);
CHECK_SIZEOF_GC(PjsEventPlayerList, 0xE0C);

#endif
