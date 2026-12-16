/* ItemIcon (file name inferred from the class names in the RTTI strings, ItemIcon::Icon,
 * ItemIcon::ManagerUnit and ItemIcon::ManagerTask). The icons that show, for each of the two
 * players, which items they just picked up: the singleton UnkItemDisplay_8009B6A0 holds a manager
 * unit per player, each unit a row of icons drawn on a render layer, and a task that updates the
 * units each frame. Definitions are in reverse address order because MWCC with -inline deferred
 * emits functions last-defined first.
 *
 * NonMatching in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). All 137 function bodies and the
 * data match after accounting for relocations; four functions are out of place. The original
 * emits clear(), destroy(), the destructor and __data() of the units' vector implementation
 * (USA 0x80347560..0x80347668, 0x108 bytes) at the end, after the icons' vector reserve(); this
 * object emits them right after the units' reserve() (0x80346CBC), so the following 0x798 bytes
 * of template code start 0x108 bytes later (550 differing words in each region's .text, no data
 * difference). The order follows the order in which the compiler instantiates the vector
 * implementation's out-of-line members from <vector>; the include order of this file does not
 * change it. Normal links use the original object. */
#include <vector>
#include "Game/UnkItemDisplay_8009B6A0.h"
#include "Game/Render.h"
#include "Game/DebugDisp.h"
#include "Game/Task.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <cstring>

namespace ItemIcon {

class ManagerUnit;

/* The update task of the item icons (class name from RTTI; the task name is "ItemIconManager").
 * Its update advances the manager units and its destructor tells the singleton that it is gone
 * (fn_80344F24). */
class ManagerTask : public Task {
  public:
    ManagerTask(Task *parent) : Task(parent) {
        m_name = "ItemIconManager";
    }
    virtual ~ManagerTask();
    virtual void Update(float dt);
};

/* One icon of a manager unit (class name from RTTI; member names inferred). It draws itself on its
 * own render layer, at a place given by its index in the unit's row. */
class Icon {
  public:
    Icon(ManagerUnit *unit, int type, int index);
    ~Icon();

    void Draw(RednerDrawArgs &args);

    /* 0x00 */ ManagerUnit *m_unit;
    /* The icon's texture in s_rasters (0 to 9). */
    /* 0x04 */ int m_type;
    /* 0x08 */ int m_index;
    /* 0x0C */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF(Icon, 0x14);

/* The row of icons of one player (class name from RTTI; member names inferred). Adding an icon
 * restarts a timer; the row is cleared when the timer runs out (it only runs while the game
 * state's field_0x8 is 3, 5 or 9 and the game is not paused) or when the game state is another
 * one. */
class ManagerUnit {
  public:
    ManagerUnit(int player);
    ~ManagerUnit();

    void fn_803455BC(int type);
    void fn_80345564();
    void fn_80345888(float dt);

    /* 0x00 */ int m_player;
    /* Seconds left before the row is cleared. */
    /* 0x04 */ float m_timer;
    /* 0x08 */ std::vector<boost::shared_ptr<Icon> > m_icons;
};
CHECK_SIZEOF(ManagerUnit, 0x14);

} // namespace ItemIcon

using ItemIcon::Icon;
using ItemIcon::ManagerTask;
using ItemIcon::ManagerUnit;

/* The texture dictionary of the icons, loaded on first use. */
static const char *s_dictionaryName = "STG_GDT.TXD";
/* The texture names of the ten icon types. */
static const char *s_textureNames[10] = {
    "ob_hni00", "ob_hni01", "ob_hni02", "ob_hni03", "ob_hni04",
    "ob_hni05", "ob_hni06", "ob_hni07", "ob_hni09", "ob_hni08",
};
/* The corners of an icon's quad, in units of its half size. */
static const float s_corners[4][2] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f}};

static RwTexDictionary *s_dictionary;
static RwRaster *s_rasters[10];
static RwIm2DVertex s_vertices[4];

/* Creates the icon's layer under render level 19 and binds Draw to it. The bound callback keeps
 * this icon's raw pointer, so the icon must stay alive while the layer can still draw. */
Icon::Icon(ManagerUnit *unit, int type, int index) : m_unit(unit), m_type(type), m_index(index) {
    m_layer = fn_8004E24C(fn_80046178()->m_levels[19]);
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Icon::Draw, this, _1));
}

