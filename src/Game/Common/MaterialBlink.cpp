#include "Game/Common/MaterialBlink.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/System/MaterialParam.h"

namespace {

/* MaterialBlinkTask (class name from RTTI, in this file's unnamed namespace): a task that makes a
 * model part blink in a colour. On odd frames (g_gameState.clock.frameCount) it writes the colour
 * into the part's parameters and on even ones it restores (-1, -1, -1), which leaves the material
 * colour unchanged. While the task tree is paused it keeps the colour restored and m_time does not
 * run down; it finishes after m_time seconds (names inferred from its bodies). */
class MaterialBlinkTask : public Task {
  public:
    MaterialBlinkTask(Task *parent, MaterialParam *parameters, float red, float green, float blue,
                      float time);
    virtual ~MaterialBlinkTask();
    virtual void Update(float dt);

  private:
    void ApplyColor();
    void ResetColor();

    /* 0x28 */ MaterialParam *m_materialParam;
    /* 0x2C */ float m_red;
    /* 0x30 */ float m_green;
    /* 0x34 */ float m_blue;
    /* 0x38 */ float m_time;
};
CHECK_SIZEOF(MaterialBlinkTask, 0x40);

MaterialBlinkTask::MaterialBlinkTask(Task *parent, MaterialParam *parameters, float red,
                                     float green, float blue, float time)
    : Task(parent), m_materialParam(parameters) {
    m_name = "MaterialBlink";
    m_red = red;
    m_green = green;
    m_blue = blue;
    m_time = time;
    SetUpdateWhilePaused();
}

MaterialBlinkTask::~MaterialBlinkTask() {
    ResetColor();
}

void MaterialBlinkTask::Update(float dt) {
    /* Apply the colour on odd frames and reset it on even ones. While the task tree is paused the
     * colour stays reset and the time does not run down. */
    bool blink = true;
    if (g_tasksPaused || !(g_gameState.clock.frameCount & 1)) {
        blink = false;
    }
    if (blink) {
        ApplyColor();
    } else {
        ResetColor();
    }

    if (!g_tasksPaused) {
        m_time -= dt;
        if (m_time <= 0.0f) {
            Finish();
        }
    }
}

void MaterialBlinkTask::ResetColor() {
    m_materialParam->SetColor(-1.0f, -1.0f, -1.0f);
}

void MaterialBlinkTask::ApplyColor() {
    m_materialParam->SetColor(m_red, m_green, m_blue);
}

} // namespace

Task *CreateMaterialBlink(Task *parent, MaterialParam *parameters, float red, float green,
                          float blue, float time) {
    return new MaterialBlinkTask(parent, parameters, red, green, blue, time);
}
