#ifndef GAME_STREAM_RELOCATEWORLD_H
#define GAME_STREAM_RELOCATEWORLD_H

#include "cdc/runtime/cdcMath/Math.h"

struct Camera;
struct CameraKey;
struct Instance;
struct Level;
struct MarkUp;
struct SFXMkr;
struct Spline;
struct StreamUnit;
struct StreamUnitPortal;
struct Terrain;
struct VMObject;

// 0x005d31c0 (PDB: 0x005d5c80 / ?STREAM_RelocateAttackWaveMovePosLimits@@YAXPAUStreamUnit@@ABVVector3@cdc@@@Z)
void STREAM_RelocateAttackWaveMovePosLimits(StreamUnit* unit, const cdc::Vector3& offset);

// 0x005d3310 (PDB: 0x005d5dd0 / ?RelocateCameras@@YAXPAUCameraKey@@HABVVector3@cdc@@@Z)
void RelocateCameras(CameraKey* cameras, int numCameras, const cdc::Vector3& offset);

// 0x005d3370 (PDB: 0x005d5e30 / ?RelocateVMObjects@@YAXPAUVMObject@@HABVVector3@cdc@@@Z)
void RelocateVMObjects(VMObject* vmObjects, int numVMObjects, const cdc::Vector3& offset);

// 0x005d34a0 (PDB: 0x005d5f60 / ?RelocateSFXMarkers@@YAXPAUSFXMkr@@HABVVector3@cdc@@@Z)
void RelocateSFXMarkers(SFXMkr* markers, int numMarkers, const cdc::Vector3& offset);

// 0x005d3500 (PDB: 0x005d5fc0 / ?STREAM_RelocateMisc@@YAXABVVector3@cdc@@@Z)
void STREAM_RelocateMisc(const cdc::Vector3& offset);

// 0x005d3520 (PDB: 0x005d5fe0 / ?RelocateSavedCameras@@YAXPAUCamera@@PAULevel@@ABVVector3@cdc@@@Z)
void RelocateSavedCameras(Camera* camera, Level* level, const cdc::Vector3& offset);

// 0x005d3640 (PDB: 0x005d6100 / ?STREAM_AdjustSpline@@YAXPAUSpline@@ABVVector3@cdc@@@Z)
void STREAM_AdjustSpline(Spline* spline, const cdc::Vector3& offset);

// 0x005d3690 (PDB: 0x005d6150 / ?STREAM_OffsetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@_N@Z)
void STREAM_OffsetInstancePosition(Instance* instance, const cdc::Vector3& offset, bool isPortalOffset);

// 0x005d3740 (PDB: 0x005d6200 / ?STREAM_SetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);

// 0x005d37c0 (PDB: 0x005d6280 / ?RelocateStreamPortals@@YAXPAUStreamUnitPortal@@HABVVector3@cdc@@@Z)
void RelocateStreamPortals(StreamUnitPortal* portals, int numPortals, const cdc::Vector3& offset);

// 0x005d3830 (PDB: 0x005d62f0 / ?RelocateMarkUps@@YAXPAUMarkUp@@HABVVector3@cdc@@@Z)
void RelocateMarkUps(MarkUp* markups, int numMarkups, const cdc::Vector3& offset);

// 0x005d38b0 (PDB: 0x005d6370 / ?RelocateTerrain@@YAXPAUTerrain@@ABVVector3@cdc@@@Z)
void RelocateTerrain(Terrain* terrain, const cdc::Vector3& offset);

// 0x005d39e0 (PDB: 0x005d64a0 / ?STREAM_RelocateUnit@@YAXPAUStreamUnit@@ABVVector3@cdc@@@Z)
void STREAM_RelocateUnit(StreamUnit* unit, const cdc::Vector3& offset);

#endif // GAME_STREAM_RELOCATEWORLD_H
