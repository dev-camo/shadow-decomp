/* EffectRay methods; class identities come from RTTI, original filename unknown. */
#include "Game/EffectRay.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectRayExecUnit.h"
#include "Game/EffectFileData.h"
#include "Game/EffectPool.h"
#include <cmath>

namespace Effect {
namespace System {

EffectRayExecUnit::EffectRayExecUnit(const EffectRayDefinition *definition, EffectPool *commandPool)
    : m_flags(0), m_elapsed(0.0f), m_length(definition->length), m_width(definition->width),
      m_prev(0), m_next(0), m_command(0), m_commandHead(0), m_commandTail(0),
      m_commandPool(commandPool) {
    m_color[0] = (definition->color[1] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[1] = (definition->color[2] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[2] = (definition->color[3] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_alpha = (definition->color[0] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_topColor[0] = m_topColor[1] = m_topColor[2] = m_topAlpha = MATERIAL_CHANNEL_MAX;
    m_lastColor[0] = m_lastColor[1] = m_lastColor[2] = m_lastAlpha = MATERIAL_CHANNEL_MAX;
}

EffectRayExecUnit::~EffectRayExecUnit() {
    EffectCommandExec *command = m_commandHead;
    EffectCommandExec *next;
    EffectPool *previousPool = EffectSystem::GetInstance()->SetPool(m_commandPool);
    while (command != 0) {
        next = command->m_next;
        delete command;
        command = next;
    }
    EffectSystem::GetInstance()->SetPool(previousPool);
}

void EffectRayExecUnit::UpdateCommands(float deltaTime) {
    EffectCommandExec *command = m_commandHead;
    while (command != 0) {
        if (!command->Update(deltaTime)) {
            if (command->m_prev != 0) {
                command->m_prev->m_next = command->m_next;
            }
            if (command->m_next != 0) {
                command->m_next->m_prev = command->m_prev;
            }
            if (command == m_commandHead) {
                m_commandHead = command->m_next;
            }
            if (command == m_commandTail) {
                m_commandTail = command->m_prev;
            }
            EffectCommandExec *next = command->m_next;
            delete command;
            command = next;
        } else {
            command = command->m_next;
        }
    }
}

void EffectRayExecUnit::ParseCommands() {
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride = 0;
        switch (m_command->type) {
        case COMMAND_3D_POSITION:
            command = new EffCmd3DPosExec(m_command, &m_flags, &m_position);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_VELOCITY:
            command = new EffCmd3DVelExec(m_command, &m_flags, &m_velocity);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_MAT_COLOR:
            command = new EffCmdMatColorExec(m_command, &m_flags, m_color);
            stride = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_MAT_ALPHA:
            command = new EffCmdMatAlphaExec(m_command, &m_flags, &m_alpha);
            stride = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_TOP_COLOR:
            command = new EffCmdTopColorExec(m_command, &m_flags, m_topColor);
            stride = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_TOP_ALPHA:
            command = new EffCmdTopAlphaExec(m_command, &m_flags, &m_topAlpha);
            stride = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_LAST_COLOR:
            command = new EffCmdLastColorExec(m_command, &m_flags, m_lastColor);
            stride = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_LAST_ALPHA:
            command = new EffCmdLastAlphaExec(m_command, &m_flags, &m_lastAlpha);
            stride = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_WAIT:
            command = new EffCmdWaitExec(m_command, &m_flags, m_commandTail);
            stride = sizeof(EffectWaitData);
            break;
        case COMMAND_LOOP_START:
            command = new EffCmdLoopStartExec(m_command, &m_flags);
            stride = sizeof(EffectLoopStartData);
            break;
        case COMMAND_LOOP_END: {
            const EffectCommandData *restart = 0;
            command = new EffCmdLoopEndExec(m_command, &m_flags, m_commandTail, &restart);
            if (restart != 0) {
                m_command = restart;
                stride = sizeof(EffectLoopStartData);
            } else {
                stride = sizeof(EffectCommandData);
            }
            break;
        }
        case COMMAND_CALLBACK:
            command = new EffCmdCallbackExec(m_command, &m_flags);
            stride = COMMAND_CALLBACK_STRIDE;
            break;
        case COMMAND_LENGTH:
            command = new EffCmdLengthExec(m_command, &m_flags, &m_length);
            stride = sizeof(EffectSingleData);
            break;
        case COMMAND_WIDTH:
            command = new EffCmdWidthExec(m_command, &m_flags, &m_width);
            stride = sizeof(EffectSingleData);
            break;
        }
        if (command != 0) {
            if (m_commandTail != 0) {
                m_commandTail->m_next = command;
                command->m_prev = m_commandTail;
                m_commandTail = command;
            } else {
                m_commandHead = m_commandTail = command;
            }
        } else {
            m_flags |= COMMAND_STOP_REQUESTED;
            return;
        }
        if (m_command->hasNext != 0 && stride != 0) {
            m_command = reinterpret_cast<const EffectCommandData *>(
                reinterpret_cast<const unsigned char *>(m_command) + stride);
        } else {
            m_command = 0;
        }
    }
}

EffectRay::EffectRay(EffectElementDefinition *definition, EffectLaunchInfo *info,
                     EffectManager *manager)
    : EffectElement(definition, info, manager), m_head(0), m_tail(0), m_commandFlags(0),
      m_definitionFlags(0), m_count(0), m_friction(0.0f), m_command(0), m_commandHead(0),
      m_commandTail(0), m_commandPool(0), m_rayPool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectRay);
    if (!IsActive()) {
        return;
    }
    const EffectRayDefinition *data = static_cast<const EffectRayDefinition *>(definition);
    m_capacity = data->emitter.capacity;
    m_genQuantity = data->emitter.generationRate;
    m_definitionFlags |= data->emitter.flags;
    m_definitionFlags |= data->flags;
    m_definitionFlags |= data->renderFlags;
    if (data->emitter.shape != 0) {
        m_definitionFlags |= data->emitter.shape->flags;
    }
    if ((m_definitionFlags & EFFECT_DEF_USE_FRICTION) != 0) {
        m_friction = data->friction;
    }
    m_rayPool = new EffectPool(sizeof(EffectRayExecUnit), m_capacity);
    if (m_rayPool == 0 || (m_capacity != 0 && m_rayPool->GetBufferSize() == 0)) {
        Deactivate();
        return;
    }
    m_size += m_rayPool->GetTotalSize();
    int commandCount = data->emitter.commandCount;
    if (commandCount == 0) {
        commandCount = m_capacity * CountCommands(data->command);
        commandCount += CountCommands(data->emitter.command);
    }
    m_commandPool = new EffectPool(0x30, commandCount);
    if (m_commandPool == 0 || (commandCount != 0 && m_commandPool->GetBufferSize() == 0)) {
        Deactivate();
        return;
    }
    m_size += m_commandPool->GetTotalSize();
    m_command = data->emitter.command;
}

EffectRay::~EffectRay() {
    EffectSystem::GetInstance()->SetPool(m_rayPool);
    EffectRayExecUnit *ray = m_head;
    while (ray != 0) {
        EffectRayExecUnit *next = ray->m_next;
        delete ray;
        ray = next;
    }
    m_head = 0;
    m_tail = 0;
    EffectCommandExec *command = m_commandHead;
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    while (command != 0) {
        EffectCommandExec *next = command->m_next;
        delete command;
        command = next;
    }
    if (m_rayPool != 0) {
        delete m_rayPool;
    }
    if (m_commandPool != 0) {
        delete m_commandPool;
    }
}

void EffectRay::UpdateCommands(float deltaTime) {
    EffectCommandExec *command = m_commandHead;
    while (command != 0) {
        if (!command->Update(deltaTime)) {
            if (command->m_prev != 0) {
                command->m_prev->m_next = command->m_next;
            }
            if (command->m_next != 0) {
                command->m_next->m_prev = command->m_prev;
            }
            if (command == m_commandHead) {
                m_commandHead = command->m_next;
            }
            if (command == m_commandTail) {
                m_commandTail = command->m_prev;
            }
            EffectCommandExec *next = command->m_next;
            delete command;
            command = next;
        } else {
            command = command->m_next;
        }
    }
}

void EffectRay::ParseCommands() {
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride = 0;
        switch (m_command->type) {
        case COMMAND_GLARE_SWITCH:
            command = new EffCmdGlareSWExec(m_command, &m_commandFlags);
            stride = COMMAND_GLARE_SWITCH_STRIDE;
            break;
        case COMMAND_3D_POSITION:
            command = new EffCmd3DPosExec(m_command, &m_commandFlags, &m_translation);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_ROTATION:
            command = new EffCmd3DRotExec(m_command, &m_commandFlags, &m_rotation);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_SCALE:
            command = new EffCmd3DSclExec(m_command, &m_commandFlags, &m_scale);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_VELOCITY:
            command = new EffCmd3DVelExec(m_command, &m_commandFlags, &m_velocity);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_FRICTION:
            command = new EffCmdFrictionExec(m_command, &m_commandFlags, &m_friction);
            stride = sizeof(EffectSingleData);
            break;
        case COMMAND_WAIT:
            command = new EffCmdWaitExec(m_command, &m_commandFlags, m_commandTail);
            stride = sizeof(EffectWaitData);
            break;
        case COMMAND_LOOP_START:
            command = new EffCmdLoopStartExec(m_command, &m_commandFlags);
            stride = sizeof(EffectLoopStartData);
            ++m_loopDepth;
            if (m_stoppedLoopDepth != 0 || IsStopRequested()) {
                ++m_stoppedLoopDepth;
            }
            break;
        case COMMAND_LOOP_END: {
            const EffectCommandData *restart = 0;
            if (m_stoppedLoopDepth != 0 || IsStopRequested()) {
                command = new EffCmdLoopEndExec(m_command, &m_commandFlags, m_commandTail, 0);
                if (m_stoppedLoopDepth != 0) {
                    --m_stoppedLoopDepth;
                }
            } else {
                command =
                    new EffCmdLoopEndExec(m_command, &m_commandFlags, m_commandTail, &restart);
            }
            if (restart != 0) {
                m_command = restart;
                stride = sizeof(EffectLoopStartData);
            } else {
                stride = sizeof(EffectCommandData);
                --m_loopDepth;
            }
            break;
        }
        case COMMAND_CALLBACK:
            command = new EffCmdCallbackExec(m_command, &m_commandFlags);
            stride = COMMAND_CALLBACK_STRIDE;
            break;
        case COMMAND_GEN_QUANTITY:
            command = new EffCmdGenQuantityExec(m_command, &m_commandFlags, &m_genQuantity);
            stride = sizeof(EffectSingleData);
            break;
        case COMMAND_REQUEST_STOP:
            command = new EffCmdRequestStopExec(m_command, &m_commandFlags, this);
            stride = sizeof(EffectCommandData);
            break;
        default:
            return;
        }
        if (command != 0) {
            if (m_commandTail != 0) {
                m_commandTail->m_next = command;
                command->m_prev = m_commandTail;
                m_commandTail = command;
            } else {
                m_commandHead = m_commandTail = command;
            }
        } else {
            m_commandFlags |= COMMAND_STOP_REQUESTED;
            return;
        }
        if (m_command->hasNext != 0 && stride != 0) {
            m_command = reinterpret_cast<const EffectCommandData *>(
                reinterpret_cast<const unsigned char *>(m_command) + stride);
        } else {
            m_command = 0;
        }
    }
}

void EffectRay::EmitRays(float deltaTime) {
    const EffectRayDefinition *definition = static_cast<const EffectRayDefinition *>(m_definition);
    int quantity = 0;
    float generated = m_genQuantity * deltaTime;
    if (generated < 1.0f) {
        if (EffectSystem::GetInstance()->Random() < generated) {
            quantity = 1;
        }
    } else {
        quantity = generated;
    }
    if (quantity > 0) {
        Vector3 velocity;
        for (int i = 0; i < quantity; ++i) {
            if (m_capacity == m_count) {
                break;
            }
            EffectSystem::GetInstance()->SetPool(m_rayPool);
            EffectRayExecUnit *ray = new EffectRayExecUnit(
                static_cast<const EffectRayDefinition *>(m_definition), m_commandPool);
            if (ray == 0) {
                break;
            }
            ++m_count;
            if (m_tail != 0) {
                m_tail->m_next = ray;
                ray->m_prev = m_tail;
                m_tail = ray;
            } else {
                m_head = m_tail = ray;
            }
            float speed =
                definition->speedRange * EffectSystem::GetInstance()->Random() + definition->speed;
            /* The spawning path requires a shape, including for the default case. */
            switch (definition->emitter.shape->type) {
            default: {
                ray->m_position = m_previousTranslation;
                //! @bug The original copies all three components after setting only y.
#ifndef SHADOW_MATCHING
                // Use the same vertical velocity as the box emitter in portable builds.
                velocity.x = 0.0f;
                velocity.z = 0.0f;
#endif
                velocity.y = speed;
                ray->m_velocity = velocity;
                break;
            }
            case EFFECT_EMITTER_SHAPE_CYLINDER: {
                const EffectEmitterCylinder *data =
                    static_cast<const EffectEmitterCylinder *>(definition->emitter.shape);
                float angle = data->angle;
                if ((m_definitionFlags & EFFECT_DEF_UNIFORM_ANGLE) != 0 && quantity > 1) {
                    if (angle > 360.0f - 0.0001f) {
                        angle *= static_cast<float>(i) / quantity;
                    } else {
                        angle *= static_cast<float>(i) / (quantity - 1);
                    }
                    angle -= data->angle / 2.0f;
                } else {
                    angle = angle * EffectSystem::GetInstance()->Random() - data->angle / 2.0f;
                }
                float radius = 0.0f;
                float spread = 0.0f;
                if (data->radius > 0.0001f) {
                    if ((m_definitionFlags & EFFECT_DEF_FIXED_RADIUS) != 0) {
                        radius = data->radius;
                    } else {
                        radius = data->radius * EffectSystem::GetInstance()->Random();
                    }
                    spread = radius / data->radius * data->spread;
                }
                float sine = std::sin(angle);
                float height = 0.0f;
                float cosine = std::cos(angle);
                if (data->height > 0.0001f) {
                    height = data->height * EffectSystem::GetInstance()->Random();
                }
                ray->m_position.x = sine * radius;
                ray->m_position.y = height;
                ray->m_position.z = cosine * radius;
                float spreadSine = std::sin(spread);
                float spreadCosine = std::cos(spread);
                ray->m_velocity.x = spreadSine * speed * sine;
                ray->m_velocity.y = spreadCosine * speed;
                ray->m_velocity.z = spreadSine * speed * cosine;
                break;
            }
            case EFFECT_EMITTER_SHAPE_SPHERE: {
                const EffectEmitterSphere *data =
                    static_cast<const EffectEmitterSphere *>(definition->emitter.shape);
                float angle = data->angle;
                angle = angle * EffectSystem::GetInstance()->Random() - data->angle;
                float radius = 0.0f;
                if (data->radius > 0.0001f) {
                    if ((m_definitionFlags & EFFECT_DEF_FIXED_RADIUS) != 0) {
                        radius = data->radius;
                    } else {
                        radius = data->radius * EffectSystem::GetInstance()->Random();
                    }
                }
                float spread = data->spread * EffectSystem::GetInstance()->Random();
                float spreadSine = std::sin(spread);
                float spreadCosine = std::cos(spread);
                float x = spreadSine * std::sin(angle);
                float z = spreadSine * std::cos(angle);
                ray->m_position.x = x * radius;
                ray->m_position.y = spreadCosine * radius;
                ray->m_position.z = z * radius;
                ray->m_velocity.x = x * speed;
                ray->m_velocity.y = spreadCosine * speed;
                ray->m_velocity.z = z * speed;
                if ((m_definitionFlags & EFFECT_DEF_INVERT_VELOCITY) != 0) {
                    ray->m_velocity.x = -ray->m_velocity.x;
                    ray->m_velocity.y = -ray->m_velocity.y;
                    ray->m_velocity.z = -ray->m_velocity.z;
                }
                break;
            }
            case EFFECT_EMITTER_SHAPE_BOX: {
                const EffectEmitterBox *data =
                    static_cast<const EffectEmitterBox *>(definition->emitter.shape);
                ray->m_position.x =
                    data->width * EffectSystem::GetInstance()->Random() - data->width * 0.5f;
                ray->m_position.y =
                    data->height * EffectSystem::GetInstance()->Random() - data->height * 0.5f;
                ray->m_position.z =
                    data->depth * EffectSystem::GetInstance()->Random() - data->depth * 0.5f;
                ray->m_velocity.x = 0.0f;
                ray->m_velocity.y = speed;
                ray->m_velocity.z = 0.0f;
                break;
            }
            }
            if ((m_definitionFlags & EFFECT_DEF_LINK_TRANSFORM) == 0) {
                ray->m_position = m_transform * ray->m_position;
                ray->m_velocity = m_transform.TransformDirection(ray->m_velocity);
            }
            ray->m_origin = ray->m_position;
            ray->m_command = definition->command;
        }
    }
}

void EffectRay::UpdateRays(float deltaTime) {
    const EffectRayDefinition *definition = static_cast<const EffectRayDefinition *>(m_definition);
    EffectRayExecUnit *ray;
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_LIFETIME) == 0) {
        float lifetime = definition->lifetime + 0.0001f;
        ray = m_head;
        while (ray != 0) {
            if ((m_flags & ELEMENT_UPDATED) != 0) {
                ray->m_elapsed += deltaTime;
            }
            if (ray->m_elapsed > lifetime) {
                ray->m_flags |= COMMAND_STOP_REQUESTED;
            }
            ray = ray->m_next;
        }
    }

