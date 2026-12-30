#include "Game/StaffRollText.h"
#include "Game/AllocateMemory.h"
#include "Game/StaffRollFont.h"
#include <cstdint>

namespace AdvReal {
namespace StaffRoll {

StaffRollText::StaffRollText(const StaffRollState *roll) : m_font(NULL), m_dict(NULL), m_loaded(0) {
    m_request.path = "stafroll/StafRoll.txd";
    m_request.data = NULL;
    m_request.size = 0;
    m_request.userData = this;
    m_request.callback = OnLoadComplete;
    //! @bug The file queue copies the unset sixth word of the request (USA (GUPE8P) 0x800455A0).
    /* Matching workaround: setting that word adds a store to this constructor. Initialise it only
     * in portable builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    m_request.field_0x14 = 0;
#endif
    /* A failed request leaves m_loaded 0, so the staff roll never starts (unchecked). */
    FileManager::Instance()->LoadAsync(&m_request, READ_PRIORITY_NORMAL);
}

StaffRollText::~StaffRollText() {
    if (m_font != NULL) {
        delete m_font;
        m_font = NULL;
    }
    if (m_dict != NULL) {
        RwTexDictionaryDestroy(m_dict);
        m_dict = NULL;
    }
    if (m_request.data != NULL) {
        FreeMemory(m_request.data);
        m_request.data = NULL;
    }
}

int StaffRollText::PrepareFont(const StaffRollState *roll) {
    if (m_loaded != 0) {
        if (m_font == NULL) {
            m_font = new StaffRollFont(roll, m_dict);
        }
        return 1;
    }
    return 0;
}

void StaffRollText::Update(const StaffRollState *roll) {}

/* Lines of KIND_HIGHLIGHT are drawn in yellow, the others in white, with the roll's alpha; the
 * page's layout selects the text origin. Requires the font (created by PrepareFont). */
void StaffRollText::Draw(const StaffRollState *roll) {
    if (m_dict != NULL) {
        s32 positions[5][2] = {{320, 16}, {320, 16}, {32, 16}, {32, 16}, {320, 16}};
        RwRGBA white = {255, 255, 255, 255};
        RwRGBA yellow = {255, 255, 0, 255};
        const StaffRollPage *page = &roll->data->pages[roll->page];
        const s32 *position = positions[roll->layout];
        RwUInt32 alpha = (RwUInt32)(255.0f * roll->alpha);
        void *vertexAlpha;
        void *zTest;
        void *zWrite;
        void *cullMode;
        RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
        RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
        RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
        RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

        RwRGBA color;
        color = white;
        color.alpha = alpha;
        m_font->SetOrigin(position[0], position[1]);
        m_font->BindFontTexture();
        m_font->SetColor(&color);
        for (u32 i = 0; i < page->lineCount; i++) {
            if (page->lines[i].kind == StaffRollLine::KIND_HIGHLIGHT) {
                color = yellow;
                color.alpha = alpha;
                m_font->SetColor(&color);
            }
            m_font->DrawLine(&page->lines[i]);
            if (page->lines[i].kind == StaffRollLine::KIND_HIGHLIGHT) {
                color = white;
                color.alpha = alpha;
                m_font->SetColor(&color);
            }
        }

        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, vertexAlpha);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, zTest);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, zWrite);
        RwRenderStateSet(rwRENDERSTATECULLMODE, cullMode);
    }
}

/* Reads the texture dictionary from the loaded file (a request without a size reads up to
 * 0x25000 bytes), then frees the file. When the file holds no texture dictionary the stream is
 * not closed and m_dict stays null; m_loaded is set either way. */
void StaffRollText::OnLoadComplete(FileRequest *request) {
    StaffRollText *text = static_cast<StaffRollText *>(request->userData);
    if (request->data != NULL) {
        RwMemory memory;
        memory.start = static_cast<RwUInt8 *>(request->data);
        if (request->size != 0) {
            memory.length = request->size;
        } else {
            memory.length = 0x25000;
        }
        RwStream *stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);
        if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
            text->m_dict = RwTexDictionaryStreamRead(stream);
            RwStreamClose(stream, &memory);
        }
    }
    text->m_loaded = 1;
    if (request != NULL && request->data != NULL) {
        FreeMemory(request->data);
        request->data = NULL;
    }
}

} // namespace StaffRoll
} // namespace AdvReal
