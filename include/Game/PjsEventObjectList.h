#ifndef GAME_PJSEVENTOBJECTLIST_H
#define GAME_PJSEVENTOBJECTLIST_H

#include "Game/TPjsEventActionModelMotion.h"
#include "layout_check.h"

class TOneFile;
class TPjsEventActionScene;

/* The objects of an event scene, each with its actor (class and member names inferred). A scene has
 * two of these lists. The North American Xbox release prints "... object loading" for the files of
 * one and "... asobi loading" for those of the other (0x22AE90, 0x22AE70). The players have a list
 * of their own (Game/PjsEventPlayerList.h). */
class PjsEventObjectList {
  public:
    enum { ENTRY_MAX = 32 };

    struct Entry {
        /* The name that all files of the actor have in common (FindOrCreateEntry); empty in a free
         * entry. */
        /* 0x00 */ char name[0x2C];
        /* 0x2C */ TPjsEventActionModelMotion *actor;
    };

    /* Empties the entries and clears the frames; the scene sets m_scene. */
    PjsEventObjectList();
    ~PjsEventObjectList();

    /* Gives entry index of the scene's archive to the actor that its name belongs to: a .DFF file
     * is the model (LoadClump), a .MTN file the motion for a cut (LoadMotion) and a .BON file the
     * skeleton (LoadBone). Returns false for other files. */
    bool Load(TOneFile *archive, int index);
    /* Whether an actor is still loading (TPjsEventActionModelMotion::IsLoading). */
    bool IsLoading();
    /* Destroys the actors and empties their entries. */
    void Release();

    /* Shows or hides the actors. */
    void SetVisible(bool visible);
    /* Moves the actors on to frame of the event, or to 0 for a frame below it. */
    void Update(float frame);

    /* Returns the entry of the actor that the file belongs to. Without one, it creates the actor in
     * the first free entry; returns null when all are in use. The actor's name is the file's name
     * without its prefix (UnkPackList_801702E4::SkipEbn), its extension and everything from "_CT"
     * on. */
    Entry *FindOrCreateEntry(const char *fileName);
    /* Destroys the actor of entry index and empties the entry, if it is in use.
     *
     * Matching workaround: an inferred inline member, of which no copy is known, as in
     * PjsEventPlayerList. Release stays a call in the destructor (USA (GUPE8P) 0x801724F0), and the
     * North American Xbox release checks the index against 32 (0x22C610). Revisit when a release
     * with a copy turns up. */
    void ReleaseEntry(int index) {
        if (m_entries[index].name[0] != 0) {
            delete m_entries[index].actor;
            m_entries[index].actor = 0;
            m_entries[index].name[0] = '\0';
        }
    }

    /* 0x000 */ Entry m_entries[ENTRY_MAX];
    /* The frame of the update before and the current one. */
    /* 0x600 */ float m_previousFrame;
    /* 0x604 */ float m_frame;
    /* The scene that has the list; the actors get it when they are created. */
    /* 0x608 */ TPjsEventActionScene *m_scene;
};
CHECK_SIZEOF(PjsEventObjectList::Entry, 0x30);
CHECK_SIZEOF(PjsEventObjectList, 0x60C);

#endif
