#include "game/markup.h"

#include <cmath>
#include <cstring>
#include <new>
#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/SweepAndPrune.h"
#include "game/Physics/Rope.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/globalinfo.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/player/player.h"

// External helpers referenced by markup.obj
struct DTPDataSection {
    // 0x005b99e0 (PDB: 0x005bc350 / ?GetPointer@DTPDataSection@@SAPAXI@Z)
    static void* GetPointer(unsigned int id);
};

// 0x005317d0 (PDB: 0x005334b0 / ?OBJ_CheckFamily@@YAHPAUInstance@@G@Z)
extern int OBJ_CheckFamily(Instance* instance, uint16_t family);

// 0x0042c5f0 in retail ICF (PDB: 0x00565f40 / ?DEBUG_MarkupType@@YAPADPBVMarkUpBox@@@Z)
extern char* DEBUG_MarkupType(const MarkUpBox* box);

// Global markup manager instance
MarkupManager* gMarkUpDetector = nullptr; // 0x01117484 (PDB: 0x0111a634)

namespace {

constexpr double kMarkupRadiusDiagScale = 1.414214; // 0x00f003c0
constexpr float kPiHalf = 1.5707963705062866f;      // 0x00f003a4 (0x3fc90fdb)
constexpr float kTenDegreesRad = 0.1745329201221466f;     // 0x00f003c8 (0x3e32b8c2)
constexpr float kFifteenDegreesRad = 0.2617993950843811f; // 0x00f003cc (0x3e860a92)
constexpr float kVelocitySweepFrames = 30.0f;       // 0x41f00000

constexpr uint32_t kTuneTypeMask =
    MUD_FLAG_LEDGEGRAB | MUD_FLAG_JUMPLANDING | MUD_FLAG_WALLVERTPOLE |
    MUD_FLAG_VERTPOLE | MUD_FLAG_HORIZPOLE | MUD_FLAG_ZIPLINE |
    MUD_FLAG_LADDER | MUD_FLAG_WATER | MUD_FLAG_ROPE; // 0x6f480000

constexpr uint32_t kOrientationTypeMask =
    MUD_FLAG_LEDGEGRAB | MUD_FLAG_WALLVERTPOLE | MUD_FLAG_VERTPOLE |
    MUD_FLAG_HORIZPOLE | MUD_FLAG_ZIPLINE | MUD_FLAG_LADDER |
    MUD_FLAG_ROPE; // 0x4f480000

inline void* EncodeSAPClientData(const MarkUpBox* boxPool, const MarkUpBox* box, uint32_t segId)
{
    const uint32_t boxId = static_cast<uint32_t>(box - boxPool) & 0xFFFFu;
    const uintptr_t encoded = static_cast<uintptr_t>(boxId | (segId << 16));
    return reinterpret_cast<void*>(encoded);
}

} // namespace

// 0x0045daf0 (PDB: 0x0045f280 / ?IsDynamic@MarkUpBox@@QBE_NXZ)
bool MarkUpBox::IsDynamic() const
{
    return instance != nullptr && markup != nullptr && markup->introID == 0;
}

// 0x0045db10 (PDB: 0x0045f2a0 / ??0MarkupManager@@IAE@II@Z)
MarkupManager::MarkupManager(unsigned int maxBoxes, unsigned int maxPairs)
    : m_sap(nullptr)
    , m_freeBoxList{nullptr, nullptr}
    , m_dynamicBoxList{nullptr, nullptr}
    , m_staticBoxList{nullptr, nullptr}
    , m_maxBoxes(static_cast<int>(maxBoxes))
    , m_boxPool(nullptr)
    , m_maxPairs(static_cast<int>(maxPairs))
    , m_mudd(nullptr)
{
    m_sap = SweepAndPrune::Create(static_cast<int>(maxBoxes), static_cast<int>(maxPairs));

    const unsigned int poolBytes = static_cast<unsigned int>(m_maxBoxes) * sizeof(MarkUpBox);
    m_boxPool = static_cast<MarkUpBox*>(cdc::Alloc::Default()->Alloc(poolBytes, cdc::kMemTagDefault));
    std::memset(m_boxPool, 0, poolBytes);

    m_freeBoxList.prev = nullptr;
    m_freeBoxList.next = nullptr;
    m_staticBoxList.prev = nullptr;
    m_staticBoxList.next = nullptr;

    for (int i = 0; i < m_maxBoxes; ++i) {
        LIST_InsertFunc(&m_freeBoxList, &m_boxPool[i]);
    }

    const unsigned int muddBytes = static_cast<unsigned int>(m_maxBoxes) * sizeof(MarkUpBox*);
    m_mudd = static_cast<MarkUpBox**>(cdc::Alloc::Default()->Alloc(muddBytes, cdc::kMemTagDefault));
}

