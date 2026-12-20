/* GadgetModelInfo (class name from RTTI): the model of a gadget, with its parts, motions and
 * collision probes. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). Function names are placeholders unless
 * stated. */
#include "Game/GadgetModelInfo.h"
#include "Game/CharaColliBase.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_8003A840.h"
#include "Game/SetClumpWorld.h"
#include "Game/fn_80169350.h"
#include "Game/HandleUser.h"
#include "Game/UnkManager_80013BC4.h"
#include "Game/FrameRotationAxes.h"
#include "Game/UnkAtomicData_80037E0C.h"
#include "Game/UnkModelAtomicState.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/fn_804157E8_motion_control.h"
#include "rw/rpworld.h"
#include <cstring>

/* Flags that only fn_8015FA48 touches (clears, then sets bit 3); nothing in this file reads them
 * (purpose unknown, placeholder name). Not matching: the original's static initializer stores 0
 * itself (USA (GUPE8P) 0x80165764) where this calls UnkBitFlagWord's out-of-line default
 * constructor, as the class's other users in the original do. */
static UnkBitFlags_80014E04 lbl_805EF210;

/* The texture dictionary that a part's texture animation needs loaded. */
static const char *s_textureDictionary = "STG_GDT.TXD";

/* Indexed by the words at 0x8 and 0xC of a probe table entry: the word that the attach methods
 * store at 0x30 of the owner's character info, and the argument they pass to the probe factory.
 * The indices are not checked. */
static const int s_ownerWords[] = {0, 1, 2};
static const int s_probeArguments[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11};

/* The render manager entry of each part kind (the word at 0x34 of a part's entry). */
static const int s_partRenderEntries[] = {4, 5, 6, 7, 0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15};

/* The world of each part group (the word at 0x30 of a part's entry). */
static const int s_groupWorlds[] = {6, 4, 2, 5, 1, 9, 8, 4, 11, 11, 13, 14, 12, 0};

/* The three words a model part keeps in the game data of each of its atomics (placeholder name):
 * the render manager entry that the part's render callback selects (-1 for none), the part's
 * resource entry and its colour state. The plugin keeps three 32-bit words (fn_80037D80 copies
 * them, the stream callbacks save them); this view names them. Two of them are pointers, so the
 * view only fits targets with 32-bit pointers: a 64-bit port needs the plugin to keep these
 * members itself. */
struct UnkModelAtomicParams {
    UnkModelAtomicParams() : renderEntry(-1), entry(0), state(0) {}

    /* 0x0 */ int renderEntry;
    /* 0x4 */ const UnkCrashEntry_802086C0 *entry;
    /* 0x8 */ UnkModelAtomicState *state;
};
CHECK_SIZEOF(UnkModelAtomicParams, 0xC);

/* Sets the material's colour to the part's colour state (an RpMaterialCallBack; behaviour from
 * its body). The state keeps the alpha first. */
static RpMaterial *fn_801643C8(RpMaterial *material, void *data) {
    UnkModelAtomicState *state = static_cast<UnkModelAtomicState *>(data);
    if (state != 0) {
        RwRGBA color;
        color.red = state->color.field_0x1;
        color.green = state->color.field_0x2;
        color.blue = state->color.field_0x3;
        color.alpha = state->color.field_0x0;
        material->color = color;
    }
    return material;
}

/* Sets the material's alpha to the byte data points to (an RpMaterialCallBack; behaviour from its
 * body). */
static RpMaterial *fn_801643B4(RpMaterial *material, void *data) {
    u8 *alpha = static_cast<u8 *>(data);
    if (alpha != 0) {
        material->color.alpha = *alpha;
    }
    return material;
}

/* The render callback of a model part: selects the part's render manager entry and, by bits 0 to
 * 2 of the part's colour state, applies its colour or its alpha to the materials before calling
 * the atomic's own render callback (behaviour from its body). */
static RpAtomic *fn_801641EC(RpAtomic *atomic) {
    UnkModelAtomicParams *params = reinterpret_cast<UnkModelAtomicParams *>(fn_80037D5C(atomic));
    if (params != 0) {
        if (params->renderEntry != -1) {
            UnkRenderManagerSingleton_800289B0::Instance()->SelectEntry(params->renderEntry);
            UnkRenderManagerSingleton_800289B0::Instance()->ApplySelectedEntry();
        }
        UnkModelAtomicState *state = params->state;
        if (state != 0) {
            if (state->flags.Test(2)) {
                if (state->flags.Test(0)) {
                    if (atomic->geometry != 0) {
                        fn_804590E8(atomic->geometry, fn_801643C8, params->state);
                    }
                } else if (state->flags.Test(1)) {
                    u8 alpha = params->state->field_0xC[0];
                    if (atomic->geometry != 0) {
                        atomic->geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
                        fn_804590E8(atomic->geometry, fn_801643B4, &alpha);
                    }
                } else if (atomic->geometry != 0) {
                    atomic->geometry->flags &= ~rpGEOMETRYMODULATEMATERIALCOLOR;
                }
            } else if (state->flags.Test(0)) {
                if (atomic->geometry != 0) {
                    fn_804590E8(atomic->geometry, fn_801643C8, params->state);
                }
            }
        }
    }
    fn_80037D04(atomic)->renderCallBack(atomic);
    if (params != 0 && params->state != 0 && params->state->flags.Test(2) &&
        !params->state->flags.Test(0) && atomic->geometry != 0) {
        atomic->geometry->flags &= ~rpGEOMETRYMODULATEMATERIALCOLOR;
    }
    return atomic;
}

/* Copies the part's three words into the atomic's game data and puts the part's render callback
 * in front of the atomic's own, unless it is already there (an RpAtomicCallBack for
 * RpClumpForAllAtomics; behaviour from its body). */
