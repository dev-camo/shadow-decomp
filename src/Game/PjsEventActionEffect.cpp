/* The effects on the frames of the actors in the event scenes: PjsEventActionEffect (USA (GUPE8P)
 * 0x803280E8-0x803285EC). The names of the class and the file are inferred: the North American Xbox
 * release links the file (0x227990) between those of TPjsEventActionData (0x227950) and
 * TPjsEventActionFade (0x228050), and the files of a folder in alphabetical order. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PjsEventActionEffect.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/Geometry.h"
#include "Game/ToRwMatrix.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rphanim.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "layout_check.h"

using Effect::System::EffectElement;

/* A running effect (names inferred). The file's static initialiser constructs the array of these
 * and registers its destruction; the constructor and destructor are the implicit ones. */
struct FrameEffect {
    /* 0x0 */ boost::weak_ptr<EffectElement> effect;
    /* 0x8 */ RwMatrix *frameMatrix; /* the frame's world matrix, owned by the frame */
    /* 0xC */ Matrix34 *matrix;      /* a copy of it, allocated with new, that the effect reads */
};
CHECK_SIZEOF(FrameEffect, 0x10);

/* Which effect a frame with a given id (RpHAnimFrameGetID) gets (names inferred). */
struct FrameEffectKind {
    /* 0x0 */ RwInt32 frameId;
    /* 0x4 */ EffectLauncherIndex launcher;
    /* 0x8 */ int effectId;
};
CHECK_SIZEOF(FrameEffectKind, 0xC);

/* The callback that EntryEffects passes to RwFrameForAllChildren for each child frame (name
 * inferred); returns the frame, so every child is visited (the data argument is not used). */
static RwFrame *EntryEffectsCallback(RwFrame *frame, void *data);
/* Stores the effect and the two matrices in the first array entry whose effect does not lock (name
 * and return type inferred). Returns true when it stored them and false when every entry is in use.
 * The North American Xbox release passes effect by value (0x227CC0). */
static bool EntryEffect(boost::weak_ptr<EffectElement> effect, RwMatrix *frameMatrix,
                        Matrix34 *matrix);

/* With the names that the effects have in common/CommonEffect.one. */
static const FrameEffectKind s_kinds[] = {
    {25000, EFFECT_LAUNCHER_COMMON, 0x22}, /* Step_Grass */
    {25001, EFFECT_LAUNCHER_COMMON, 0x1B}, /* BombShim */
    {25002, EFFECT_LAUNCHER_COMMON, 0x1F}, /* Shadow_jet */
};

static const int POOL_SIZE = 0x80;

static FrameEffect s_pool[POOL_SIZE];

/* The number of frames with one of the ids that EntryEffectsCallback found since EntryEffects
 * cleared it. */
static int s_entryCount;

PjsEventActionEffect::PjsEventActionEffect() {
    for (int i = 0; i < POOL_SIZE; i++) {
        s_pool[i].matrix = 0;
    }
}

void PjsEventActionEffect::Initialize() {
    StopEffects();
}

void PjsEventActionEffect::Finalize() {
    StopEffects();
}

void PjsEventActionEffect::StopEffects() {
    for (int i = 0; i < POOL_SIZE; i++) {
        boost::shared_ptr<EffectElement> effect = s_pool[i].effect.lock();

        if (effect) {
            effect->RequestStop();
            /* RequestStop already sets this flag; the original sets it a second time here (two
             * read-modify-writes of the flags, USA (GUPE8P) 0x803283E8 and 0x80328408). */
            effect->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }

        s_pool[i].effect.reset();

        if (s_pool[i].matrix != 0) {
            delete s_pool[i].matrix;
            s_pool[i].matrix = 0;
        }
    }
}

int PjsEventActionEffect::EntryEffects(RpClump *clump) {
    s_entryCount = 0;
    RwFrameForAllChildren(static_cast<RwFrame *>(clump->object.parent), EntryEffectsCallback, 0);
    return s_entryCount;
}

void PjsEventActionEffect::UpdateMatrices() {
    for (int i = 0; i < POOL_SIZE; i++) {
        boost::shared_ptr<EffectElement> effect = s_pool[i].effect.lock();

        if (effect && s_pool[i].matrix != 0 && s_pool[i].frameMatrix != 0) {
            *s_pool[i].matrix = ToMatrix34(s_pool[i].frameMatrix);
        }
    }
}

static RwFrame *EntryEffectsCallback(RwFrame *frame, void *) {
    /* The count is unsigned, so i is compared with it as unsigned, as in the original. */
    for (int i = 0; i < sizeof(s_kinds) / sizeof(s_kinds[0]); i++) {
        /* The original calls this twice, too, and uses only the second result: USA (GUPE8P)
         * 0x803281D8 and 0x803281E0, North American Xbox release 0x227ED1 and 0x227ED7, PS2 release
         * (SLUS-21261) 0x62FDE8 and 0x62FE0C. */
        RpHAnimFrameGetID(frame);

        if (s_kinds[i].frameId == RpHAnimFrameGetID(frame)) {
            RwMatrix *frameMatrix = RwFrameGetLTM(frame);
            Matrix34 *matrix = new Matrix34;

            *matrix = ToMatrix34(frameMatrix);
            //! @bug The result is not used: when the array is full, the effect runs all the same,
            //! but nothing moves or stops it, and its matrix is never deleted.
            EntryEffect(
                LaunchEffectFollowingMatrix(s_kinds[i].launcher, matrix, s_kinds[i].effectId, 0),
                frameMatrix, matrix);
            s_entryCount++;
        }
    }

    return frame;
}

static bool EntryEffect(boost::weak_ptr<EffectElement> effect, RwMatrix *frameMatrix,
                        Matrix34 *matrix) {
    for (int i = 0; i < POOL_SIZE; i++) {
        boost::shared_ptr<EffectElement> used = s_pool[i].effect.lock();

        if (!used) {
            //! @bug An effect that did not start or has ended by itself leaves its matrix in the
            //! entry; it is overwritten here without being deleted.
            s_pool[i].effect = effect;
            s_pool[i].frameMatrix = frameMatrix;
            s_pool[i].matrix = matrix;
            return true;
        }
    }

    return false;
}