// 0x0045dbe0 (PDB: 0x0045f370 / ?Relocate@MarkupManager@@QAEXABVVector3@cdc@@@Z)
void MarkupManager::Relocate(const cdc::Vector3& offset)
{
    m_sap->Relocate(offset);
}

// 0x0045dbf0 (PDB: 0x0045f380 / ?GetMarkUpBoxById@MarkupManager@@QAEPAVMarkUpBox@@H@Z)
MarkUpBox* MarkupManager::GetMarkUpBoxById(int id)
{
    if (id < m_maxBoxes) {
        return &m_boxPool[id];
    }
    return nullptr;
}

// 0x0045dc10 (PDB: 0x0045f3a0 / ?FreeMarkUpBox@MarkupManager@@IAEXPAVMarkUpBox@@@Z)
void MarkupManager::FreeMarkUpBox(MarkUpBox* box)
{
    SAPBox* sap = box->sapbox;
    while (sap != nullptr) {
        SAPBox* next = sap->next;
        sap->next = nullptr;
        m_sap->DestroyBox(sap);
        sap = next;
    }

    box->flags |= static_cast<uint32_t>(MUD_FLAG_DISABLED);
    LIST_DeleteFunc(box);
    LIST_InsertFunc(&m_freeBoxList, box);
}

// 0x0045dc60 (PDB: 0x0045f400 / ?CreateBox@MarkupManager@@QAEPAXABVVector3@cdc@@0@Z)
void* MarkupManager::CreateBox(const cdc::Vector3& pos, const cdc::Vector3& halfExtents)
{
    MarkUpBox* box = static_cast<MarkUpBox*>(LIST_GetFunc(&m_freeBoxList));
    LIST_InsertFunc(&m_staticBoxList, box);

    box->velocity = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    box->associateRef = nullptr;

    const cdc::Vector3 lo = pos - halfExtents;
    const cdc::Vector3 hi = pos + halfExtents;
    SAPBox* sap = m_sap->CreateBox(lo, hi, 0);
    box->sapbox = sap;
    sap->clientData = EncodeSAPClientData(m_boxPool, box, 0xFFFFu);

    box->instance = nullptr;
    box->markup = nullptr;
    return box;
}

// 0x0045dd00 (PDB: 0x0045f4a0 / ?MoveBox@MarkupManager@@QAE_NPAXABVVector3@cdc@@1@Z)
bool MarkupManager::MoveBox(void* handle, const cdc::Vector3& pos, const cdc::Vector3& halfExtents)
{
    MarkUpBox* box = static_cast<MarkUpBox*>(handle);
    if (box == nullptr) {
        return false;
    }

    const cdc::Vector3 lo = pos - halfExtents;
    const cdc::Vector3 hi = pos + halfExtents;
    m_sap->MoveBox(box->sapbox, lo, hi);
    return box->sapbox->pairList != nullptr;
}

// 0x0045dd70 (PDB: 0x0045f510 / ?AssociateInstance@MarkupManager@@QAEXPAUInstance@@PAPAX@Z)
void MarkupManager::AssociateInstance(Instance* instance, void** ref)
{
    *ref = nullptr;
    for (MarkUpBox* box = static_cast<MarkUpBox*>(m_staticBoxList.next);
         box != nullptr;
         box = static_cast<MarkUpBox*>(box->next)) {
        if (box->markup != nullptr && static_cast<int>(box->markup->introID) == instance->introUniqueID) {
            box->instance = instance;
            box->flags = box->markup->flags & ~static_cast<uint32_t>(MUD_FLAG_DISABLED);

            if (OBJ_CheckFamily(instance, 0x1f) != 0) {
                box->flags |= static_cast<uint32_t>(MUD_FLAG_ROPE);
            } else if (OBJ_CheckFamily(instance, 0x21) != 0) {
                box->flags |= static_cast<uint32_t>(MUD_FLAG_WATER);
            } else if (OBJ_CheckFamily(instance, 0x2a) != 0) {
                box->flags |= static_cast<uint32_t>(MUD_FLAG_ZIPLINE);
            }

            box->associateRef = ref;
            *ref = box;
        }
    }
}

// 0x0045de10 (PDB: 0x0045f5b0 / ?DisAssociateInstance@MarkupManager@@QAEXPAUInstance@@PAX@Z)
void MarkupManager::DisAssociateInstance(Instance* instance, void* handle)
{
    (void)instance;
    MarkUpBox* box = static_cast<MarkUpBox*>(handle);
    if (box != nullptr && box->associateRef != nullptr && *box->associateRef != nullptr) {
        box->instance = nullptr;
        *box->associateRef = nullptr;
        box->associateRef = nullptr;
        box->flags |= static_cast<uint32_t>(MUD_FLAG_DISABLED);
    }
}

