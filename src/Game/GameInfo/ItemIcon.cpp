/* ItemIcon (file name inferred from the class names in the RTTI strings, ItemIcon::Icon,
 * ItemIcon::ManagerUnit and ItemIcon::ManagerTask). The icons that show, for each of the two
 * players, which items they just picked up: the singleton Manager holds a manager unit per player,
 * each unit a row of icons drawn on a render layer, and a task that updates the units each frame.
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */
#include <vector>
#include "Game/GameInfo/ItemIcon.h"
#include "Game/System/Render.h"
#include "Game/Math/ColorARGB.h"
#include "Game/System/Task.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Camera/CameraScreen.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <cstring>

namespace ItemIcon {

class ManagerUnit;

/* The update task of the item icons (class name from RTTI; the task name is "ItemIconManager").
 * Its update advances the manager units and its destructor tells the singleton that it is gone
 * (Manager::Finalize). */
class ManagerTask : public Task {
  public:
    ManagerTask(Task *parent);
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

/* The row of icons of one player (class name from RTTI; method and member names inferred). Adding
 * an icon restarts a timer; the row is cleared when the timer runs out (it counts down only while
 * the running stage action is StageAction::Play, StageAction::Pause or StageAction::Dead and the
 * game is not paused) or when another action runs. */
class ManagerUnit {
  public:
    ManagerUnit(int player);
    ~ManagerUnit();

    void AddIcon(int type);
    void Clear();
    void Update(float dt);

    /* 0x00 */ int m_player;
    /* Seconds left before the row is cleared. */
    /* 0x04 */ float m_timer;
    /* 0x08 */ std::vector<boost::shared_ptr<Icon> > m_icons;
};
CHECK_SIZEOF(ManagerUnit, 0x14);

} // namespace ItemIcon

using ItemIcon::Icon;
using ItemIcon::Manager;
using ItemIcon::ManagerSingleton;
using ItemIcon::ManagerTask;
using ItemIcon::ManagerUnit;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::Get2DDrawRectangle;

namespace ScreenType = SonicteamUSA::System::Camera::ScreenType;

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

/* Creates the icon's layer in RenderLevel_SpriteBack and binds Draw to it. The bound callback keeps
 * this icon's raw pointer, so the icon must stay alive while the layer can still draw. */
Icon::Icon(ManagerUnit *unit, int type, int index) : m_unit(unit), m_type(type), m_index(index) {
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteBack));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Icon::Draw, this, _1));
}

Icon::~Icon() {}

/* Draws the icon as a 48-unit textured quad, 372 units below the top of its player's screen and
 * with the row about centred on the screen (26 units per icon against a 50-unit spacing), fading
 * out over the row's last 0.2 seconds. Does nothing while the running stage action is
 * StageAction::Pause or when the player has no screen. Requires m_unit to be live (the unit owns
 * its icons), m_type in 0..9 (CreateIcon checks it) and m_unit->m_timer >= 0 (the update clears the
 * row as soon as the timer goes below 0, so the alpha stays in 0..255). The vertices are shared by
 * all icons; their u and v are set once by the singleton's constructor. */
void Icon::Draw(RednerDrawArgs &) {
    if (StageActionManager::Instance()->m_actionId == StageAction::Pause) {
        return;
    }
    int screenType = CameraScreenManager::Instance()->GetUserScreenType(m_unit->m_player);
    if (screenType == ScreenType::None) {
        return;
    }

    const Rect<int> rect = *Get2DDrawRectangle(screenType);
    float x = 0.5f * rect.size.w + rect.GetX();
    float y = 372.0f + rect.GetY();
    /* The icons are 50 units apart; the row starts left of the centre. */
    float rowStart = -(26.0f * (m_unit->m_icons.size() - 1.0f));
    x += rowStart + 50.0f * m_index;

    ColorARGB color(0xFF, 0xFF, 0xFF, 0xFF);
    if (m_unit->m_timer < 0.2f) {
        color.alpha = 255.0f * (m_unit->m_timer / 0.2f);
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(rwBLENDSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(rwBLENDINVSRCALPHA));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, reinterpret_cast<void *>(TRUE));
    if (s_dictionary) {
        RwTexDictionarySetCurrent(s_dictionary);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, s_rasters[m_type]);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, reinterpret_cast<void *>(rwFILTERLINEAR));
    }

    for (int i = 0; i < 4; i++) {
        s_vertices[i].r = color.red;
        s_vertices[i].g = color.green;
        s_vertices[i].b = color.blue;
        s_vertices[i].a = color.alpha;
        s_vertices[i].x = 24.0f * s_corners[i][0] + x;
        s_vertices[i].y = 24.0f * s_corners[i][1] + y;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, s_vertices, 4);
}

ManagerUnit::ManagerUnit(int player) : m_player(player) {
    m_icons.reserve(16);
}

