#pragma once

#ifndef GAME_BGOBJECT_H
#define GAME_BGOBJECT_H

struct BGInstance;
struct CameraCore;
struct Instance;
struct MultiSpline;
struct Terrain;

// 0x0041d5f0 (PDB: 0x0041c5c0 / ?BGOBJECT_SplineUpdate@@YAXPAUBGInstance@@PAUMultiSpline@@@Z)
void BGOBJECT_SplineUpdate(BGInstance* bgInstance, MultiSpline* multiSpline);

// 0x0041d860 (PDB: 0x0041c830 / ?BGOBJECT_UnlinkFromParent@@YAXPAUBGInstance@@@Z)
void BGOBJECT_UnlinkFromParent(BGInstance* bgInstance);

// 0x0041d880 (PDB: 0x0041c850 / ?BGOBJECT_LinkToParent@@YAXPAUBGInstance@@PAUInstance@@H@Z)
void BGOBJECT_LinkToParent(BGInstance* bgInstance, Instance* instance, int seg);

// 0x0041d8a0 (PDB: 0x0041c870 / ?BGOBJECT_InitObjects@@YAXPAUTerrain@@@Z)
void BGOBJECT_InitObjects(Terrain* terrain);

// 0x0041d8e0 (PDB: 0x0041c8b0 / ?BGOBJECT_DynamicLinkToParent@@YAXPAUBGInstance@@PAUInstance@@H@Z)
void BGOBJECT_DynamicLinkToParent(BGInstance* bgInstance, Instance* instance, int seg);

// 0x0041da60 (PDB: 0x0041ca30 / ?BGOBJECT_Process@@YAXPAUTerrain@@PAUCameraCore@@@Z)
void BGOBJECT_Process(Terrain* terrain, CameraCore* camera);

#endif // GAME_BGOBJECT_H