// 0x0045de40 (PDB: 0x0045f5e0 / ?RemoveMarkup@MarkupManager@@IAEXPAUMarkUp@@HPAUBaseInstance@@@Z)
void MarkupManager::RemoveMarkup(MarkUp* markupList, int count, BaseInstance* instance)
{
    for (int i = 0; i < count; ++i) {
        MarkUp* target = &markupList[i];
        for (MarkUpBox* box = static_cast<MarkUpBox*>(m_staticBoxList.next);
             box != nullptr;
             box = static_cast<MarkUpBox*>(box->next)) {
            if (box->markup == target && (instance == nullptr || box->instance == instance)) {
                if (box->associateRef != nullptr) {
                    *box->associateRef = nullptr;
                    box->associateRef = nullptr;
                }
                FreeMarkUpBox(box);
                break;
            }
        }
    }
}

// 0x0045deb0 (PDB: 0x0045f650 / ?RemoveLevelMarkup@MarkupManager@@QAEXPBULevel@@@Z)
void MarkupManager::RemoveLevelMarkup(const Level* level)
{
    if (level->numMarkUps > 0 && gPlayer != nullptr && gPlayer->lastAttachedMarkup != nullptr) {
        const MarkUp* lastMarkup = gPlayer->lastAttachedMarkup->markup;
        if (lastMarkup >= level->markupList && lastMarkup < level->markupList + level->numMarkUps) {
            PLAYER_ForgetLastMarkup();
        }
    }
    RemoveMarkup(level->markupList, level->numMarkUps, nullptr);
}

// 0x0045df10 (PDB: 0x0045f6b0 / ?RemoveInstanceMarkup@MarkupManager@@QAEXPAUBaseInstance@@@Z)
void MarkupManager::RemoveInstanceMarkup(BaseInstance* instance)
{
    Model* model = instance->object->modelList[instance->currentBaseModel];
    RemoveMarkup(static_cast<MarkUp*>(model->markUpList), model->numMarkUps, instance);
}

// 0x0045df40 (PDB: 0x0045f6e0 / ?GetMarkUp@MarkupManager@@QBEPBUMarkUp@@PAX@Z)
const MarkUp* MarkupManager::GetMarkUp(void* handle) const
{
    return static_cast<MarkUpBox*>(handle)->markup;
}

// 0x0045df50 (PDB: 0x0045f6f0 / ?FindMarkUp@MarkupManager@@QBEPAVMarkUpBox@@HH@Z)
MarkUpBox* MarkupManager::FindMarkUp(int markupID, int introUniqueID) const
{
    for (MarkUpBox* box = static_cast<MarkUpBox*>(m_staticBoxList.next);
         box != nullptr;
         box = static_cast<MarkUpBox*>(box->next)) {
        if (box->markup != nullptr && static_cast<int>(box->markup->markupID) == markupID) {
            if (introUniqueID == 0) {
                return box;
            }
            if (box->instance != nullptr && box->instance->intro->UniqueID == introUniqueID) {
                return box;
            }
        }
    }
    return nullptr;
}

// 0x0045dfa0 (PDB: 0x0045f740 / ?GetPlayerMarkupTuneData@@YAPBUPlayerMarkupTuneData@@I@Z)
const PlayerMarkupTuneData* GetPlayerMarkupTuneData(unsigned int flags)
{
    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    const PlayerProp* prop = static_cast<const PlayerProp*>(playerInst->data);
    switch (flags & kTuneTypeMask) {
        case MUD_FLAG_WALLVERTPOLE:
            return prop->oldData.PlayerMarkupTuneDataTable.WallVPole;
        case MUD_FLAG_VERTPOLE:
            return prop->oldData.PlayerMarkupTuneDataTable.VPole;
        case MUD_FLAG_HORIZPOLE:
            return prop->oldData.PlayerMarkupTuneDataTable.HPole;
        case MUD_FLAG_LADDER:
            return prop->oldData.PlayerMarkupTuneDataTable.Ladder;
        case MUD_FLAG_WATER:
            return prop->oldData.PlayerMarkupTuneDataTable.Water;
        case MUD_FLAG_ROPE:
            return prop->oldData.PlayerMarkupTuneDataTable.Rope;
        case MUD_FLAG_JUMPLANDING:
            return prop->oldData.PlayerMarkupTuneDataTable.JumpLanding;
        case MUD_FLAG_ZIPLINE:
            return prop->oldData.PlayerMarkupTuneDataTable.Zipline;
        default:
            return prop->oldData.PlayerMarkupTuneDataTable.Ledge;
    }
}

