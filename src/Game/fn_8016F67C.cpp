/* The event actor (UnkActor_80170A9C): its model, motions, morphs and parts (USA (GUPE8P)
 * 0x8016F67C..0x80170C58; original file name unknown). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). Function names are placeholders
 * unless stated. */
#include "Game/TPjsEventActionScene.h"
#include "Game/FrameEffectPool.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkMotionSystem_800151EC.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/TGameDefaultParam.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038E84.h"
#include "Game/EffectElement.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_8003815C.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80079808.h"
#include "rw/rpdmorph.h"
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

UnkActor_80170A9C::UnkActor_80170A9C(const char *name, TPjsEventActionScene *owner) {
    field_0x0 = 4;
    field_0xE24 = name;
    field_0xE28 = true;
    field_0xE2C = 0;
    field_0xE30 = 0.0f;
    field_0xE34 = owner;
    field_0xE38 = false;
    memset(&field_0x4, 0, 8);
    memset(&field_0xC, 0, sizeof(field_0xC));
    memset(&field_0x20, 0, sizeof(field_0x20));
    memset(&field_0xA4, 0, 0x10);
    memset(field_0xB4, 0, sizeof(field_0xB4));
    field_0x20.field_0x80 = -1;
    for (int i = 0; i < 20; i++) {
        field_0xB4[i].field_0xA8 = -1;
    }
    memset(field_0xE3C, 0, sizeof(field_0xE3C));
}

UnkActor_80170A9C::~UnkActor_80170A9C() {
    fn_8016F7F4();
    fn_8017079C();
    ReleaseMotion();
    if (field_0xC.field_0x0 != 0) {
        RpDMorphAnimationDestroy(field_0xC.field_0x0);
        field_0xC.field_0x4 = 0;
    }
    memset(&field_0xC, 0, sizeof(field_0xC));
    if (field_0x4 != 0) {
        RpWorld *world = RpClumpGetWorld(field_0x4);
        if (world != 0) {
            RpWorldRemoveClump(world, field_0x4);
        }
        RpClumpDestroy(field_0x4);
        field_0x8 = 0;
    }
    memset(&field_0x4, 0, 8);
    memset(&field_0xA4, 0, 0x10);
}

void UnkActor_80170A9C::fn_8017079C() {
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x40 != 0) {
            delete field_0xB4[i].field_0x40;
        }
        /* The control is released inside a 12-step loop; only the first step finds it set. */
        for (int j = 0; j < 12; j++) {
            if (field_0xB4[i].field_0x3C != 0) {
                fn_8041B884(field_0xB4[i].field_0x3C);
                field_0xB4[i].field_0x3C = 0;
            }
        }
        if (field_0xB4[i].field_0xA8 >= 0) {
            fn_804129D4(field_0xB4[i].field_0xA4);
            field_0xB4[i].field_0xA8 = -1;
        }
        for (int j = 0; j < 12; j++) {
            if (field_0xB4[i].field_0x74[j] == 2 && field_0xB4[i].field_0x44[j] != 0) {
                fn_80049B34(field_0xB4[i].field_0x44[j]);
                field_0xB4[i].field_0x44[j] = 0;
            }
        }
        if (field_0xB4[i].field_0x8 != 0) {
            RpWorld *world = RpClumpGetWorld(field_0xB4[i].field_0x8);
            if (world != 0) {
                RpWorldRemoveClump(world, field_0xB4[i].field_0x8);
            }
            RpClumpDestroy(field_0xB4[i].field_0x8);
            field_0xB4[i].field_0xC = 0;
        }
    }
    memset(field_0xB4, 0, sizeof(field_0xB4));
}

void UnkActor_80170A9C::ReleaseMotion() {
    if (field_0x20.field_0x4 != 0) {
        delete field_0x20.field_0x4;
    }
    if (field_0x20.field_0x8 == 2) {
        /* As in fn_8017079C, a 12-step loop where only the first step finds the control. */
        for (int i = 0; i < 12; i++) {
            if (field_0x20.field_0x0 != 0) {
                fn_8041B884(field_0x20.field_0x0);
                field_0x20.field_0x0 = 0;
            }
        }
    }
    if (field_0x20.field_0x80 >= 0) {
        fn_804129D4(field_0x20.field_0x7C);
        field_0x20.field_0x80 = -1;
    }
    for (int i = 0; i < 12; i++) {
        if (field_0x20.field_0x4C[i] == 2 && field_0x20.field_0x1C[i] != 0) {
            fn_80049B34(field_0x20.field_0x1C[i]);
            field_0x20.field_0x1C[i] = 0;
        }
    }
    memset(&field_0x20, 0, sizeof(field_0x20));
}

