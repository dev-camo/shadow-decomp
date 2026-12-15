#include "Game/MaterialBlink.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_80027D5C.h"

namespace {

/* MaterialBlinkTask (class name from RTTI, in this file's unnamed namespace): a task that makes a
 * model part blink in a colour. On odd frames (bit 0 of the frame counter at 0x88 of
 * lbl_8057D6A0) it writes the colour into the part's parameters and on even ones it restores
 * (-1, -1, -1), which leaves the material colour unchanged. While the task tree is paused it keeps
 * the colour restored and m_time does not run down; it finishes after m_time seconds (names
 * inferred from its bodies). */
class MaterialBlinkTask : public Task {
  public:
    MaterialBlinkTask(Task *parent, Unk801A35ACParameters *parameters, float red, float green,
                      float blue, float time);
    virtual ~MaterialBlinkTask();
    virtual void Update(float dt);

  private:
    void ApplyColor();
    void ResetColor();

    /* 0x28 */ Unk801A35ACParameters *m_parameters;
    /* 0x2C */ float m_red;
    /* 0x30 */ float m_green;
    /* 0x34 */ float m_blue;
    /* 0x38 */ float m_time;
};
CHECK_SIZEOF(MaterialBlinkTask, 0x40);

MaterialBlinkTask::MaterialBlinkTask(Task *parent, Unk801A35ACParameters *parameters, float red,
                                     float green, float blue, float time)
    : Task(parent), m_parameters(parameters) {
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
    if (lbl_805EE1DC || !(lbl_8057D6A0.field_0x88.field_0x0 & 1)) {
        blink = false;
    }
    if (blink) {
        ApplyColor();
    } else {
        ResetColor();
    }

    if (!lbl_805EE1DC) {
        m_time -= dt;
        if (m_time <= 0.0f) {
            Finish();
        }
    }
}

void MaterialBlinkTask::ResetColor() {
    m_parameters->SetColor(-1.0f, -1.0f, -1.0f);
}

void MaterialBlinkTask::ApplyColor() {
    m_parameters->SetColor(m_red, m_green, m_blue);
}

} // namespace

Task *fn_80336888(Task *parent, Unk801A35ACParameters *parameters, float red, float green,
                  float blue, float time) {
    return new MaterialBlinkTask(parent, parameters, red, green, blue, time);
}