    ray = m_head;
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    while (ray != 0) {
        do {
            if ((ray->m_flags & COMMAND_STOP_REQUESTED) != 0) {
                break;
            }
            ray->ParseCommands();
            if ((ray->m_flags & COMMAND_STOP_REQUESTED) != 0) {
                break;
            }
            ray->UpdateCommands(deltaTime);
            if ((ray->m_flags & COMMAND_STOP_REQUESTED) != 0) {
                break;
            }
        } while (0);
        ray = ray->m_next;
    }

    ray = m_head;
    EffectSystem::GetInstance()->SetPool(m_rayPool);
    while (ray != 0) {
        EffectRayExecUnit *next = ray->m_next;
        if ((ray->m_flags & COMMAND_STOP_REQUESTED) != 0) {
            if (ray->m_prev != 0) {
                ray->m_prev->m_next = ray->m_next;
            }
            if (ray->m_next != 0) {
                ray->m_next->m_prev = ray->m_prev;
            }
            if (ray == m_head) {
                m_head = ray->m_next;
            }
            if (ray == m_tail) {
                m_tail = ray->m_prev;
            }
            delete ray;
            --m_count;
        }
        ray = next;
    }

    ray = m_head;
    while (ray != 0) {
        ray->m_position += ray->m_velocity * deltaTime;
        if (m_friction != 0.0f) {
            float speed = ray->m_velocity.Length();
            if (speed > 0.0001f) {
                float loss = speed * m_friction;
                if (loss > speed) {
                    ray->m_velocity *= 0.0f;
                } else {
                    ray->m_velocity *= (speed - loss) / speed;
                }
            }
        }
        ray = ray->m_next;
    }
}

void EffectRay::Update(float deltaTime) {
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    const EffectRayDefinition *definition = static_cast<const EffectRayDefinition *>(m_definition);
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) == 0 &&
        m_elapsed > definition->emitter.duration + 0.0001f) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    ParseCommands();
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) == 0) {
        UpdateCommands(deltaTime);
    }
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) != 0) {
        Deactivate();
        return;
    }
    UpdateTransform(deltaTime);
    if (IsStopRequested()) {
        if ((m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0 && m_commandHead != 0) {
            EmitRays(deltaTime);
            UpdateRays(deltaTime);
        } else {
            UpdateRays(deltaTime);
            if (m_count == 0) {
                Deactivate();
            }
        }
    } else {
        EmitRays(deltaTime);
        UpdateRays(deltaTime);
    }
}

} // namespace System
} // namespace Effect
