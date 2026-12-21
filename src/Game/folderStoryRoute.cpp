/* folderStoryRoute (class name from RTTI): the story route chart of the pause screen. File name
 * inferred from the class. Method names are placeholders. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/folderStoryRoute.h"
#include <cstdio>
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* A stage or boss node of the "SRIconsBG" scene. A stage has the number of its record and -1
 * for the bit; a boss has -1 for the record and the number of its bit in
 * UnkObject_801E5614::field_0x16E0. */
struct RouteIcon {
    /* 0x0 */ s32 record;
    /* 0x4 */ s32 bit;
    /* 0x8 */ const char *node;
};

static const RouteIcon lbl_804B4738[0x20] = {
    {5, -1, "0100"},  {6, -1, "0200"},  {7, -1, "0201"},  {8, -1, "0202"},  {9, -1, "0300"},
    {10, -1, "0301"}, {11, -1, "0302"}, {12, -1, "0400"}, {13, -1, "0401"}, {14, -1, "0402"},
    {15, -1, "0403"}, {16, -1, "0404"}, {17, -1, "0500"}, {18, -1, "0501"}, {19, -1, "0502"},
    {20, -1, "0503"}, {21, -1, "0504"}, {22, -1, "0600"}, {23, -1, "0601"}, {24, -1, "0602"},
    {25, -1, "0603"}, {26, -1, "0604"}, {-1, 0, "1"},     {-1, 1, "2"},     {-1, 2, "3"},
    {-1, 3, "4"},     {-1, 4, "5"},     {-1, 5, "6"},     {-1, 6, "7"},     {-1, 7, "8"},
    {-1, 8, "9"},     {-1, 9, "10"},
};

/* A line node of the "StoryRoute" scene. A line to a boss has -1 for the record and the part and
 * the number of the boss's bit; a line between stages has the number of the first stage's record,
 * the index of that record's part and -1 for the bit. */
struct RouteLine {
    /* 0x0 */ s32 record;
    /* 0x4 */ s32 part;
    /* 0x8 */ s32 bit;
    /* 0xC */ const char *node;
};

static const RouteLine lbl_804B4AE0[0x37] = {
    {-1, -1, 0, "hsline"},      {-1, -1, 1, "hsline2"},     {-1, -1, 2, "hsline3"},
    {-1, -1, 3, "hsline4"},     {-1, -1, 4, "hsline5"},     {-1, -1, 5, "hsline6"},
    {-1, -1, 6, "hsline7"},     {-1, -1, 7, "hsline8"},     {-1, -1, 8, "hsline9"},
    {-1, -1, 9, "hsline10"},    {5, 0, -1, "line100-200"},  {5, 1, -1, "line100-201"},
    {5, 2, -1, "line100-202"},  {6, 0, -1, "line200-300"},  {6, 2, -1, "line200-301"},
    {7, 0, -1, "line201-300"},  {7, 1, -1, "line201-301"},  {7, 2, -1, "line201-302"},
    {8, 0, -1, "line202-301"},  {8, 2, -1, "line202-302"},  {9, 0, -1, "line300-400"},
    {9, 1, -1, "line300-401"},  {9, 2, -1, "line300-402"},  {10, 0, -1, "line301-401"},
    {10, 1, -1, "line301-402"}, {10, 2, -1, "line301-403"}, {11, 0, -1, "line302-402"},
    {11, 1, -1, "line302-403"}, {11, 2, -1, "line302-404"}, {12, 0, -1, "line400-500"},
    {12, 2, -1, "line400-501"}, {13, 0, -1, "line401-500"}, {13, 1, -1, "line401-501"},
    {13, 2, -1, "line401-502"}, {14, 0, -1, "line402-501"}, {14, 1, -1, "line402-502"},
    {14, 2, -1, "line402-503"}, {15, 0, -1, "line403-502"}, {15, 1, -1, "line403-503"},
    {15, 2, -1, "line403-504"}, {16, 0, -1, "line404-503"}, {16, 2, -1, "line404-504"},
    {17, 0, -1, "line500-600"}, {17, 1, -1, "line500-601"}, {18, 0, -1, "line501-600"},
    {18, 1, -1, "line501-601"}, {18, 2, -1, "line501-602"}, {19, 0, -1, "line502-601"},
    {19, 1, -1, "line502-602"}, {19, 2, -1, "line502-603"}, {20, 0, -1, "line503-602"},
    {20, 1, -1, "line503-603"}, {20, 2, -1, "line503-604"}, {21, 1, -1, "line504-603"},
    {21, 2, -1, "line504-604"},
};