ManagerUnit::~ManagerUnit() {
    Clear();
}

/* Counts the timer down by dt (not while the tasks are paused) while the running stage action is
 * StageAction::Play, StageAction::Pause or StageAction::Dead, and clears the row when it runs out
 * or in any other action. Does nothing for an empty row. */
void ManagerUnit::Update(float dt) {
    if (!m_icons.empty()) {
        StageAction::ActionId action = StageActionManager::Instance()->m_actionId;
        if (action != StageAction::Play && action != StageAction::Dead &&
            action != StageAction::Pause) {
            Clear();
        } else {
            if (!g_tasksPaused) {
                m_timer -= dt;
            }
            if (m_timer < 0.0f) {
                Clear();
                return;
            }
        }
    }
}

/* Adds an icon of the type at the end of the row and restarts the timer. */
void ManagerUnit::AddIcon(int type) {
    m_timer = 2.2f;
    m_icons.push_back(boost::shared_ptr<Icon>(new Icon(this, type, m_icons.size())));
}

/* Removes all icons (destroying them and their layers) and zeroes the timer. */
void ManagerUnit::Clear() {
    m_icons.clear();
    m_timer = 0.0f;
}

ManagerTask::ManagerTask(Task *parent) : Task(parent) {
    m_name = "ItemIconManager";
}

ManagerTask::~ManagerTask() {
    ManagerSingleton::Instance()->Finalize();
}

void ManagerTask::Update(float dt) {
    ManagerSingleton::Instance()->Update(dt);
}

/* Clears the textures, sets the texture coordinates of the shared quad and creates a manager
 * unit for each of the two players. The task is created later by Initialize. */
Manager::Manager() : m_task(NULL) {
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

Manager::~Manager() {
    m_units.clear();
    memset(s_rasters, 0, sizeof(s_rasters));
    s_dictionary = NULL;
}

/* Creates the update task under the PostManager root. The task is not deleted here: the task tree
 * owns it, and its destructor calls Finalize. m_task stays null if the allocation fails. */
void Manager::Initialize() {
    m_task = new ManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager));
}

/* Called by the task's destructor: clears every row, forgets the textures (the dictionary is
 * reloaded on the next icon) and the task. */
void Manager::Finalize() {
    Clear();
    memset(s_rasters, 0, sizeof(s_rasters));
    s_dictionary = NULL;
    m_task = NULL;
}

/* Shows the icon of an item that a player has got (called by GetItemCommand). Rings have one for 5,
 * 10 and 20; the gauges, which have none, and rings in any other number give -1, which CreateIcon
 * ignores. */
void Manager::CreateIconForItem(int playerIdx, ItemKind item, int count) {
    int type = -1;
    switch (item) {
    case ITEM_RING:
        if (count == 5) {
            type = 0;
        } else if (count == 10) {
            type = 1;
        } else if (count == 20) {
            type = 2;
        }
        break;
    case ITEM_BARRIER:
        type = 3;
        break;
    case ITEM_HEAT_BARRIER:
        type = 4;
        break;
    case ITEM_MAGNET_BARRIER:
        type = 5;
        break;
    case ITEM_UNBEATEN:
        type = 6;
        break;
    case ITEM_RECOVER:
        type = 9;
        break;
    case ITEM_1UP:
        type = 8;
        break;
    case ITEM_BLANK:
        type = 7;
        break;
    }
    CreateIcon(playerIdx, type);
}

/* Adds an icon of type (0 to 9) to the player's (0 or 1) row; other values are ignored. Loads
 * the icon textures on first use and does nothing while the dictionary is not loaded. A texture
 * that is missing from the dictionary leaves its raster null. */
void Manager::CreateIcon(int player, int type) {
    if (0 <= player && player < 2 && type > -1 && type < 10) {
        if (!s_dictionary) {
            s_dictionary = static_cast<RwTexDictionary *>(
                ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, s_dictionaryName));
            if (s_dictionary) {
                for (int i = 0; i < 10; i++) {
                    RwTexture *texture =
                        RwTexDictionaryFindNamedTexture(s_dictionary, s_textureNames[i]);
                    if (texture) {
                        s_rasters[i] = texture->raster;
                    }
                }
            } else {
                return;
            }
        }
        m_units.at(player)->AddIcon(type);
    }
}

/* Clears the rows of both players. */
void Manager::Clear() {
    for (std::vector<boost::shared_ptr<ManagerUnit> >::iterator it = m_units.begin();
         it != m_units.end(); it++) {
        (*it)->Clear();
    }
}

/* Advances the rows of both players by dt. */
void Manager::Update(float dt) {
    for (std::vector<boost::shared_ptr<ManagerUnit> >::iterator it = m_units.begin();
         it != m_units.end(); it++) {
        (*it)->Update(dt);
    }
}