static RpAtomic *fn_80164168(RpAtomic *atomic, void *data) {
    fn_80037D80(atomic, data, sizeof(UnkModelAtomicParams));
    UnkAtomicRenderLink_80037D04 link;
    //! @bug The link's data word is left unset and its stack word is copied as it is; fn_801641EC
    //! never reads it. Builds without SHADOW_MATCHING clear it.
#ifndef SHADOW_MATCHING
    link.data = 0;
#endif
    link.renderCallBack = atomic->renderCallBack;
    if (link.renderCallBack == fn_801641EC) {
        return atomic;
    }
    fn_80037D28(atomic, &link);
    RpAtomicSetRenderCallBack(atomic, fn_801641EC);
    return atomic;
}

/* Stores the part's colour state in the atomic's game data (an RpAtomicCallBack for
 * RpClumpForAllAtomics; behaviour from its body). */
static RpAtomic *fn_80164128(RpAtomic *atomic, void *data) {
    UnkModelAtomicParams *params = reinterpret_cast<UnkModelAtomicParams *>(fn_80037D5C(atomic));
    if (params != 0) {
        params->state = static_cast<UnkModelAtomicState *>(data);
    }
    return atomic;
}

/* Points the atomic's colour state at the atomic entry data and copies the entry's colour, then
 * sets bit 0 of the state's flags (an RpAtomicCallBack; behaviour from its body). */
static RpAtomic *fn_801640A4(RpAtomic *atomic, void *data) {
    const UnkModelAtomicEntry *entry = static_cast<const UnkModelAtomicEntry *>(data);
    UnkModelAtomicParams *params = reinterpret_cast<UnkModelAtomicParams *>(fn_80037D5C(atomic));
    if (params != 0 && params->state != 0) {
        if (entry != 0) {
            params->state->entry = entry;
            params->state->color = entry->color;
        }
        params->state->flags.Set(0);
    }
    return atomic;
}

/* Detaches the atomic's colour state (an RpAtomicCallBack; behaviour from its body). */
static RpAtomic *fn_80164064(RpAtomic *atomic, void *data) {
    UnkModelAtomicParams *params = reinterpret_cast<UnkModelAtomicParams *>(fn_80037D5C(atomic));
    if (params != 0) {
        params->state = 0;
    }
    return atomic;
}

/* Clears bit 0 of the part's colour state flags (an RpAtomicCallBack; behaviour from its body). */
static RpAtomic *fn_80164014(RpAtomic *atomic, void *data) {
    UnkModelAtomicParams *params = reinterpret_cast<UnkModelAtomicParams *>(fn_80037D5C(atomic));
    if (params != 0 && params->state != 0) {
        params->state->flags.Reset(0);
    }
    return atomic;
}

void GadgetModelInfo::fn_80163770(int worldIndex) {
    RpWorld *world = fn_800593D0(fn_8003A840(), worldIndex);
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        SetClumpWorld(world, (*it).field_0x0);
    }
}

/* Attaches each part whose entry has bit 0 of the word at 0x38 set to its parent: the frame with
 * the entry's parent frame id under the first part whose entry's name equals the entry's parent
 * name (behaviour from its body). */
void GadgetModelInfo::fn_80163660() {
    for (std::list<UnkModelPartData>::iterator child = field_0x4C.begin();
         child != field_0x4C.end(); child++) {
        if (child->field_0x10->field_0x38 & 1) {
            for (std::list<UnkModelPartData>::iterator parent = field_0x4C.begin();
                 parent != field_0x4C.end(); parent++) {
                if (strcmp(parent->field_0x10->name, child->field_0x10->parentName) == 0) {
                    RwFrame *frame =
                        fn_80038E84(parent->field_0x4, child->field_0x10->parentFrameId);
                    if (frame != 0) {
                        fn_80487348(frame, child->field_0x4);
                    }
                    break;
                }
            }
        }
    }
}

/* Puts the clump of each part in its world: the world the clump's own data selects when bit 1 of
 * the word at 0x38 of its entry is set, otherwise the world of the entry's group (behaviour from
 * its body). */
void GadgetModelInfo::fn_80163830() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        if (it->field_0x10->field_0x38 & 2) {
            int index = fn_80169350(fn_80169364(it->field_0x0));
            RpWorld *world = fn_800593D0(fn_8003A840(), index);
            SetClumpWorld(world, (*it).field_0x0);
        } else {
            int index = s_groupWorlds[it->field_0x10->field_0x30];
            RpWorld *world = fn_800593D0(fn_8003A840(), index);
            SetClumpWorld(world, (*it).field_0x0);
        }
    }
}

GadgetModelInfo::GadgetModelInfo(int group, int id) {
    field_0x70 = group;
    field_0x30 = static_cast<UnkResource_80012700 *>(
        UnkResourceManager_800122D4::Instance()->GetData(field_0x70, id));
    fn_80163D8C();
}

GadgetModelInfo::GadgetModelInfo(int group, const char *fileName) {
    field_0x70 = group;
    field_0x30 = static_cast<UnkResource_80012700 *>(
        UnkResourceManager_800122D4::Instance()->GetData(field_0x70, fileName));
    fn_80163D8C();
}

void GadgetModelInfo::fn_80163D8C() {
    field_0x28 = 0;
    field_0x2C = 0;
    field_0x34 = 0;
    field_0x38 = 0.0f;
    field_0x3C.Clear();
    field_0x40 = 0.0f;
    field_0x44 = 1.0f;
    field_0x48 = 0.15f;
    field_0x2C = field_0x30->m_crashEntryCount;
    field_0x4C.clear();
    field_0x58.clear();
    field_0x64.clear();
}