/* Matching workaround: auto_inline around the two destructors, the form used for checked_delete
 * chains. The original keeps checked_delete<ItemIcon::Icon> and
 * checked_delete<ItemIcon::ManagerUnit> (USA (GUPE8P) 0x80345828 and 0x8034539C) out of line and
 * has them call these destructors; without the pragma checked_delete is expanded into the
 * deleters' operator() (measured). Revisit with the destructor pragma decision. */
#pragma auto_inline on
Icon::~Icon() {}
#pragma auto_inline reset

/* Draws the icon as a 48-unit textured quad, 372 units below the top of its player's screen and
 * with the row about centred on the screen (26 units per icon against a 50-unit spacing), fading
 * out over the row's last 0.2 seconds. Does nothing while the game state's field_0x8 is 5 or when
 * the player has no screen. Requires m_unit to be live (the unit owns its icons), m_type in 0..9
 * (fn_80344DA0 checks it) and m_unit->m_timer >= 0 (the update clears the row as soon as the timer
 * goes below 0, so the alpha stays in 0..255). The vertices are shared by all icons; their u and v
 * are set once by the singleton's constructor. */
void Icon::Draw(RednerDrawArgs &) {
    if (fn_80074470()->field_0x8 == 5) {
        return;
    }
    int screen = fn_80271D8C(fn_8000DCC0(), m_unit->m_player);
    if (screen == -1) {
        return;
    }

    UnkRect_80272E94 rect = *fn_80272E7C(screen);
    float x = 0.5f * rect.size.w + fn_8000F850(&rect);
    float y = 372.0f + fn_8000F858(&rect);
    /* The icons are 50 units apart; the row starts left of the centre. */
    float rowStart = -(26.0f * (m_unit->m_icons.size() - 1.0f));
    x += 50.0f * m_index + rowStart;

    UnkDebugColor_802E0E84 color(0xFF, 0xFF, 0xFF, 0xFF);
    if (m_unit->m_timer < 0.2f) {
        color.field_0x0 = 255.0f * (m_unit->m_timer / 0.2f);
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(rwBLENDINVSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, reinterpret_cast<void *>(TRUE));
    if (s_dictionary != NULL) {
        fn_8048D0C4(s_dictionary);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, s_rasters[m_type]);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, reinterpret_cast<void *>(rwFILTERLINEAR));
    }

    for (int i = 0; i < 4; i++) {
        s_vertices[i].emissiveColor.red = color.field_0x1;
        s_vertices[i].emissiveColor.green = color.field_0x2;
        s_vertices[i].emissiveColor.blue = color.field_0x3;
        s_vertices[i].emissiveColor.alpha = color.field_0x0;
        s_vertices[i].x = 24.0f * s_corners[i][0] + x;
        s_vertices[i].y = 24.0f * s_corners[i][1] + y;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, s_vertices, 4);
}

ManagerUnit::ManagerUnit(int player) : m_player(player) {
    m_icons.reserve(16);
}

#pragma auto_inline on
ManagerUnit::~ManagerUnit() {
    fn_80345564();
}
#pragma auto_inline reset

/* Counts the timer down by dt (not while lbl_805EE1DC pauses the game) while the game state's
 * field_0x8 is 3, 5 or 9, and clears the row when it runs out or in any other state. Does
 * nothing for an empty row. */
void ManagerUnit::fn_80345888(float dt) {
    if (!m_icons.empty()) {
        int state = fn_80074470()->field_0x8;
        if (state != 3 && state != 9 && state != 5) {
            fn_80345564();
        } else {
            if (!lbl_805EE1DC) {
                m_timer -= dt;
            }
            if (m_timer < 0.0f) {
                fn_80345564();
            }
        }
    }
}

/* Adds an icon of the type at the end of the row and restarts the timer. */
void ManagerUnit::fn_803455BC(int type) {
    m_timer = 2.2f;
    m_icons.push_back(boost::shared_ptr<Icon>(new Icon(this, type, m_icons.size())));
}

/* Removes all icons (destroying them and their layers) and zeroes the timer. */
void ManagerUnit::fn_80345564() {
    m_icons.clear();
    m_timer = 0.0f;
}

ManagerTask::~ManagerTask() {
    UnkItemDisplaySingleton_8009B6A0::Instance()->fn_80344F24();
}

void ManagerTask::Update(float dt) {
    UnkItemDisplaySingleton_8009B6A0::Instance()->fn_80344C8C(dt);
}

