/* SonicteamUSA::System::DebugDisp (class name from RTTI; see DebugDisp.h) and the functions
 * that create and queue the debug shapes. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
/* Matching workaround: nothing here uses ToRwV3d.h and FrameRotationAxes.h. They are included, in
 * this order, for the zero templates of the one (USA (GUPE8P) 0x805058E0) and the axes of the other
 * (0x805058FC), which the original has in .rodata. Revisit when the headers from which the original
 * has them are found. */
#include "Game/Debug/DebugDisp.h"
#include "Game/Debug/DebugDispBase.h"
#include "Game/Debug/DebugDispBox.h"
#include "Game/Debug/DebugDispCapsule.h"
#include "Game/Debug/DebugDispCylinder.h"
#include "Game/Debug/DebugDispLine.h"
#include "Game/Debug/DebugDispSphere.h"
#include "Game/System/TOneFile.h"
#include "Game/System/Render.h"
#include "Game/Common/TaskManager.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/Math/FrameRotationAxes.h"
#include <list>
#include <rw/rpworld.h>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::DebugDispBase;

typedef std::list<DebugDispBase *> DebugDispList;

/* The task name (the original string; the constructor reads it through this pointer). */
static const char *s_taskName = "DebugDispDeleteList";

const ColorARGB g_defaultDebugColor(0xC0, 0xFF, 0xFF, 0xFF);

/* The shape lists (names inferred). The functions that create a shape queue it in the opaque queue
 * when its colour's alpha is 0xFF and in the translucent queue otherwise. The first are drawn in
 * RenderLevel_Opeq, the others in RenderLevel_Trans; the sprite lists are drawn in
 * RenderLevel_Sprite. Each layer draws its drawn list, draws each queued shape and moves it to the
 * drawn list, then draws and deletes each shape of its once list; Update deletes the drawn lists.
 * No kept code adds to the sprite queue or to the three once lists (see UnkDeadStripped_802E0A34).
 * The lists outlive DebugDisp: its destructor neither empties them nor deletes their shapes. */
static DebugDispList s_opaqueQueue;
static DebugDispList s_translucentQueue;
static DebugDispList s_spriteQueue;
static DebugDispList s_opaqueDrawn;
static DebugDispList s_translucentDrawn;
static DebugDispList s_spriteDrawn;
static DebugDispList s_opaqueOnce;
static DebugDispList s_translucentOnce;
static DebugDispList s_spriteOnce;

/* The models (see DebugDispBase.h for the first four). Nothing kept draws the cone, and no
 * other file reads its pointer (name inferred). */
RpClump *g_debugSphereModel;
RpClump *g_debugCubeModel;
RpClump *g_debugCylinderModel;
RpClump *g_debugCapsuleModel;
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

static void DrawSprite() {
    DebugDispList::iterator it;

    for (it = s_spriteDrawn.begin(); it != s_spriteDrawn.end(); it++) {
        (*it)->Draw();
    }
    for (it = s_spriteQueue.begin(); it != s_spriteQueue.end();) {
        (*it)->Draw();
        it++;
        s_spriteDrawn.push_back(s_spriteQueue.front());
        s_spriteQueue.pop_front();
    }
    for (it = s_spriteOnce.begin(); it != s_spriteOnce.end();) {
        (*it)->Draw();
        delete *it;
        it++;
        s_spriteOnce.pop_front();
    }
}

namespace SonicteamUSA {
namespace System {

/* Neither RenderLevelManager's instance nor the created layers are checked for null. */
DebugDisp::DebugDisp() : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::System)) {
    m_name = s_taskName;
    LoadModels();
    m_opaqueLayer = CreateRenderWithFunction(
        RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq), this, DrawOpaque);
    m_translucentLayer = CreateRenderWithFunction(
        RenderLevelManager::Instance()->GetLevel(RenderLevel_Trans), this, DrawTranslucent);
    m_spriteLayer = CreateRenderWithFunction(
        RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite), this, DrawSprite);
}

DebugDisp::~DebugDisp() {
    if (g_debugSphereModel) {
        RpClumpDestroy(g_debugSphereModel);
        g_debugSphereModel = 0;
    }
    if (g_debugCubeModel) {
        RpClumpDestroy(g_debugCubeModel);
        g_debugCubeModel = 0;
    }
    if (g_debugCylinderModel) {
        RpClumpDestroy(g_debugCylinderModel);
        g_debugCylinderModel = 0;
    }
    if (g_debugCapsuleModel) {
        RpClumpDestroy(g_debugCapsuleModel);
        g_debugCapsuleModel = 0;
    }
    if (s_coneModel) {
        RpClumpDestroy(s_coneModel);
        s_coneModel = 0;
    }
    delete m_opaqueLayer;
    delete m_translucentLayer;
    delete m_spriteLayer;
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
    for (it = s_spriteDrawn.begin(); it != s_spriteDrawn.end();) {
        delete *it;
        it++;
        s_spriteDrawn.pop_front();
    }
}

