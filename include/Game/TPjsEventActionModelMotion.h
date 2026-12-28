#ifndef GAME_TPJSEVENTACTIONMODELMOTION_H
#define GAME_TPJSEVENTACTIONMODELMOTION_H

#include <dolphin/types.h>
#include "Game/MotionControl.h"
#include "Game/WorldIndex.h"
#include "layout_check.h"

struct RpAtomic;
struct RpClump;
typedef struct RwMatrixTag RwMatrix;
struct RwFrame;
struct RpDMorphAnimation;
class MotionBinding;
class TOneFile;
class TPjsEventActionScene;
struct PackEntry;

/* An actor of an event scene: a player or an object with its model, its skeleton, its morph
 * animation and a motion for each cut of the scene. It can have clones, copies of the model with
 * motions of their own. The scene's lists of players and objects create the actors and give them
 * their files, which are entries of the scene's archive.
 *
 * The class name is the original's: the constructor in the PS2 release (SLUS-21261) binds a member
 * function that draws the model (0x2FC870), and the type name of that function object contains the
 * class (0x7EE650). The names of the members are inferred. */
class TPjsEventActionModelMotion {
  public:
    /* How far a file has loaded. An enumeration in the original too: IsLoading reads the states as
     * words in the GameCube releases (USA (GUPE8P) 0x8016FEC4) and as single bytes in the PS2
     * release (0x2FD2A0), as the enumerations of the two compilers are. The names are inferred. */
    enum LoadState { LOAD_STATE_NONE = 0, LOAD_STATE_LOADING = 1, LOAD_STATE_LOADED = 2 };
    /* The sizes of the arrays. The North American Xbox release prints "too many cuts" and "the
     * clone number is odd", in Japanese, for a cut or a clone that is not below them (0x22A99D,
     * 0x22A98A). */
    enum { CUT_MAX = 12, CLONE_MAX = 20, DELAYED_CALLBACK_MAX = 32 };

    /* The result of FindFrame. A class in the original too: the PS2 release (0x2FC900) and the
     * North American Xbox release (0x229E3B) return it through a hidden pointer, where a frame
     * pointer would come back in a register. */
    struct FrameRef {
        /* 0x0 */ RwFrame *frame;
    };

    /* The actor's model (.DFF). */
    struct Model {
        /* 0x0 */ RpClump *clump;
        /* 0x4 */ LoadState state;
    };

    /* The actor's morph animation (.DMA). The North American Xbox release calls it "dmorph". */
    struct DMorph {
        /* 0x00 */ RpDMorphAnimation *animation;
        /* 0x04 */ LoadState state;
        /* The atomic that objRpClumpGetAtomic finds in the model. Nothing reads it. */
        /* 0x08 */ RpAtomic *atomic;
        /* Relate has started the animation. */
        /* 0x0C */ bool isStarted;
        /* 0x10 */ u8 field_0x10[0x4];
    };

    /* The actor's skeleton (.BON) and its motions (.MTN). */
    struct Motion {
        /* 0x00 */ _stMtnPlayWork *playWork;
        /* 0x04 */ MotionBinding *motionBinding;
        /* The state of the skeleton's request and of all motions: LoadBone sets it to
         * LOAD_STATE_LOADING, and IsLoading to LOAD_STATE_LOADED while no motion of the actor or of
         * a clone is loading. */
        /* 0x08 */ LoadState state;
        /* Nothing sets it (see Hide). */
        /* 0x0C */ RpClump *clump;
        /* The skeleton's file, and the id under which the list of packs keeps it. The play works of
         * the actor and of its clones are created from that id. */
        /* 0x10 */ PackEntry *boneData;
        /* 0x14 */ u32 boneId;
        /* 0x18 */ LoadState boneState;
        /* The motion of each cut, until SwitchMotions registers it, and how far it has loaded. */
        /* 0x1C */ void *motionData[CUT_MAX];
        /* 0x4C */ LoadState motionStates[CUT_MAX];
        /* The registered motion (MotionResourceLoadItem) and its cut, which is -1 at the start. */
        /* 0x7C */ s32 motionId;
        /* 0x80 */ s32 currentCut;
    };

    /* What the actor is attached to (AttachTo). */
    struct Attachment {
        /* 0x0 */ TPjsEventActionModelMotion *target;
        /* 0x4 */ u32 nodeId;
        /* Only cleared. */
        /* 0x8 */ s32 field_0x8;
        /* 0xC */ bool isAttached;
    };

