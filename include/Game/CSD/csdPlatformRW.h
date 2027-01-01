#ifndef GAME_CSD_CSDPLATFORMRW_H
#define GAME_CSD_CSDPLATFORMRW_H

#include "Game/CSD/csdPlatform.h"
#include "rw/rwcore.h"

namespace Chao {
namespace CSD {

/* The RenderWare implementation of the library's drawing interface (the class name is in the
 * text of its assertion). The vertex buffer holds up to VERTEX_BUFFER_SIZE vertices; the render
 * states that OnBegin changes are saved in the members and restored by OnEnd. */
class CPlatformRW : public CPlatform {
  public:
    enum { VERTEX_BUFFER_SIZE = 4 };

    virtual ~CPlatformRW() {}
    virtual void SetBlendMode(int blendMode, const std::int32_t *values, int valueCount);
    virtual void BeginDrawPrimitive2D(int mode, const std::int32_t *values, int valueCount);
    virtual void DrawPrimitive2D(const Vertex *vertices, std::int32_t vertexCount,
                                 const std::int32_t *values, int valueCount);
    virtual void EndDrawPrimitive2D(const std::int32_t *values, int valueCount) {}
    virtual void BeginDrawPlainPrimitive2D(int mode, const std::int32_t *values, int valueCount);
    virtual void DrawPlainPrimitive2D(const PlainVertex *vertices, std::int32_t vertexCount,
                                      const std::int32_t *values, int valueCount);
    virtual void EndDrawPlainPrimitive2D(const std::int32_t *values, int valueCount) {}
    virtual void Print(const char *message) {}
    virtual void OnBegin();
    virtual void OnEnd();

    /* 0x08 */ RwIm2DVertex m_vertices[VERTEX_BUFFER_SIZE];
    /* 0x68 */ s32 m_savedSrcBlend;
    /* 0x6C */ s32 m_savedDestBlend;
    /* 0x70 */ s32 m_savedVertexAlpha;
    /* 0x74 */ s32 m_savedZWrite;
    /* 0x78 */ s32 m_savedZTest;
    /* 0x7C */ s32 m_savedCullMode;
    /* 0x80 */ RwTexDictionary *m_savedDictionary;
};
CHECK_SIZEOF_GC(Chao::CSD::CPlatformRW, 0x84);
CHECK_SIZEOF_PS2(Chao::CSD::CPlatformRW, 0x130);

} // namespace CSD
} // namespace Chao

#endif