// 0x0045e040 (PDB: 0x0045f7e0 / ?GetGlobalMarkupTuneData@@YAPBUGlobalMarkupTuneData@@I@Z)
const GlobalMarkupTuneData* GetGlobalMarkupTuneData(unsigned int flags)
{
    switch (flags & kTuneTypeMask) {
        case MUD_FLAG_WALLVERTPOLE:
            return &globalInfo->markupTuneData.WallVPole;
        case MUD_FLAG_VERTPOLE:
            return &globalInfo->markupTuneData.VPole;
        case MUD_FLAG_ROPE:
            return &globalInfo->markupTuneData.Rope;
        case MUD_FLAG_LADDER:
            return &globalInfo->markupTuneData.Ladder;
        case MUD_FLAG_HORIZPOLE:
            return &globalInfo->markupTuneData.HPole;
        case MUD_FLAG_ZIPLINE:
            return &globalInfo->markupTuneData.Zipline;
        case MUD_FLAG_WATER:
            return &globalInfo->markupTuneData.Water;
        case MUD_FLAG_JUMPLANDING:
            return &globalInfo->markupTuneData.JumpLanding;
        default:
            return &globalInfo->markupTuneData.Ledge;
    }
}

// 0x0045e0f0 (PDB: 0x0045f890 / ?MARKUP_Find@@YAPAVMarkUpBox@@HH@Z)
MarkUpBox* MARKUP_Find(int markupID, int introUniqueID)
{
    return gMarkUpDetector->FindMarkUp(markupID, introUniqueID);
}

// PDB: 0x004702f0 / ?MARKUP_FindDebug@@YAXHH@Z
void MARKUP_FindDebug(int markupID, int introUniqueID)
{
    (void)markupID;
    (void)introUniqueID;
}

// 0x0045e110 (PDB: 0x0045f8b0 / ?IsEnabled@MarkUpBox@@QBE_NXZ)
bool MarkUpBox::IsEnabled() const
{
    if ((flags & static_cast<uint32_t>(MUD_FLAG_DISABLED)) != 0) {
        return false;
    }
    if (instance != nullptr) {
        if ((instance->iflags2 & 0x00000002) != 0) {
            return false;
        }
        if ((instance->iflags2 & 0x20000000) != 0) {
            return false;
        }
        if (IsDynamic() && (instance->iflags & 0x00000800) != 0) {
            return false;
        }
    }
    return true;
}

// 0x0045e160 (PDB: 0x0045f900 / ?MARKUP_GetDTPData@@YAPAUMarkupDTPData@@PAUMarkUp@@@Z)
MarkupDTPData* MARKUP_GetDTPData(MarkUp* markup)
{
    if (markup->DTPMarkupDataID == 0) {
        return nullptr;
    }
    return static_cast<MarkupDTPData*>(
        DTPDataSection::GetPointer(static_cast<unsigned int>(markup->DTPMarkupDataID)));
}

// 0x0045e180 (PDB: 0x0045f920 / ?Create@MarkupManager@@SAPAV1@II@Z)
MarkupManager* MarkupManager::Create(unsigned int maxBoxes, unsigned int maxPairs)
{
    const unsigned int totalBoxes = maxBoxes + 500u;
    void* mem = cdc::Alloc::Default()->Alloc(sizeof(MarkupManager), cdc::kMemTagDefault);
    if (mem != nullptr) {
        return new (mem) MarkupManager(totalBoxes, maxPairs);
    }
    return nullptr;
}

