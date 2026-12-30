/* The screen fade and its tasks, SonicteamUSA::System::Fade::FadeTask and FadeDrawTask (USA
 * (GUPE8P) 0x80044148..0x80044E34). File name inferred from the namespace of the two tasks
 * (RTTI). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Fade.h"
#include "Game/RsFramework.h"
#include "Game/NowLoading.h"
#include "rw/rtfsyst.h"
#include <cstdint>

/* The logo: a 109x135 quad at (456, 274), drawn as a triangle strip. */
static const RwV2d s_logoPositions[4] = {
    {456.0f, 274.0f}, {565.0f, 274.0f}, {456.0f, 409.0f}, {565.0f, 409.0f}};
static const RwV2d s_logoUVs[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}};

static const RwRGBA s_black = {0, 0, 0, 0};

namespace SonicteamUSA {
namespace System {
namespace Fade {

/* The two tasks (class names from RTTI). Their virtual functions are defined in the class: the
 * vtables and RTTI records follow all of the file's code, where this compiler emits them only
 * for a class whose virtual functions are all inline. */

/* Updates the fade every frame. */
class FadeTask : public Task {
  public:
    FadeTask(Task *parent) : Task(parent) {
        m_name = "FadeTask";
        SetUpdateWhilePaused();
    }
    virtual ~FadeTask() {}
    virtual void Update(float dt) {
        FadeManagerSingleton::Instance()->Update(dt);
    }
};
CHECK_SIZEOF(FadeTask, 0x28);

/* Draws the fade unless it is clear. */
class FadeDrawTask : public Task {
  public:
    FadeDrawTask(Task *parent) : Task(parent) {
        m_name = "FadeDrawTask";
        SetUpdateWhilePaused();
    }
    virtual ~FadeDrawTask() {}
    virtual void Update(float dt) {
        if (GetFadeState() != FadeManager::STATE_CLEAR) {
            FadeManagerSingleton::Instance()->Draw();
        }
    }
};
CHECK_SIZEOF(FadeDrawTask, 0x28);

/* The logo fades in at 5 per second once the screen has stayed covered for 0.4 seconds (while
 * NowLoading::IsShown returns 0), or at once in the last 0.2 seconds of a fade-out that shows it,
 * and fades out at the same speed otherwise. */
void FadeManager::Update(float dt) {
    float logoTimer = m_logoTimer;
    m_logoTimer = 0.0f;

    if (m_state >= STATE_FADING_IN) {
        float step = dt * m_rate;

        if (m_state == STATE_FADING_IN) {
            m_alpha -= step;
            if (m_alpha <= m_target) {
                m_alpha = m_target;
                if (m_alpha <= 0.0f) {
                    m_state = STATE_CLEAR;
                } else {
                    m_state = STATE_COVERED;
                }
            }
        } else {
            m_alpha += step;
            if (m_alpha >= m_target) {
                m_alpha = m_target;
                m_state = STATE_COVERED;
            }
            if (m_showLogo && (1.0f - m_alpha) * m_duration <= 0.2f) {
                m_logoTimer = 0.4f;
            }
        }
        UpdateVertexColors();
    } else if (m_state == STATE_COVERED) {
        if ((m_alpha >= 1.0f || m_showLogo) && !NowLoading::IsShown()) {
            m_logoTimer += logoTimer + dt;
        }
    }

    if (m_logoTimer >= 0.4f) {
        if (m_logoAlpha < 1.0f) {
            m_logoAlpha += 5.0f * dt;
            if (m_logoAlpha > 1.0f) {
                m_logoAlpha = 1.0f;
            }
        }
    } else if (m_logoAlpha > 0.0f) {
        m_logoAlpha -= 5.0f * dt;
        if (m_logoAlpha < 0.0f) {
            m_logoAlpha = 0.0f;
        }
    }
}

void FadeManager::Draw() {
    int index = 0;
    RwInt32 vertexAlpha;
    RwInt32 zTest;
    RwInt32 zWrite;
    RwInt32 cullMode;

    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(TRUE)));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    for (int i = 0; i < 10; i++) {
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, &m_vertices[index], 4);
        index += 4;
    }

    if (m_logoAlpha > 0.0f && m_color.red == 0 && m_color.green == 0 && m_color.blue == 0) {
        RwUInt32 alpha = 255.0f * m_logoAlpha;

        for (int i = 0; i < 4; i++) {
            m_logoVertices[i].r = 255;
            m_logoVertices[i].g = 255;
            m_logoVertices[i].b = 255;
            m_logoVertices[i].a = alpha;
        }
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_logoRaster);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_logoVertices, 4);
    }

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(zTest)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(zWrite)));
    RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
}

void FadeManager::FadeIn(BOOL fromCurrent, float target) {
    m_showLogo = FALSE;
    if (fromCurrent) {
        if (m_state != STATE_CLEAR && m_state != STATE_FADING_IN) {
            m_state = STATE_FADING_IN;
            m_target = target;
            UpdateVertexColors();
        }
    } else {
        m_state = STATE_FADING_IN;
        m_alpha = 1.0f;
        m_target = target;
        UpdateVertexColors();
    }
}

void FadeManager::FadeOut(BOOL showLogo, BOOL fromCurrent, float target) {
    m_showLogo = showLogo;
    if (fromCurrent) {
        if (m_state != STATE_COVERED && m_state != STATE_FADING_OUT) {
            m_state = STATE_FADING_OUT;
            m_target = target;
            UpdateVertexColors();
        }
    } else {
        m_state = STATE_FADING_OUT;
        m_alpha = 0.0f;
        m_target = target;
        UpdateVertexColors();
    }
}

