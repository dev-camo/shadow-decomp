/* The render state the library draws with (RenderState.h). The original file name is unknown;
 * function names are inferred. Definitions are in reverse address order (deferred inlining emits
 * the last definition first). */
#include "Game/CSD/RenderState.h"
#include "Game/CSD/csdPlatform.h"

namespace Chao {
namespace CSD {

RenderState::RenderState()
    : m_enterCount(0), m_applied(0), m_changed(0), m_texture(0), m_addressU(-1), m_addressV(-1),
      m_filter(-1), m_blendMode(-1), m_vertexAlpha(-1), m_textured(0), m_appliedTextured(0) {
    for (int i = 0; i < 3; i++) {
        m_appliedField0x30[i] = 0;
        m_field_0x30[i] = 0;
    }
}

RenderState::~RenderState() {}

RenderState &GetRenderState() {
    static RenderState s_state;
    return s_state;
}

void RenderState::SetTexture(const RCPtr<CTexList> &texList, int texture) {
    if (!(m_texList == texList) || m_texture != texture) {
        m_texList = texList;
        m_texture = texture;
        MarkChanged();
    }
}

void RenderState::SetAddressing(int addressU, int addressV) {
    if (m_addressU == addressU && m_addressV == addressV) {
        return;
    }
    m_addressU = addressU;
    m_addressV = addressV;
    MarkChanged();
}

void RenderState::SetFilter(int filter) {
    if (m_filter == filter) {
        return;
    }
    m_filter = filter;
    MarkChanged();
}

void RenderState::SetBlendMode(int mode) {
    if (m_blendMode == mode) {
        return;
    }
    m_blendMode = mode;
    MarkChanged();
}

void RenderState::SetVertexAlpha(int enabled) {
    if (m_vertexAlpha == enabled) {
        return;
    }
    m_vertexAlpha = enabled;
    MarkChanged();
}

void RenderState::Apply() {
    if (!m_changed) {
        return;
    }

    /* Leave the state the previous quad was drawn in. */
    if (m_applied) {
        if (m_appliedTextured) {
            GetPlatform()->EndDrawPrimitive2D(m_appliedField0x30, 3);
        } else {
            GetPlatform()->EndDrawPlainPrimitive2D(m_appliedField0x30, 3);
        }
    }

    if (m_texList != NULL) {
        m_texList->SetTexture(m_texture, m_field_0x30, 3);
        m_texList->SetAddressing(m_addressU, m_addressV, m_field_0x30, 3);
        m_texList->SetFilter(m_texture, m_filter, m_field_0x30, 3);
    }
    GetPlatform()->SetBlendMode(m_blendMode, m_field_0x30, 3);
    if (m_textured) {
        GetPlatform()->BeginDrawPrimitive2D(m_vertexAlpha, m_field_0x30, 3);
    } else {
        GetPlatform()->BeginDrawPlainPrimitive2D(m_vertexAlpha, m_field_0x30, 3);
    }

    for (int i = 0; i < 3; i++) {
        m_appliedField0x30[i] = m_field_0x30[i];
    }
    m_appliedTextured = m_textured;
    m_applied = 1;
    m_changed = 0;
}

void RenderState::SetTextured(int textured) {
    if (m_textured == textured) {
        return;
    }
    m_textured = textured;
    MarkChanged();
}

void RenderState::Enter() {
    if (m_enterCount == 0) {
        Begin();
    }
    m_enterCount++;
}

void RenderState::Leave() {
    m_enterCount--;
    if (m_enterCount == 0) {
        End();
    }
}

void RenderState::Begin() {
    GetPlatform()->Begin();
    m_applied = 0;
    MarkChanged();
}

void RenderState::End() {
    GetPlatform()->End();
    m_texList.Reset(NULL);
    if (m_applied) {
        if (m_appliedTextured) {
            GetPlatform()->EndDrawPrimitive2D(m_field_0x30, 3);
        } else {
            GetPlatform()->EndDrawPlainPrimitive2D(m_field_0x30, 3);
        }
    }
}

void RenderState::SetField0x30(const std::int32_t *values) {
    for (int i = 0; i < 3; i++) {
        if (m_field_0x30[i] != values[i]) {
            m_field_0x30[i] = values[i];
            MarkChanged();
        }
    }
}

} // namespace CSD
} // namespace Chao