/* The allocation is not checked: a failed allocation passes null to the loader functions. */
void DebugDisp::LoadModels() {
    TOneFile *file = new TOneFile("DebugModels.one", NULL);

    g_debugSphereModel = file->LoadClump("sphere_model.dff");
    g_debugCubeModel = file->LoadClump("cube_model.dff");
    g_debugCylinderModel = file->LoadClump("cylinder_model.dff");
    g_debugCapsuleModel = file->LoadClump("capsule_model.dff");
    s_coneModel = file->LoadClump("cone_model.dff");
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

void DrawDebugSphere(const Sphere &sphere, const ColorARGB &color) {
    DrawDebugSphere(sphere.center, sphere.radius, color);
}

void DrawDebugSphere(const Vector3 &center, float radius, const ColorARGB &color) {
    if (color.alpha == 0xFF) {
        s_opaqueQueue.push_front(new DebugDispSphere(center, radius, color));
    } else {
        s_translucentQueue.push_front(new DebugDispSphere(center, radius, color));
    }
}

void DrawDebugBox(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                  RotateOrder order) {
    DrawDebugBox(center, halfSize, rotation, g_defaultDebugColor, order);
}

void DrawDebugBox(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                  const ColorARGB &color, RotateOrder order) {
    if (color.alpha == 0xFF) {
        s_opaqueQueue.push_front(new DebugDispBox(center, halfSize, rotation, color, order));
    } else {
        s_translucentQueue.push_front(new DebugDispBox(center, halfSize, rotation, color, order));
    }
}

void DrawDebugCapsule(const Vector3 &center, float halfLength, float radius, const Angle3 &rotation,
                      RotateOrder order) {
    DrawDebugCapsule(center, halfLength, radius, rotation, g_defaultDebugColor, order);
}

void DrawDebugCapsule(const Vector3 &center, float halfLength, float radius, const Angle3 &rotation,
                      const ColorARGB &color, RotateOrder order) {
    if (color.alpha == 0xFF) {
        s_opaqueQueue.push_front(
            new DebugDispCapsule(center, halfLength, radius, rotation, color, order));
    } else {
        s_translucentQueue.push_front(
            new DebugDispCapsule(center, halfLength, radius, rotation, color, order));
    }
}

void DrawDebugCylinder(const Vector3 &center, float halfLength, float radius,
                       const Angle3 &rotation, RotateOrder order) {
    DrawDebugCylinder(center, halfLength, radius, rotation, g_defaultDebugColor, order);
}

void DrawDebugCylinder(const Vector3 &center, float halfLength, float radius,
                       const Angle3 &rotation, const ColorARGB &color, RotateOrder order) {
    if (color.alpha == 0xFF) {
        s_opaqueQueue.push_front(
            new DebugDispCylinder(center, halfLength, radius, rotation, color, order));
    } else {
        s_translucentQueue.push_front(
            new DebugDispCylinder(center, halfLength, radius, rotation, color, order));
    }
}

void DrawDebugLine(const Line &segment, const ColorARGB &color) {
    DrawDebugLine(segment, 0.0f, color);
}

void DrawDebugLine(const Line &segment, float width, const ColorARGB &color) {
    if (color.alpha == 0xFF) {
        s_opaqueQueue.push_front(new DebugDispLine(segment, width, color));
    } else {
        s_translucentQueue.push_front(new DebugDispLine(segment, width, color));
    }
}

/* Matching workaround: a function that the linker removed from the shipped binary, because nothing
 * calls it (name unknown). The E3 2005 prototype (G9SJ8P) keeps it at 0x800213B0, in front of its
 * copy of DrawDebugLine (0x80021488); it differs from that one in the lists only. The compiler
 * writes its copy of an inline function behind the first function that uses it. The copies of
 * push_front (USA (GUPE8P) 0x802E0A34 and 0x802E0A54) stand in front of DrawDebugLine, so the
 * function was probably still in the file. Revisit if its name is found. */
void UnkDeadStripped_802E0A34(const Line &segment, float width, const ColorARGB &color) {
    if (color.alpha == 0xFF) {
        s_opaqueOnce.push_front(new DebugDispLine(segment, width, color));
    } else {
        s_translucentOnce.push_front(new DebugDispLine(segment, width, color));
    }
}