    /* A clone of the actor. Number 0 stands for the actor itself, whose motions go to m_motion
     * (OnMotionLoaded). */
    struct Clone {
        /* 0x00 */ TPjsEventActionModelMotion *actor;
        /* 0x04 */ s32 number;
        /* The copy of the actor's model (Relate). */
        /* 0x08 */ RpClump *clump;
        /* LoadMotion sets it to LOAD_STATE_LOADING, and IsLoading to LOAD_STATE_LOADED once no
         * motion of the clone is loading and a clone with a play work also has its model and its
         * binding. */
        /* 0x0C */ LoadState state;
        /* The file name of the motion that was requested last. SwitchMotions registers every motion
         * of the clone under it. */
        /* 0x10 */ char motionName[0x2C];
        /* 0x3C */ _stMtnPlayWork *playWork;
        /* 0x40 */ MotionBinding *motionBinding;
        /* As in Motion. */
        /* 0x44 */ void *motionData[CUT_MAX];
        /* 0x74 */ LoadState motionStates[CUT_MAX];
        /* 0xA4 */ s32 motionId;
        /* 0xA8 */ s32 currentCut;
    };

    /* What LoadMotion passes to its callback. */
    struct MotionRequest {
        /* 0x0 */ Clone *clone;
        /* 0x4 */ s32 cut;
    };

    /* A call of a callback that has to wait (OnMotionLoaded). */
    struct DelayedCallback {
        /* Null in a free entry. */
        /* 0x0 */ void *data;
        /* 0x4 */ void *user;
        /* 0x8 */ void (*function)(void *data, void *user);
    };

    /* name stays with the caller. */
    TPjsEventActionModelMotion(const char *name, TPjsEventActionScene *scene);
    /* Hides the actor and releases all its parts. */
    ~TPjsEventActionModelMotion();

    /* Request entry index of the archive as the actor's model, skeleton or morph animation, or as
     * the motion of a clone in a cut of the scene. LoadClump also takes the actor's world from the
     * entry's name (SetWorldIndex). They return true; the result is a byte in the North American
     * Xbox release (0x22A877, 0x22AA1D). */
    bool LoadClump(TOneFile *archive, int index);
    bool LoadBone(TOneFile *archive, int index);
    bool LoadDMorph(TOneFile *archive, int index);
    bool LoadMotion(TOneFile *archive, int index, int clone, int cut);

    /* The archive's callbacks for these requests: they store the part and connect it with the
     * others. The words "clump", "dmorph" and "motion" are those of the North American Xbox
     * release, which prints "clump CB", "dmorph CB", "motion CB" and, for the skeleton, "born CB"
     * there (0x22A453, 0x22A222, 0x22A8BA, 0x22AA72).
     *
     * The first three have parameters of the types that the archive passes because OnClumpLoaded
     * keeps its arguments in the lowest saved registers, r28 and r29 (USA (GUPE8P)
     * 0x80170680-0x80170684), as this compiler keeps parameters; a local variable that a void
     * pointer is converted to gets a register above those of the scene. The types of the other two
     * are inferred from that. */
    static void OnClumpLoaded(RpClump *clump, TPjsEventActionModelMotion *actor);
    static void OnDMorphLoaded(RpDMorphAnimation *animation, TPjsEventActionModelMotion *actor);
    static void OnBoneLoaded(PackEntry *bone, TPjsEventActionModelMotion *actor);
    /* user is the MotionRequest. A motion that arrives before the skeleton is stored, too, but the
     * call is also repeated later. */
    static void OnMotionLoaded(void *data, void *user);

    /* What the callbacks call. The North American Xbox release passes the actor to these three on
     * the stack, where a member function would get it in a register (0x22A8EC, 0x22A467, 0x22A89E).
     * Whether they were static members or free functions is not known.
     *
     * Creates the play works of the actor and of the clones whose motion for the first cut is
     * there, once the skeleton has loaded; then calls Relate. */
    static void CreateMotionWorks(TPjsEventActionModelMotion *actor);
    /* Connects the parts that have loaded: binds the play work to the model, starts the morph
     * animation and copies the model for each clone that has a play work. The word is that of the
     * North American Xbox release, which prints "cannot relate", in Japanese, when it gets no
     * binding (0x22A14E). */
    static void Relate(TPjsEventActionModelMotion *actor);
    /* Stores a call in the first free entry of m_delayedCallbacks, if there is one. A function of
     * its own in the North American Xbox release (0x229E50). */
    static void AddDelayedCallback(TPjsEventActionModelMotion *actor, void *data, void *user,
                                   void (*function)(void *data, void *user));

    /* Whether the model, the morph animation or a motion of the actor or of a clone is still
     * loading; the skeleton is not asked for. It also brings the states of the motions and of the
     * clones up to date. */
    bool IsLoading();
    /* Takes the actor's world from the file name of its model: WORLD_OL for the players of events
     * (IsEventPlayer), otherwise the world whose tag, with '!' for '_', the name contains, and
     * WORLD_O without one. A member function in the North American Xbox release (0x22A86E). */
    void SetWorldIndex(const char *name);