int UnkActor_80170A9C::fn_80170730(TOneFile *archive, int index) {
    fn_8004BB24(archive, index, reinterpret_cast<UnkArchiveCallback_8004C358>(fn_8017066C), this);
    field_0x8 = 1;
    fn_8016F9E0(&field_0x0, fn_8004CA28(archive, index)->name);
    return 1;
}

void fn_8017066C(RpClump *clump, UnkActor_80170A9C *actor) {
    actor->field_0x4 = clump;
    actor->field_0x8 = 2;
    actor->fn_8017000C();
    TPjsEventActionScene *owner = actor->field_0xE34;
    if (owner->field_0x1C58 != 0) {
        TTextureChangeManagerSingleton::Instance()->fn_8004F9E8(clump, owner->field_0x1C58, "Event",
                                                                false, owner);
    }
    /* World 10 draws the clump with the actor's opacity (0 to 1) as its alpha. */
    switch (actor->field_0x0) {
    case 10:
        RwRGBA color;
        color.alpha = 255.0f * actor->field_0xE30;
        color.red = 255;
        color.green = 255;
        color.blue = 255;
        fn_80037B84(clump, &color);
        break;
    }
    fn_8003815C(clump);
}

int UnkActor_80170A9C::fn_8017061C(TOneFile *archive, int index) {
    fn_8004ADB0(archive, index, reinterpret_cast<UnkArchiveCallback_8004C358>(fn_801705EC), this);
    field_0xC.field_0x4 = 1;
    return 1;
}

void fn_801705EC(RpDMorphAnimation *animation, UnkActor_80170A9C *actor) {
    actor->field_0xC.field_0x0 = animation;
    actor->field_0xC.field_0x4 = 2;
    actor->fn_8017000C();
}

int UnkActor_80170A9C::fn_80170540(TOneFile *archive, int index, int part, int slot) {
    UnkPartLoad_80170540 *request =
        static_cast<UnkPartLoad_80170540 *>(fn_80049B90(sizeof(UnkPartLoad_80170540), 2));
    request->field_0x0 = &field_0xB4[part];
    request->field_0x4 = slot;
    field_0xB4[part].field_0x0 = this;
    field_0xB4[part].field_0x4 = part;
    fn_8004C358(archive, index, fn_80170440, request);
    field_0xB4[part].field_0xC = 1;
    field_0xB4[part].field_0x74[slot] = 1;
    strcpy(field_0xB4[part].field_0x10, fn_8004CA28(archive, index)->name);
    return 1;
}

void fn_80170440(void *data, void *user) {
    UnkPartLoad_80170540 *request = static_cast<UnkPartLoad_80170540 *>(user);
    UnkActorPart_80170A9C *part = request->field_0x0;
    UnkActor_80170A9C *actor = part->field_0x0;
    /* While the actor's motion is still loading, the call is also queued to run again from
     * fn_8016FAAC; the data is stored now as well (the original does not return here). */
    if (actor->field_0x20.field_0x18 != 2) {
        for (int i = 0; i < 32; i++) {
            if (actor->field_0xE3C[i].field_0x0 == 0) {
                actor->field_0xE3C[i].field_0x0 = data;
                actor->field_0xE3C[i].field_0x4 = user;
                actor->field_0xE3C[i].field_0x8 = fn_80170440;
                break;
            }
        }
    }
    if (part->field_0x4 == 0) {
        actor->field_0x20.field_0x1C[request->field_0x4] = data;
        actor->field_0x20.field_0x4C[request->field_0x4] = 2;
        actor->field_0xB4[0].field_0xC = 0;
        actor->field_0xB4[0].field_0x74[0] = 2;
    } else {
        actor->field_0xB4[part->field_0x4].field_0x44[request->field_0x4] = data;
        actor->field_0xB4[part->field_0x4].field_0x74[request->field_0x4] = 2;
    }
    //! @bug When the call was queued above, the queued entry still points to request, which is
    //! freed here, so the later replay from fn_8016FAAC reads freed memory.
    fn_80049B34(request);
    actor->fn_8017014C();
}

int UnkActor_80170A9C::fn_801703EC(TOneFile *archive, int index) {
    fn_8004C358(archive, index, reinterpret_cast<UnkArchiveCallback_8004C358>(fn_80170298), this);
    field_0x20.field_0x8 = 1;
    field_0x20.field_0x18 = 1;
    return 1;
}