/* The icon node and its shadow node of the "SRIcons" scene for the three entries of the current
 * record. */
struct RouteMarker {
    /* 0x0 */ const char *node;
    /* 0x4 */ const char *shadow;
};

static RouteMarker lbl_805224D8[3] = {
    {"dark", "dark_shadow"},
    {"normal", "normal_shadow"},
    {"hero", "hero_shadow"},
};

bool UnkFlags_800BBDD8::fn_800BBDD8(int bit) const {
    return (field_0x0 & (1 << bit)) != 0;
}

/* Constructs the members, copies field_0x30 and field_0x34 of the object of fn_800BADE8, takes
 * the scenes from the project, puts each of the three scenes at the end of its motion and starts
 * in state 0. */
folderStoryRoute::folderStoryRoute(CProject *project) : field_0x50(0) {
    TPauseManager *object = fn_800BADE8();

    field_0x44 = object->field_0x30;
    field_0x48 = object->field_0x34;
    fn_800BBA1C(project);
    m_storyRoute.fn_8003D9B0();
    m_iconsBG.fn_8003D9B0();
    m_icons.fn_8003D9B0();
    m_state = 0;
}

folderStoryRoute::~folderStoryRoute() {}

/* Creates the "Root/StoryRoute" scenes and, when that gives a scene list, takes the three scenes
 * from it. */
void folderStoryRoute::fn_800BBA1C(CProject *project) {
    m_scenes = project->fn_8036D2FC("Root/StoryRoute", 0);

    if (m_scenes != RCPtr<CSceneList>(0)) {
        m_storyRoute.fn_800BAC10(m_scenes->fn_8036F470("StoryRoute"));
        m_iconsBG.fn_800BAC10(m_scenes->fn_8036F470("SRIconsBG"));
        m_icons.fn_800BAC10(m_scenes->fn_8036F470("SRIcons"));
    }
}

/* Sets the pattern and the colour of each icon node that the "SRIconsBG" scene has. A stage whose
 * record number is among the object's used record numbers (field_0x4) gets pattern 1. Any
 * other stage gets pattern 0, and colour 0x828296FF on its four corners when the byte at 0x0 of
 * all three parts of its record is clear. A boss gets pattern 0, and that colour when its bit is
 * clear. */
void folderStoryRoute::fn_800BB7A4() {
    /* A constant of the function (inferred): the original passes the address of one read-only
     * word, which .sdata2 holds among this function's constants. */
    static const u32 dimmed = 0x828296FF;
    UnkObject_800BB74C *object = fn_800BB74C();

    for (int i = 0; i < 0x20; i++) {
        const RouteIcon *icon = &lbl_804B4738[i];
        RCPtr<CNode> node = m_iconsBG.fn_8003CBEC()->fn_803666B4(icon->node);

        if (node != RCPtr<CNode>(0)) {
            if (icon->bit == -1) {
                int index;

                for (index = 0; index <= object->field_0x0.field_0x30.field_0x0; index++) {
                    if (object->field_0x0.field_0x30.field_0x4[index] == icon->record) {
                        break;
                    }
                }

                if (index <= object->field_0x0.field_0x30.field_0x0) {
                    node->SetPattern(1);
                } else {
                    node->SetPattern(0);

                    const UnkRecord_801E5684 *record =
                        &object->field_0x0.field_0x30.field_0x78[icon->record];

                    if (!record->field_0x4[2].field_0x0 && !record->field_0x4[1].field_0x0 &&
                        !record->field_0x4[0].field_0x0) {
                        for (int corner = 0; corner < 4; corner++) {
                            node->SetColor(corner, dimmed);
                        }
                    }
                }
            } else {
                node->SetPattern(0);

                if (!object->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(icon->bit)) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, dimmed);
                    }
                }
            }
        }
    }
}

/* Returns the object, constructing it on first use (placeholder name). Its code is between
 * fn_800BB3B4 and fn_800BB7A4, which a definition here gives; that it belongs to this file is
 * inferred from that and from the object's place in the file's .bss. */
UnkObject_800BB74C *fn_800BB74C(void) {
    if (lbl_805EE014 == 0) {
        static UnkObject_800BB74C object;

        lbl_805EE014 = &object;
    }
    return lbl_805EE014;
}

/* Colours the line nodes that the "StoryRoute" scene has: 0x5499DBC0 on the four corners when the
 * byte at 0x0 of the line's part of its record is non-zero or, for a line to a boss, when its
 * bit is set, otherwise 0x96969680. Then, for the object's used record numbers (field_0x4)
 * that are 0x1B or below, takes field_0x0 of the word's record in the constant table and, from
 * the second such word on, colours the node "line%3d-%3d", named by that value of the previous
 * such word and of this one, 0xFFFFFFC0 when the scene has it. */
