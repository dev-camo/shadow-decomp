/* SonicteamUSA::System::DebugDisp (class name from RTTI; see Game/DebugDisp.h) and the functions
 * that create and queue the debug shapes. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). The axes of
 * FrameRotationAxes.h are in the original .rodata (0x805058FC, USA (GUPE8P)), so the file
 * includes it although nothing here rotates a frame.
 * Not matching:
 * - in the original .rodata, 0x1C zero bytes (0x805058E0) come first and the string "Memory
 *   allocation failure" (0x805059E4) last. In no region does code read either: LoadModels uses the
 *   section start only as the base of its string offsets, and nothing addresses the string. The
 *   zero bytes are not reproduced, as in DebugDispCapsule.cpp (no kept code shows what they belong
 *   to). The string is the failure message of the allocator in <memory>; which function brought
 *   it here is unknown (probably a copy of the void-pointer list's insert, which <list> only
 *   declares; ElecSecurityCodeGenerator.cpp, which also uses the void-pointer list, has no copy of
 *   the string). So LoadModels' six string loads (0x802E0F60, USA) read offsets 0x1C lower than
 *   the original's, with the same registers and strings; they are the only differing words of the
 *   functions the original object has, and this .rodata is 0xE8 bytes against 0x120;
 * - in the original .text the two push_front copies (0x802E0A34 and 0x802E0A54) come first, before
 *   fn_802E0AA0, where this build places them after it. The compiler emits a template copy right
 *   after the last-defined function that uses it, so the original file probably defined a later
 *   function that queued a shape and that the linker removed (inferred). It is not reproduced:
 *   nothing shows its body. The executable links the original object.
 * In the rest of the compiled object:
 * - .text also has weak copies of the void-pointer list members that push_front, pop_front, front
 *   and the list destructor call (begin, end, push_back, front, erase and others); the original
 *   object calls the kept copies in other objects;
 * - .data and .sdata are 0x2C and 0x1C bytes against the original's 0x30 and 0x20 (the original's
 *   last four bytes of each are zero padding in all three regions);
 * - .sdata2 is 0x1C writable bytes against 0x10 read-only ones: the two doubles of <cmath>'s
 *   sqrtf come first, so "Task" and 0.0f are at 0x10 and 0x18 instead of 0 and 8;
 * - .sbss2 has 4 bytes that the original does not have.
 * Revisit when a kept reader of the zero bytes, the source of the string or the removed function
 * is found. */
#include "Game/DebugDisp.h"
#include "Game/DebugDispBase.h"
#include "Game/DebugDispBox.h"
#include "Game/DebugDispCapsule.h"
#include "Game/DebugDispCylinder.h"
#include "Game/DebugDispLine.h"
#include "Game/DebugDispSphere.h"
#include "Game/FrameRotationAxes.h"
#include "Game/UnkFile_8004CFB0.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkWorld_80021B08.h"
#include <list>
#include <rw/rpworld.h>

using SonicteamUSA::System::DebugDispBase;

typedef std::list<DebugDispBase *> DebugDispList;

/* The task name (the original string; the constructor reads it through this pointer). */
static const char *s_taskName = "DebugDispDeleteList";

UnkDebugColor_802E0E84 lbl_805F06D8(0xC0, 0xFF, 0xFF, 0xFF);

/* The shape lists (names inferred). The creators queue a shape in the opaque queue when its
 * colour's byte 0 is 0xFF and in the translucent queue otherwise; the layer at render level 2
 * draws the opaque shapes, the one at level 6 the translucent ones and the one at level 14 its
 * own. Each layer draws its drawn list, draws each queued shape and moves it to the drawn list,
 * then draws and deletes each shape of its once list; Update deletes the drawn lists. No kept
 * code adds to the level 14 queue or to the three once lists. The lists outlive DebugDisp: its
 * destructor neither empties them nor deletes their shapes. */
static DebugDispList s_opaqueQueue;
static DebugDispList s_translucentQueue;
static DebugDispList s_level14Queue;
static DebugDispList s_opaqueDrawn;
static DebugDispList s_translucentDrawn;
static DebugDispList s_level14Drawn;
static DebugDispList s_opaqueOnce;
static DebugDispList s_translucentOnce;
static DebugDispList s_level14Once;

/* The models: sphere, cube, cylinder, capsule and cone (see Game/DebugDispBase.h for the first
 * four). Nothing kept draws the cone, and no other file reads its pointer (name inferred). */
RpClump *lbl_805F06DC;
RpClump *lbl_805F06E0;
RpClump *lbl_805F06E4;
RpClump *lbl_805F06E8;
static RpClump *s_coneModel;

