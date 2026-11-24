#pragma once

#include <cstdint>
#include <cstddef>

struct Instance;

namespace Dialogue {

// PDB TI: 0x7b06 / size: 0x14 (20 bytes)
struct PhraseProp {
    uint16_t flags;             // 0x00 (0x01: interruptible/requires enter range, 0x02: face player)
    uint8_t talkingAnim;        // 0x02 (0xFF = none)
    uint8_t laraAnim;           // 0x03 (0xFF = none)
    char soundStreamName[16];   // 0x04
};
static_assert(sizeof(PhraseProp) == 0x14, "Dialogue::PhraseProp size mismatch");

// PDB TI: 0x7b0d / size: 0x14 (20 bytes) + variable phrasePtr[]
struct ConversationProp {
    uint16_t flags;                     // 0x00 (0x0400, 0x1000 random, 0x2000 hold, 0x4000 loop)
    uint16_t gameEventVariable;         // 0x02
    uint8_t priority;                   // 0x04
    uint8_t pad05[3];                   // 0x05
    int numPhrases;                     // 0x08
    ConversationProp* hailConversation; // 0x0c
    ConversationProp* exitConversation; // 0x10
    // PhraseProp* phrasePtr[numPhrases] follows immediately at +0x14

    PhraseProp* const* PhrasePtrs() const
    {
        return reinterpret_cast<PhraseProp* const*>(this + 1);
    }
};
static_assert(sizeof(ConversationProp) == 0x14, "Dialogue::ConversationProp size mismatch");

// PDB TI: 0x7b10 / size: 0x18 (24 bytes) + variable conversationPtr[]
struct DialogueProp {
    uint16_t flags;             // 0x00 (0x4000 auto-active, 0x8000 deactivate on end outside range)
    uint16_t pad02;             // 0x02
    float hailDistance;         // 0x04
    float enterDistance;        // 0x08
    float exitDistance;         // 0x0c
    uint8_t facingAnim;         // 0x10
    uint8_t facingJoint;        // 0x11 (0xFF = none)
    uint16_t facingRate;        // 0x12
    int numConversations;       // 0x14
    // ConversationProp* conversationPtr[numConversations] follows immediately at +0x18

    ConversationProp* const* ConversationPtrs() const
    {
        return reinterpret_cast<ConversationProp* const*>(this + 1);
    }
};
static_assert(sizeof(DialogueProp) == 0x18, "Dialogue::DialogueProp size mismatch");

// PDB TI: 0x975c / size: 0x2c (44 bytes)
struct DialogueData {
    DialogueData* m_pNext;                  // 0x00
    Instance* m_pInstance;                  // 0x04
    const DialogueProp* m_pProp;            // 0x08
    const ConversationProp* m_pCurConv;     // 0x0c
    const PhraseProp* m_pCurPhrase;         // 0x10
    uint8_t m_inEnterRange;                 // 0x14
    uint8_t m_inHailRange;                  // 0x15
    uint8_t m_bActive;                      // 0x16
    uint8_t m_pad17;                        // 0x17
    int m_finishedConvIdx;                  // 0x18
    int m_curConvIdx;                       // 0x1c
    int m_curPhraseIdx;                     // 0x20
    int m_soundHandle;                      // 0x24
    int m_state;                            // 0x28

    // 0x00426ba0 (PDB: 0x00427950 / ?GetNextConversation@DialogueData@Dialogue@@QAE_NXZ)
    bool GetNextConversation();

    // 0x00426bd0 (PDB: 0x00427980 / ?CheckGameEvents@DialogueData@Dialogue@@QAEXXZ)
    void CheckGameEvents();

    // 0x00427050 (PDB: 0x00427e00 / ?EndConversation@DialogueData@Dialogue@@QAEXXZ)
    void EndConversation();

    // 0x00427100 (PDB: 0x00427eb0 / ?Update@DialogueData@Dialogue@@QAEXXZ)
    void Update();
};
static_assert(sizeof(DialogueData) == 0x2c, "Dialogue::DialogueData size mismatch");
static_assert(offsetof(DialogueData, m_pInstance) == 0x04, "DialogueData::m_pInstance offset");
static_assert(offsetof(DialogueData, m_inEnterRange) == 0x14, "DialogueData::m_inEnterRange offset");
static_assert(offsetof(DialogueData, m_finishedConvIdx) == 0x18, "DialogueData::m_finishedConvIdx offset");
static_assert(offsetof(DialogueData, m_state) == 0x28, "DialogueData::m_state offset");

// PDB TI: 0x9746 / size: 0x598 (1432 bytes)
class DialogueManager {
public:
    static const int kMaxDialogues = 32;

    DialogueData m_pool[kMaxDialogues];     // 0x000 (32 * 0x2c = 0x580)
    DialogueData* m_pActiveList;            // 0x580
    DialogueData* m_pFreeList;              // 0x584
    DialogueData* m_pCurrentDialogue;       // 0x588
    DialogueData* m_pNextDialogue;          // 0x58c
    int m_numActive;                        // 0x590
    uint8_t m_pad594;                       // 0x594
    uint8_t m_bestPriority;                 // 0x595
    uint16_t m_pad596;                      // 0x596

    // 0x004270b0 (PDB: 0x00427e60 / ??0DialogueManager@Dialogue@@QAE@XZ)
    DialogueManager();

    // 0x00426c30 (PDB: 0x004279e0 / ?init@DialogueManager@Dialogue@@QAEXXZ)
    void init();

    // 0x00426c80 (PDB: 0x00427a30 / ?addDialogue@DialogueManager@Dialogue@@QAEXPAUInstance@@PBUDialogueProp@2@@Z)
    void addDialogue(Instance* instance, const DialogueProp* prop);

    // 0x00426d10 (PDB: 0x00427ac0 / ?removeDialogue@DialogueManager@Dialogue@@QAEXPAUInstance@@@Z)
    void removeDialogue(Instance* instance);

    // 0x00426da0 (PDB: 0x00427b50 / ?Query@DialogueManager@Dialogue@@QAEIPAUInstance@@I@Z)
    unsigned int Query(Instance* instance, unsigned int query);

    // 0x00426e10 (PDB: 0x00427bc0 / ?PlayPhrase@DialogueManager@Dialogue@@QAEHPBUConversationProp@2@HH@Z)
    int PlayPhrase(const ConversationProp* conv, int phraseIdx, int streamUnitID);

    // 0x004272d0 (PDB: 0x00428080 / ?HandleMessage@DialogueManager@Dialogue@@QAEXPAUInstance@@HH@Z)
    void HandleMessage(Instance* instance, int message, int data);

    // 0x00427350 (PDB: 0x00428100 / ?update@DialogueManager@Dialogue@@QAEXXZ)
    void update();
};
static_assert(sizeof(DialogueManager) == 0x598, "Dialogue::DialogueManager size mismatch");
static_assert(offsetof(DialogueManager, m_pActiveList) == 0x580, "DialogueManager::m_pActiveList offset");
static_assert(offsetof(DialogueManager, m_pCurrentDialogue) == 0x588, "DialogueManager::m_pCurrentDialogue offset");
static_assert(offsetof(DialogueManager, m_numActive) == 0x590, "DialogueManager::m_numActive offset");
static_assert(offsetof(DialogueManager, m_bestPriority) == 0x595, "DialogueManager::m_bestPriority offset");

// Retail VA: 0x01075be0 (PDB: 0x00166418 seg 3)
extern DialogueManager theDialogueManager;

} // namespace Dialogue
