/* csdmMotionPattern.cpp (original name from the library's allocation calls): the accessors that
 * override the animated values of an element's entry (csdm.h). Function names are inferred.
 * Definitions are in reverse address order (deferred inlining emits the last definition first).
 *
 * Every setter allocates the entry's overrides block when it is the first to need it. The
 * allocation lines differ between the setters (the original passes a different __LINE__ in
 * each, see csdBase.h), so the setters repeat that code instead of sharing a helper. */
#include "Game/CSD/csdmScene.h"
#include "Game/CSD/csdAnimation.h"
#include "Game/CSD/csdMatrix.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdAccess.h"

namespace Chao {
namespace CSD {

/* Releases an entry created by the constructor: its pieces, then the block itself. */
static void ReleaseEntryBlock(unsigned char *block) {
    ReleaseEntry(reinterpret_cast<MotionPattern *>(block));
    if (block != NULL) {
        Free(block);
    }
}

CMotionPattern::CMotionPattern(f32 aspect) : m_aspect(aspect) {
    //! @bug m_node is not set, and CScene::SetRootPattern copies it with the rest of the pattern. A
    //! getter follows it when the channel has neither an override nor a computed value.
#ifndef SHADOW_MATCHING
    m_node = NULL;
#endif
    MotionPattern *entry = static_cast<MotionPattern *>(Alloc(sizeof(MotionPattern), __FILE__, 54));
    ResetEntry(entry);

    RCPtr<unsigned char>::FunctionRelease release(ReleaseEntryBlock);
    RCPtr<unsigned char> block(reinterpret_cast<unsigned char *>(entry), release);
    Attach(entry, block);
}

void CMotionPattern::Copy(const CResourceBase<MotionPattern> &other) {
    const CMotionPattern &pattern = static_cast<const CMotionPattern &>(other);

    CResourceBase<MotionPattern>::Copy(other);
    m_node = pattern.m_node;
    m_aspect = pattern.m_aspect;
}

Vector2 CMotionPattern::GetTranslation() const {
    if (GetData()->overrideMask & (1 << CHANNEL_TRANSLATE_X)) {
        Vector2 override;

        override.x = GetData()->overrides[CHANNEL_TRANSLATE_X].number;
        //! @bug Only the x bit is tested. After SetTranslateX alone, nothing has written the y word
        //! of a new block. Builds without SHADOW_MATCHING take y as if it had no override then.
#ifdef SHADOW_MATCHING
        override.y = GetData()->overrides[CHANNEL_TRANSLATE_Y].number;
#else
        if (GetData()->overrideMask & (1 << CHANNEL_TRANSLATE_Y)) {
            override.y = GetData()->overrides[CHANNEL_TRANSLATE_Y].number;
        } else if (GetData()->updated != 0) {
            override.y = GetData()->channels.named.translate.y;
        } else {
            override.y = m_node->GetInitialValue(CHANNEL_TRANSLATE_Y).number;
        }
#endif
        return override;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.translate;
    }
    return MakeVector2(m_node->GetInitialValue(CHANNEL_TRANSLATE_X).number,
                       m_node->GetInitialValue(CHANNEL_TRANSLATE_Y).number);
}

void CMotionPattern::UpdateTransform() {
    MotionPattern *entry = GetData();
    f32 sizeAWidth;
    f32 sizeAHeight;
    f32 sizeBWidth;
    f32 sizeBHeight;
    f32 offsetX;
    f32 offsetY;

    entry->flags &= ~kEntryChangeMask;
    GetScreenSizeA(&sizeAWidth, &sizeAHeight);
    GetScreenSizeB(&sizeBWidth, &sizeBHeight);
    GetScaledScreenOffsetA(&offsetX, &offsetY);

    if (entry->screenState == NULL) {
        m_pool.Reset(static_cast<MatrixValue *>(Alloc(2 * sizeof(MatrixValue), __FILE__, 240)),
                     RCPtr<MatrixValue>::FreeRelease());
        SetMatrixPool(&*m_pool, 2);
        AllocEntryMatrices(entry);
        ClearMatrixPool();
        entry->screenState = static_cast<ScreenState *>(Alloc(sizeof(ScreenState), __FILE__, 247));
        entry->ownsVertices = 1;
    } else if (entry->screenState->sizeA[0] != sizeAWidth ||
               entry->screenState->sizeA[1] != sizeAHeight ||
               entry->screenState->sizeB[0] != sizeBWidth ||
               entry->screenState->sizeB[1] != sizeBHeight ||
               entry->screenState->offsetA[0] != offsetX ||
               entry->screenState->offsetA[1] != offsetY) {
        entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
        entry->flags &= ~(1 << CHANNEL_TRANSLATE_X);
        entry->flags &= ~(1 << CHANNEL_TRANSLATE_Y);
    }

    if (!(entry->flags & ENTRY_ALL_CHANNELS_SET)) {
        if (!(entry->flags & (1 << CHANNEL_HIDDEN))) {
            entry->combinedHidden = entry->channels.named.hidden;
            entry->flags |= 1 << CHANNEL_HIDDEN;
            entry->flags |= ENTRY_HIDDEN_CHANGED;
            entry->flags |= ENTRY_APPLY;
        }
        if (!(entry->flags & ENTRY_TINT_CHANNEL)) {
            entry->combinedTint = entry->channels.named.tint;
            entry->flags |= ENTRY_TINT_CHANNEL;
            entry->flags |= ENTRY_TINT_CHANGED;
            entry->flags |= ENTRY_APPLY;
        }
        if ((entry->flags & ENTRY_TRANSFORM_CHANNELS) != ENTRY_TRANSFORM_CHANNELS) {
            PushMatrix(&entry->matrix);

            f32 x = entry->channels.named.translate.x;
            f32 y = entry->channels.named.translate.y;

            ScaleByScreenA(&x, &y);

            f32 screenAspect = GetScreenAspectB();

            y *= screenAspect / m_aspect;
            TranslateMatrix(x, y);
            UseTopMatrixAsSource();
            RotateMatrix(entry->channels.named.rotation);
            ScaleMatrix(entry->channels.named.scale.x, entry->channels.named.scale.y);
            PopMatrix();
            entry->flags |= ENTRY_TRANSFORM_CHANNELS;
            entry->flags |= ENTRY_MATRIX_CHANGED;
            entry->flags |= ENTRY_APPLY;
        }
        entry->flags |= ENTRY_ALL_CHANNELS_SET;

        entry->screenState->sizeA[0] = sizeAWidth;
        entry->screenState->sizeA[1] = sizeAHeight;
        entry->screenState->sizeB[0] = sizeBWidth;
        entry->screenState->sizeB[1] = sizeBHeight;
        entry->screenState->offsetA[0] = offsetX;
        entry->screenState->offsetA[1] = offsetY;
    }
}

void CMotionPattern::SetTranslation(f32 x, f32 y) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_TRANSLATE_X)) &&
        entry->overrides[CHANNEL_TRANSLATE_X].number == x &&
        (entry->overrideMask & (1 << CHANNEL_TRANSLATE_Y)) &&
        entry->overrides[CHANNEL_TRANSLATE_Y].number == y) {
        return;
    }
    entry->overrideMask |= (1 << CHANNEL_TRANSLATE_X) | (1 << CHANNEL_TRANSLATE_Y);
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 339));
    }
    entry->overrides[CHANNEL_TRANSLATE_X].number = x;
    entry->overrides[CHANNEL_TRANSLATE_Y].number = y;
    entry->flags &= ~((1 << CHANNEL_TRANSLATE_X) | (1 << CHANNEL_TRANSLATE_Y));
    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