/* The draw callbacks of the three layers (names inferred). The second and third loops take the
 * front shape each time: the iterator starts at the front and moves past it before pop_front
 * frees its node. */
static void DrawOpaque() {
    DebugDispList::iterator it;

    for (it = s_opaqueDrawn.begin(); it != s_opaqueDrawn.end(); it++) {
        (*it)->Draw();
    }
    for (it = s_opaqueQueue.begin(); it != s_opaqueQueue.end();) {
        (*it)->Draw();
        it++;
        s_opaqueDrawn.push_back(s_opaqueQueue.front());
        s_opaqueQueue.pop_front();
    }
    for (it = s_opaqueOnce.begin(); it != s_opaqueOnce.end();) {
        (*it)->Draw();
        delete *it;
        it++;
        s_opaqueOnce.pop_front();
    }
}

static void DrawTranslucent() {
    DebugDispList::iterator it;

    for (it = s_translucentDrawn.begin(); it != s_translucentDrawn.end(); it++) {
        (*it)->Draw();
    }
    for (it = s_translucentQueue.begin(); it != s_translucentQueue.end();) {
        (*it)->Draw();
        it++;
        s_translucentDrawn.push_back(s_translucentQueue.front());
        s_translucentQueue.pop_front();
    }
    for (it = s_translucentOnce.begin(); it != s_translucentOnce.end();) {
        (*it)->Draw();
        delete *it;
        it++;
        s_translucentOnce.pop_front();
    }
}

static void DrawLevel14() {
    DebugDispList::iterator it;

    for (it = s_level14Drawn.begin(); it != s_level14Drawn.end(); it++) {
        (*it)->Draw();
    }
    for (it = s_level14Queue.begin(); it != s_level14Queue.end();) {
        (*it)->Draw();
        it++;
        s_level14Drawn.push_back(s_level14Queue.front());
        s_level14Queue.pop_front();
    }
    for (it = s_level14Once.begin(); it != s_level14Once.end();) {
        (*it)->Draw();
        delete *it;
        it++;
        s_level14Once.pop_front();
    }
}

namespace SonicteamUSA {
namespace System {

/* Neither fn_80046178's result nor the created layers are checked for null. */
DebugDisp::DebugDisp() : Task(fn_801EB304(fn_8001C4F8(), 0)) {
    m_name = s_taskName;
    LoadModels();
    m_opaqueLayer = fn_8004E2D4(fn_80046178()->m_levels[2], this, DrawOpaque);
    m_translucentLayer = fn_8004E2D4(fn_80046178()->m_levels[6], this, DrawTranslucent);
    m_level14Layer = fn_8004E2D4(fn_80046178()->m_levels[14], this, DrawLevel14);
}

DebugDisp::~DebugDisp() {
    if (lbl_805F06DC != 0) {
        fn_80457468(lbl_805F06DC);
        lbl_805F06DC = 0;
    }
    if (lbl_805F06E0 != 0) {
        fn_80457468(lbl_805F06E0);
        lbl_805F06E0 = 0;
    }
    if (lbl_805F06E4 != 0) {
        fn_80457468(lbl_805F06E4);
        lbl_805F06E4 = 0;
    }
    if (lbl_805F06E8 != 0) {
        fn_80457468(lbl_805F06E8);
        lbl_805F06E8 = 0;
    }
    if (s_coneModel != 0) {
        fn_80457468(s_coneModel);
        s_coneModel = 0;
    }
    delete m_opaqueLayer;
    delete m_translucentLayer;
    delete m_level14Layer;
}

/* As in the layers' callbacks, the iterator moves past the front shape before pop_front frees
 * its node. */
void DebugDisp::Update(float) {
    DebugDispList::iterator it;

    for (it = s_opaqueDrawn.begin(); it != s_opaqueDrawn.end();) {
        delete *it;
        it++;
        s_opaqueDrawn.pop_front();
    }
    for (it = s_translucentDrawn.begin(); it != s_translucentDrawn.end();) {
        delete *it;
        it++;
        s_translucentDrawn.pop_front();
    }
    for (it = s_level14Drawn.begin(); it != s_level14Drawn.end();) {
        delete *it;
        it++;
        s_level14Drawn.pop_front();
    }
}

/* The allocation is not checked: a failed allocation passes null to the loader functions. */
void DebugDisp::LoadModels() {
    UnkFile_8004CFB0 *file = new UnkFile_8004CFB0("DebugModels.one", NULL);
    int index;

    index = fn_8004C910(file, "sphere_model.dff");
    lbl_805F06DC = index != -1 ? fn_8004BB24(file, index, 0, 0) : 0;
    index = fn_8004C910(file, "cube_model.dff");
    lbl_805F06E0 = index != -1 ? fn_8004BB24(file, index, 0, 0) : 0;
    index = fn_8004C910(file, "cylinder_model.dff");
    lbl_805F06E4 = index != -1 ? fn_8004BB24(file, index, 0, 0) : 0;
    index = fn_8004C910(file, "capsule_model.dff");
    lbl_805F06E8 = index != -1 ? fn_8004BB24(file, index, 0, 0) : 0;
    index = fn_8004C910(file, "cone_model.dff");
    s_coneModel = index != -1 ? fn_8004BB24(file, index, 0, 0) : 0;
    delete file;
}

} // namespace System
} // namespace SonicteamUSA