UnkPackList_801702E4::~UnkPackList_801702E4() {}

void fn_80170298(PackEntry *motions, UnkActor_80170A9C *actor) {
    actor->field_0x20.field_0x10 = motions;
    actor->field_0x20.field_0x18 = 2;
    actor->field_0x20.field_0x14 =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->Add(
            actor->field_0x20.field_0x10);
    actor->fn_8017014C();
}

void UnkActor_80170A9C::fn_8017014C() {
    if (field_0x20.field_0x18 == 2) {
        UnkMotionSystem_800151EC::Instance()->fn_800150FC(1);
        if (field_0x20.field_0x0 == 0 && field_0x20.field_0x18 == 2) {
            field_0x20.field_0x0 = fn_8041B908(field_0x20.field_0x14, 1);
            stMtnControlWorkFlag(field_0x20.field_0x0, 0, 15, ST_MTN_FLAG_CTRL_SET);
        }
        for (int i = 1; i < 20; i++) {
            if (field_0xB4[i].field_0x3C == 0 && field_0xB4[i].field_0x74[0] == 2) {
                field_0xB4[i].field_0x3C = fn_8041B908(field_0x20.field_0x14, 1);
                stMtnControlWorkFlag(field_0xB4[i].field_0x3C, 0, 15, ST_MTN_FLAG_CTRL_SET);
            }
        }
        UnkMotionSystem_800151EC::Instance()->fn_800150FC(2);
    }
    fn_8017000C();
}

/* Starts animation on each atomic of clump when both are non-null.
 * Matching workaround: inferred inline helper (name and form inferred). At both uses the original
 * loads the animation before it tests the clump, as an inline call evaluates its arguments first;
 * revisit when the original name or another caller is found. */
inline void StartMorph(RpClump *clump, RpDMorphAnimation *animation) {
    if (clump != 0 && animation != 0) {
        RpClumpForAllAtomics(clump, fn_8016F70C, animation);
    }
}

void UnkActor_80170A9C::fn_8017000C() {
    if (field_0x20.field_0x4 == 0 && field_0x8 == 2 && field_0x20.field_0x0 != 0) {
        field_0x20.field_0x4 = new Unk80015A7C(field_0x4, field_0x20.field_0x0);
    }
    if (!field_0xC.field_0xC && field_0x8 == 2 && field_0xC.field_0x4 == 2) {
        field_0xC.field_0x8 = fn_80038FEC(field_0x4, 0);
        StartMorph(field_0x4, field_0xC.field_0x0);
        field_0xC.field_0xC = true;
    }
    if (field_0x8 == 2) {
        for (int i = 1; i < 20; i++) {
            if (field_0xB4[i].field_0x3C != 0 && field_0xB4[i].field_0x40 == 0) {
                field_0xB4[i].field_0x8 = RpClumpClone(field_0x4);
                field_0xB4[i].field_0x40 =
                    new Unk80015A7C(field_0xB4[i].field_0x8, field_0xB4[i].field_0x3C);
            }
        }
    }
}

bool UnkActor_80170A9C::fn_8016FEC4() {
    bool loading = false;
    bool busy;
    for (int i = 0; i < 12; i++) {
        /* The second test is redundant; the original makes both comparisons. */
        if (field_0x20.field_0x4C[i] == 1 && field_0x20.field_0x4C[i] != 0) {
            loading = true;
        }
    }
    if (!loading) {
        field_0x20.field_0x8 = 2;
    }
    for (int i = 1; i < 20; i++) {
        int empty = 0;
        busy = false;
        for (int j = 0; j < 12; j++) {
            if (field_0xB4[i].field_0x74[j] == 0) {
                empty++;
            } else if (field_0xB4[i].field_0x74[j] == 1) {
                field_0x20.field_0x8 = 1;
                busy = true;
            }
        }
        if (field_0xB4[i].field_0x3C != 0 &&
            (field_0xB4[i].field_0x40 == 0 || field_0xB4[i].field_0x8 == 0)) {
            busy = true;
        }
        if (empty != 12 && !busy) {
            field_0xB4[i].field_0xC = 2;
        }
    }
    if (field_0x8 == 1 || field_0xC.field_0x4 == 1 || field_0x20.field_0x8 == 1) {
        return true;
    }
    for (int i = 0; i < 20; i++) {
        if (field_0xB4[i].field_0xC == 1) {
            return true;
        }
    }
    return false;
}

