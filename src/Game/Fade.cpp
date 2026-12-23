/* The screen fade and its tasks, SonicteamUSA::System::Fade::FadeTask and FadeDrawTask (USA
 * (GUPE8P) 0x80044148..0x80044E34). File name inferred from the namespace of the two tasks
 * (RTTI). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/UnkManager_80044254.h"
#include "Game/UnkFilePath_80051810.h"
#include "Game/NowLoading.h"
#include "rw/rtfsyst.h"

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
        UnkManagerSingleton_80044254::Instance()->Update(dt);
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
        if (fn_80044E10() != UnkManager_80044254::STATE_CLEAR) {
            UnkManagerSingleton_80044254::Instance()->Draw();
        }
    }
};
CHECK_SIZEOF(FadeDrawTask, 0x28);

} // namespace Fade
} // namespace System
} // namespace SonicteamUSA

/* The logo fades in at 5 per second once the screen has stayed covered for 0.4 seconds (while
 * fn_802BEB68 returns 0), or at once in the last 0.2 seconds of a fade-out that shows it, and
 * fades out at the same speed otherwise. */
void UnkManager_80044254::Update(float dt) {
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
        if ((m_alpha >= 1.0f || m_showLogo) && !fn_802BEB68()) {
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

void UnkManager_80044254::Draw() {
    int index = 0;
    RwInt32 vertexAlpha;
    RwInt32 zTest;
    RwInt32 zWrite;
    RwInt32 cullMode;

    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    for (int i = 0; i < 10; i++) {
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, &m_vertices[index], 4);
        index += 4;
    }

    if (m_logoAlpha > 0.0f && m_color.red == 0 && m_color.green == 0 && m_color.blue == 0) {
        RwUInt32 alpha = 255.0f * m_logoAlpha;

        for (int i = 0; i < 4; i++) {
            m_logoVertices[i].emissiveColor.red = 255;
            m_logoVertices[i].emissiveColor.green = 255;
            m_logoVertices[i].emissiveColor.blue = 255;
            m_logoVertices[i].emissiveColor.alpha = alpha;
        }
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_logoRaster);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_logoVertices, 4);
    }

    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlpha);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)zTest);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)zWrite);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)cullMode);
}

void UnkManager_80044254::FadeIn(float target, BOOL fromCurrent) {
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

void UnkManager_80044254::FadeOut(float target, BOOL showLogo, BOOL fromCurrent) {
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

void UnkManager_80044254::SetAlpha(float alpha) {
    m_alpha = alpha;
    if (alpha == 0.0f) {
        m_state = STATE_CLEAR;
    } else if (alpha == 1.0f) {
        m_state = STATE_COVERED;
    }
    UpdateVertexColors();
}

void UnkManager_80044254::SetColor(const RwRGBA *color) {
    m_color = *color;
    UpdateVertexColors();
}

/* Builds the strips and the logo quad, then reads the logo. */
UnkManager_80044254::UnkManager_80044254()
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
            m_vertices[index].emissiveColor.red = m_color.red;
            m_vertices[index].emissiveColor.green = m_color.green;
            m_vertices[index].emissiveColor.blue = m_color.blue;
            m_vertices[index].emissiveColor.alpha = alpha;
            index++;
            m_vertices[index].x = x + width;
            m_vertices[index].y = y;
            m_vertices[index].z = 0.1f;
            m_vertices[index].emissiveColor.red = m_color.red;
            m_vertices[index].emissiveColor.green = m_color.green;
            m_vertices[index].emissiveColor.blue = m_color.blue;
            m_vertices[index].emissiveColor.alpha = alpha;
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
        m_logoVertices[i].emissiveColor.red = 255;
        m_logoVertices[i].emissiveColor.green = 255;
        m_logoVertices[i].emissiveColor.blue = 255;
        m_logoVertices[i].emissiveColor.alpha = 0;
    }

    LoadLogo();
}

UnkManager_80044254::~UnkManager_80044254() {
    if (m_logoRaster != NULL) {
        RwRasterDestroy(m_logoRaster);
        m_logoRaster = NULL;
    }
}

void UnkManager_80044254::UpdateVertexColors() {
    RwInt32 alpha = 255.0f * m_alpha;

    for (int i = 0; i < 40; i++) {
        m_vertices[i].emissiveColor.red = m_color.red;
        m_vertices[i].emissiveColor.green = m_color.green;
        m_vertices[i].emissiveColor.blue = m_color.blue;
        m_vertices[i].emissiveColor.alpha = alpha;
    }
}

/* Keeps the raster of the "logo" texture in FadeLogo.txd in m_logoRaster. The read buffer has the
 * file's exact length (only the low word of the length is used) and is not checked for NULL, nor
 * is the stream; when the file or the texture is missing, m_logoRaster stays NULL.
 *
 * Matching workaround: the locals are declared here, and in this order. The compiler numbers the
 * locals of an expanded function in the order of their declarations, and the constructor's
 * registers need size, path, asyncMode and fileSystem in that order and before buffer. With every
 * local declared at its first use, 40 words of the constructor differ. ReadTextureFile of the PAL
 * selection screen (Game/fn_80305BE8.cpp) reads its file with the same statements and has the same
 * order. Revisit if a form with first-use declarations gives the original's registers. */
void UnkManager_80044254::LoadLogo() {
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
    path = fn_80051810("FadeLogo.txd");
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
    fn_80051830(path);
    fn_804799B8(fileSystem, asyncMode);
}

extern "C" void fn_8004414C(Task *updateParent, Task *drawParent) {
    UnkManagerSingleton_80044254::Instance();
    new SonicteamUSA::System::Fade::FadeTask(updateParent);
    new SonicteamUSA::System::Fade::FadeDrawTask(drawParent);
}

extern "C" void fn_80044148(void) {}