/* The creators below do not check the allocation (a failed one queues a null pointer, whose Draw
 * call the layer then makes) and do not need a DebugDisp: without one the shapes stay queued
 * until a DebugDisp's layers draw them. */
using SonicteamUSA::System::DebugDispBox;
using SonicteamUSA::System::DebugDispCapsule;
using SonicteamUSA::System::DebugDispCylinder;
using SonicteamUSA::System::DebugDispLine;
using SonicteamUSA::System::DebugDispSphere;

void fn_802E0F3C(const UnkSphere_80021C04 *sphere, const UnkDebugColor_802E0E84 &color) {
    fn_802E0E84(&sphere->m_center, color, sphere->m_radius);
}

void fn_802E0E84(const Fn8040Vector3 *center, const UnkDebugColor_802E0E84 &color, float radius) {
    if (color.field_0x0 == 0xFF) {
        s_opaqueQueue.push_front(new DebugDispSphere(*center, color, radius));
    } else {
        s_translucentQueue.push_front(new DebugDispSphere(*center, color, radius));
    }
}

void fn_802E0E5C(const Fn8040Vector3 *center, const Fn8040Vector3 *halfSize,
                 const UnkRotation3 *rotation, int order) {
    fn_802E0D94(center, halfSize, rotation, lbl_805F06D8, order);
}

void fn_802E0D94(const Fn8040Vector3 *center, const Fn8040Vector3 *halfSize,
                 const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color, int order) {
    if (color.field_0x0 == 0xFF) {
        s_opaqueQueue.push_front(new DebugDispBox(center, halfSize, rotation, color, order));
    } else {
        s_translucentQueue.push_front(new DebugDispBox(center, halfSize, rotation, color, order));
    }
}

void fn_802E0D6C(const Fn8040Vector3 *position, const UnkRotation3 *rotation, int order,
                 float halfLength, float radius) {
    fn_802E0C88(position, rotation, lbl_805F06D8, order, halfLength, radius);
}

void fn_802E0C88(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                 const UnkDebugColor_802E0E84 &color, int order, float halfLength, float radius) {
    if (color.field_0x0 == 0xFF) {
        s_opaqueQueue.push_front(
            new DebugDispCapsule(position, rotation, color, order, halfLength, radius));
    } else {
        s_translucentQueue.push_front(
            new DebugDispCapsule(position, rotation, color, order, halfLength, radius));
    }
}

void fn_802E0C60(const Fn8040Vector3 &center, const UnkRotation3 &rotation, int order,
                 float halfLength, float radius) {
    fn_802E0B7C(&center, &rotation, lbl_805F06D8, order, halfLength, radius);
}

void fn_802E0B7C(const Fn8040Vector3 *center, const UnkRotation3 *rotation,
                 const UnkDebugColor_802E0E84 &color, int order, float halfLength, float radius) {
    if (color.field_0x0 == 0xFF) {
        s_opaqueQueue.push_front(
            new DebugDispCylinder(center, rotation, color, order, halfLength, radius));
    } else {
        s_translucentQueue.push_front(
            new DebugDispCylinder(center, rotation, color, order, halfLength, radius));
    }
}

void fn_802E0B58(const UnkSegment_80020A20 &segment, const UnkDebugColor_802E0E84 &color) {
    fn_802E0AA0(segment, color, 0.0f);
}

void fn_802E0AA0(const UnkSegment_80020A20 &segment, const UnkDebugColor_802E0E84 &color,
                 float width) {
    if (color.field_0x0 == 0xFF) {
        s_opaqueQueue.push_front(new DebugDispLine(segment, color, width));
    } else {
        s_translucentQueue.push_front(new DebugDispLine(segment, color, width));
    }
}