/* Detaches the clumps' callbacks, the motions and the probes, and releases the parts, before the
 * members are destroyed. */
GadgetModelInfo::~GadgetModelInfo() {
    fn_8016232C();
    fn_80161880();
    fn_801604FC();
    fn_80162804();
}

/* Removes each part's clump from the world it is in. */
void GadgetModelInfo::fn_801635D8() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        RpWorld *world = fn_8046256C(it->field_0x0);
        if (world != 0) {
            fn_804623EC(world, it->field_0x0);
        }
    }
}

/* Detaches each part attached to a parent (bit 0 of the word at 0x38 of its entry) from it. */
void GadgetModelInfo::fn_80163534() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        if ((it->field_0x10->field_0x38 & 1) && it->field_0x4->object.parent != 0) {
            fn_80487448(it->field_0x4);
        }
    }
}

void GadgetModelInfo::fn_801633DC(const Fn8040Matrix34 *matrix) {
    /* The columns of the row-major matrix become the RenderWare matrix's axes and position. */
    RwMatrix transform;
    transform.right.x = matrix->values[0][0];
    transform.right.y = matrix->values[1][0];
    transform.right.z = matrix->values[2][0];
    transform.up.x = matrix->values[0][1];
    transform.up.y = matrix->values[1][1];
    transform.up.z = matrix->values[2][1];
    transform.at.x = matrix->values[0][2];
    transform.at.y = matrix->values[1][2];
    transform.at.z = matrix->values[2][2];
    transform.pos.x = matrix->values[0][3];
    transform.pos.y = matrix->values[1][3];
    transform.pos.z = matrix->values[2][3];
    transform.pad3 = 0;
    transform.pad2 = 0;
    transform.pad1 = 0;
    transform.flags = 0;
    fn_8047EBA0(&transform);

    /* Places each part that is not attached to a parent and not held (bit 0 of its flags): its
     * base matrix, then the model matrix after it. */
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (!(it->field_0x10->field_0x38 & 1) && !(it->field_0x18 & 1)) {
            fn_804876E8(it->field_0x4, it->field_0x14, rwCOMBINEREPLACE);
            fn_804876E8(it->field_0x4, &transform, rwCOMBINEPOSTCONCAT);
        }
    }

    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        Fn8040Matrix34 motionMatrix;
        fn_80016414(&motionMatrix, &transform);
        fn_804172D8(it->field_0x4.get(), &motionMatrix);
    }
}

/* The update tests and calls its callbacks through these two functions, which the original keeps
 * out of line (USA (GUPE8P) 0x801633CC and 0x801633A0, only called from the update). The gadgets
 * assign the members with function1's own assignment, so the members are plain function1 objects
 * and these are file helpers rather than members of a callback class (names inferred). */
/* True when callback is empty. */
static inline bool isCallbackEmpty(const ColliDetectCallback &callback) {
    return callback.empty();
}

/* Calls callback with args when it is set. */
static inline void callCallback(const ColliDetectCallback &callback, ColliDetectArgs &args) {
    if (!callback.empty()) {
        callback(args);
    }
}

/* Not matching: this and the iterator of the probe loop get each other's saved registers (r30
 * and r31); the instructions are otherwise the same. */
void GadgetModelInfo::fn_80162FB0(float dt) {
    /* Reports the probes' contacts unless collisions are switched off (flags 0 and 1): the 0x10
     * callback when a probe starts touching, the 0x4 callback every frame it touches and the 0x1C
     * callback when it stops (bit 0 of the probe record's last word holds the touching state). */
    if (!field_0x3C.Test(0) && !field_0x3C.Test(1)) {
        ColliDetectArgs args;
        for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
             ++it) {
            SonicteamUSA::System::Collision::CollisionResultList *hits = &it->probe->hits;
            if (hits != 0 && hits->Size() > 0) {
                if (!(it->field_0x10 & 1)) {
                    if (!isCallbackEmpty(field_0x10)) {
                        args.m_hits = hits;
                        args.field_0x4 = this;
                        callCallback(field_0x10, args);
                    }
                    it->field_0x10 |= 1;
                }
                if (!isCallbackEmpty(m_collisionCallback)) {
                    args.m_hits = hits;
                    args.field_0x4 = this;
                    callCallback(m_collisionCallback, args);
                }
            } else if (it->field_0x10 & 1) {
                if (!isCallbackEmpty(field_0x1C)) {
                    args.m_hits = 0;
                    args.field_0x4 = this;
                    callCallback(field_0x1C, args);
                }
                it->field_0x10 &= ~1;
            }
        }
    }

    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (!(it->field_0x1C & 1)) {
            if (!(it->field_0x1C & 2)) {
                fn_80415EA4(it->field_0x4.get());
            }
            it->field_0xC->fn_800159AC();
        }
    }
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x10->field_0x38 & 1) {
            fn_8048722C(it->field_0x4);
        }
    }

    if (field_0x3C.Test(0)) {
        if (field_0x38 > 0.0f) {
            field_0x38 -= dt;
        } else {
            field_0x3C.Reset(0);
        }
    }

    if (field_0x3C.Test(5)) {
        if (field_0x3C.Test(2)) {
            fn_8016271C();
        } else {
            fn_80162790();
        }
    } else if (field_0x3C.Test(4)) {
        field_0x40 -= dt;
        if (field_0x40 <= 0.0f) {
            field_0x40 = 0.0f;
            fn_80162644();
        } else if (field_0x3C.Test(2)) {
            fn_8016271C();
        } else {
            fn_80162790();
        }
    }

    /* Fades the model in (flag 9) or out (flag 8) by 0.98 of the step at 0x48 per frame. */
    if (field_0x3C.Test(7)) {
        if (field_0x3C.Test(9)) {
            field_0x44 += 0.98f * field_0x48;
            if (field_0x44 < 1.0f) {
                fn_8015FDD8(this, field_0x44);
            } else {
                field_0x44 = 1.0f;
                fn_8015FD10(this);
                field_0x3C.Reset(7);
                field_0x3C.Reset(9);
            }
        } else if (field_0x3C.Test(8)) {
            field_0x44 -= 0.98f * field_0x48;
            if (field_0x44 < 0.0f) {
                field_0x44 = 0.0f;
                fn_8015FDD8(this, field_0x44);
                field_0x3C.Reset(7);
                field_0x3C.Reset(8);
                field_0x3C.Set(10);
            } else {
                fn_8015FDD8(this, field_0x44);
            }
        }
    }
}