// 0x0045e1c0 (PDB: 0x0045f960 / ?CreateSAPBox@MarkupManager@@IAEXPAVMarkUpBox@@@Z)
void MarkupManager::CreateSAPBox(MarkUpBox* box)
{
    BaseInstance* inst = box->instance;
    MarkUp* markup = box->markup;
    const bool isDynamic = (inst != nullptr && markup != nullptr && markup->introID == 0);

    if (markup->polyLine != nullptr) {
        const GlobalMarkupTuneData* tune = GetGlobalMarkupTuneData(box->flags);
        const float xyPad = static_cast<float>(tune->maxTargetXYRadius * kMarkupRadiusDiagScale);
        float hiZPad = static_cast<float>(tune->targetHiZRadius * kMarkupRadiusDiagScale);
        float loZPad = static_cast<float>(tune->targetLoZRadius * kMarkupRadiusDiagScale);

        if (hiZPad < 0.0f) {
            hiZPad = 0.0f;
        }
        if (loZPad > hiZPad - 1.0f) {
            loZPad = hiZPad - 1.0f;
        }

        const cdc::Vector3 hiPad = cdc::Vector3::Make(xyPad, xyPad, hiZPad, 0.0f);
        const cdc::Vector3 zeroVec = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        const cdc::Vector3 loPad = cdc::CompMax(cdc::Vector3::Make(xyPad, xyPad, loZPad, 0.0f), zeroVec);

        const cdc::Vector3* points = markup->polyLine->Points();
        cdc::Vector3 lo;
        cdc::Vector3 hi;
        if (isDynamic) {
            const cdc::Vector3 p0 = cdc::Mul3x4(*inst->matrix, points[0]);
            const cdc::Vector3 p1 = cdc::Mul3x4(*inst->matrix, points[1]);
            lo = cdc::CompMin(p0 - loPad, p1 - loPad);
            hi = cdc::CompMax(p0 + hiPad, p1 + hiPad);
        } else {
            lo = cdc::CompMin(points[0] - loPad, points[1] - loPad);
            hi = cdc::CompMax(points[0] + hiPad, points[1] + hiPad);
        }

        if (lo.z > hi.z - 1.0f) {
            lo.z = hi.z - 1.0f;
        }

        SAPBox* prevSap = m_sap->CreateBox(lo, hi, SAPBox::FLAG_STATIC);
        box->sapbox = prevSap;
        prevSap->clientData = EncodeSAPClientData(m_boxPool, box, 0u);

        for (int seg = 1; seg < box->nSegments; ++seg) {
            const cdc::Vector3* curPoints = markup->polyLine->Points();
            if (isDynamic) {
                const cdc::Vector3 p0 = cdc::Mul3x4(*inst->matrix, curPoints[seg]);
                const cdc::Vector3 p1 = cdc::Mul3x4(*inst->matrix, curPoints[seg + 1]);
                lo = cdc::CompMin(p0 - loPad, p1 - loPad);
                hi = cdc::CompMax(p0 + hiPad, p1 + hiPad);
            } else {
                lo = cdc::CompMin(curPoints[seg] - loPad, curPoints[seg + 1] - loPad);
                hi = cdc::CompMax(curPoints[seg] + hiPad, curPoints[seg + 1] + hiPad);
            }

            SAPBox* sap = m_sap->CreateBox(lo, hi, SAPBox::FLAG_STATIC);
            prevSap->next = sap;
            prevSap = sap;
            sap->clientData = EncodeSAPClientData(m_boxPool, box, static_cast<uint32_t>(seg));
        }
    } else {
        const cdc::Vector3 basePos = cdc::Vector3::Make(markup->pos[0], markup->pos[1], markup->pos[2], 0.0f);
        cdc::Vector3 p0 = basePos + cdc::Vector3::Make(
            static_cast<float>(markup->bbox[0]),
            static_cast<float>(markup->bbox[1]),
            static_cast<float>(markup->bbox[2]),
            0.0f);
        cdc::Vector3 p1 = basePos + cdc::Vector3::Make(
            static_cast<float>(markup->bbox[3]),
            static_cast<float>(markup->bbox[4]),
            static_cast<float>(markup->bbox[5]),
            0.0f);

        if (isDynamic) {
            p0 = cdc::Mul3x4(*inst->matrix, p0);
            p1 = cdc::Mul3x4(*inst->matrix, p1);
        }

        const cdc::Vector3 lo = cdc::CompMin(p0, p1);
        const cdc::Vector3 hi = cdc::CompMax(p0, p1);
        SAPBox* sap = m_sap->CreateBox(lo, hi, SAPBox::FLAG_STATIC);
        box->sapbox = sap;
        sap->clientData = EncodeSAPClientData(m_boxPool, box, 0xFFFFu);

        DEBUG_MarkupType(box);
    }
}

