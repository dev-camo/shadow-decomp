#ifndef GAME_CSD_CSDPLATFORM_H
#define GAME_CSD_CSDPLATFORM_H

#include <cstdint>
#include <dolphin/types.h>
#include "Game/CSD/csdBase.h"
#include "layout_check.h"

namespace Chao {
namespace CSD {

struct Vertex;
struct PlainVertex;

/* Blend modes passed to RenderState::SetBlendMode and CPlatform::SetBlendMode (names inferred
 * from CPlatformRW::SetBlendMode). Note that NodeBlendMode numbers them the other way round. */
enum BlendMode { BLEND_MODE_ADD = 0, BLEND_MODE_ALPHA = 1 };

/* The library's interface to the target system: message output and 2D drawing. The class name is
 * inferred from its RenderWare implementation's name, CPlatformRW (from that class's assert text),
 * without the RW suffix. Three vtables are involved: this class's (0x8055FC10, every slot pure
 * except the destructor), CPlatformRW's (0x8055FBD8) and a class derived from it (0x8055FC70) that
 * supplies the slot CPlatformRW leaves pure. The parameter lists of the slots called by RenderState
 * and by the drawing functions (csdDraw.h) are inferred from those calls. Deleting destructors free
 * through CBase (the allocator's object slot). */
class CPlatform : public CBase {
  public:
    CPlatform() : m_beginCount(0) {}
    virtual ~CPlatform() {}
    /* Receives the text of PrintError and PrintFatalError (name inferred); CPlatformRW's is
     * empty. */
    virtual void Print(const char *message) = 0;
    /* Whether the target is big-endian (name inferred from its three callers, which choose a byte
     * order by it). The implementation returns 1, that of the North American Xbox release
     * (0x335880) returns 0. */
    virtual int IsBigEndian() = 0;
    /* Slots called by RenderState and the drawing functions of csdDraw.h (names inferred, except
     * DrawPrimitive2D from CPlatformRW's assert text); the parameters are inferred from those calls
     * (the array is RenderState's three words at 0x30, passed with their count). All seven
     * implementations ignore values and valueCount. SetBlendMode sets the two blend factors for
     * additive (BLEND_MODE_ADD) or normal alpha blending (BLEND_MODE_ALPHA). BeginDrawPrimitive2D
     * and BeginDrawPlainPrimitive2D set the vertex-alpha render state to whether mode is 1;
     * EndDrawPrimitive2D and EndDrawPlainPrimitive2D leave the corresponding state (empty in
     * CPlatformRW). DrawPrimitive2D and DrawPlainPrimitive2D each draw one triangle strip of
     * vertexCount textured (Vertex) or untextured (PlainVertex) vertices; DrawQuadElement and
     * DrawTextElement pass the four vertices of a quad. The type of vertexCount is inferred from
     * CPlatformRW::DrawPlainPrimitive2D, which keeps a copy of it in RenderWare's integer type. */
    virtual void SetBlendMode(int blendMode, const std::int32_t *values, int valueCount) = 0;
    virtual void BeginDrawPrimitive2D(int mode, const std::int32_t *values, int valueCount) = 0;
    virtual void DrawPrimitive2D(const Vertex *vertices, std::int32_t vertexCount,
                                 const std::int32_t *values, int valueCount) = 0;
    virtual void EndDrawPrimitive2D(const std::int32_t *values, int valueCount) = 0;
    virtual void BeginDrawPlainPrimitive2D(int mode, const std::int32_t *values,
                                           int valueCount) = 0;
    virtual void DrawPlainPrimitive2D(const PlainVertex *vertices, std::int32_t vertexCount,
                                      const std::int32_t *values, int valueCount) = 0;
    virtual void EndDrawPlainPrimitive2D(const std::int32_t *values, int valueCount) = 0;
    /* Called by the outermost Begin and End; the RenderWare implementation saves and restores
     * render states here (names inferred). */
    virtual void OnBegin() = 0;
    virtual void OnEnd() = 0;

    /* Nestable: only the outermost pair calls OnBegin and OnEnd (names inferred). */
    void Begin();
    void End();

    /* 0x04 */ int m_beginCount;
};
CHECK_SIZEOF(Chao::CSD::CPlatform, 0x8);

} // namespace CSD
} // namespace Chao

#endif