void folderStoryRoute::fn_800BB3B4() {
    /* Constants of the function (inferred, as in fn_800BB7A4). */
    static const u32 lit = 0x5499DBC0;
    static const u32 unlit = 0x96969680;
    static const u32 passed = 0xFFFFFFC0;
    UnkObject_800BB74C *object = fn_800BB74C();

    for (int i = 0; i < 0x37; i++) {
        const RouteLine *line = &lbl_804B4AE0[i];
        RCPtr<CNode> node = m_storyRoute.fn_8003CBEC()->fn_803666B4(line->node);

        if (node != RCPtr<CNode>(0)) {
            if (line->bit == -1) {
                if (object->field_0x0.field_0x30.field_0x78[line->record]
                        .field_0x4[line->part]
                        .field_0x0) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, lit);
                    }
                } else {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, unlit);
                    }
                }
            } else {
                if (object->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(line->bit)) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, lit);
                    }
                } else {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, unlit);
                    }
                }
            }
        }
    }

    int index = 0;
    int number;
    int previous = -1;

    while (index <= object->field_0x0.field_0x30.field_0x0) {
        number = object->field_0x0.field_0x30.field_0x4[index];

        if (number > 0x1B) {
            index++;
            continue;
        }

        /* Matching workaround: two statements stand for a lookup through the object
         * (fn_800B74B4()->record(number), inferred): the original calls fn_800B74B4, discards the
         * result and indexes the table. Its class is only declared (layout and size unknown), so
         * it cannot have the member here. Revisit when UnkObject_800B74B4 is defined. */
        fn_800B74B4();
        int stage = lbl_804C4A18[number].field_0x0;

        if (previous != -1) {
            char name[0x18];

            sprintf(name, "line%3d-%3d", previous, stage);

            RCPtr<CNode> node = m_storyRoute.fn_8003CBEC()->fn_803666B4(name);

            if (node != RCPtr<CNode>(0)) {
                for (int corner = 0; corner < 4; corner++) {
                    node->SetColor(corner, passed);
                }
            }
        }

        previous = stage;
        index++;
    }
}

/* Places the three markers of the "SRIcons" scene. For each of the three entries of the record at
 * index lbl_8057D6A0.field_0xA8.field_0x4 of lbl_804C4A18: when lbl_8057D6A0.field_0xA8.field_0x0
 * is 600 or more it hides the entry's icon and shadow nodes. Otherwise it takes the record that
 * the entry's first word numbers and, when bit 0x1 of that record's field_0x8 is set, the record
 * that the same entry of that record numbers; then it moves the icon node to the node named by
 * the record's field_0x0 as four digits, and the shadow node 2 further in both directions, when
 * the scene has that node.
 *
 * Neither lookup checks its index, and nothing here ties field_0x0 to the record that field_0x4
 * selects. In the table, the entries' first words are record indices in the records at indices 5
 * to 34 and -2 in the others (indices 0 to 4 and 35 to 58: stages 0 to 3 and 5, 610 to 618, 710
 * and 800 and up). Starting from the records of stages below 600 among indices 5 to 34, both
 * lookups stay within the table's 0x3B records; for the records at indices 0 to 4 the first
 * lookup would take index -2. */