// 0x0045e7b0 (PDB: 0x0045ff50 / ?MoveSAPBox@MarkupManager@@IAEXPAVMarkUpBox@@@Z)
void MarkupManager::MoveSAPBox(MarkUpBox* box)
{
    BaseInstance* inst = box->instance;
    MarkUp* markup = box->markup;
    const bool isDynamic = (inst != nullptr && markup != nullptr && markup->introID == 0);

    box->velocity = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    if (inst->body != nullptr) {
        box->velocity = inst->body->GetLinearVelocity();
    } else if (isDynamic && markup->polyLine != nullptr) {
        const cdc::Vector3 curP0 = cdc::Mul3x4(*inst->matrix, markup->polyLine->Points()[0]);
        const cdc::Vector3 oldP0 = cdc::Mul3x4(*inst->oldMatrix, markup->polyLine->Points()[0]);
        box->velocity = (oldP0 - curP0) / g_gameTracker.timeMult;
    }

    if (markup->polyLine != nullptr) {
        const GlobalMarkupTuneData* tune = GetGlobalMarkupTuneData(box->flags);
        const float xyPad = static_cast<float>(tune->maxTargetXYRadius * kMarkupRadiusDiagScale);
        const float loZPad = static_cast<float>(tune->targetLoZRadius * kMarkupRadiusDiagScale);
        const float hiZPad = static_cast<float>(tune->targetHiZRadius * kMarkupRadiusDiagScale);

        const cdc::Vector3 loPad = cdc::Vector3::Make(xyPad, xyPad, loZPad, 0.0f);
        const cdc::Vector3 hiPad = cdc::Vector3::Make(xyPad, xyPad, hiZPad, 0.0f);

        for (SAPBox* sap = box->sapbox; sap != nullptr; sap = sap->next) {
            const uint32_t seg = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(sap->clientData) >> 16);
            const cdc::Vector3* points = markup->polyLine->Points();

            cdc::Vector3 p0;
            cdc::Vector3 p1;
            if (isDynamic) {
                p0 = cdc::Mul3x4(*inst->matrix, points[seg]);
                p1 = cdc::Mul3x4(*inst->matrix, points[seg + 1]);
            } else {
                p0 = points[seg];
                p1 = points[seg + 1];
            }

            const cdc::Vector3 velOffset = box->velocity * kVelocitySweepFrames;
            const cdc::Vector3 p0Next = p0 + velOffset;
            const cdc::Vector3 p1Next = p1 + velOffset;

            const cdc::Vector3 hi = cdc::CompMax(cdc::CompMax(p0, p0Next), cdc::CompMax(p1, p1Next)) + hiPad;
            cdc::Vector3 lo = cdc::CompMin(cdc::CompMin(p0, p0Next), cdc::CompMin(p1, p1Next)) - loPad;
            if (lo.z > hi.z - 1.0f) {
                lo.z = hi.z - 1.0f;
            }

            m_sap->MoveBox(sap, lo, hi);
        }
    } else {
        const cdc::Vector3 basePos = cdc::Vector3::Make(markup->pos[0], markup->pos[1], markup->pos[2], 0.0f);
        cdc::Vector3 p0 = basePos + cdc::Vector3::Make(
            static_cast<float>(markup->bbox[0]),
            static_cast<float>(markup->bbox[1]),
            static_cast<float>(markup->bbox[2]),
            0.0f);
        cdc::Vector3 p1 = basePos + cdc::Vector3::Make(
            static_cast<float>(markup->bbox[3]),
            static_cast<float>(markup->bbox[4]),
            static_cast<float>(markup->bbox[5]),
            0.0f);

        if (isDynamic) {
            p0 = cdc::Mul3x4(*inst->matrix, p0);
            p1 = cdc::Mul3x4(*inst->matrix, p1);
        }

        const cdc::Vector3 velOffset = box->velocity * kVelocitySweepFrames;
        const cdc::Vector3 p0Next = p0 + velOffset;
        const cdc::Vector3 p1Next = p1 + velOffset;

        const cdc::Vector3 lo = cdc::CompMin(cdc::CompMin(p0, p0Next), cdc::CompMin(p1, p1Next));
        const cdc::Vector3 hi = cdc::CompMax(cdc::CompMax(p0, p0Next), cdc::CompMax(p1, p1Next));
        m_sap->MoveBox(box->sapbox, lo, hi);
    }
}

// 0x0045ed80 (PDB: 0x00460520 / ?AddMarkup@MarkupManager@@IAEXPAUMarkUp@@HIPAUBaseInstance@@@Z)
void MarkupManager::AddMarkup(MarkUp* markupList, int count, unsigned int mask, BaseInstance* instance)
{
    for (int i = 0; i < count; ++i) {
        MarkUp* m = &markupList[i];
        uint32_t flags = m->flags;
        int nSegments = 0;

        if (m->polyLine != nullptr) {
            nSegments = m->polyLine->numPoints - 1;
            flags |= static_cast<uint32_t>(MUD_FLAG_POLYLINE);

            if ((flags & (MUD_FLAG_WALLVERTPOLE | MUD_FLAG_LADDER)) != 0) {
                --nSegments;
                if ((flags & MUD_FLAG_LADDER) != 0) {
                    cdc::Vector3* points = m->polyLine->Points();
                    const cdc::Vector3 halfWidth = (points[2] - points[1]) * 0.5f;
                    points[0] = points[0] + halfWidth;
                    points[1] = points[1] + halfWidth;
                }
            }

            if (nSegments <= 0) {
                continue;
            }

            const cdc::Vector3* points = m->polyLine->Points();
            const cdc::Vector3 diff = points[0] - points[nSegments];
            if (diff.IsZero3()) {
                flags |= static_cast<uint32_t>(MUD_FLAG_WRAPS);
            }
        }

        if ((flags & MUD_FLAG_RAILSLIDE) != 0) {
            flags = 0;
        }

        if ((flags & mask) != 0) {
            MarkUpBox* box = static_cast<MarkUpBox*>(LIST_GetFunc(&m_freeBoxList));
            LIST_InsertFunc(&m_staticBoxList, box);

            box->markup = m;
            box->associateRef = nullptr;
            box->velocity = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            box->instance = instance;
            box->flags = flags;
            box->nSegments = nSegments;
            box->attach_delay = 0.0f;
            box->attach_frames = 0.0f;
            CreateSAPBox(box);
        }
    }
}