    /* Puts the model and the clones in the actor's world and starts the effects of their frames.
     * Returns whether there was one of them. */
    bool Show();
    /* Takes the clones out of their world. Returns true. */
    bool Hide();
    /* Attaches the actor to a node of target's skeleton. Does nothing without a target. */
    void AttachTo(TPjsEventActionModelMotion *target, u32 nodeId);
    /* The transform of the node that the actor is attached to, or null. The attachment ends when
     * the node is missing. A function of its own in the North American Xbox release (0x229DA0),
     * which Update calls there. */
    MotionTransform *GetAttachTransform() {
        if (!m_attachment.isAttached) {
            return 0;
        }
        if (m_attachment.target->m_motion.playWork == 0) {
            return 0;
        }
        MotionTransform *transform =
            stMtnGetNodeTransform(m_attachment.target->m_motion.playWork, m_attachment.nodeId);
        if (transform == 0) {
            m_attachment.isAttached = false;
            return 0;
        }
        return transform;
    }
    /* Copies that node's matrix to matrix. Returns false when there is none. */
    bool GetAttachMatrix(RwMatrix *matrix);
    /* The frame of the model that has the id, or null. */
    FrameRef FindFrame(int id);

    /* Moves the actor from frame from to frame to of the event. While IsLoading holds, it only
     * makes one of the calls that have to wait. */
    void Update(float from, float to);
    /* Starts the motions of the current cut (TPjsEventActionData::s_keyIndex) if they do not play
     * yet: registers the file of the actor and of each clone and unloads the motion before it. */
    void SwitchMotions();
    /* Makes the first call that waits in m_delayedCallbacks. A function of its own in the North
     * American Xbox release (0x229EB0). */
    void RunDelayedCallback();
    /* Callbacks for the atomics of a model. The first starts the morph animation data, the second
     * moves it on by the seconds that data points to. */
    static RpAtomic *SetAtomicMorphAnimation(RpAtomic *atomic, void *data);
    static RpAtomic *AddAtomicMorphTime(RpAtomic *atomic, void *data);

    /* The parts of the destructor. The North American Xbox release has all four as functions
     * (0x229F00, 0x229930, 0x2298D0, 0x229870), the PS2 release the first two (0x2FDDF0,
     * 0x2FDCF0). */
    void ReleaseClones();
    void ReleaseMotion();
    void ReleaseDMorph();
    void ReleaseClump();

    /* WORLD_O until the model is requested. */
    /* 0x000 */ WorldIndex m_worldIndex;
    /* 0x004 */ Model m_model;
    /* 0x00C */ DMorph m_dmorph;
    /* 0x020 */ Motion m_motion;
    /* 0x0A4 */ Attachment m_attachment;
    /* 0x0B4 */ Clone m_clones[CLONE_MAX];
    /* The name in the actor's entry of its list. SwitchMotions registers the actor's motions under
     * it; the North American Xbox release checks for null in the constructor and prints, in
     * Japanese, that motions do not seem to play without a file name (0x2297D9). */
    /* 0xE24 */ const char *m_name;
    /* Until the first update has moved the actor. */
    /* 0xE28 */ bool m_isFirstUpdate;
    /* Only cleared. */
    /* 0xE2C */ s32 field_0xE2C;
    /* The alpha of the model in the world WORLD_AL, from 0 to 1. */
    /* 0xE30 */ float m_opacity;
    /* 0xE34 */ TPjsEventActionScene *m_scene;
    /* Set by Show and cleared by Hide. Only the drawing function of the PS2 release reads it. */
    /* 0xE38 */ bool m_isVisible;
    /* The word "delayed callback" is that of the North American Xbox release, which prints, in
     * Japanese, that the buffer is too small when all entries are in use (0x229E75). */
    /* 0xE3C */ DelayedCallback m_delayedCallbacks[DELAYED_CALLBACK_MAX];
};
CHECK_SIZEOF(TPjsEventActionModelMotion::Model, 0x8);
CHECK_SIZEOF(TPjsEventActionModelMotion::DMorph, 0x14);
CHECK_SIZEOF(TPjsEventActionModelMotion::Motion, 0x84);
CHECK_SIZEOF(TPjsEventActionModelMotion::Attachment, 0x10);
CHECK_SIZEOF(TPjsEventActionModelMotion::Clone, 0xAC);
CHECK_SIZEOF(TPjsEventActionModelMotion::MotionRequest, 0x8);
CHECK_SIZEOF(TPjsEventActionModelMotion::DelayedCallback, 0xC);
CHECK_SIZEOF(TPjsEventActionModelMotion, 0xFBC);

#endif
