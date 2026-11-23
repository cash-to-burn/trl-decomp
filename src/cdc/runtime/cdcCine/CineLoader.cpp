#include "cdc/runtime/cdcCine/CineLoader.h"
#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcCine/CineCommandFactory.h"
#include "cdc/runtime/cdcCine/CineManager.h"
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#endif

namespace cdc {

namespace {

void ReportLoadFailure(const char* message)
{
#ifdef _WIN32
    OutputDebugStringA(message);
#else
    (void)message;
#endif
}

} // namespace

void DataLoader::Align(uint32_t alignment)
{
    const uintptr_t mask = static_cast<uintptr_t>(alignment - 1);
    while ((reinterpret_cast<uintptr_t>(m_pCurrent) & mask) != 0) {
        ++m_pCurrent;
    }
}

const char* DataLoader::LoadIdentifier()
{
    const char* str = reinterpret_cast<const char*>(m_pCurrent);
    m_pCurrent += std::strlen(str) + 1;
    return str;
}

float DataLoader::LoadFloat()
{
    Align(4);
    float val = 0.0f;
    std::memcpy(&val, m_pCurrent, sizeof(float));
    m_pCurrent += sizeof(float);
    return val;
}

int16_t DataLoader::LoadShort()
{
    Align(2);
    int16_t val = 0;
    std::memcpy(&val, m_pCurrent, sizeof(int16_t));
    m_pCurrent += sizeof(int16_t);
    return val;
}

int32_t DataLoader::LoadLong()
{
    Align(4);
    int32_t val = 0;
    std::memcpy(&val, m_pCurrent, sizeof(int32_t));
    m_pCurrent += sizeof(int32_t);
    return val;
}

uint8_t DataLoader::LoadByte()
{
    const uint8_t val = *m_pCurrent;
    ++m_pCurrent;
    return val;
}

// 0x005e2f30 (PDB: 0x005e5c90 / ?RelocateStrings@DataLoader@cdc@@QAEPADXZ)
char* DataLoader::RelocateStrings()
{
    uint32_t totalBytes = 0;
    for (uint32_t i = 0; i < m_stringPointers.size; ++i) {
        totalBytes += static_cast<uint32_t>(std::strlen(*m_stringPointers[i])) + 1;
    }

    char* pBuffer = static_cast<char*>(Alloc::Default()->Alloc(totalBytes, kMemTagDefault));
    char* pWrite = pBuffer;
    for (uint32_t i = 0; i < m_stringPointers.size; ++i) {
        const char* src = *m_stringPointers[i];
        const size_t len = std::strlen(src) + 1;
        std::memcpy(pWrite, src, len);
        *m_stringPointers[i] = pWrite;
        pWrite += len;
    }

    m_stringPointers.clear();
    return pBuffer;
}

// 0x005e2960 (PDB: 0x005e56f0 / ?GetCineName@CineLoader@cdc@@SAPBDPBD@Z)
const char* CineLoader::GetCineName(const uint8_t* pData)
{
    return reinterpret_cast<const char*>(pData + 4);
}

// 0x005e3c20 (PDB: 0x005e6950 / ?LoadFromBuffer@CineLoader@cdc@@SAPAVCineData@2@PBD_N@Z)
CineData* CineLoader::LoadFromBuffer(const uint8_t* pData, bool bRelocateStrings)
{
    if (CineManager::s_pInstance == nullptr) {
        CineManager::Create();
    }

    CineData* pCineData = new CineData();
    CineLoader loader(pData);
    const bool ok = loader.LoadCineData(pCineData);
    if (bRelocateStrings) {
        pCineData->SetStringBuffer(loader.RelocateStrings());
    }
    if (ok) {
        pCineData->m_matSpawningOffset.Identity();
        CineManager::s_pInstance->AddCineData(pCineData);
        return pCineData;
    }

    delete pCineData;
    return nullptr;
}

// 0x005e3a30 (PDB: 0x005e6760 / ?LoadCineData@CineLoader@cdc@@QAE_NPAVCineData@2@@Z)
bool CineLoader::LoadCineData(CineData* pCineData)
{
    if (m_loader.LoadShort() != static_cast<int16_t>(CineData::kFormatVersion)) {
        return false;
    }

    m_useIntID = static_cast<uint8_t>(m_loader.LoadShort());
    pCineData->GetNameRef() = m_loader.LoadIdentifier();
    m_loader.m_stringPointers.push_back(&pCineData->GetNameRef());

    pCineData->GetIDRef() = m_loader.LoadID();
    m_loader.LoadLong();
    pCineData->GetEndTimeRef() = m_loader.LoadFloat();

    const int16_t numSplines = m_loader.LoadShort();
    Array<CineSpline*>& splines = pCineData->GetSplinesRef();
    splines.resize(static_cast<uint32_t>(numSplines), nullptr);
    for (int16_t i = 0; i < numSplines; ++i) {
        LoadCineSpline(splines[static_cast<uint32_t>(i)]);
    }

    const int offset = m_loader.GetOffset();
    const int16_t marker = m_loader.LoadShort();
    if (marker != kMarker) {
        char buf[512];
        std::snprintf(
            buf,
            sizeof(buf),
            "LoadCineData() \"%s\" failed %d at cine offset %d (0x%x)",
            pCineData->GetName(),
            static_cast<int>(marker),
            offset,
            offset);
        ReportLoadFailure(buf);
        return false;
    }
    return true;
}

// 0x005e38d0 (PDB: 0x005e6600 / ?LoadCineSpline@CineLoader@cdc@@QAE_NAAPAVCineSpline@2@@Z)
bool CineLoader::LoadCineSpline(CineSpline*& pSpline)
{
    const int16_t marker = m_loader.LoadShort();
    if (marker != kMarker) {
        const int offset = m_loader.GetOffset();
        char buf[256];
        std::snprintf(
            buf,
            sizeof(buf),
            "LoadCineSpline() failed %d at cine offset %d (0x%x)",
            static_cast<int>(marker),
            offset,
            offset);
        ReportLoadFailure(buf);
        return false;
    }

    const uint8_t type = m_loader.LoadByte();
    switch (type) {
    case TypeDirectorSpline: {
        DirectorSpline* s = new DirectorSpline();
        pSpline = s;
        return LoadDirectorSpline(s->AsDirectorSpline());
    }
    case TypeFOVSpline: {
        FOVSpline* s = new FOVSpline();
        pSpline = s;
        return LoadFOVSpline(s->AsFOVSpline());
    }
    case TypeMasterCommandSpline: {
        MasterCommandSpline* s = new MasterCommandSpline();
        pSpline = s;
        return LoadMasterCommandSpline(s->AsMasterCommandSpline());
    }
    case TypeCineThreeDSpline: {
        CineThreeDSpline* s = new CineThreeDSpline();
        pSpline = s;
        return LoadCineThreeDSpline(s->AsCineThreeDSpline());
    }
    default:
        return false;
    }
}

bool CineLoader::LoadDirectorSpline(DirectorSpline* pSpline)
{
    return LoadCommandNodes(pSpline->GetNodesRef());
}

bool CineLoader::LoadFOVSpline(FOVSpline* pSpline)
{
    return LoadOneAxisNodes(pSpline->GetNodesRef());
}

bool CineLoader::LoadMasterCommandSpline(MasterCommandSpline* pSpline)
{
    return LoadCommandNodes(pSpline->GetNodesRef());
}

// 0x005e3750 (PDB: 0x005e6480 / ?LoadCineThreeDSpline@CineLoader@cdc@@QAE_NPAVCineThreeDSpline@2@@Z)
bool CineLoader::LoadCineThreeDSpline(CineThreeDSpline* pSpline)
{
    (void)m_loader.LoadIdentifier();
    pSpline->GetFocusSplineRef() = m_loader.LoadID();
    pSpline->GetColorRef().r = m_loader.LoadFloat();
    pSpline->GetColorRef().g = m_loader.LoadFloat();
    pSpline->GetColorRef().b = m_loader.LoadFloat();
    pSpline->GetActorClassRef().m_id = m_loader.LoadID();
    pSpline->GetExpandRef() = (m_loader.LoadByte() != 0);
    pSpline->GetCloneRef() = (m_loader.LoadByte() != 0);
    pSpline->GetCloneLocationRef() = (m_loader.LoadByte() != 0);
    pSpline->GetCloneSourceRef() = m_loader.LoadID();

    LoadCineThreeDNodes(pSpline->GetPointsRef());
    LoadOneAxisNodes(pSpline->GetRollNodesRef());
    LoadCineThreeDNodes(pSpline->GetScaleNodesRef());
    LoadCommandNodes(pSpline->GetCommandNodesRef());
    return true;
}

// 0x005e3490 (PDB: 0x005e61c0 / ?LoadCineThreeDNodes@CineLoader@cdc@@QAE_NAAV?$Array@PAVCineThreeDNode@cdc@@@2@@Z)
bool CineLoader::LoadCineThreeDNodes(Array<CineThreeDNode*>& nodes)
{
    const int16_t numNodes = m_loader.LoadShort();
    nodes.resize(static_cast<uint32_t>(numNodes), nullptr);
    for (int16_t i = 0; i < numNodes; ++i) {
        CineThreeDNode* node = new CineThreeDNode();
        nodes[static_cast<uint32_t>(i)] = node;
        node->GetNodePosRef().x = m_loader.LoadFloat();
        node->GetNodePosRef().y = m_loader.LoadFloat();
        node->GetNodePosRef().z = m_loader.LoadFloat();
        node->GetControlPosRef().x = m_loader.LoadFloat();
        node->GetControlPosRef().y = m_loader.LoadFloat();
        node->GetControlPosRef().z = m_loader.LoadFloat();
        node->GetTimeRef() = m_loader.LoadFloat();
        LoadCineCommands(node->GetCommandsRef());
    }
    return true;
}

// 0x005e2ff0 (PDB: 0x005e5d50 / ?LoadOneAxisNodes@CineLoader@cdc@@QAE_NAAV?$Array@PAVOneAxisNode@cdc@@@2@@Z)
bool CineLoader::LoadOneAxisNodes(Array<OneAxisNode*>& nodes)
{
    const int16_t numNodes = m_loader.LoadShort();
    nodes.resize(static_cast<uint32_t>(numNodes), nullptr);
    for (int16_t i = 0; i < numNodes; ++i) {
        OneAxisNode* node = new OneAxisNode();
        nodes[static_cast<uint32_t>(i)] = node;
        node->GetXRef() = m_loader.LoadFloat();
        node->GetVRef() = m_loader.LoadFloat();
        node->GetTimeRef() = m_loader.LoadFloat();
    }
    return true;
}

// 0x005e3660 (PDB: 0x005e6390 / ?LoadCommandNodes@CineLoader@cdc@@QAE_NAAV?$Array@PAVCommandNode@cdc@@@2@@Z)
bool CineLoader::LoadCommandNodes(Array<CommandNode*>& nodes)
{
    const int16_t numNodes = m_loader.LoadShort();
    nodes.resize(static_cast<uint32_t>(numNodes), nullptr);
    for (int16_t i = 0; i < numNodes; ++i) {
        CommandNode* node = new CommandNode();
        nodes[static_cast<uint32_t>(i)] = node;
        node->GetTimeRef() = m_loader.LoadFloat();
        LoadCineCommands(node->GetCommandsRef());
    }
    return true;
}

// 0x005e3100 (PDB: 0x005e5e60 / ?LoadCineCommands@CineLoader@cdc@@QAE_NAAVCineCommands@2@@Z)
bool CineLoader::LoadCineCommands(CineCommands& commands)
{
    const int16_t numCommands = m_loader.LoadShort();
    Array<CineCommandBase*>& cmdArray = commands.GetCineCommandsRef();
    cmdArray.resize(static_cast<uint32_t>(numCommands), nullptr);
    for (int16_t i = 0; i < numCommands; ++i) {
        cmdArray[static_cast<uint32_t>(i)] = LoadCineCommand();
    }
    return true;
}

RuntimeCineCommand* CineLoader::LoadCineCommand()
{
    return CineCommandFactory::s_pInstance->LoadCineCommand(m_loader);
}

} // namespace cdc