// 0x0045eed0 (PDB: 0x00460670 / ?AddLevelMarkup@MarkupManager@@QAEXPBULevel@@I@Z)
void MarkupManager::AddLevelMarkup(const Level* level, unsigned int mask)
{
    AddMarkup(level->markupList, level->numMarkUps, mask, nullptr);
}

// 0x0045eef0 (PDB: 0x00460690 / ?AddInstanceMarkup@MarkupManager@@QAEXPAUBaseInstance@@I@Z)
void MarkupManager::AddInstanceMarkup(BaseInstance* instance, unsigned int mask)
{
    Model* model = instance->object->modelList[instance->currentBaseModel];
    AddMarkup(static_cast<MarkUp*>(model->markUpList), model->numMarkUps, mask, instance);
}

// 0x0045ef30 (PDB: 0x004606d0 / ?UpdateInstanceMarkup@MarkupManager@@QAEXPAUBaseInstance@@@Z)
void MarkupManager::UpdateInstanceMarkup(BaseInstance* instance)
{
    for (MarkUpBox* box = static_cast<MarkUpBox*>(m_staticBoxList.next);
         box != nullptr;
         box = static_cast<MarkUpBox*>(box->next)) {
        if (box->instance == instance) {
            MoveSAPBox(box);
        }
    }
}

// 0x0045ef60 (PDB: 0x00460700 / ?GetMarkUpDetected@MarkupManager@@QAEPAPAVMarkUpBox@@PAXAAHII@Z)
MarkUpBox** MarkupManager::GetMarkUpDetected(void* boxHandle, int& outCount, unsigned int excludeMask, unsigned int includeMask)
{
    outCount = 0;
    MarkUpBox* queryBox = static_cast<MarkUpBox*>(boxHandle);
    if (queryBox == nullptr) {
        return nullptr;
    }

    const unsigned int effectiveExclude = excludeMask | static_cast<unsigned int>(MUD_FLAG_DISABLED);
    for (BoxPair* pair = queryBox->sapbox->pairList; pair != nullptr; pair = pair->next) {
        if (pair->otherBox != nullptr) {
            const uint32_t boxIdx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pair->otherBox->clientData)) & 0xFFFFu;
            MarkUpBox* candidate = &m_boxPool[boxIdx];
            if (candidate->IsEnabled() &&
                candidate->markup != nullptr &&
                (candidate->flags & effectiveExclude) == 0 &&
                (candidate->flags & includeMask) != 0) {
                m_mudd[outCount++] = candidate;
            }
        }
    }

    return outCount != 0 ? m_mudd : nullptr;
}

// 0x0045f030 (PDB: 0x004607e0 / ?GetSegmentPos@MarkUpBox@@QBE?AVVector3@cdc@@H@Z)
cdc::Vector3 MarkUpBox::GetSegmentPos(int pointIdx) const
{
    cdc::Vector3 pos = markup->polyLine->Points()[pointIdx];
    if (IsDynamic() && instance->matrix != nullptr) {
        pos = cdc::Mul3x4(*instance->matrix, pos);
    }
    return pos;
}

// 0x0045f0c0 (PDB: 0x00460870 / ?GetSegmentExtents@MarkUpBox@@QBE_NHAAVVector3@cdc@@0@Z)
bool MarkUpBox::GetSegmentExtents(int segIdx, cdc::Vector3& outStart, cdc::Vector3& outEnd) const
{
    if ((flags & MUD_FLAG_ROPE) != 0) {
        const Rope* rope = reinterpret_cast<const Rope*>(
            INSTANCE_Query(static_cast<Instance*>(instance), 0xd5));
        cdc::Vector3 p0;
        cdc::Vector3 p1;
        rope->GetMarkupEndPoints(&p0, &p1);
        if (p1.z > p0.z) {
            outStart = p1;
            outEnd = p0;
        } else {
            outStart = p0;
            outEnd = p1;
        }
        return true;
    }

    if (nSegments != 0 && segIdx < nSegments) {
        outStart = GetSegmentPos(segIdx);
        outEnd = GetSegmentPos(segIdx + 1);
        return true;
    }
    if (nSegments != 0 && segIdx >= nSegments) {
        outStart = GetSegmentPos(nSegments - 1);
        outEnd = GetSegmentPos(nSegments);
        return true;
    }

    return false;
}

