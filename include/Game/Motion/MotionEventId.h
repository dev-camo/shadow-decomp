#ifndef GAME_MOTION_MOTIONEVENTID_H
#define GAME_MOTION_MOTIONEVENTID_H

/* The events in the game's motion files (.MTP), as stMtnGetEvent reports them. LOOP and MIRROR
 * belong to the whole motion and are always reported; MotionStartRequestedMotion looks for them
 * when the motion starts. A frame event is reported when the motion passes its frame. A window,
 * from 0xD000 on, is reported in every update from its first to its last frame; -1 as the last
 * frame stands for the end of the motion. The motion files of the three regions have no others.
 *
 * What the data of an event says depends on who handles it. The names are inferred from the
 * handlers and from the motions that have the events, except that ATTRIBUTE is the word of the
 * boss classes with names like BlackBullCtrlUnit_CheckMotionAttribute, which keep its data. */
enum MotionEventId {
    MOTION_EVENT_LOOP = 1,                      /* the motion starts again at its end, by default */
    MOTION_EVENT_MIRROR = 2,                    /* reverses whether the motion is mirrored */
    MOTION_EVENT_ATTRIBUTE = 0x5000,            /* starts with a number, for example of an action */
    MOTION_EVENT_SOUND_FRAME = 0x5001,          /* starts with the number of a sound */
    MOTION_EVENT_DISPLAY_FRAME = 0x5003,        /* sounds, effects and vibrations */
    MOTION_EVENT_ATTACK_WINDOW = 0xD000,        /* the body or a part of it attacks */
    MOTION_EVENT_WEAPON_ATTACK_WINDOW = 0xD001, /* the player's stick weapon attacks */
    MOTION_EVENT_FLIP_WINDOW = 0xD003,          /* the player turns round on a rail */
    MOTION_EVENT_DISPLAY_WINDOW = 0xD004        /* like MOTION_EVENT_DISPLAY_FRAME */
};

#endif