void GadgetModelInfo::fn_80162EF4() {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (!(it->field_0x1C & 2)) {
            fn_80415EA4(it->field_0x4.get());
            it->field_0xC->fn_800159AC();
        }
    }
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x10->field_0x38 & 1) {
            fn_8048722C(it->field_0x4);
        }
    }
}

bool GadgetModelInfo::fn_80162EA8(int arg0) {
    UnkResource_80012700 *resource = field_0x30;
    if (resource != 0) {
        for (int i = 0; i < resource->m_entryCount; i++) {
            if (arg0 == resource->m_entries[i].field_0x8) {
                return true;
            }
        }
    }
    return false;
}

UnkModelPartData::UnkModelPartData()
    : field_0x0(0), field_0x4(0), field_0x8(0), field_0x10(0), field_0x14(0), field_0x18(0),
      field_0x1C(0), field_0x20(0) {}

UnkModelPartData::~UnkModelPartData() {}

bool GadgetModelInfo::fn_80162AD0(int index, bool arg1) {
    if (index > field_0x30->m_entryCount - 1) {
        return false;
    }
    field_0x28 = index;
    field_0x34 = &field_0x30->m_entries[field_0x28];

    UnkModelPartData part;
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    for (int i = 0; i < field_0x34->partCount; i++) {
        part.field_0x10 = &field_0x30->m_crashEntries[field_0x34->parts[i].index];
        part.field_0x0 =
            static_cast<RpClump *>(resources->GetData(field_0x70, part.field_0x10->fileName));
        if (part.field_0x10->registryName != 0) {
            part.field_0x8 = part.field_0x10->registryName;
            fn_8010A458()->fn_801EB660(std::string(part.field_0x10->registryName), part.field_0x0);
        } else {
            part.field_0x8 = 0;
        }
        part.field_0xC = UnkHandle_80039ED4();
        RwTexDictionary *textures;
        if (part.field_0x10->motionName != 0 &&
            (textures = static_cast<RwTexDictionary *>(
                 resources->GetData(field_0x70, s_textureDictionary))) != 0) {
            fn_8048D0C4(textures);
            UnkManagerNode_80013BC4 *node = static_cast<UnkManagerNode_80013BC4 *>(
                resources->GetData(field_0x70, part.field_0x10->motionName));
            part.field_0xC = fn_8004F9E8(UnkManagerSingleton_80013BC4::Instance(), part.field_0x0,
                                         node, part.field_0x10->motionName, true, 0);
        }
        part.field_0x0 = fn_80457090(part.field_0x0);
        part.field_0x4 = static_cast<RwFrame *>(part.field_0x0->object.parent);
        part.field_0x18 = 0;
        part.field_0x14 = new RwMatrix;
        UnkModelAtomicState *state = new UnkModelAtomicState;
        part.field_0x1C = state;
        if (arg1) {
            state->flags.Set(2);
        }
        fn_80169448(part.field_0x0);

        UnkModelAtomicParams params;
        params.entry = part.field_0x10;
        params.renderEntry = s_partRenderEntries[part.field_0x10->kind];
        fn_80456C54(part.field_0x0, fn_80164168, &params);
        fn_80456C54(part.field_0x0, fn_80164128, state);

        fn_8047EFC8(part.field_0x14, &s_zAxis, part.field_0x10->angleZ, rwCOMBINEREPLACE);
        fn_8047EFC8(part.field_0x14, &s_xAxis, part.field_0x10->angleX, rwCOMBINEPOSTCONCAT);
        fn_8047EFC8(part.field_0x14, &s_yAxis, part.field_0x10->angleY, rwCOMBINEPOSTCONCAT);
        fn_8047F59C(part.field_0x14, &part.field_0x10->field_0x18, rwCOMBINEPOSTCONCAT);
        field_0x4C.push_back(part);
    }
    fn_80163830();
    fn_80163660();
    return true;
}

bool GadgetModelInfo::fn_80162A68(int arg0, bool arg1) {
    for (int i = 0; i < field_0x30->m_entryCount; i++) {
        if (arg0 == field_0x30->m_entries[i].field_0x8) {
            return fn_80162AD0(i, arg1);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_801629D8(const char *name, bool arg1) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->m_entryCount; i++) {
        if (strcmp(field_0x30->m_entries[i].name, name) == 0) {
            return fn_80162AD0(i, arg1);
        }
    }
    return false;
}

void UnkModelPartData::fn_80162944() {
    if (field_0x20 != 0) {
        delete field_0x20;
        field_0x20 = 0;
    }
    if (field_0x14 != 0) {
        delete field_0x14;
        field_0x14 = 0;
    }
    if (field_0x1C != 0) {
        delete field_0x1C;
        field_0x1C = 0;
    }
    field_0x0 = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xC.Reset();
    field_0x10 = 0;
    field_0x18 = 0;
}

/* Releases the model's parts and their registry references (behaviour inferred). */
void GadgetModelInfo::fn_80162804() {
    fn_80163534();
    fn_801635D8();
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        UnkModelPartData &part = *it;
        if (part.field_0x8 != 0) {
            fn_8010A458()->fn_801EB550(std::string(part.field_0x8));
        }
        if (part.field_0x0 != 0) {
            fn_80456C54(part.field_0x0, fn_80164064, 0);
            RpWorld *world = fn_8046256C(part.field_0x0);
            if (world != 0) {
                fn_804623EC(world, part.field_0x0);
            }
            fn_80457468(part.field_0x0);
        }
        part.fn_80162944();
    }
    field_0x4C.clear();
    field_0x3C.Reset(2);
}