void UnkActor_80170A9C::SwitchMotions() {
    if (field_0x20.field_0x0 != 0 && field_0x20.field_0x80 != TPjsEventActionData::s_keyIndex) {
        if (field_0x20.field_0x1C[TPjsEventActionData::s_keyIndex] != 0) {
            s32 motionId = fn_80412BFC(field_0x20.field_0x1C[TPjsEventActionData::s_keyIndex],
                                       field_0xE24, fn_80049B34, 0);
            if (field_0x20.field_0x80 >= 0) {
                fn_804129D4(field_0x20.field_0x7C);
                field_0x20.field_0x80 = -1;
            }
            field_0x20.field_0x7C = motionId;
        }
        field_0x20.field_0x1C[TPjsEventActionData::s_keyIndex] = 0;
        field_0x20.field_0x80 = TPjsEventActionData::s_keyIndex;
        fn_804173A8(field_0x20.field_0x0, &TPjsEventActionData::s_position, 0, 0);
        fn_80417568(field_0x20.field_0x0, field_0x20.field_0x7C);
    }
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x8 != 0 && field_0xB4[i].field_0x3C != 0 &&
            field_0xB4[i].field_0xA8 != TPjsEventActionData::s_keyIndex) {
            if (field_0xB4[i].field_0xA4 >= 0) {
                fn_804129D4(field_0xB4[i].field_0xA4);
                field_0xB4[i].field_0xA4 = -1;
            }
            field_0xB4[i].field_0xA4 =
                fn_80412BFC(field_0xB4[i].field_0x44[TPjsEventActionData::s_keyIndex],
                            field_0xB4[i].field_0x10, fn_80049B34, 0);
            field_0xB4[i].field_0x44[TPjsEventActionData::s_keyIndex] = 0;
            field_0xB4[i].field_0xA8 = TPjsEventActionData::s_keyIndex;
            fn_804173A8(field_0xB4[i].field_0x3C, &TPjsEventActionData::s_position, 0, 0);
            fn_80417568(field_0xB4[i].field_0x3C, field_0xB4[i].field_0xA4);
        }
    }
}

void UnkActor_80170A9C::fn_8016FAAC(float from, float to) {
    if (fn_8016FEC4()) {
        for (int i = 0; i < 32; i++) {
            if (field_0xE3C[i].field_0x0 != 0) {
                field_0xE3C[i].field_0x8(field_0xE3C[i].field_0x0, field_0xE3C[i].field_0x4);
                field_0xE3C[i].field_0x0 = 0;
                return;
            }
        }
        return;
    }

    SwitchMotions();
    if (field_0xC.field_0x0 != 0) {
        /* The first update starts the morph; later ones advance it by the elapsed frames. */
        if (!field_0xE28) {
            float frames = (to - from) / 30.0f;
            if (field_0x4 != 0) {
                RpClumpForAllAtomics(field_0x4, fn_8016F6D8, &frames);
            }
        } else {
            StartMorph(field_0x4, field_0xC.field_0x0);
        }
        if (fn_80172EB8(field_0xE24)) {
            if (field_0x20.field_0x0 != 0) {
                MotionTransform *transform = GetAttachTransform();
                if (transform != 0) {
                    fn_804172D8(field_0x20.field_0x0, &transform->matrix);
                }
            } else {
                RwMatrix matrix;
                if (fn_8016F73C(&matrix)) {
                    RwFrame *frame = static_cast<RwFrame *>(field_0x4->object.parent);
                    RwMatrixTransform(&frame->modelling, &matrix, rwCOMBINEREPLACE);
                    RwFrameUpdateObjects(static_cast<RwFrame *>(field_0x4->object.parent));
                }
            }
        } else {
            RwFrameTranslate(static_cast<RwFrame *>(field_0x4->object.parent),
                             &TPjsEventActionData::s_basePosition, rwCOMBINEREPLACE);
        }
    }

    if (field_0x20.field_0x0 != 0) {
        stMtnRequestCurrentFrame(field_0x20.field_0x0, 0, to);
        fn_80415EA4(field_0x20.field_0x0);
        if (field_0x20.field_0x4 != 0) {
            field_0x20.field_0x4->fn_800159AC();
        }
    }
    if (field_0x20.field_0x0 == 0 && field_0xC.field_0x0 == 0) {
        RwFrameTranslate(static_cast<RwFrame *>(field_0x4->object.parent),
                         &TPjsEventActionData::s_basePosition, rwCOMBINEREPLACE);
    }
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x8 != 0 && field_0xB4[i].field_0x3C != 0) {
            stMtnRequestCurrentFrame(field_0xB4[i].field_0x3C, 0, to);
            fn_80415EA4(field_0xB4[i].field_0x3C);
            field_0xB4[i].field_0x40->fn_800159AC();
        }
    }
    field_0xE28 = false;
}

