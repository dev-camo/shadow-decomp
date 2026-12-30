/* The members of EggLastMech::SlotManager, the boss's part at 0xEC, and of its record SlotResult
 * (class, method, member and file names inferred except m_uEnableMarkBit; no RTTI). The file
 * starts at USA (GUPE8P) 0x80313C10: the function before it, 0x80313B34, is the static
 * initializer of the file before (it is listed in .ctors), which MWCC places at the end of that
 * file's code. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EggLastMech.h"
#include "Game/Random.h"
#include "Game/SoundId.h"

namespace EggLastMech {

/* The reaction that each mark of a side stands for. */
static const SlotReaction s_playerReactions[5] = {SLOT_REACTION_BREAK_TIME, SLOT_REACTION_SHADOW,
                                                  SLOT_REACTION_MISSILE_PLAYER, SLOT_REACTION_RING,
                                                  SLOT_REACTION_BOMB_PLAYER};
static const SlotReaction s_bossReactions[5] = {SLOT_REACTION_PAWN, SLOT_REACTION_BREAK_TIME,
                                                SLOT_REACTION_MISSILE_BOSS,
                                                SLOT_REACTION_BREAK_TIME, SLOT_REACTION_BOMB_BOSS};
static const SlotReaction *s_reactionTables[2] = {s_playerReactions, s_bossReactions};

/* The marks that each side may pick at first. */
static const u32 s_initialMasks[2] = {0x1E, 0x15};

SlotManager::SlotManager(EggLastMech *mech) : m_mech(mech) {
    m_reaction = SLOT_REACTION_NONE;
    m_state = STATE_START;
    m_waitTimer = 0.0f;
    m_spinningMask = 7;
    m_unusedMarkMask = 0x1F;
    for (int i = 0; i < 2; i++) {
        m_uEnableMarkBit[i] = s_initialMasks[i];
        m_selectedMark[i] = SLOT_MARK_MISSILE;
    }
    for (int i = 0; i < 3; i++) {
        m_switches[i] = new SlotSwitch(mech, static_cast<SlotId>(i));
    }
    m_display = EggLastMechSlotDisp2D::Create();
}

SlotManager::~SlotManager() {
    for (int i = 2; i >= 0; i--) {
        delete m_switches[i];
    }
    m_spinSound.Stop();
}

SlotResult::SlotResult() {
    Reset();
}

bool SlotResult::AreAllDifferent() const {
    if (m_marks[0] != m_marks[1] && m_marks[1] != m_marks[2] && m_marks[2] != m_marks[0]) {
        return true;
    }
    return false;
}

/* An ordinary member function: the PS2 release (SLUS-21261) calls it (0x611140, between SelectSlot
 * and AreAllDifferent there), and this compiler expands it in Update, its only caller. */
void SlotManager::ChooseMarks() {
    for (int i = 0; i < 2; i++) {
        /* Picks one of the side's marks that is still unused, or any of the side's marks when all
         * of them were used. bits is never 0: when SelectSlot empties a side's mask it refills it
         * from s_initialMasks without the mark just used, which leaves at least two bits. */
        u32 bits = m_unusedMarkMask & m_uEnableMarkBit[i];
        if (bits == 0) {
            bits = m_uEnableMarkBit[i];
        }
        SlotMark candidates[5];
        int count = 0;
        for (int bit = 0; bit < 5; bit++) {
            if (bits & (1 << bit)) {
                candidates[count] = static_cast<SlotMark>(bit);
                count++;
            }
        }
        u32 index = RandomInt(count);
        //! @bug RandomInt can return count itself (its float rounds up to 1), and the
        //! original then reads candidates[count], a slot this loop never set (USA (GUPE8P)
        //! 0x80313D90, Japan (GUPJ8P) 0x80314338, PAL (GUPP8P) 0x803153E0). The value can
        //! later become a shift count or a table index. Portable builds take the last
        //! candidate instead; count is at least 1 because bits is never 0.
#ifndef SHADOW_MATCHING
        if (index >= static_cast<u32>(count)) {
            index = count - 1;
        }
#endif
        m_selectedMark[i] = candidates[index];
    }
}

