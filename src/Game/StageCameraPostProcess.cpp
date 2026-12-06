#include "Game/StageCameraPostProcess.h"

#include "Game/CameraModeUser.h"
#include "Game/CharCommand.h"
#include "Game/PlayerManage.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <algorithm>
#include <vector>

/* SetTransparentCommand (class name from RTTI, USA 0x804D09C4; constructor USA 0x801DAB3C). */
class SetTransparentCommand : public CharCommand {
  public:
    SetTransparentCommand(bool enable, float alpha, int cameraIndex);

    /* 0x14 */ bool m_enable;
    /* 0x18 */ float m_alpha;
    /* 0x1C */ int m_cameraIndex;
};
CHECK_SIZEOF(SetTransparentCommand, 0x20);

extern "C" {
int fn_801C94D4(PJSCamera::StageCameraManager *manager);
boost::shared_ptr<UnkCameraModeEntry_801CCBF4> fn_80270950(UnkEntry_8000D0F0 *entry);
bool fn_801C7D04(const UnkProbeFilterRecord *record);
}

namespace {

const char *s_taskName = "StageCameraPostProcess";
/* Fade distance thresholds (names inferred from Update).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises these floats at startup. The original sets them with a start-up function in .ctors
 * (USA 0x801CE630; a constant float initialiser would be emitted as initialised .sdata data
 * instead), and the shared stand-in reproduces those two float stores. Revisit when the original
 * initialiser is found. */
UnkStartupFloat_800E2570 s_fadeStartDist(15.0f);
UnkStartupFloat_800E2570 s_fadeEndDist(6.0f);

inline boost::shared_ptr<UnkCameraModeEntry_801CCBF4>
GetActiveModeEntry(UnkManager_80009548 *manager, int index) {
    return fn_80270950(fn_8000D0F0(manager, index).get());
}

} // namespace

namespace PJSCamera {

StageCameraPostProcess::StageCameraPostProcess(Task *parent, StageCameraManager *manager)
    : Task(parent), m_manager(manager), m_enabled(false), m_playerFaded(false) {
    m_name = s_taskName;
    m_fadedChars.clear();
    m_currentHits.clear();
    m_fadedChars.reserve(8);
    m_currentHits.reserve(8);
}

StageCameraPostProcess::~StageCameraPostProcess() {}

void StageCameraPostProcess::ResetTransparency() {
    if (m_playerFaded) {
        int index = fn_801C94D4(m_manager);
        boost::shared_ptr<CharInfo> player(fn_800A8C54(fn_80074194(), index).lock());
        if (player.get() != 0) {
            player->fn_801DC980(new SetTransparentCommand(false, 1.0f, fn_801C94D4(m_manager)));
        }
        m_playerFaded = false;
    }

    for (std::vector<boost::weak_ptr<CharInfo> >::iterator it = m_fadedChars.begin();
         it != m_fadedChars.end(); ++it) {
        boost::shared_ptr<CharInfo> target(it->lock());
        if (target.get() != 0) {
            target->fn_801DC980(new SetTransparentCommand(false, 1.0f, fn_801C94D4(m_manager)));
        }
    }
    m_fadedChars.clear();
    m_enabled = false;
}

void StageCameraPostProcess::Update() {
    if (!m_enabled) {
        return;
    }

    int index = fn_801C94D4(m_manager);
    boost::shared_ptr<CharInfo> player(fn_800A8C54(fn_80074194(), index).lock());
    if (player.get() != 0) {
        boost::shared_ptr<UnkCameraModeEntry_801CCBF4> entry(
            GetActiveModeEntry(fn_80009548(), index));
        if (entry.get() != 0 && entry->field_0x8 >= 0 && entry->field_0x8 <= 0x400) {
            Fn8040Vector3 *camPos = fn_80010244(fn_80009548(), index);
            float dist = fn_8040CF50(player->m_position - *camPos);
            if (dist < s_fadeStartDist.value) {
                float alpha;
                if (dist < s_fadeEndDist.value) {
                    alpha = 0.0f;
                } else {
                    alpha = (dist - s_fadeEndDist.value) /
                            (s_fadeStartDist.value - s_fadeEndDist.value);
                }
                player->fn_801DC980(new SetTransparentCommand(true, alpha, index));
                m_playerFaded = true;
            } else if (m_playerFaded) {
                player->fn_801DC980(new SetTransparentCommand(false, 1.0f, index));
                m_playerFaded = false;
            }

            {
                UnkSegment_80020A20 segment(player->m_position, *camPos);
                boost::shared_ptr<SonicteamUSA::System::Collision::CollisionResultList> hits(
                    fn_80021FE4(fn_80020D40(), &segment, 2, 0xD, fn_801C7D04, 0));
                if (hits.get() != 0) {
                    for (UnkProbeIterator_80027374 it(hits->fn_8001EE04());
                         it != hits->fn_8001EDEC(); fn_80027374(&it, 0)) {
                        boost::shared_ptr<CharInfo> target(
                            fn_800C4568(fn_80021B08(), fn_800587A0(&it.node->target)).lock());
                        if (target.get() != 0) {
                            m_currentHits.push_back(target);
                        }
                    }
                }
            }

            m_fadedChars.erase(
                std::remove_if(
                    m_fadedChars.begin(), m_fadedChars.end(),
                    boost::bind(&StageCameraPostProcess::RemoveIfNotOccluding, this, _1)),
                m_fadedChars.end());

            for (std::vector<boost::shared_ptr<CharInfo> >::iterator hitIt = m_currentHits.begin();
                 hitIt != m_currentHits.end(); ++hitIt) {
                std::vector<boost::weak_ptr<CharInfo> >::iterator fadedIt = m_fadedChars.begin();
                for (; fadedIt != m_fadedChars.end(); ++fadedIt) {
                    boost::shared_ptr<CharInfo> faded(fadedIt->lock());
                    if (*hitIt == faded) {
                        break;
                    }
                }
                if (fadedIt == m_fadedChars.end()) {
                    (*hitIt)->fn_801DC980(new SetTransparentCommand(true, 0.4f, index));
                    m_fadedChars.push_back(boost::weak_ptr<CharInfo>(*hitIt));
                }
            }
            m_currentHits.clear();
        }
    }
}

bool StageCameraPostProcess::RemoveIfNotOccluding(boost::weak_ptr<CharInfo> entry) {
    boost::shared_ptr<CharInfo> target(entry.lock());
    if (target.get() != 0) {
        std::vector<boost::shared_ptr<CharInfo> >::iterator it =
            std::find(m_currentHits.begin(), m_currentHits.end(), target);
        if (it == m_currentHits.end()) {
            target->fn_801DC980(new SetTransparentCommand(false, 1.0f, fn_801C94D4(m_manager)));
            return true;
        }
        return false;
    }
    return true;
}

} // namespace PJSCamera