/* Clears the textures, sets the texture coordinates of the shared quad and creates a manager
 * unit for each of the two players. The task is created later by fn_80344F70. */
UnkItemDisplay_8009B6A0::UnkItemDisplay_8009B6A0() : m_task(NULL) {
    s_dictionary = NULL;
    memset(s_rasters, 0, sizeof(s_rasters));
    for (int i = 0; i < 4; i++) {
        s_vertices[i].u = 0.5f * (1.0f + s_corners[i][0]);
        s_vertices[i].v = 0.5f * (1.0f + s_corners[i][1]);
    }
    m_units.reserve(2);
    for (int player = 0; player < 2; player++) {
        m_units.push_back(boost::shared_ptr<ManagerUnit>(new ManagerUnit(player)));
    }
}

UnkItemDisplay_8009B6A0::~UnkItemDisplay_8009B6A0() {
    m_units.clear();
    memset(s_rasters, 0, sizeof(s_rasters));
    s_dictionary = NULL;
}

/* Creates the update task under the task manager's parent for layer 15. The task is not deleted
 * here: the task tree owns it, and its destructor calls fn_80344F24. m_task stays null if the
 * allocation fails. */
void UnkItemDisplay_8009B6A0::fn_80344F70() {
    m_task = new ManagerTask(fn_801EB304(fn_8001C4F8(), 15));
}

/* Called by the task's destructor: clears every row, forgets the textures (the dictionary is
 * reloaded on the next icon) and the task. */
void UnkItemDisplay_8009B6A0::fn_80344F24() {
    fn_80344D4C();
    memset(s_rasters, 0, sizeof(s_rasters));
    s_dictionary = NULL;
    m_task = NULL;
}

/* Shows the icon for an item a player picked up (called by GetItemCommand). Item 0 with a count
 * of 5, 10 or 20 gives icons 0 to 2 and items 1 to 6 and 9 give icons 3, 4, 5, 6, 9, 8 and 7;
 * any other item or count gives -1, which fn_80344DA0 ignores. */
void UnkItemDisplay_8009B6A0::fn_80344E78(int playerIdx, int item, int count) {
    int type = -1;
    switch (item) {
    case 0:
        if (count == 5) {
            type = 0;
        } else if (count == 10) {
            type = 1;
        } else if (count == 20) {
            type = 2;
        }
        break;
    case 1:
        type = 3;
        break;
    case 2:
        type = 4;
        break;
    case 3:
        type = 5;
        break;
    case 4:
        type = 6;
        break;
    case 5:
        type = 9;
        break;
    case 6:
        type = 8;
        break;
    case 9:
        type = 7;
        break;
    }
    fn_80344DA0(playerIdx, type);
}

/* Adds an icon of type (0 to 9) to the player's (0 or 1) row; other values are ignored. Loads
 * the icon textures on first use and does nothing while the dictionary is not loaded. A texture
 * that is missing from the dictionary leaves its raster null. */
void UnkItemDisplay_8009B6A0::fn_80344DA0(int player, int type) {
    if (player >= 0 && player < 2 && type > -1 && type < 10) {
        if (s_dictionary == NULL) {
            s_dictionary = static_cast<RwTexDictionary *>(
                UnkResourceManager_800122D4::Instance()->GetData(0, s_dictionaryName));
            if (s_dictionary != NULL) {
                for (int i = 0; i < 10; i++) {
                    RwTexture *texture = fn_8048CFFC(s_dictionary, s_textureNames[i]);
                    if (texture != NULL) {
                        s_rasters[i] = texture->raster;
                    }
                }
            } else {
                return;
            }
        }
        m_units.at(player)->fn_803455BC(type);
    }
}

/* Clears the rows of both players. */
void UnkItemDisplay_8009B6A0::fn_80344D4C() {
    for (std::vector<boost::shared_ptr<ManagerUnit> >::iterator it = m_units.begin();
         it != m_units.end(); ++it) {
        (*it)->fn_80345564();
    }
}

/* Advances the rows of both players by dt. */
void UnkItemDisplay_8009B6A0::fn_80344C8C(float dt) {
    for (std::vector<boost::shared_ptr<ManagerUnit> >::iterator it = m_units.begin();
         it != m_units.end(); ++it) {
        (*it)->fn_80345888(dt);
    }
}
