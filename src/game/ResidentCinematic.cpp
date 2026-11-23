#include "game/ResidentCinematic.h"
#include "game/main.h"
#include <cstdlib>
#include <cstring>
#include <new>

extern GameTracker gameTrackerX; // 0x010e52b0 (PDB: 0x010e7ff0)

ResidentCinematic* g_pResidentCinematic = nullptr; // 0x010f0da0

ResidentCinematic::ResidentCinematic()
    : CinematicHandlerHost()
    , m_pCinematicHandler(nullptr)
    , m_restorePositions(true)
    , m_endTriggerID(0)
    , m_pName(nullptr)
    , m_pDataPointer(nullptr)
    , m_dataSize(0)
    , m_packetOffset(0)
    , m_firstPacket(true)
    , m_morePackets(true)
    , m_hasCinematic(false)
    , m_hasSubtitles(false)
    , m_isPlaying(false)
    , m_isCueing(false)
    , m_noRingBuffer(true)
{
}

// 0x004643d0 (PDB: 0x00465d90 / ?ResidentCinematicPlaying@@YA_NXZ)
bool ResidentCinematicPlaying()
{
    return g_pResidentCinematic != nullptr && g_pResidentCinematic->IsCinematicPlaying();
}

// 0x004643f0 (PDB: 0x00465db0 / ?StopResidentCinematic@@YAXXZ)
void StopResidentCinematic()
{
    if (g_pResidentCinematic != nullptr) {
        g_pResidentCinematic->Stop();
    }
}

// 0x00464400 (PDB: 0x00465dc0 / ?StopResidentCinematicForUnit@@YAXH@Z)
void StopResidentCinematicForUnit(int streamUnitID)
{
    if (g_pResidentCinematic != nullptr && g_pResidentCinematic->GetCameraUnitId() == streamUnitID) {
        g_pResidentCinematic->Stop();
    }
}

// 0x00464430 (PDB: 0x00465df0 / ?HasCinematic@ResidentCinematic@@UAE_NXZ)
bool ResidentCinematic::HasCinematic()
{
    return m_hasCinematic;
}

// 0x00464440 (PDB: 0x00465e00 / ?HasSubtitles@ResidentCinematic@@UAE_NXZ)
bool ResidentCinematic::HasSubtitles()
{
    return m_hasSubtitles;
}

// 0x00464450 (PDB: 0x00465e10 / ?IsCinematicPlaying@ResidentCinematic@@UAE_NXZ)
bool ResidentCinematic::IsCinematicPlaying()
{
    return m_pCinematicHandler != nullptr && m_pCinematicHandler->AllDataProcessed();
}

// 0x00464490 (PDB: 0x00465e50 / ?GetMediaTime@ResidentCinematic@@UAEMXZ)
float ResidentCinematic::GetMediaTime()
{
    if (cdc::CineController::s_pInstance != nullptr) {
        return cdc::CineController::s_pInstance->GetEditCineTime() * 30.0f;
    }
    return 0.0f;
}

// 0x004644b0 (PDB: 0x00465e70 / ?IsPlaying@ResidentCinematic@@UAE_NXZ)
bool ResidentCinematic::IsPlaying()
{
    return m_isPlaying;
}

// 0x004644c0 (PDB: 0x00465e80 / ?IsCueing@ResidentCinematic@@UAE_NXZ)
bool ResidentCinematic::IsCueing()
{
    return m_isCueing;
}

// 0x004644d0 (PDB: 0x00465e90 / ?FillCinematicBuffer@ResidentCinematic@@AAEXXZ)
void ResidentCinematic::FillCinematicBuffer()
{
    if (m_pCinematicHandler == nullptr || !m_morePackets) {
        return;
    }

    while (m_morePackets) {
        const char* pkt = m_pDataPointer + m_packetOffset;
        const int pktType = *reinterpret_cast<const int*>(pkt);
        const int pktSize = *reinterpret_cast<const int*>(pkt + 0x04);

        if (pktType == 1) {
            if (m_pCinematicHandler->GetFreeSpaceLowerLimit() < pktSize) {
                return;
            }
            const int writeOff = m_pCinematicHandler->GetWriteOffsetLowerLimit();
            const int bufSize = m_pCinematicHandler->GetBufferSize();
            const int spaceToEnd = bufSize - writeOff;

            if (pktSize < spaceToEnd) {
                std::memcpy(m_pCinematicHandler->GetBuffer() + writeOff, pkt + 0x10, static_cast<size_t>(pktSize));
            } else {
                std::memcpy(m_pCinematicHandler->GetBuffer() + writeOff, pkt + 0x10, static_cast<size_t>(spaceToEnd));
                std::memcpy(m_pCinematicHandler->GetBuffer(), pkt + 0x10 + spaceToEnd, static_cast<size_t>(pktSize - spaceToEnd));
            }

            if (!m_firstPacket) {
                const int endMarker = *reinterpret_cast<const int*>(pkt + 0x14);
                if (endMarker == -1) {
                    m_morePackets = false;
                }
            }
            m_firstPacket = false;

            const int oldLower = m_pCinematicHandler->GetWriteOffsetLowerLimit();
            m_pCinematicHandler->SetWriteOffsetLowerLimit(oldLower + pktSize);
            const int oldUpper = m_pCinematicHandler->GetWriteOffsetUpperLimit();
            m_pCinematicHandler->SetWriteOffsetUpperLimit(oldUpper + pktSize);
        }

        int alignedSize = pktSize;
        if ((alignedSize & 0xf) != 0) {
            alignedSize += 0x10 - (alignedSize & 0xf);
        }
        m_packetOffset += alignedSize + 0x10;
    }
}