void SlotManager::SelectSlot(SlotId slot, SlotSide side, SlotMark mark) {
    m_mech->m_slotSelectedThisFrame = true;
    if (mark != SLOT_MARK_NONE) {
        m_selectedMark[side] = mark;
    }
    if (m_spinningMask == 7) {
        /* The first switch of the round: bomb or missile is given to the other side too. */
        if (m_selectedMark[side] == SLOT_MARK_BOMB || m_selectedMark[side] == SLOT_MARK_MISSILE) {
            m_selectedMark[side == SLOT_SIDE_PLAYER ? SLOT_SIDE_BOSS : SLOT_SIDE_PLAYER] =
                m_selectedMark[side];
        }
    }
    m_spinningMask &= ~(1 << slot);
    m_result.m_marks[slot] = m_selectedMark[side];
    m_result.m_side = side;
    m_switches[slot]->StopAt(m_selectedMark[side]);
    if (m_spinningMask == 0 && m_result.IsComplete()) {
        m_unusedMarkMask &= ~(1 << m_selectedMark[side]);
        for (int i = 0; i < 2; i++) {
            m_uEnableMarkBit[i] &= ~(1 << m_selectedMark[side]);
            if (m_uEnableMarkBit[i] == 0) {
                m_uEnableMarkBit[i] = ~(1 << m_selectedMark[side]) & s_initialMasks[i];
            }
        }
    }
}

void SlotManager::ResetSlots() {
    m_spinningMask = 7;
    for (int i = 0; i < 3; i++) {
        m_switches[i]->Reset();
    }
    m_result.Reset();
}

SlotId SlotManager::GetFirstSpinningSlot() {
    for (int i = 0; i < 3; i++) {
        if (m_spinningMask & (1 << i)) {
            return static_cast<SlotId>(i);
        }
    }
    return SLOT_0;
}

void SlotManager::Update() {
    switch (m_state) {
    case STATE_START:
        m_reaction = SLOT_REACTION_NONE;
        m_state = STATE_NEW_ROUND;
        break;
    case STATE_NEW_ROUND:
        m_spinSound.Stop();
        ResetSlots();
        ChooseMarks();
        OpenDisplay();
        m_reaction = SLOT_REACTION_PENDING;
        m_state = STATE_SPIN;
        /* Falls through to STATE_SPIN in the same call (the original has no break here). */
    case STATE_SPIN:
        if (m_spinSound.m_owner == 0) {
            m_spinSound = m_mech->GetEffectController()->PlayLoopSound(SE_ZF049_SLOTROLL_LP);
        }
        if (m_spinningMask == 0) {
            m_spinSound.Stop();
            m_waitTimer = 1.0f;
            m_state = STATE_WAIT;
        }
        break;
    case STATE_WAIT:
        if (!m_mech->IsPlayingHalfHealthEvent()) {
            if ((m_waitTimer -= m_mech->GetDeltaTime()) < 0.0f) {
                if (m_result.IsComplete()) {
                    /* All three switches have the same mark. */
                    SlotMark mark = m_result.m_marks[0];
                    m_reaction = s_reactionTables[m_result.m_side][mark];
                    m_display->ShowResult(m_result.m_marks[0], m_result.m_side);
                    m_mech->GetEffectController()->PlaySound2D(SE_ZF052_SLOTCOOL);
                } else {
                    m_reaction = SLOT_REACTION_BREAK_TIME;
                    m_mech->GetEffectController()->PlaySound2D(SE_ZF053_SLOTBOO);
                }
                m_mech->HandleSlotReaction();
                m_state = STATE_DONE;
            }
        }
        break;
    case STATE_DONE:
        break;
    }
    for (int i = 0; i < 3; i++) {
        m_switches[i]->Update();
        SetDisplayReelPosition(static_cast<SlotId>(i), m_switches[i]->m_reelPos);
    }
}

void SlotManager::StopSlotByPlayer(SlotId slot) {
    SelectSlot(slot, SLOT_SIDE_PLAYER, SLOT_MARK_NONE);
}

void SlotManager::StartNewRound() {
    m_state = STATE_NEW_ROUND;
}

void SlotManager::SetDisplayReelPosition(SlotId slot, float value) {
    if (m_display) {
        m_display->SetReelPosition(slot, value);
    }
}

void SlotManager::OpenDisplay() {
    if (m_display) {
        m_display->Open();
    }
}

void SlotManager::HideDisplay() {
    m_display->Hide();
}

} // namespace EggLastMech