// 0x0045f240 (PDB: 0x004609f0 / ?GetFacingNormal@MarkUpBox@@QBE?AVVector3@cdc@@XZ)
cdc::Vector3 MarkUpBox::GetFacingNormal() const
{
    const cdc::Vector3* points = markup->polyLine->Points();
    const cdc::Vector3 v0 = points[0] - points[1];
    const cdc::Vector3 v1 = points[2] - points[1];

    cdc::Vector3 normal;
    cdc::Cross3(&normal, v1, v0);
    normal.Normalize3();

    if (IsDynamic()) {
        normal = cdc::Mul3x3(*instance->matrix, normal);
    }
    return normal;
}

// 0x0045f320 (PDB: 0x00460ad0 / ?MARKUP_IsOrientationValid@@YA_NPBVMarkUpBox@@H@Z)
bool MARKUP_IsOrientationValid(const MarkUpBox* box, int segIdx)
{
    if (!box->IsEnabled()) {
        return false;
    }

    bool valid = false;
    switch (box->flags & kOrientationTypeMask) {
        case MUD_FLAG_ROPE:
        case MUD_FLAG_ZIPLINE:
            valid = true;
            break;

        case MUD_FLAG_LEDGEGRAB: {
            cdc::Vector3 s0;
            cdc::Vector3 s1;
            if (box->GetSegmentExtents(segIdx, s0, s1)) {
                const float elev = cdc::Limit180(MATH3D_ElevationFromPosToPosf(&s0, &s1));
                valid = (std::fabs(elev) <= kFifteenDegreesRad);
            }
            break;
        }

        case MUD_FLAG_HORIZPOLE: {
            cdc::Vector3 s0;
            cdc::Vector3 s1;
            if (box->GetSegmentExtents(segIdx, s0, s1)) {
                const float elev = cdc::Limit180(MATH3D_ElevationFromPosToPosf(&s0, &s1));
                valid = (std::fabs(elev) <= kTenDegreesRad);
            }
            break;
        }

        case MUD_FLAG_VERTPOLE: {
            cdc::Vector3 s0;
            cdc::Vector3 s1;
            if (box->GetSegmentExtents(segIdx, s0, s1)) {
                const float elev = cdc::Limit180(MATH3D_ElevationFromPosToPosf(&s0, &s1) - kPiHalf);
                valid = (std::fabs(elev) <= kTenDegreesRad);
            }
            break;
        }

        case MUD_FLAG_LADDER:
        case MUD_FLAG_WALLVERTPOLE: {
            const cdc::Vector3 normal = box->GetFacingNormal();
            const float elev = cdc::Limit180(MATH3D_ElevationFromVector(&normal));
            valid = (std::fabs(elev) <= kTenDegreesRad);
            break;
        }

        default:
            break;
    }

    return valid;
}

// 0x0045f4d0 (PDB: 0x00460c80 / ?FindMarkUp@MarkupManager@@QBEPAVMarkUpBox@@IHABVVector3@cdc@@M@Z)
MarkUpBox* MarkupManager::FindMarkUp(unsigned int flags, int introUniqueID, const cdc::Vector3& pos, float maxDist) const
{
    float bestDist = maxDist + 1.0f;
    MarkUpBox* bestBox = nullptr;

    for (MarkUpBox* box = static_cast<MarkUpBox*>(m_staticBoxList.next);
         box != nullptr;
         box = static_cast<MarkUpBox*>(box->next)) {
        if ((box->flags & flags) != flags) {
            continue;
        }

        if (introUniqueID != 0) {
            if (box->instance != nullptr && box->instance->intro->UniqueID == introUniqueID) {
                return box;
            }
            if (box->markup != nullptr && static_cast<int>(box->markup->introID) == introUniqueID) {
                return box;
            }
        }

        if (maxDist >= 0.0f) {
            const cdc::Vector3 segPos = box->GetSegmentPos(0);
            const float dist = (segPos - pos).Len3();
            if (dist <= maxDist && dist < bestDist) {
                bestDist = dist;
                bestBox = box;
            }
        }
    }

    return bestBox;
}