// 0x00464650 (PDB: 0x00466010 / ?PackResidentCinematic@ResidentCinematic@@QAEXPAFPAH1@Z)
void ResidentCinematic::PackResidentCinematic(const char* pData, int* pOutSize, int* pOutUnitID)
{
    char* mutableData = const_cast<char*>(pData);
    int* pPackedFlag = reinterpret_cast<int*>(mutableData + 0xc8);
    int* pPackedSize = reinterpret_cast<int*>(mutableData + 0xcc);
    int* pPackedUnit = reinterpret_cast<int*>(mutableData + 0xd0);

    if (*pPackedFlag == 1) {
        *pOutSize = *pPackedSize;
        *pOutUnitID = *pPackedUnit;
        return;
    }

    *pPackedFlag = 1;
    *pOutSize = 0;
    *pOutUnitID = 0;

    int srcOff = 0x800;
    int dstOff = 0x800;
    bool keepGoing = true;
    bool firstDataPkt = true;

    while (keepGoing) {
        const char* pkt = mutableData + srcOff;
        const int pktType = *reinterpret_cast<const int*>(pkt);
        const int pktSize = *reinterpret_cast<const int*>(pkt + 0x04);

        int alignedSize = pktSize;
        if ((alignedSize & 0xf) != 0) {
            alignedSize += 0x10 - (alignedSize & 0xf);
        }

        if (pktType == 1) {
            if (!firstDataPkt) {
                const int unitOrEnd = *reinterpret_cast<const int*>(pkt + 0x14);
                if (*pOutUnitID < unitOrEnd) {
                    *pOutUnitID = unitOrEnd;
                }
                if (unitOrEnd == -1) {
                    keepGoing = false;
                }
            }
            firstDataPkt = false;
            std::memmove(mutableData + dstOff, pkt + 0x10, static_cast<size_t>(pktSize));
            dstOff += pktSize;
            *pOutSize += pktSize;
        }

        srcOff += alignedSize + 0x10;
    }

    *pPackedUnit = *pOutUnitID;
    *pPackedSize = *pOutSize;
}

// 0x00464750 (PDB: 0x00466110 / ?Stop@ResidentCinematic@@UAEXXZ)
void ResidentCinematic::Stop()
{
    if (m_pCinematicHandler == nullptr) {
        return;
    }
    m_isPlaying = false;
    gameTrackerX.activeCinematic = nullptr;
    m_pCinematicHandler->Stop();
    CinematicHandler::Destroy(m_pCinematicHandler);
    g_pResidentCinematic = nullptr;
    delete this;
}

// 0x004647a0 (PDB: 0x00466160 / ?ActivateInstances@ResidentCinematic@@UAEXXZ)
void ResidentCinematic::ActivateInstances()
{
    if (m_pCinematicHandler != nullptr) {
        m_pCinematicHandler->ActivateInstances();
    }
}

// 0x004647b0 (PDB: 0x00466170 / ?DirectInstance@ResidentCinematic@@UAE_NPAUInstance@@@Z)
bool ResidentCinematic::DirectInstance(Instance* inst)
{
    if (m_pCinematicHandler != nullptr) {
        return m_pCinematicHandler->DirectInstance(inst);
    }
    return false;
}

// 0x004647d0 (PDB: 0x00466190 / ?DirectCamera@ResidentCinematic@@UAE_NPAUCamera@@@Z)
bool ResidentCinematic::DirectCamera(Camera* camera)
{
    if (m_pCinematicHandler != nullptr) {
        return m_pCinematicHandler->DirectCamera(camera);
    }
    return false;
}