void folderStoryRoute::fn_800BAF94() {
    int current = lbl_8057D6A0.field_0xA8.field_0x4;

    /* Matching workaround: here and twice below, a call of fn_800B74B4 whose result is unused and
     * an indexing of the table stand for a lookup through the object
     * (fn_800B74B4()->record(number), inferred), as in fn_800BB3B4. In the loop the original
     * computes the marker's record address before the test of field_0x0, even when the entry's
     * first word is -2 (as in stages 0 to 3 and 5, 610 to 618, 710 and 800 and up). The original
     * tests the address of the record it will draw for null. Revisit when UnkObject_800B74B4 is
     * defined. */
    fn_800B74B4();
#ifndef SHADOW_MATCHING
    const int tableSize = static_cast<int>(sizeof(lbl_804C4A18) / sizeof(lbl_804C4A18[0]));
    if (current < 0 || current >= tableSize) {
        return;
    }
#endif
    const UnkRecord_80176C3C *record = &lbl_804C4A18[current];

    for (int i = 0; i < 3; i++) {
        int next = record->field_0x1C[i][0];

        fn_800B74B4();
        //! @bug The original forms &lbl_804C4A18[next] before the >= 600 check, even when next
        //! is -2 (indices 0 to 4 and 35 to 58 of lbl_804C4A18, forming an out-of-bounds pointer
        //! before the table). Builds without SHADOW_MATCHING form target only on the < 600 branch
        //! and bounds-check the table indices.
#ifdef SHADOW_MATCHING
        const UnkRecord_80176C3C *target = &lbl_804C4A18[next];
#endif

        if (lbl_8057D6A0.field_0xA8.field_0x0 >= 600) {
            RCPtr<CNode> node;

            node = m_icons.fn_8003CBEC()->fn_803666B4(lbl_805224D8[i].node);
            node->SetHidden(1);
            node = m_icons.fn_8003CBEC()->fn_803666B4(lbl_805224D8[i].shadow);
            node->SetHidden(1);
        } else {
#ifdef SHADOW_MATCHING
            if (target->field_0x8 & 1) {
                next = target->field_0x1C[i][0];
                fn_800B74B4();
                target = &lbl_804C4A18[next];
            }
#else
            const UnkRecord_80176C3C *target =
                (next >= 0 && next < tableSize) ? &lbl_804C4A18[next] : 0;

            if (target != 0 && (target->field_0x8 & 1)) {
                next = target->field_0x1C[i][0];
                fn_800B74B4();
                target = (next >= 0 && next < tableSize) ? &lbl_804C4A18[next] : 0;
            }
#endif

            if (target != 0) {
                char name[0x18];

                sprintf(name, "%04d", static_cast<int>(target->field_0x0));

                RCPtr<CNode> place = m_icons.fn_8003CBEC()->fn_803666B4(name);

                if (place != RCPtr<CNode>(0)) {
                    RCPtr<CNode> node;

                    node = m_icons.fn_8003CBEC()->fn_803666B4(lbl_805224D8[i].node);
                    node->SetTranslation(place->GetTranslation());
                    node = m_icons.fn_8003CBEC()->fn_803666B4(lbl_805224D8[i].shadow);
                    node->SetTranslation(2.0f + place->GetTranslation().x,
                                         2.0f + place->GetTranslation().y);
                }
            }
        }
    }
}

/* State 0 opens when the object's field_0x30 is 4: it calls field_0x50's fn_801ABDB8, queues
 * the opening motions and sets up the icons, the lines and the markers. States 1 and 3 wait until
 * the "StoryRoute" scene has nothing queued and its motion is over, then go to state 2 and state
 * 0. State 2 queues the closing motions and goes to state 3 when field_0x30 is no longer 4.
 * Every call then updates the three scenes and returns whether any update returned true. */
bool folderStoryRoute::fn_800BADF0() {
    switch (m_state) {
    case 0:
        if (lbl_805EF9F4->field_0x30 == 4) {
            field_0x44 = lbl_805EF9F4->field_0x30;
            field_0x50.fn_801ABDB8();
            m_storyRoute.fn_8003DA58("Open", 1);
            m_iconsBG.fn_8003DA58("SRIconsOpen", 1);
            m_icons.fn_8003DA58("SRIconsOpen", 1);
            fn_800BB7A4();
            fn_800BB3B4();
            fn_800BAF94();
            m_state = 1;
        }
        break;
    case 1:
        if (m_storyRoute.fn_8003DBB0()) {
            m_state = 2;
        }
        break;
    case 2:
        if (lbl_805EF9F4->field_0x30 != 4) {
            field_0x44 = lbl_805EF9F4->field_0x30;
            m_storyRoute.fn_8003DA58("Close", 1);
            m_iconsBG.fn_8003DA58("SRIconsClose", 1);
            m_icons.fn_8003DA58("SRIconsClose", 1);
            m_state = 3;
        }
        break;
    case 3:
        if (m_storyRoute.fn_8003DBB0()) {
            field_0x44 = lbl_805EF9F4->field_0x30;
            m_state = 0;
        }
        break;
    }

    int count = m_storyRoute.fn_8003D914(false);

    count += m_iconsBG.fn_8003D914(false);
    count += m_icons.fn_8003D914(false);
    return count != 0;
}

/* Matching workaround: enable automatic inlining for the deferred templates. The tree cleanup
 * at USA (GUPE8P) 0x800BBDF4 expands one recursive level (252 bytes, 112 without it). Enabling
 * it for the whole file grows fn_800BB7A4 from 632 to 688 bytes.
 * Revisit when the original MSL settings are known. */
#pragma auto_inline on