void CMotionPattern::SetHidden(s32 hidden) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_HIDDEN)) &&
        entry->overrides[CHANNEL_HIDDEN].integer == hidden) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_HIDDEN;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 399));
    }
    entry->overrides[CHANNEL_HIDDEN].integer = hidden;
    entry->flags &= ~(1 << CHANNEL_HIDDEN);
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

void CMotionPattern::ClearHidden() {
    MotionPattern *entry = GetData();

    if (!(entry->overrideMask & (1 << CHANNEL_HIDDEN))) {
        return;
    }
    entry->overrideMask &= ~(1 << CHANNEL_HIDDEN);
    entry->flags &= ~(1 << CHANNEL_HIDDEN);
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

s32 CMotionPattern::GetHidden() const {
    if (GetData()->overrideMask & (1 << CHANNEL_HIDDEN)) {
        return GetData()->overrides[CHANNEL_HIDDEN].integer;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.hidden;
    }

    return m_node->GetInitialValue(CHANNEL_HIDDEN).integer;
}

f32 CMotionPattern::GetRotation() const {
    if (GetData()->overrideMask & (1 << CHANNEL_ROTATION)) {
        return GetData()->overrides[CHANNEL_ROTATION].number;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.rotation;
    }

    return m_node->GetInitialValue(CHANNEL_ROTATION).number;
}

void CMotionPattern::SetRotation(f32 rotation) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_ROTATION)) &&
        entry->overrides[CHANNEL_ROTATION].number == rotation) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_ROTATION;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 495));
    }
    entry->overrides[CHANNEL_ROTATION].number = rotation;
    entry->flags &= ~(1 << CHANNEL_ROTATION);
    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

