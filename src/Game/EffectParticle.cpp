/* EffectParticle methods; original filename unknown. */
#include "Game/EffectParticle.h"
#include "Game/EffectCommandExec.h"
#include "Game/UnkEffectFileData.h"
#include "Game/EffectPool.h"
#include <cmath>

namespace Effect {
namespace System {

EffectParticleExecUnit::EffectParticleExecUnit(const UnkEffectElementData2 *definition,
                                               EffectPool *commandPool)
    : m_rotation(0.0f, 0.0f, 0.0f),
      m_scale(definition->particle.scale, definition->particle.scale, definition->particle.scale),
      m_uvLower(0.0f, 0.0f), field_0x3C(0.0f), m_uvUpper(1.0f, 1.0f), field_0x48(1.0f), m_flags(0),
      m_elapsed(0.0f), m_prev(0), m_next(0), m_command(0), m_commandHead(0), m_commandTail(0),
      m_commandPool(commandPool) {
    m_color[0] = (definition->color[1] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[1] = (definition->color[2] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[2] = (definition->color[3] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[3] = (definition->color[0] & 0xFF) << MATERIAL_FRACTION_BITS;
}

EffectParticleExecUnit::EffectParticleExecUnit(const UnkEffectElementData5 *definition,
                                               EffectPool *commandPool)
    : m_rotation(0.0f, 0.0f, 0.0f),
      m_scale(definition->particle.scale, definition->particle.scale, definition->particle.scale),
      m_uvLower(0.0f, 0.0f), field_0x3C(0.0f), m_uvUpper(1.0f, 1.0f), field_0x48(1.0f), m_flags(0),
      m_elapsed(0.0f), m_prev(0), m_next(0), m_command(0), m_commandHead(0), m_commandTail(0),
      m_commandPool(commandPool) {
    m_color[0] = (definition->color[1] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[1] = (definition->color[2] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[2] = (definition->color[3] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[3] = (definition->color[0] & 0xFF) << MATERIAL_FRACTION_BITS;
}

EffectParticleExecUnit::~EffectParticleExecUnit() {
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

void EffectParticleExecUnit::ParseCommands() {
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride = 0;
        switch (m_command->type) {
        case COMMAND_PTN_ANIM:
            command = new EffCmdPtnAnimExec(m_command, &m_flags, &m_uvLower, &m_uvUpper);
            stride = sizeof(EffectPtnAnimData);
            break;
        case COMMAND_3D_POSITION:
            command = new EffCmd3DPosExec(m_command, &m_flags, &m_position);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_ROTATION:
            command = new EffCmd3DRotExec(m_command, &m_flags, &m_rotation);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_2D_ROTATION:
            command = new EffCmd2DRotExec(m_command, &m_flags, &m_rotation.z);
            stride = sizeof(EffectSingleData);
            break;
        case COMMAND_3D_SCALE:
            command = new EffCmd3DSclExec(m_command, &m_flags, &m_scale);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_2D_SCALE:
            command = new EffCmd2DSclExec(m_command, &m_flags, &m_scale);
            stride = sizeof(EffectVector2Data);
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
            command = new EffCmdMatAlphaExec(m_command, &m_flags, &m_color[3]);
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

EffectParticle::EffectParticle(UnkEffectElementData *definition, EffectLaunchInfo *info,
                               EffectManager *manager)
    : EffectElement(definition, info, manager), m_head(0), m_tail(0), m_commandFlags(0),
      m_definitionFlags(0), m_count(0), m_gravity(0.0f), m_friction(0.0f), m_command(0),
      m_commandHead(0), m_commandTail(0), m_commandPool(0), m_particlePool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectParticle);
    if ((m_flags & ELEMENT_ACTIVE) == 0) {
        return;
    }
    /* Only the two original particle definition variants provide these embedded records. */
    switch (m_definition->type) {
    case EFFECT_ELEMENT_PARTICLE: {
        const UnkEffectElementData2 *data = static_cast<const UnkEffectElementData2 *>(definition);
        m_definitionFlags |= data->renderFlags;
        m_particleData = &data->particle;
        m_emitterData = &data->emitter;
        break;
    }
    case EFFECT_ELEMENT_PARTICLE_3D: {
        const UnkEffectElementData5 *data = static_cast<const UnkEffectElementData5 *>(definition);
        m_definitionFlags |= data->renderFlags;
        m_particleData = &data->particle;
        m_emitterData = &data->emitter;
        break;
    }
    }
    m_maxCount = m_emitterData->capacity;
    m_genQuantity = m_emitterData->generationRate;
    m_definitionFlags |= m_emitterData->flags;
    m_definitionFlags |= m_particleData->flags;
    if (m_emitterData->shape != 0) {
        m_definitionFlags |= m_emitterData->shape->flags;
    }
    if ((m_definitionFlags & EFFECT_DEF_USE_GRAVITY) != 0) {
        m_gravity = m_particleData->gravity;
    }
    if ((m_definitionFlags & EFFECT_DEF_USE_FRICTION) != 0) {
        m_friction = m_particleData->friction;
    }
    m_particlePool = new EffectPool(sizeof(EffectParticleExecUnit), m_maxCount);
    if (m_particlePool == 0 ||
        (m_maxCount != 0 && m_particlePool->m_blockStride *
                                    (m_particlePool->m_usedCount + m_particlePool->m_freeCount) ==
                                0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    m_size += m_particlePool->m_blockStride *
                  (m_particlePool->m_usedCount + m_particlePool->m_freeCount) +
              sizeof(EffectPool);
    int commandCount = m_emitterData->commandCount;
    if (commandCount == 0) {
        commandCount = m_maxCount * CountCommands(m_particleData->command);
        commandCount += CountCommands(m_emitterData->command);
    }
    /* The largest allocated command executor used by this effect occupies 0x30 bytes. */
    m_commandPool = new EffectPool(0x30, commandCount);
    if (m_commandPool == 0 ||
        (commandCount != 0 &&
         m_commandPool->m_blockStride * (m_commandPool->m_usedCount + m_commandPool->m_freeCount) ==
             0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    m_size +=
        m_commandPool->m_blockStride * (m_commandPool->m_usedCount + m_commandPool->m_freeCount) +
        sizeof(EffectPool);
    m_command = m_emitterData->command;
}

EffectParticle::~EffectParticle() {
    EffectSystem::GetInstance()->SetPool(m_particlePool);
    EffectParticleExecUnit *particle = m_head;
    while (particle != 0) {
        EffectParticleExecUnit *next = particle->m_next;
        delete particle;
        particle = next;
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
    if (m_particlePool != 0) {
        delete m_particlePool;
    }
    if (m_commandPool != 0) {
        delete m_commandPool;
    }
}

void EffectParticle::ParseCommands() {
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
        case COMMAND_GRAVITY:
            command = new EffCmdGravityExec(m_command, &m_commandFlags, &m_gravity);
            stride = sizeof(EffectSingleData);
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
            if (m_stoppedLoopDepth != 0 || (m_flags & ELEMENT_STOP_REQUESTED) != 0) {
                ++m_stoppedLoopDepth;
            }
            break;
        case COMMAND_LOOP_END: {
            const EffectCommandData *restart = 0;
            if (m_stoppedLoopDepth != 0 || (m_flags & ELEMENT_STOP_REQUESTED) != 0) {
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

/* Matching workaround: as in EffectRay, declare shape before quantity. Moving it to
 * first use adds a copy after each node constructor. Revisit when the original emitter
 * helpers are recovered. */
void EffectParticle::EmitParticles(float deltaTime) {
    const UnkEffectParticleShape *shape;
    int quantity = 0;
    float generated = m_genQuantity * deltaTime;
    if (generated < 1.0f) {
        if (EffectSystem::GetInstance()->Random() < generated) {
            quantity = 1;
        }
    } else {
        quantity = generated;
    }
    if (quantity <= 0) {
        return;
    }
    float angleRange;
    float translationSpeed = 0.0f;
    if ((m_definitionFlags & EFFECT_DEF_INHERIT_VELOCITY) != 0) {
        translationSpeed = m_translationVelocity.Length();
    }
    for (int i = 0; i < quantity; ++i) {
        if (m_maxCount == m_count) {
            break;
        }
        EffectSystem::GetInstance()->SetPool(m_particlePool);
        /* The original constructors supply only EFFECT_ELEMENT_PARTICLE and
         * EFFECT_ELEMENT_PARTICLE_3D to this class. */
        EffectParticleExecUnit *particle;
        switch (m_definition->type) {
        case EFFECT_ELEMENT_PARTICLE:
            particle = new EffectParticleExecUnit(
                static_cast<const UnkEffectElementData2 *>(m_definition), m_commandPool);
            break;
        case EFFECT_ELEMENT_PARTICLE_3D:
            particle = new EffectParticleExecUnit(
                static_cast<const UnkEffectElementData5 *>(m_definition), m_commandPool);
            break;
        }
        if (particle == 0) {
            break;
        }
        ++m_count;
        if (m_tail != 0) {
            m_tail->m_next = particle;
            particle->m_prev = m_tail;
            m_tail = particle;
        } else {
            m_head = m_tail = particle;
        }
        const UnkEffectParticleData124 *parameters = m_particleData;
        float speed =
            parameters->speedRange * EffectSystem::GetInstance()->Random() + parameters->speed;
        shape = m_emitterData->shape;
        float extent;
        /* The spawning path requires a shape, including for the default case. */
        switch (shape->type) {
        default: {
            particle->m_position = m_previousTranslation;
            //! @bug The original copies all three components after setting only y.
            Vector3 velocity;
#ifndef SHADOW_MATCHING
            // Use the same vertical velocity as the box emitter in portable builds.
            velocity.x = 0.0f;
            velocity.z = 0.0f;
#endif
            velocity.y = speed;
            particle->m_velocity = velocity;
            break;
        }
        case EFFECT_EMITTER_SHAPE_CYLINDER: {
            const UnkEffectParticleShape0 *data =
                static_cast<const UnkEffectParticleShape0 *>(shape);
            angleRange = data->angle;
            float angle;
            if ((m_definitionFlags & EFFECT_DEF_UNIFORM_ANGLE) != 0 && quantity > 1) {
                if (angleRange > 360.0f - 0.0001f) {
                    angle = angleRange * (static_cast<float>(i) / quantity);
                } else {
                    angle = angleRange * (static_cast<float>(i) / (quantity - 1));
                }
                angle -= angleRange / 2.0f;
            } else {
                angle = angleRange * EffectSystem::GetInstance()->Random() - data->angle / 2.0f;
            }
            float radius = 0.0f;
            float spread = 0.0f;
            if (data->radius > 0.0001f) {
                if ((m_definitionFlags & EFFECT_DEF_FIXED_RADIUS) != 0) {
                    radius = data->radius;
                } else {
                    radius = data->radius * EffectSystem::GetInstance()->Random();
                }
                spread = data->spread * (radius / data->radius);
            }
            float sine = std::sin(angle);
            float height = 0.0f;
            float cosine = std::cos(angle);
            if (data->height > 0.0001f) {
                height = data->height * EffectSystem::GetInstance()->Random();
            }
            particle->m_position.Set(sine * radius, height, cosine * radius);
            float spreadSine = std::sin(spread);
            float spreadCosine = std::cos(spread);
            particle->m_velocity.Set(sine * (spreadSine * speed), spreadCosine * speed,
                                     cosine * (spreadSine * speed));
            break;
        }
        case EFFECT_EMITTER_SHAPE_SPHERE: {
            const UnkEffectParticleShape1 *data =
                static_cast<const UnkEffectParticleShape1 *>(shape);
            float radius;
            float spread;
            float range = data->angle;
            float angle = range * EffectSystem::GetInstance()->Random() - data->angle;
            radius = 0.0f;
            if (data->radius > 0.0001f) {
                if ((m_definitionFlags & EFFECT_DEF_FIXED_RADIUS) != 0) {
                    radius = data->radius;
                } else {
                    radius = data->radius * EffectSystem::GetInstance()->Random();
                }
            }
            spread = data->spread * EffectSystem::GetInstance()->Random();
            float spreadSine = std::sin(spread);
            float spreadCosine = std::cos(spread);
            float x = spreadSine * std::sin(angle);
            float z = spreadSine * std::cos(angle);
            particle->m_position.Set(x * radius, spreadCosine * radius, z * radius);
            particle->m_velocity.Set(x * speed, spreadCosine * speed, z * speed);
            if ((m_definitionFlags & EFFECT_DEF_INVERT_VELOCITY) != 0) {
                particle->m_velocity.x = -particle->m_velocity.x;
                particle->m_velocity.y = -particle->m_velocity.y;
                particle->m_velocity.z = -particle->m_velocity.z;
            }
            break;
        }
        case EFFECT_EMITTER_SHAPE_BOX: {
            const UnkEffectParticleShape2 *data =
                static_cast<const UnkEffectParticleShape2 *>(shape);
            extent = data->width;
            particle->m_position.x = extent * EffectSystem::GetInstance()->Random() - extent * 0.5f;
            extent = data->height;
            particle->m_position.y = extent * EffectSystem::GetInstance()->Random() - extent * 0.5f;
            extent = data->depth;
            particle->m_position.z = extent * EffectSystem::GetInstance()->Random() - extent * 0.5f;
            particle->m_velocity.Set(0.0f, speed, 0.0f);
            break;
        }
        }
        if ((m_definitionFlags & EFFECT_DEF_LINK_TRANSFORM) == 0) {
            particle->m_position = m_transform * particle->m_position;
            particle->m_velocity = m_transform.TransformDirection(particle->m_velocity);
            if (translationSpeed > 0.0001f) {
                float projection = Dot(particle->m_velocity, m_translationVelocity);
                float velocityLength = particle->m_velocity.Length();
                float alignment = projection / (translationSpeed * velocityLength);
                particle->m_velocity +=
                    m_translationVelocity * (alignment > 0.0 ? alignment : -alignment);
            }
        }
        particle->m_command = m_particleData->command;
    }
}

void EffectParticle::UpdateParticles(float deltaTime) {
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_LIFETIME) == 0) {
        float lifetime = m_particleData->lifetime;
        for (EffectParticleExecUnit *particle = m_head; particle != 0;
             particle = particle->m_next) {
            if ((m_flags & ELEMENT_UPDATED) != 0) {
                particle->m_elapsed += deltaTime;
            }
            if (particle->m_elapsed > 0.0001f + lifetime) {
                particle->m_flags |= COMMAND_STOP_REQUESTED;
            }
        }
    }

    /* Matching workaround: declaring the command cursors and the movement cursor
     * together keeps the original registers across the three passes. Revisit if
     * the command traversal is recovered as a shared helper. */
    EffectCommandExec *nextCommand;
    EffectCommandExec *command;
    EffectParticleExecUnit *moving;
    EffectParticleExecUnit *commandParticle = m_head;
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    for (; commandParticle != 0; commandParticle = commandParticle->m_next) {
        if ((commandParticle->m_flags & COMMAND_STOP_REQUESTED) != 0) {
            continue;
        }
        commandParticle->ParseCommands();
        if ((commandParticle->m_flags & COMMAND_STOP_REQUESTED) != 0) {
            continue;
        }
        command = commandParticle->m_commandHead;
        while (command != 0) {
            if (!command->Update(deltaTime)) {
                if (command->m_prev != 0) {
                    command->m_prev->m_next = command->m_next;
                }
                if (command->m_next != 0) {
                    command->m_next->m_prev = command->m_prev;
                }
                if (command == commandParticle->m_commandHead) {
                    commandParticle->m_commandHead = command->m_next;
                }
                if (command == commandParticle->m_commandTail) {
                    commandParticle->m_commandTail = command->m_prev;
                }
                nextCommand = command->m_next;
                delete command;
                command = nextCommand;
            } else {
                command = command->m_next;
            }
        }
    }
    EffectParticleExecUnit *next;
    EffectParticleExecUnit *particle = m_head;
    EffectSystem::GetInstance()->SetPool(m_particlePool);
    while (particle != 0) {
        next = particle->m_next;
        if ((particle->m_flags & COMMAND_STOP_REQUESTED) != 0) {
            if (particle->m_prev != 0) {
                particle->m_prev->m_next = particle->m_next;
            }
            if (particle->m_next != 0) {
                particle->m_next->m_prev = particle->m_prev;
            }
            if (particle == m_head) {
                m_head = particle->m_next;
            }
            if (particle == m_tail) {
                m_tail = particle->m_prev;
            }
            delete particle;
            --m_count;
        }
        particle = next;
    }

    for (moving = m_head; moving != 0; moving = moving->m_next) {
        moving->m_position += moving->m_velocity * deltaTime;
        if (m_friction != 0.0f) {
            float speed = moving->m_velocity.Length();
            if (speed > 0.0001f) {
                float loss = speed * m_friction;
                if (loss > speed) {
                    moving->m_velocity *= 0.0f;
                } else {
                    moving->m_velocity *= (speed - loss) / speed;
                }
            }
        }
        if (m_gravity != 0.0f) {
            moving->m_velocity.y -= deltaTime * m_gravity;
        }
    }
}

void EffectParticle::Update(float deltaTime) {
    if ((m_flags & ELEMENT_ACTIVE) != 0 && (m_flags & ELEMENT_PAUSED) == 0) {
        if ((m_flags & ELEMENT_UPDATED) != 0) {
            m_elapsed += deltaTime;
        }
        if ((m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) == 0 &&
            m_elapsed > 0.0001f + m_emitterData->duration) {
            m_flags &= ~ELEMENT_ACTIVE;
            return;
        }
        EffectSystem::GetInstance()->SetPool(m_commandPool);
        ParseCommands();
        if ((m_commandFlags & COMMAND_STOP_REQUESTED) == 0) {
            EffectCommandExec *next;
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
                    next = command->m_next;
                    delete command;
                    command = next;
                } else {
                    command = command->m_next;
                }
            }
        }
        if ((m_commandFlags & COMMAND_STOP_REQUESTED) != 0) {
            m_flags &= ~ELEMENT_ACTIVE;
            return;
        }
        UpdateTransform(deltaTime);
        if ((m_flags & ELEMENT_STOP_REQUESTED) != 0) {
            if ((m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0 && m_commandHead != 0) {
                EmitParticles(deltaTime);
                UpdateParticles(deltaTime);
            } else {
                UpdateParticles(deltaTime);
                if (m_count == 0) {
                    m_flags &= ~ELEMENT_ACTIVE;
                }
            }
        } else {
            EmitParticles(deltaTime);
            UpdateParticles(deltaTime);
        }
    }
}

} // namespace System
} // namespace Effect
