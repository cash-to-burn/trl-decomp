#include "game/DialogueManager.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/anim/anim.h"
#include "game/event.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/math3d.h"

#include <cmath>
#include <cstdio>

extern Instance* s_playerInstance; // 0x010e52bc (PDB: 0x010e646c)

namespace {

// Retail RNG seed at 0x010e591c
uint32_t g_dialogueRandSeed = 1;

// 0x00426b50
int DialogueRandomRange(int minVal, int maxVal)
{
    g_dialogueRandSeed = g_dialogueRandSeed * 0x41c64e6du + 0x3039u;
    const int r = static_cast<int>((g_dialogueRandSeed >> 16) & 0x7fffu);
    const float t = static_cast<float>(r) * (1.0f / 32767.0f);
    return static_cast<int>(t * static_cast<float>(maxVal - minVal) + static_cast<float>(minVal) + 0.5f);
}

// 0x00426b00
float Distance3D(const cdc::Vector3& a, const cdc::Vector3& b)
{
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

struct DialogueAnimPostData {
    Instance* target;
    Instance* sender;
    uint32_t animIndex;
    int field0C;
    int field10;
    int field14;
    int field18;
};

} // namespace

namespace Dialogue {

DialogueManager theDialogueManager;

// 0x00426ba0 (PDB: 0x00427950)
bool DialogueData::GetNextConversation()
{
    const int cur = m_curConvIdx;
    m_finishedConvIdx = cur;
    const int next = cur + 1;
    m_curConvIdx = next;

    if (next < m_pProp->numConversations) {
        m_pCurConv = m_pProp->ConversationPtrs()[next];
        return true;
    }

    m_curConvIdx = 0;
    return false;
}

// 0x00426bd0 (PDB: 0x00427980)
void DialogueData::CheckGameEvents()
{
    const int count = m_pProp->numConversations;
    for (int i = 0; i < count; ++i) {
        const ConversationProp* conv = m_pProp->ConversationPtrs()[i];
        if (!conv) {
            continue;
        }
        const uint16_t evVar = conv->gameEventVariable;
        if (evVar == 0) {
            continue;
        }
        if (g_eventVariables && g_eventVariables[evVar] != 0) {
            if (i > m_curConvIdx) {
                m_pCurConv = conv;
                m_curConvIdx = i;
                m_state = 3;
            }
        }
    }
}

// 0x00427050 (PDB: 0x00427e00)
void DialogueData::EndConversation()
{
    if (EVENT_IsSoundStreamPlaying(m_soundHandle)) {
        if (m_pCurPhrase && (m_pCurPhrase->flags & 0x01u)) {
            EVENT_StopSoundStream(m_soundHandle);
        }
    }

    if (m_pCurConv && (m_pCurConv->flags & 0x0400u)) {
        m_state = 7;
    }

    if (m_pProp && (m_pProp->flags & 0x8000u) && !m_inEnterRange) {
        m_bActive = 0;
    }
}

// 0x00427100 (PDB: 0x00427eb0)
void DialogueData::Update()
{
    switch (m_state) {
    case 1: {
        // Play next hail phrase
        const int handle = theDialogueManager.PlayPhrase(
            m_pCurConv->hailConversation,
            m_curPhraseIdx,
            m_pInstance->currentStreamUnitID);
        m_soundHandle = handle;
        if (handle != 0) {
            ++m_curPhraseIdx;
            m_state = 2;
            return;
        }
        if (m_state != 8) {
            EndConversation();
        }
        break;
    }
    case 2: {
        // Wait for hail phrase to finish
        if (!EVENT_IsSoundStreamPlaying(m_soundHandle)) {
            m_state = 1;
        }
        break;
    }
    case 3: {
        // Play next main conversation phrase
        const ConversationProp* conv = m_pCurConv;
        const int handle = theDialogueManager.PlayPhrase(
            conv,
            m_curPhraseIdx,
            m_pInstance->currentStreamUnitID);
        m_soundHandle = handle;
        if (handle != 0) {
            ++m_curPhraseIdx;
            m_state = 4;
            return;
        }
        if (m_state == 8) {
            return;
        }
        if (m_inEnterRange || m_curPhraseIdx >= conv->numPhrases) {
            const uint16_t flags = conv->flags;
            if (!(flags & 0x2000u)) {
                if (GetNextConversation()) {
                    m_state = 3;
                    m_curPhraseIdx = 0;
                    return;
                }
            } else if (!(flags & 0x4000u)) {
                m_finishedConvIdx = m_curConvIdx;
                m_pCurConv = nullptr;
            }
        }
        EndConversation();
        break;
    }
    case 4: {
        // Wait for main phrase to finish
        if (!EVENT_IsSoundStreamPlaying(m_soundHandle)) {
            m_state = 3;
        }
        break;
    }
    case 5: {
        // Stop interruptible sound and play exit conversation phrase
        if (EVENT_IsSoundStreamPlaying(m_soundHandle)) {
            if (m_pCurPhrase && (m_pCurPhrase->flags & 0x01u)) {
                EVENT_StopSoundStream(m_soundHandle);
            }
        }
        const ConversationProp* exitConv = m_pCurConv->exitConversation;
        if (exitConv) {
            const int handle = theDialogueManager.PlayPhrase(
                exitConv,
                m_curPhraseIdx,
                m_pInstance->currentStreamUnitID);
            m_soundHandle = handle;
            if (handle != 0) {
                ++m_curPhraseIdx;
                m_state = 6;
                return;
            }
            if (m_state == 8) {
                return;
            }
        }
        EndConversation();
        break;
    }
    case 6: {
        // Wait for exit phrase to finish
        if (!EVENT_IsSoundStreamPlaying(m_soundHandle)) {
            m_state = 5;
        }
        break;
    }
    case 7:
        break;
    case 8:
        std::printf("DialogueManager tried to play invalid phrase!!!\n");
        break;
    default:
        break;
    }
}

// 0x004270b0 (PDB: 0x00427e60)
DialogueManager::DialogueManager()
{
    for (int i = 0; i < kMaxDialogues; ++i) {
        DialogueData& d = m_pool[i];
        d.m_pNext = nullptr;
        d.m_pInstance = nullptr;
        d.m_pProp = nullptr;
        d.m_inEnterRange = 0;
        d.m_inHailRange = 0;
        d.m_bActive = 0;
        d.m_finishedConvIdx = -1;
        d.m_pCurConv = nullptr;
        d.m_pCurPhrase = nullptr;
        d.m_curConvIdx = 0;
        d.m_curPhraseIdx = 0;
        d.m_soundHandle = 0;
        d.m_state = 0;
    }
}

// 0x00426c30 (PDB: 0x004279e0)
void DialogueManager::init()
{
    m_pActiveList = nullptr;
    m_pFreeList = &m_pool[0];

    for (int i = 0; i < kMaxDialogues; ++i) {
        if (i != kMaxDialogues - 1) {
            m_pool[i].m_pNext = &m_pool[i + 1];
        } else {
            m_pool[i].m_pNext = nullptr;
        }
    }

    m_numActive = 0;
    m_pCurrentDialogue = nullptr;
    m_pNextDialogue = nullptr;
}

// 0x00426c80 (PDB: 0x00427a30)
void DialogueManager::addDialogue(Instance* instance, const DialogueProp* prop)
{
    if (m_numActive == kMaxDialogues) {
        std::printf("DialogueManager::AddDialogue():Max Number Dialogues already allocated!!!\n");
    }

    DialogueData* node = m_pFreeList;
    m_pFreeList = node->m_pNext;
    node->m_pNext = m_pActiveList;
    m_pActiveList = node;
    ++m_numActive;

    node->m_pInstance = instance;
    node->m_pProp = prop;

    if (prop && prop->numConversations != 0) {
        node->m_pCurConv = prop->ConversationPtrs()[0];
        if (prop->flags & 0x4000u) {
            node->m_bActive = 1;
        }
    }
}

// 0x00426d10 (PDB: 0x00427ac0)
void DialogueManager::removeDialogue(Instance* instance)
{
    DialogueData* cur = m_pActiveList;
    DialogueData* prev = nullptr;

    for (int i = 0; i < m_numActive; ++i) {
        if (cur->m_pInstance == instance) {
            if (prev) {
                prev->m_pNext = cur->m_pNext;
            } else {
                m_pActiveList = cur->m_pNext;
            }

            cur->m_pNext = m_pFreeList;
            cur->m_pInstance = nullptr;
            cur->m_pProp = nullptr;
            cur->m_inEnterRange = 0;
            cur->m_inHailRange = 0;
            cur->m_bActive = 0;
            cur->m_finishedConvIdx = -1;
            cur->m_pCurConv = nullptr;
            cur->m_pCurPhrase = nullptr;
            cur->m_curConvIdx = 0;
            cur->m_curPhraseIdx = 0;
            cur->m_soundHandle = 0;
            cur->m_state = 0;

            m_pFreeList = cur;
            --m_numActive;
            return;
        }
        prev = cur;
        cur = cur->m_pNext;
    }
}

// 0x00426da0 (PDB: 0x00427b50)
unsigned int DialogueManager::Query(Instance* instance, unsigned int query)
{
    DialogueData* cur = m_pActiveList;
    for (int i = 0; i < m_numActive; ++i) {
        if (cur->m_pInstance == instance) {
            switch (query) {
            case 0x11d:
                return (m_pCurrentDialogue == cur) ? 1u : 0u;
            case 0x11e:
                return static_cast<unsigned int>(cur->m_curConvIdx);
            case 0x11f:
                return static_cast<unsigned int>(cur->m_finishedConvIdx);
            default:
                return 0u;
            }
        }
        cur = cur->m_pNext;
    }
    return 0u;
}

// 0x00426e10 (PDB: 0x00427bc0)
int DialogueManager::PlayPhrase(const ConversationProp* conv, int phraseIdx, int streamUnitID)
{
    int soundHandle = 0;
    if (conv->numPhrases <= phraseIdx) {
        return 0;
    }

    int idx = phraseIdx;
    if (conv->flags & 0x1000u) {
        idx = DialogueRandomRange(0, conv->numPhrases - 1);
        m_pCurrentDialogue->m_curPhraseIdx = conv->numPhrases;
    }

    const PhraseProp* phrase = conv->PhrasePtrs()[idx];
    if (!phrase) {
        return 0;
    }

    if (!m_pCurrentDialogue->m_inEnterRange && (phrase->flags & 0x01u)) {
        return 0;
    }

    soundHandle = EVENT_CreateSoundStream(phrase->soundStreamName, streamUnitID);
    if (soundHandle == 0) {
        m_pCurrentDialogue->m_state = 8;
        return 0;
    }

    EVENT_PlaySoundStream(soundHandle);

    if (phrase->talkingAnim != 0xffu) {
        DialogueAnimPostData postData;
        postData.target = m_pCurrentDialogue->m_pInstance;
        postData.sender = m_pCurrentDialogue->m_pInstance;
        postData.animIndex = phrase->talkingAnim;
        postData.field0C = 0;
        postData.field10 = 0;
        postData.field14 = 0;
        postData.field18 = 1;
        INSTANCE_Post(m_pCurrentDialogue->m_pInstance, 0x40003, reinterpret_cast<int>(&postData));
    }

    if (phrase->laraAnim != 0xffu) {
        DialogueAnimPostData postData;
        postData.target = s_playerInstance;
        postData.sender = m_pCurrentDialogue->m_pInstance;
        postData.animIndex = phrase->laraAnim;
        postData.field0C = 0;
        postData.field10 = 0;
        postData.field14 = 0;
        postData.field18 = 1;
        INSTANCE_Post(m_pCurrentDialogue->m_pInstance, 0x40003, reinterpret_cast<int>(&postData));
    }

    if (phrase->flags & 0x02u) {
        const uint8_t joint = m_pCurrentDialogue->m_pProp->facingJoint;
        if (joint != 0xffu) {
            const uint16_t facingRate = m_pCurrentDialogue->m_pProp->facingRate;
            Instance* inst = m_pCurrentDialogue->m_pInstance;
            if (inst->animComponent && inst->animComponent->mAnimProcessor) {
                AnimProcessor* animProc = inst->animComponent->mAnimProcessor;
                if (!animProc->DoesControllerExist(joint, 8)) {
                    animProc->AttachControllerToSeg(joint, 8);
                }
            }

            const float angle = MATH3D_AngleFromPosToPosf(&inst->position, &s_playerInstance->position);
            cdc::Vector3 targetVec = cdc::Vector3::Make(0.0f, 0.0f, angle);
            const float diffDeg = (inst->rotation.z - angle) * 57.2957763671875f;
            if (diffDeg < 89.0f && diffDeg > -89.0f) {
                G2EmulationSetInterpController_Vector(inst, joint, 8, &targetVec, facingRate, 4);
            }
        }
    }

    m_pCurrentDialogue->m_pCurPhrase = phrase;
    return soundHandle;
}

// 0x004272d0 (PDB: 0x00428080)
void DialogueManager::HandleMessage(Instance* instance, int message, int data)
{
    if (message == 0x800102) {
        if (m_pCurrentDialogue) {
            m_pCurrentDialogue->EndConversation();
        }
        return;
    }

    DialogueData* cur = m_pActiveList;
    for (int i = 0; i < m_numActive; ++i) {
        if (cur->m_pInstance == instance && message == 0x800100) {
            const DialogueProp* prop = cur->m_pProp;
            if (data < prop->numConversations) {
                cur->m_pCurConv = prop->ConversationPtrs()[data];
                cur->m_curConvIdx = data;
            }
        }
        cur = cur->m_pNext;
    }
}

// 0x00427350 (PDB: 0x00428100)
void DialogueManager::update()
{
    m_pNextDialogue = nullptr;
    m_bestPriority = 0;

    DialogueData* cur = m_pActiveList;
    for (int i = 0; i < m_numActive; ++i) {
        cur->m_finishedConvIdx = -1;

        const float dist = Distance3D(cur->m_pInstance->position, s_playerInstance->position);
        const DialogueProp* prop = cur->m_pProp;

        if (dist <= prop->hailDistance) {
            if (!cur->m_inHailRange) {
                cur->m_inHailRange = 1;
                if (cur->m_pCurConv && cur->m_pCurConv->hailConversation) {
                    cur->m_bActive = 1;
                    cur->m_state = 1;
                }
            }

            if (dist <= prop->enterDistance) {
                if (!cur->m_inEnterRange) {
                    cur->m_inEnterRange = 1;
                    cur->m_bActive = 1;
                    cur->m_state = 3;
                    cur->m_curPhraseIdx = 0;
                }
            } else if (cur->m_inEnterRange) {
                cur->m_inEnterRange = 0;
                cur->m_state = 5;
            }
        } else if (cur->m_inHailRange) {
            cur->m_inHailRange = 0;
        }

        if (cur->m_bActive) {
            cur->CheckGameEvents();
            const ConversationProp* conv = cur->m_pCurConv;
            if (conv->priority > m_bestPriority) {
                if (cur->m_state != 0) {
                    m_pNextDialogue = cur;
                    m_bestPriority = conv->priority;
                }
            } else if (!(conv->flags & 0x0400u)) {
                cur->m_bActive = 0;
            }
        }

        cur = cur->m_pNext;
    }

    if (m_pNextDialogue != m_pCurrentDialogue) {
        if (m_pCurrentDialogue) {
            m_pCurrentDialogue->EndConversation();
        }
        m_pCurrentDialogue = m_pNextDialogue;
    }

    if (m_pCurrentDialogue) {
        m_pCurrentDialogue->Update();
    }
}

} // namespace Dialogue