void GadgetModelInfo::fn_80162790() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x0 != 0) {
            fn_80038FC0(it->field_0x0);
        }
    }
    field_0x3C.Set(2);
}

void GadgetModelInfo::fn_8016271C() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x0 != 0) {
            fn_80038F94(it->field_0x0);
        }
    }
    field_0x3C.Reset(2);
}

bool GadgetModelInfo::fn_801626F4() {
    return field_0x3C.Test(2);
}

void GadgetModelInfo::fn_8016268C(float arg0) {
    if (arg0 < 0.0f) {
        field_0x40 = 0.0f;
        field_0x3C.Set(5);
    } else {
        field_0x40 = arg0;
        field_0x3C.Set(4);
    }
}

/* Ends the timed state of flags 4 and 5 (behaviour from its body). */
void GadgetModelInfo::fn_80162644() {
    field_0x3C.Reset(5);
    field_0x3C.Reset(4);
    fn_8016271C();
}

int GadgetModelInfo::fn_801625D8(int arg0, bool arg1) {
    if (arg0 < 0) {
        arg0 = field_0x2C - 1;
    } else if (arg0 > field_0x2C - 1) {
        arg0 = 0;
    }
    fn_80162804();
    fn_80162AD0(arg0, arg1);
    return arg0;
}

bool GadgetModelInfo::fn_8016248C(int index) {
    const UnkModelAtomicEntry *entry = &field_0x30->m_atomicEntries[index];
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (strcmp(entry->name, it->field_0x10->name) == 0) {
            if (entry->field_0x8 == 0) {
                /* The entry's colour bytes (alpha first) as fractions of 255. */
                RwRGBAReal color;
                color.alpha = entry->color.field_0x0 / 255.0f;
                color.red = entry->color.field_0x1 / 255.0f;
                color.green = entry->color.field_0x2 / 255.0f;
                color.blue = entry->color.field_0x3 / 255.0f;
                fn_80039114(it->field_0x0, &color);
                return true;
            }
            if (entry->field_0x8 == 1) {
                fn_800390E8(it->field_0x0);
                fn_80456C54(it->field_0x0, fn_801640A4, const_cast<UnkModelAtomicEntry *>(entry));
                return true;
            }
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80162424(int arg0) {
    for (int i = 0; i < field_0x30->m_atomicEntryCount; i++) {
        if (arg0 == field_0x30->m_atomicEntries[i].id) {
            return fn_8016248C(i);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_8016239C(const char *name) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->m_atomicEntryCount; i++) {
        if (strcmp(field_0x30->m_atomicEntries[i].field_0x0, name) == 0) {
            return fn_8016248C(i);
        }
    }
    return false;
}

void GadgetModelInfo::fn_8016232C() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        fn_80456C54(it->field_0x0, fn_80164014, 0);
    }
}

UnkModelAtomicState *GadgetModelInfo::fn_80162298(int arg0) {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        UnkModelAtomicState *state = it->field_0x1C;
        bool found = state->entry != 0 ? state->entry->id == arg0 : false;
        if (found) {
            return state;
        }
    }
    return 0;
}

UnkModelAtomicState *GadgetModelInfo::fn_801621F0(const char *name) {
    if (name == 0) {
        return 0;
    }
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        UnkModelAtomicState *state = it->field_0x1C;
        bool found = state->entry != 0 ? strcmp(state->entry->field_0x0, name) == 0 : false;
        if (found) {
            return it->field_0x1C;
        }
    }
    return 0;
}

bool GadgetModelInfo::fn_80162084(int index, boost::weak_ptr<CharInfo> info) {
    if (field_0x30->m_probeCount <= 0) {
        return false;
    }
    if (index < 0 || index >= field_0x30->m_probeCount) {
        return false;
    }

    const UnkModelProbeResource *entry = &field_0x30->m_probes[index];
    void *collision = UnkResourceManager_800122D4::Instance()->GetData(field_0x70, entry->fileName);
    if (collision != 0) {
        UnkModelProbeData probe;
        probe.name = entry->name;
        probe.probe = fn_800C81F4(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(info),
                                  collision, s_probeArguments[entry->field_0xC], 0);
        probe.resource = entry;
        field_0x64.push_back(probe);

        boost::shared_ptr<CharInfo> owner = info.lock();
        if (owner.get() != 0) {
            owner->field_0x30 = s_ownerWords[entry->field_0x8];
        }
        return true;
    }
    return false;
}