Vector2 CMotionPattern::GetScale() const {
    if (GetData()->overrideMask & (1 << CHANNEL_SCALE_X)) {
        Vector2 override;

        override.x = GetData()->overrides[CHANNEL_SCALE_X].number;
        //! @bug Only the x bit is tested. After SetScaleX alone, nothing has written the y word
        //! of a new block. Builds without SHADOW_MATCHING take y as if it had no override then.
#ifdef SHADOW_MATCHING
        override.y = GetData()->overrides[CHANNEL_SCALE_Y].number;
#else
        if (GetData()->overrideMask & (1 << CHANNEL_SCALE_Y)) {
            override.y = GetData()->overrides[CHANNEL_SCALE_Y].number;
        } else if (GetData()->updated != 0) {
            override.y = GetData()->channels.named.scale.y;
        } else {
            override.y = m_node->GetInitialValue(CHANNEL_SCALE_Y).number;
        }
#endif
        return override;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.scale;
    }
    return MakeVector2(m_node->GetInitialValue(CHANNEL_SCALE_X).number,
                       m_node->GetInitialValue(CHANNEL_SCALE_Y).number);
}

u32 CMotionPattern::GetTint() const {
    if (GetData()->overrideMask & (1 << CHANNEL_TINT)) {
        return GetData()->overrides[CHANNEL_TINT].bits;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.tint;
    }

    return m_node->GetInitialValue(CHANNEL_TINT).bits;
}

void CMotionPattern::SetTint(const u32 &tint) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_TINT)) &&
        entry->overrides[CHANNEL_TINT].bits == tint) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_TINT;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 659));
    }
    entry->overrides[CHANNEL_TINT].bits = tint;
    entry->flags &= ~ENTRY_TINT_CHANNEL;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

void CMotionPattern::ClearTint() {
    MotionPattern *entry = GetData();

    if (!(entry->overrideMask & (1 << CHANNEL_TINT))) {
        return;
    }
    entry->overrideMask &= ~(1 << CHANNEL_TINT);
    entry->flags &= ~ENTRY_TINT_CHANNEL;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

f32 CMotionPattern::GetPattern() const {
    if (GetData()->overrideMask & (1 << CHANNEL_PATTERN)) {
        return GetData()->overrides[CHANNEL_PATTERN].number;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.pattern;
    }

    return m_node->GetInitialValue(CHANNEL_PATTERN).number;
}

void CMotionPattern::SetPattern(f32 pattern) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_PATTERN)) &&
        entry->overrides[CHANNEL_PATTERN].number == pattern) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_PATTERN;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 735));
    }
    entry->overrides[CHANNEL_PATTERN].number = pattern;
    entry->channels.named.pattern = pattern;
    if (m_node->GetScene() != NULL) {
        SetEntryPattern(GetData(), m_node->GetData(), m_node->GetScene()->GetData());
    }
    entry->flags &= ~(1 << CHANNEL_PATTERN);
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

u32 CMotionPattern::GetColor(int corner) const {
    if (GetData()->overrideMask & ((1 << CHANNEL_COLOR_0) << corner)) {
        return GetData()->overrides[CHANNEL_COLOR_0 + corner].bits;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.colors[corner];
    }

    return m_node->GetInitialValue(CHANNEL_COLOR_0 + corner).bits;
}