/* Stores in *world the index of the world whose tag (with '!' for '_') name contains: 6 when
 * fn_80172EB8 accepts the name, 4 when no tag matches (behaviour from its body). */
void fn_8016F9E0(s32 *world, const char *name) {
    if (fn_80172EB8(name)) {
        *world = 6;
        return;
    }
    for (int i = 0; i < 15; i++) {
        char tag[0x10];
        strcpy(tag, UnkManager_8003A840::Instance()->s_worldTable[i].tag);
        for (int j = 0; j < 8; j++) {
            if (tag[j] == '_') {
                tag[j] = '!';
            }
        }
        if (strstr(name, tag) != 0) {
            *world = i;
            return;
        }
    }
    *world = 4;
}

bool UnkActor_80170A9C::fn_8016F88C() {
    bool attached = false;
    field_0xE38 = true;
    if (field_0x4 != 0) {
        SetClumpWorld(UnkManager_8003A840::Instance()->GetWorld(field_0x0), field_0x4);
        attached = true;
        Singleton<UnkFrameEffectPool_803284B4,
                  CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
            ->AttachEffects(field_0x4);
    }
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x8 != 0) {
            SetClumpWorld(UnkManager_8003A840::Instance()->GetWorld(field_0x0),
                          field_0xB4[i].field_0x8);
            attached = true;
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->AttachEffects(field_0xB4[i].field_0x8);
        }
    }
    return attached;
}

bool UnkActor_80170A9C::fn_8016F7F4() {
    field_0xE38 = false;
    if (field_0x20.field_0xC != 0) {
        RpWorld *world = RpClumpGetWorld(field_0x20.field_0xC);
        if (world != 0) {
            RpWorldRemoveClump(world, field_0x20.field_0xC);
        }
    }
    /* Set again after each part is removed, so the result is always true. */
    bool removed = true;
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x8 != 0) {
            RpWorld *world = RpClumpGetWorld(field_0xB4[i].field_0x8);
            if (world != 0) {
                RpWorldRemoveClump(world, field_0xB4[i].field_0x8);
                removed = true;
            }
        }
    }
    return removed;
}

void UnkActor_80170A9C::fn_8016F7D0(UnkActor_80170A9C *target, u32 nodeId) {
    if (target != 0) {
        field_0xA4 = target;
        field_0xA8 = nodeId;
        field_0xAC = 0;
        field_0xB0 = true;
    }
}

bool UnkActor_80170A9C::fn_8016F73C(RwMatrix *matrix) {
    MotionTransform *transform = GetAttachTransform();
    if (transform != 0) {
        fn_80016390(matrix, &transform->matrix);
        return true;
    }
    return false;
}

/* RpClumpForAllAtomics callbacks over a clump's atomics: start the morph animation passed as data
 * (fn_8016F70C) or advance it by the frame time that data points to (fn_8016F6D8). */
RpAtomic *fn_8016F70C(RpAtomic *atomic, void *data) {
    RpDMorphAtomicSetAnimation(atomic, static_cast<RpDMorphAnimation *>(data));
    return atomic;
}

RpAtomic *fn_8016F6D8(RpAtomic *atomic, void *data) {
    RpDMorphAtomicAddTime(atomic, *static_cast<float *>(data));
    return atomic;
}

UnkFrameRef_8016F67C UnkActor_80170A9C::fn_8016F67C(int id) {
    UnkFrameRef_8016F67C result;
    memset(&result, 0, sizeof(result));
    if (field_0x4 != 0) {
        result.frame = fn_80038E84(static_cast<RwFrame *>(field_0x4->object.parent), id);
    }
    return result;
}

/* Matching workaround: stands in for a function that the linker removed. The literal 0.0f (USA
 * (GUPE8P) 0x805F4C10) is the first of this file's constants, ahead of fn_8016FAAC's 30.0f, but
 * only the constructor uses it. The compiler collects the constants while it generates the
 * functions, a file's last function first, so a function behind fn_8016FAAC used 0.0f before the
 * constructor did. The PS2 release (SLUS-21261) keeps an uncalled function of the actor here,
 * behind fn_8016F67C (0x2FC870: it draws the clump); that one has no 0.0f. What the removed
 * function did with the value is not known. Revisit if a build that keeps it turns up. */
void UnkDeadStripped_8016F67C(UnkActor_80170A9C *actor) {
    actor->field_0xE30 = 0.0f;
}