bool GadgetModelInfo::fn_80161FC8(int arg0, const boost::weak_ptr<CharInfo> &info) {
    if (info.expired()) {
        return false;
    }
    for (int i = 0; i < field_0x30->m_probeCount; i++) {
        if (arg0 == field_0x30->m_probes[i].id) {
            return fn_80162084(i, info);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80161F08(const char *nodeName, const boost::weak_ptr<CharInfo> &info) {
    if (nodeName == 0 || info.expired()) {
        return false;
    }
    for (int i = 0; i < field_0x30->m_probeCount; i++) {
        if (strcmp(field_0x30->m_probes[i].name, nodeName) == 0) {
            return fn_80162084(i, info);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80161CDC(int index, boost::weak_ptr<CharInfo> info,
                                  _stMtnPlayWork *motion) {
    const UnkModelProbeResource *entry = &field_0x30->m_probes[index];
    void *collision = UnkResourceManager_800122D4::Instance()->GetData(field_0x70, entry->fileName);
    if (collision != 0) {
        UnkModelProbeData probe;
        probe.name = entry->name;
        probe.probe = fn_800C7F7C(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(info),
                                  collision, motion, s_probeArguments[entry->field_0xC], 0);
        probe.resource = entry;
        field_0x64.push_back(probe);

        boost::shared_ptr<CharInfo> owner = info.lock();
        if (owner.get() != 0) {
            owner->field_0x30 = s_ownerWords[entry->field_0x8];
        }
        return true;
    }
    return false;
}

bool GadgetModelInfo::fn_80161BD8(int arg0, const boost::weak_ptr<CharInfo> &info, int arg2) {
    _stMtnPlayWork *motion = 0;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg2 == it->field_0x18->field_0x18) {
            motion = it->field_0x4.get();
        }
    }
    if (motion == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->m_probeCount; i++) {
        if (arg0 == field_0x30->m_probes[i].id) {
            return fn_80161CDC(i, info, motion);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80161AB8(const char *name, const boost::weak_ptr<CharInfo> &info,
                                  const char *motionName) {
    if (name == 0 || motionName == 0) {
        return false;
    }
    _stMtnPlayWork *motion = 0;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x18->name, motionName) == 0) {
            motion = it->field_0x4.get();
        }
    }
    if (motion == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->m_probeCount; i++) {
        if (strcmp(field_0x30->m_probes[i].name, name) == 0) {
            return fn_80161CDC(i, info, motion);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80161A24(int arg0) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->fn_8016193C();
            field_0x64.erase(it);
            return true;
        }
    }
    return false;
}

/* Not matching: this source keeps the record's address (node + 8) in a saved register across the
 * strcmp call, where the original recomputes it for the release call. */
bool GadgetModelInfo::fn_8016198C(const char *name) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->fn_8016193C();
            field_0x64.erase(it);
            return true;
        }
    }
    return false;
}

void UnkModelProbeData::fn_8016193C() {
    if (probe.get() != 0) {
        fn_800C78B0(WorldSingleton::Instance(), &probe);
    }
    name = 0;
    field_0x10 = 0;
    resource = 0;
}

/* Hands every probe back to the world and empties the probe list. */
void GadgetModelInfo::fn_80161880() {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        it->fn_8016193C();
    }
    field_0x64.clear();
}

void GadgetModelInfo::fn_801617D0(int arg0, int arg1, float arg2, float arg3, float arg4) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->SetSize(arg2, arg1, arg3, arg4);
        }
    }
}

void GadgetModelInfo::fn_80161740(int arg0, const Fn8040Vector3 *vector, int selector) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->UnkSlot17(vector, selector);
        }
    }
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
GadgetModelInfo::fn_80161614(int arg0) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            probe = it->probe;
            return probe;
        }
    }
    return probe;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
GadgetModelInfo::fn_80161518(const char *name) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            probe = it->probe;
            return probe;
        }
    }
    return probe;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
GadgetModelInfo::fn_80161428(int arg0) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            attack = fn_800C4374(WorldSingleton::Instance(), it->probe);
            return attack;
        }
    }
    return attack;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
GadgetModelInfo::fn_80161334(const char *name) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            attack = fn_800C4374(WorldSingleton::Instance(), it->probe);
            return attack;
        }
    }
    return attack;
}

void GadgetModelInfo::fn_80161308(float arg0) {
    field_0x38 = arg0;
    field_0x3C.Set(0);
}

void GadgetModelInfo::fn_801612E0() {
    field_0x3C.Set(1);
}

void GadgetModelInfo::fn_801612B8() {
    field_0x3C.Reset(1);
}

void GadgetModelInfo::fn_80161230(int arg0, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->UnkSlot2(arg1);
        }
    }
}

void GadgetModelInfo::fn_801611A4(const char *name, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->probe->UnkSlot2(arg1);
        }
    }
}

void GadgetModelInfo::fn_8016111C(int arg0, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->UnkSlot1(arg1);
        }
    }
}

void GadgetModelInfo::fn_80161090(const char *name, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->probe->UnkSlot1(arg1);
        }
    }
}

void GadgetModelInfo::fn_8016108C() {}

UnkModelMotionData::UnkModelMotionData()
    : field_0x0(0), field_0xC(0), field_0x10(0), field_0x14(0), field_0x18(0), field_0x1C(0) {}

UnkModelMotionData::~UnkModelMotionData() {}