// 0x004647f0 (PDB: 0x004661b0 / ?GetCameraUnitId@ResidentCinematic@@UAEHXZ)
int ResidentCinematic::GetCameraUnitId()
{
    if (m_pCinematicHandler != nullptr) {
        return m_pCinematicHandler->GetCameraUnitId();
    }
    return 0;
}

// 0x00464800 (PDB: 0x004661c0 / ?Init@ResidentCinematic@@QAEXPBDH_N1HPAFH@Z)
void ResidentCinematic::Init(
    const char* pName,
    int streamUnitID,
    bool cameraControl,
    bool restorePositions,
    int endTriggerID,
    const char* pDataPointer,
    int dataSize)
{
    m_pName = pName;
    m_dataSize = dataSize;
    m_restorePositions = restorePositions;
    m_pDataPointer = pDataPointer;
    m_firstPacket = true;
    m_morePackets = true;
    m_endTriggerID = endTriggerID;

    const int hasCineVal = *reinterpret_cast<const int*>(pDataPointer + 0x20);
    m_hasCinematic = (hasCineVal != 0);
    const int hasSubVal = *reinterpret_cast<const int*>(pDataPointer + 0x24);
    m_hasSubtitles = (hasSubVal != 0);

    m_packetOffset = 0x800;
    m_pCinematicHandler = CinematicHandler::Create(this, cameraControl, restorePositions, endTriggerID);

    if (m_noRingBuffer) {
        int outSize = 0;
        int outUnit = 0;
        PackResidentCinematic(m_pDataPointer, &outSize, &outUnit);
        m_pCinematicHandler->SetBufferPointer(
            const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(m_pDataPointer + m_packetOffset)));
        const int oldLower = m_pCinematicHandler->GetWriteOffsetLowerLimit();
        m_pCinematicHandler->SetWriteOffsetLowerLimit(oldLower + m_dataSize);
        const int oldUpper = m_pCinematicHandler->GetWriteOffsetUpperLimit();
        m_pCinematicHandler->SetWriteOffsetUpperLimit(oldUpper + m_dataSize);
    }
    (void)streamUnitID;
}

// 0x004648c0 (PDB: 0x00466280 / ?PlayResidentCinematic@@YAXPBDH_N1HPAFH@Z)
void PlayResidentCinematic(
    const char* pName,
    int streamUnitID,
    bool cameraControl,
    bool restorePositions,
    int endTriggerID,
    const char* pDataPointer,
    int dataSize)
{
    if (g_pResidentCinematic != nullptr) {
        g_pResidentCinematic->Stop();
    }

    void* mem = std::malloc(sizeof(ResidentCinematic));
    g_pResidentCinematic = (mem != nullptr) ? new (mem) ResidentCinematic() : nullptr;
    if (g_pResidentCinematic != nullptr) {
        g_pResidentCinematic->Init(
            pName, streamUnitID, cameraControl, restorePositions, endTriggerID, pDataPointer, dataSize);
        g_pResidentCinematic->Play();
    }
}

// 0x00464960 (PDB: 0x00466320 / ?ProcessResidentCinematic@@YAXXZ)
void ProcessResidentCinematic()
{
    if (g_pResidentCinematic == nullptr || g_pResidentCinematic->m_pCinematicHandler == nullptr) {
        return;
    }
    if (!g_pResidentCinematic->m_noRingBuffer) {
        g_pResidentCinematic->FillCinematicBuffer();
    }
    g_pResidentCinematic->m_pCinematicHandler->ActivateInstances();
    g_pResidentCinematic->m_pCinematicHandler->NextFrame();
    if (g_pResidentCinematic->m_pCinematicHandler->ReadyToPlay()) {
        g_pResidentCinematic->Stop();
    }
}

// 0x004649b0 (PDB: 0x00466370 / ?Play@ResidentCinematic@@UAEXXZ)
void ResidentCinematic::Play()
{
    if (m_pCinematicHandler == nullptr) {
        return;
    }
    m_isPlaying = true;
    gameTrackerX.activeCinematic = this;
    m_pCinematicHandler->Start();
    if (m_pCinematicHandler == nullptr) {
        return;
    }
    if (!m_noRingBuffer) {
        FillCinematicBuffer();
    }
    m_pCinematicHandler->ActivateInstances();
    m_pCinematicHandler->NextFrame();
    if (m_pCinematicHandler->ReadyToPlay()) {
        Stop();
    }
}
