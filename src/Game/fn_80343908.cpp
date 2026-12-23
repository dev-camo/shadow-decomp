#include "Game/fn_80343908.h"
#include "Game/fn_803424B0.h"

UnkStaffRollText_80343DA4::UnkStaffRollText_80343DA4(const UnkStaffRollState_80342244 *roll)
    : m_font(NULL), m_dict(NULL), m_loaded(0) {
    m_request.path = "stafroll/StafRoll.txd";
    m_request.data = NULL;
    m_request.field_0x8 = 0;
    m_request.userData = this;
    m_request.callback = fn_80343908;
    //! @bug The file queue copies the unset sixth word of the request (USA (GUPE8P) 0x800455A0).
    /* Matching workaround: setting that word adds a store to this constructor. Initialise it only
     * in portable builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    m_request.field_0x14 = 0;
#endif
    /* A failed request leaves m_loaded 0, so the staff roll never starts (unchecked). */
    UnkFileManager_800371D8::Instance()->LoadAsync(&m_request, 1);
}

UnkStaffRollText_80343DA4::~UnkStaffRollText_80343DA4() {
    if (m_font != NULL) {
        delete m_font;
        m_font = NULL;
    }
    if (m_dict != NULL) {
        RwTexDictionaryDestroy(m_dict);
        m_dict = NULL;
    }
    if (m_request.data != NULL) {
        fn_80049B34(m_request.data);
        m_request.data = NULL;
    }
}

int UnkStaffRollText_80343DA4::fn_80343CA0(const UnkStaffRollState_80342244 *roll) {
    if (m_loaded != 0) {
        if (m_font == NULL) {
            m_font = new UnkStaffRollFont_80342E00(roll, m_dict);
        }
        return 1;
    }
    return 0;
}

void UnkStaffRollText_80343DA4::fn_80343C9C(const UnkStaffRollState_80342244 *roll) {}

/* Lines of kind 1 are drawn in yellow, the others in white, with the roll's alpha; the page's
 * layout selects the text origin. Requires the font (created by fn_80343CA0). */
void UnkStaffRollText_80343DA4::fn_803439D0(const UnkStaffRollState_80342244 *roll) {
    if (m_dict != NULL) {
        s32 positions[5][2] = {{320, 16}, {320, 16}, {32, 16}, {32, 16}, {320, 16}};
        RwRGBA white = {255, 255, 255, 255};
        RwRGBA yellow = {255, 255, 0, 255};
        const UnkStaffRollPage_80341CD4 *page = &roll->data->pages[roll->page];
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
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

        RwRGBA color;
        color = white;
        color.alpha = alpha;
        m_font->fn_80342DB8(position[0], position[1]);
        m_font->fn_80342CDC();
        m_font->fn_80342D7C(&color);
        for (u32 i = 0; i < page->lineCount; i++) {
            if (page->lines[i].kind == 1) {
                color = yellow;
                color.alpha = alpha;
                m_font->fn_80342D7C(&color);
            }
            m_font->fn_80342B94(&page->lines[i]);
            if (page->lines[i].kind == 1) {
                color = white;
                color.alpha = alpha;
                m_font->fn_80342D7C(&color);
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
void UnkStaffRollText_80343DA4::fn_80343908(UnkFileRequest_80045044 *request) {
    UnkStaffRollText_80343DA4 *text = (UnkStaffRollText_80343DA4 *)request->userData;
    if (request->data != NULL) {
        RwMemory memory;
        memory.start = (RwUInt8 *)request->data;
        if (request->field_0x8 != 0) {
            memory.length = request->field_0x8;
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
        fn_80049B34(request->data);
        request->data = NULL;
    }
}