bool GadgetModelInfo::fn_80160C90(int index) {
    const UnkModelMotionResource *resource = &field_0x30->m_motions[index];
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (strcmp(resource->partName, it->field_0x10->name) == 0) {
            /* One motion per part: bit 0 of the part's flags marks a part that has one. */
            if (it->field_0x18 & 1) {
                return false;
            }

            unsigned int id = fn_804106C0(resource->field_0xC);
            const char *extension = strchr(resource->fileName, '.');
            bool isMotionPack;
            if (extension != 0 && strncmp(extension, ".MTP", 4) == 0) {
                isMotionPack = true;
            } else {
                isMotionPack = false;
            }
            unsigned int motionId;
            if (isMotionPack) {
                motionId = UnkResourceManager_800122D4::Instance()->GetMotionId(field_0x70,
                                                                                resource->fileName);
            } else {
                motionId = fn_80412738(resource->field_0x14);
            }

            _stMtnPlayWork *control = fn_8041B908(id, 1);
            Unk80015A7C *counter = new Unk80015A7C(it->field_0x0, control);

            UnkModelMotionData motion;
            motion.field_0x0 = resource->name;
            motion.field_0x4 = boost::shared_ptr<_stMtnPlayWork>(control, fn_8041B884);
            motion.field_0x10 = id;
            motion.field_0x14 = motionId;
            motion.field_0xC = counter;
            motion.field_0x18 = resource;
            field_0x58.push_back(motion);
            it->field_0x18 |= 1;
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80160C28(int arg0) {
    for (int i = 0; i < field_0x30->m_motionCount; i++) {
        if (arg0 == field_0x30->m_motions[i].field_0x18) {
            return fn_80160C90(i);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80160BA0(const char *name) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->m_motionCount; i++) {
        if (strcmp(field_0x30->m_motions[i].name, name) == 0) {
            return fn_80160C90(i);
        }
    }
    return false;
}

/* Requests a model motion selected by the resource entry's identifier (behaviour inferred). */
bool GadgetModelInfo::fn_80160B18(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (arg0 == entry.field_0x18->field_0x18) {
            fn_80417568(entry.field_0x4.get(), static_cast<u16>(entry.field_0x14));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80160A84(int arg0, int arg1) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (arg0 == entry.field_0x18->field_0x18) {
            fn_80417568(entry.field_0x4.get(), static_cast<u16>(arg1 + entry.field_0x14 - 1));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_801609F8(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (strcmp(entry.field_0x0, name) == 0) {
            fn_80417568(entry.field_0x4.get(), static_cast<u16>(entry.field_0x14));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80160960(const char *name, int arg1) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (strcmp(entry.field_0x0, name) == 0) {
            fn_80417568(entry.field_0x4.get(), static_cast<u16>(arg1 + entry.field_0x14 - 1));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_801608AC(int arg0, int arg1) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (arg0 == entry.field_0x18->field_0x18) {
            u16 motion = arg1 + entry.field_0x14 - 1;
            fn_80417568(entry.field_0x4.get(), motion);
            MotionRange range;
            fn_804125F4(&range, motion);
            stMtnRequestCurrentFrame(entry.field_0x4.get(), 0, range.endFrame);
            return true;
        }
    }
    return false;
}

void GadgetModelInfo::fn_8016082C(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->field_0x18) {
            stMtnControlWorkFlag(it->field_0x4.get(), 0, 1, 0);
        }
    }
}

void GadgetModelInfo::fn_801607A8(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            stMtnControlWorkFlag(it->field_0x4.get(), 0, 1, 0);
        }
    }
}

/* Clears a motion record and deletes its frame counter (name inferred). Matching workaround: the
 * original calls the list iterator's operator* out of line here, which happens when the record is
 * passed through an inline function; written inline in the loop, the dereference is inlined.
 * fn_80160670 shows the same out-of-line call. Revisit if an out-of-line copy of this helper or a
 * member with this body turns up. */
static inline void releaseMotion(UnkModelMotionData &motion) {
    motion.field_0x0 = 0;
    if (motion.field_0xC != 0) {
        delete motion.field_0xC;
        motion.field_0xC = 0;
    }
    motion.field_0x10 = 0;
    motion.field_0x14 = 0;
    motion.field_0x18 = 0;
    motion.field_0x1C = 0;
}

/* Destroys the motion with id arg0 as fn_801604FC does for every motion, and removes it from the
 * motion list. */
void GadgetModelInfo::fn_80160670(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->field_0x18) {
            for (std::list<UnkModelPartData>::iterator part = field_0x4C.begin();
                 part != field_0x4C.end(); ++part) {
                if (strcmp(it->field_0x18->partName, part->field_0x10->name) == 0) {
                    part->field_0x18 &= ~1;
                    break;
                }
            }
            releaseMotion(*it);
            field_0x58.erase(it);
            return;
        }
    }
}

/* Destroys every motion: clears bit 0 of the flags of the part the motion plays on, releases the
 * motion record and empties the motion list. */
void GadgetModelInfo::fn_801604FC() {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        for (std::list<UnkModelPartData>::iterator part = field_0x4C.begin();
             part != field_0x4C.end(); ++part) {
            if (strcmp(it->field_0x18->partName, part->field_0x10->name) == 0) {
                part->field_0x18 &= ~1;
                break;
            }
        }
        releaseMotion(*it);
    }
    field_0x58.clear();
}

void GadgetModelInfo::fn_80160480(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->field_0x18) {
            it->field_0x1C |= 1;
            return;
        }
    }
}

void GadgetModelInfo::fn_80160400(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            it->field_0x1C |= 1;
            return;
        }
    }
}

void GadgetModelInfo::fn_80160384(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->field_0x18) {
            it->field_0x1C &= ~1;
            return;
        }
    }
}

boost::weak_ptr<_stMtnPlayWork> GadgetModelInfo::fn_801602B4(int arg0) {
    boost::weak_ptr<_stMtnPlayWork> control;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->field_0x18) {
            control = boost::weak_ptr<_stMtnPlayWork>(it->field_0x4);
            return control;
        }
    }
    return control;
}

boost::weak_ptr<_stMtnPlayWork> GadgetModelInfo::fn_801601A0(const char *name) {
    boost::weak_ptr<_stMtnPlayWork> control;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            control = boost::weak_ptr<_stMtnPlayWork>(it->field_0x4);
            return control;
        }
    }
    return control;
}