void FadeManager::SetAlpha(float alpha) {
    m_alpha = alpha;
    if (alpha == 0.0f) {
        m_state = STATE_CLEAR;
    } else if (alpha == 1.0f) {
        m_state = STATE_COVERED;
    }
    UpdateVertexColors();
}

void FadeManager::SetColor(const RwRGBA *color) {
    m_color = *color;
    UpdateVertexColors();
}

/* Builds the strips and the logo quad, then reads the logo. */
FadeManager::FadeManager()
    : m_alpha(0.0f), m_duration(1.0f), m_rate(1.0f), m_color(s_black), m_state(STATE_CLEAR),
      m_logoTimer(0.0f), m_logoAlpha(0.0f), m_logoRaster(NULL), m_showLogo(FALSE) {

    /* Ten strips of four vertices, 64 wide and 480 high, side by side from x = 0. */
    int index = 0;
    RwInt32 alpha = 255.0f * m_alpha;

    float width = 64.0f;
    float x = 0.0f;
    float y = 0.0f;
    int i;
    for (i = 0; i < 10; i++) {
        for (int row = 0; row < 2; row++) {
            m_vertices[index].x = x;
            m_vertices[index].y = y;
            m_vertices[index].z = 0.1f;
            m_vertices[index].r = m_color.red;
            m_vertices[index].g = m_color.green;
            m_vertices[index].b = m_color.blue;
            m_vertices[index].a = alpha;
            index++;
            m_vertices[index].x = x + width;
            m_vertices[index].y = y;
            m_vertices[index].z = 0.1f;
            m_vertices[index].r = m_color.red;
            m_vertices[index].g = m_color.green;
            m_vertices[index].b = m_color.blue;
            m_vertices[index].a = alpha;
            index++;
            y += 480.0f;
        }
        x += width;
        y = 0.0f;
    }

    /* The y coordinates are multiplied by 1.0f, a multiplication the code keeps. */
    float scale = 1.0f;
    for (i = 0; i < 4; i++) {
        m_logoVertices[i].x = s_logoPositions[i].x;
        m_logoVertices[i].y = scale * s_logoPositions[i].y;
        m_logoVertices[i].z = 0.1f;
        m_logoVertices[i].u = s_logoUVs[i].x;
        m_logoVertices[i].v = s_logoUVs[i].y;
        m_logoVertices[i].r = 255;
        m_logoVertices[i].g = 255;
        m_logoVertices[i].b = 255;
        m_logoVertices[i].a = 0;
    }

    LoadLogo();
}

FadeManager::~FadeManager() {
    if (m_logoRaster != NULL) {
        RwRasterDestroy(m_logoRaster);
        m_logoRaster = NULL;
    }
}

void FadeManager::UpdateVertexColors() {
    RwInt32 alpha = 255.0f * m_alpha;

    for (int i = 0; i < 40; i++) {
        m_vertices[i].r = m_color.red;
        m_vertices[i].g = m_color.green;
        m_vertices[i].b = m_color.blue;
        m_vertices[i].a = alpha;
    }
}

/* Keeps the raster of the "logo" texture in FadeLogo.txd in m_logoRaster. The read buffer has the
 * file's exact length (only the low word of the length is used) and is not checked for NULL, nor
 * is the stream; when the file or the texture is missing, m_logoRaster stays NULL.
 *
 * Matching workaround: the locals are declared here, and in this order. The compiler numbers the
 * locals of an expanded function in the order of their declarations, and the constructor's
 * registers need size, path, asyncMode and fileSystem in that order and before buffer. With every
 * local declared at its first use, 37 words of the constructor differ. ReadTextureFile of the PAL
 * selection screen (Game/PalSel.cpp) reads its file with the same statements and has the same
 * order. Revisit if a form with first-use declarations gives the original's registers. */
void FadeManager::LoadLogo() {
    RwUInt32 size;
    char *path;
    RtFile *file;
    RwBool asyncMode;
    RtFileSystem *fileSystem;
    RwUInt8 *buffer;
    RwStream *stream;
    RwTexDictionary *dictionary;
    RwTexture *texture;
    RwMemory memory;

    fileSystem = RtFSManagerGetDefaultFileSystem();
    asyncMode = fn_804799C0(fileSystem);

    fn_804799B8(fileSystem, FALSE);
    path = RsPathnameCreate("FadeLogo.txd");
    file = static_cast<RtFile *>(RwFopen(path, "r"));
    if (file != NULL) {
        size = static_cast<RwUInt32>(file->length.supportValue);
        buffer = static_cast<RwUInt8 *>(RwMalloc(size, 0));
        memory.start = buffer;
        memory.length = size;
        RwFread(buffer, size, 1, file);
        RwFclose(file);

        stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);
        if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
            dictionary = RwTexDictionaryStreamRead(stream);
            if (dictionary != NULL) {
                texture = RwTexDictionaryFindNamedTexture(dictionary, "logo");
                if (texture != NULL) {
                    m_logoRaster = texture->raster;
                    RwTextureSetRaster(texture, NULL);
                }
                RwTexDictionaryDestroy(dictionary);
            }
            RwStreamClose(stream, &memory);
        }
        RwFree(buffer);
    }
    RsPathnameDestroy(path);
    fn_804799B8(fileSystem, asyncMode);
}

} // namespace Fade
} // namespace System
} // namespace SonicteamUSA

void InitializeFade(Task *updateParent, Task *drawParent) {
    FadeManagerSingleton::Instance();
    new SonicteamUSA::System::Fade::FadeTask(updateParent);
    new SonicteamUSA::System::Fade::FadeDrawTask(drawParent);
}

void FinalizeFade() {}