void CMotionPattern::SetColor(int corner, const u32 &color) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & ((1 << CHANNEL_COLOR_0) << corner)) &&
        entry->overrides[CHANNEL_COLOR_0 + corner].bits == color) {
        return;
    }
    entry->overrideMask |= (1 << CHANNEL_COLOR_0) << corner;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 816));
    }
    entry->overrides[CHANNEL_COLOR_0 + corner].bits = color;
    entry->channels.named.colors[corner] = color;
    SetEntryColors(GetData());
    TintEntryColors(GetData());
    entry->flags |= (1 << CHANNEL_COLOR_0) << corner;
}

void CMotionPattern::ClearColor(int corner) {
    MotionPattern *entry = GetData();

    if (!(entry->overrideMask & ((1 << CHANNEL_COLOR_0) << corner))) {
        return;
    }
    entry->overrideMask &= ~((1 << CHANNEL_COLOR_0) << corner);
    entry->flags &= ~((1 << CHANNEL_COLOR_0) << corner);
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

s32 CMotionPattern::GetValue(int index) const {
    if (GetData()->overrideMask & ((1 << CHANNEL_FIELD_0x30) << index)) {
        return GetData()->overrides[CHANNEL_FIELD_0x30 + index].integer;
    }
    if (GetData()->updated != 0) {
        return GetData()->channels.named.field_0x30[index];
    }

    return m_node->GetInitialValue(CHANNEL_FIELD_0x30 + index).integer;
}

void CMotionPattern::SetValue(int index, s32 value) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & ((1 << CHANNEL_FIELD_0x30) << index)) &&
        entry->overrides[CHANNEL_FIELD_0x30 + index].integer == value) {
        return;
    }
    entry->overrideMask |= (1 << CHANNEL_FIELD_0x30) << index;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 894));
    }
    entry->overrides[CHANNEL_FIELD_0x30 + index].integer = value;
    entry->channels.named.field_0x30[index] = value;
    entry->flags |= (1 << CHANNEL_FIELD_0x30) << index;
}

void CMotionPattern::SetTranslateX(f32 x) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_TRANSLATE_X)) &&
        entry->overrides[CHANNEL_TRANSLATE_X].number == x) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_TRANSLATE_X;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 934));
    }
    entry->overrides[CHANNEL_TRANSLATE_X].number = x;
    entry->flags &= ~(1 << CHANNEL_TRANSLATE_X);
    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

void CMotionPattern::SetTranslateY(f32 y) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_TRANSLATE_Y)) &&
        entry->overrides[CHANNEL_TRANSLATE_Y].number == y) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_TRANSLATE_Y;
    if (entry->overrides == NULL) {
        entry->overrides = static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 960));
    }
    entry->overrides[CHANNEL_TRANSLATE_Y].number = y;
    entry->flags &= ~(1 << CHANNEL_TRANSLATE_Y);
    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

void CMotionPattern::SetScaleX(f32 scaleX) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_SCALE_X)) &&
        entry->overrides[CHANNEL_SCALE_X].number == scaleX) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_SCALE_X;
    if (entry->overrides == NULL) {
        entry->overrides =
            static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 1023));
    }
    entry->overrides[CHANNEL_SCALE_X].number = scaleX;
    entry->flags &= ~(1 << CHANNEL_SCALE_X);
    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

void CMotionPattern::SetScaleY(f32 scaleY) {
    MotionPattern *entry = GetData();

    if ((entry->overrideMask & (1 << CHANNEL_SCALE_Y)) &&
        entry->overrides[CHANNEL_SCALE_Y].number == scaleY) {
        return;
    }
    entry->overrideMask |= 1 << CHANNEL_SCALE_Y;
    if (entry->overrides == NULL) {
        entry->overrides =
            static_cast<ChannelValue *>(Alloc(sizeof(EntryChannels), __FILE__, 1067));
    }
    entry->overrides[CHANNEL_SCALE_Y].number = scaleY;
    entry->flags &= ~(1 << CHANNEL_SCALE_Y);
    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    MarkEntryDirty(entry);
}

} // namespace CSD
} // namespace Chao