s32 GadgetModelInfo::fn_80160124(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            return it->field_0x14;
        }
    }
    return 0;
}

bool GadgetModelInfo::fn_80160040(int arg0) {
    boost::weak_ptr<_stMtnPlayWork> control = fn_801602B4(arg0);
    if (!control.expired()) {
        boost::shared_ptr<_stMtnPlayWork> locked = control.lock();
        if (locked.get() != 0) {
            return stMtnControlWorkFlag(locked.get(), 0, 3, 1) != 0;
        }
    }
    return false;
}

void GadgetModelInfo::fn_8015FF60() {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        stMtnControlWorkFlag(it->field_0x4.get(), 0, 11, 0);
    }
}

void GadgetModelInfo::fn_8015FC94(float arg0) {
    field_0x3C.Set(7);
    field_0x3C.Set(8);
    field_0x3C.Reset(10);
    if (arg0 > 0.0f) {
        field_0x48 = arg0;
    } else {
        field_0x48 = 0.15f;
    }
}

void GadgetModelInfo::fn_8015FC20(float arg0) {
    field_0x3C.Set(7);
    field_0x3C.Set(9);
    field_0x44 = 0.0f;
    if (arg0 > 0.0f) {
        field_0x48 = arg0;
    } else {
        field_0x48 = 0.15f;
    }
}

bool GadgetModelInfo::fn_8015FBF8() {
    return field_0x3C.Test(10);
}

void GadgetModelInfo::fn_8015FA78(UnkModelPart_8015FA78 *(*callback)(UnkModelPart_8015FA78 *part,
                                                                     void *userData),
                                  void *userData) {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        UnkModelPart_8015FA78 part;
        part.clump = it->field_0x0;
        part.name = it->field_0x10->name;
        part.field_0x8 = it->field_0x10->id;
        if (callback(&part, userData) == 0) {
            break;
        }
    }
}

UnkCrashEntry_802086C0 *GadgetModelInfo::fn_8015F7BC(int arg0) {
    UnkResource_80012700 *resource = field_0x30;
    if (resource != 0) {
        for (int i = 0; i < resource->m_crashEntryCount; i++) {
            if (arg0 == resource->m_crashEntries[i].id) {
                return &resource->m_crashEntries[i];
            }
        }
    }
    return 0;
}

void fn_8015FA48(void) {
    lbl_805EF210.Clear();
    lbl_805EF210.Set(3);
}

boost::shared_ptr<GadgetModelInfo> fn_8015F9D8(int arg0, int id) {
    boost::shared_ptr<GadgetModelInfo> model(new GadgetModelInfo(arg0, id));
    return model;
}

boost::shared_ptr<GadgetModelInfo> fn_8015F800(int arg0, const char *fileName) {
    boost::shared_ptr<GadgetModelInfo> model(new GadgetModelInfo(arg0, fileName));
    return model;
}

int fn_8015FF44(GadgetModelInfo *model) {
    if (model->field_0x30 != 0) {
        return model->field_0x30->m_entryCount;
    }
    return 0;
}

/* Not matching (this and fn_8015FD10): the original calls the part iterator's operator* out of
 * line for the colour state access and keeps the iterator on the stack, where this source inlines
 * it; the same out-of-line call appears where a dereferenced part is passed to an inline function
 * (fn_80163830, fn_801604FC), but no such function is known here. */
/* Starts or updates a fade (flag 6): on the first call the parts leave their worlds and move into
 * world 10, then every part with a colour state gets bit 1 of its flags and the alpha
 * 255 * fraction (truncated as an int, then stored in the alpha byte). */
void fn_8015FDD8(GadgetModelInfo *model, float fraction) {
    if (!model->field_0x3C.Test(6)) {
        model->fn_801635D8();
        model->fn_80163770(10);
        int alpha = 255.0f * fraction;
        for (std::list<UnkModelPartData>::iterator it = model->field_0x4C.begin();
             it != model->field_0x4C.end(); ++it) {
            if (it->field_0x1C != 0) {
                (*it).field_0x1C->field_0xC[0] = alpha;
                (*it).field_0x1C->flags.Set(1);
            }
        }
        model->field_0x3C.Set(6);
    } else {
        int alpha = 255.0f * fraction;
        for (std::list<UnkModelPartData>::iterator it = model->field_0x4C.begin();
             it != model->field_0x4C.end(); ++it) {
            if (it->field_0x1C != 0) {
                (*it).field_0x1C->field_0xC[0] = alpha;
            }
        }
    }
}

/* Ends a fade: clears bit 1 of every colour state's flags, puts the parts back into their own
 * worlds and clears flag 6. */
void fn_8015FD10(GadgetModelInfo *model) {
    if (model->field_0x3C.Test(6)) {
        for (std::list<UnkModelPartData>::iterator it = model->field_0x4C.begin();
             it != model->field_0x4C.end(); ++it) {
            if (it->field_0x1C != 0) {
                (*it).field_0x1C->flags.Reset(1);
            }
        }
        model->fn_801635D8();
        model->fn_80163830();
        model->field_0x3C.Reset(6);
    }
}

const char *fn_801626D8(GadgetModelInfo *model) {
    if (model->field_0x34 != 0) {
        return model->field_0x34->name;
    }
    return 0;
}

void *fn_801616CC(GadgetModelInfo *model, int id) {
    for (int i = 0; i < model->field_0x30->m_probeCount; i++) {
        const UnkModelProbeResource *entry = &model->field_0x30->m_probes[i];
        if (id == entry->id) {
            return UnkResourceManager_800122D4::Instance()->GetData(model->field_0x70,
                                                                    entry->fileName);
        }
    }
    return 0;
}
