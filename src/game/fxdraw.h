#ifndef GAME_FXDRAW_H
#define GAME_FXDRAW_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/fx.h"

#include <cstddef>
#include <cstdint>

namespace cdc {
class RenderFSEffect;
}

struct Instance;
struct Model;
struct Object;
class ParticleString;
struct RopeRenderParameters;

// PDB TI: 0x6f4b / size: 0x20 (32 bytes)
struct DRAWVERTEX {
    float x;            // 0x00
    float y;            // 0x04
    float z;            // 0x08
    unsigned int color; // 0x0c
    float u;            // 0x10
    float v;            // 0x14
    int anPad[2];       // 0x18..0x1f
};
static_assert(sizeof(DRAWVERTEX) == 0x20, "DRAWVERTEX size mismatch");
static_assert(offsetof(DRAWVERTEX, color) == 0x0c, "DRAWVERTEX::color offset mismatch");
static_assert(offsetof(DRAWVERTEX, u) == 0x10, "DRAWVERTEX::u offset mismatch");

// PDB TI: 0xbe5c / size: 0x14 (20 bytes)
struct DRAWSPRITE {
    float x;            // 0x00
    float y;            // 0x04
    float z;            // 0x08
    int color;          // 0x0c
    float size;         // 0x10
};
static_assert(sizeof(DRAWSPRITE) == 0x14, "DRAWSPRITE size mismatch");
static_assert(offsetof(DRAWSPRITE, size) == 0x10, "DRAWSPRITE::size offset mismatch");

// PDB TI: 0xbe86 / size: 0x130 (304 bytes)
struct ropeRenderInfo {
    DRAWVERTEX ps2PtCache[3]; // 0x00
    cdc::Vector3 ptCache[3];  // 0x60
    DRAWVERTEX quadPts[4];    // 0x90
    int currentPt;            // 0x110
    int tex;                  // 0x114
    int texTop;               // 0x118
    int texBottom;            // 0x11c
    unsigned int attr;        // 0x120
    float width;              // 0x124
    float baseV;              // 0x128
    float lengthPerV;         // 0x12c
};
static_assert(sizeof(ropeRenderInfo) == 0x130, "ropeRenderInfo size mismatch");
static_assert(offsetof(ropeRenderInfo, ptCache) == 0x60, "ropeRenderInfo::ptCache offset mismatch");
static_assert(offsetof(ropeRenderInfo, quadPts) == 0x90, "ropeRenderInfo::quadPts offset mismatch");
static_assert(offsetof(ropeRenderInfo, currentPt) == 0x110, "ropeRenderInfo::currentPt offset mismatch");
static_assert(offsetof(ropeRenderInfo, lengthPerV) == 0x12c, "ropeRenderInfo::lengthPerV offset mismatch");

// PDB TI: 0x69dd / size: 0xc000 (49152 bytes)
struct VertexPool {
    struct Vtx {
        float x;
        float y;
        float z;
        float pad;
    } vertex[2048];           // 0x0000..0x7fff
    unsigned int color[4096]; // 0x8000..0xbfff
};
static_assert(sizeof(VertexPool) == 0xc000, "VertexPool size mismatch");
static_assert(offsetof(VertexPool, color) == 0x8000, "VertexPool::color offset mismatch");

// Retail 0x004462b0 / PDB 0x004475d0
float MATH3D_RandFloat(float minVal, float maxVal);

// Retail 0x004462f0 / PDB 0x00447610
void FXDRAW_DrawGlowQuad(
    DRAWVERTEX* verts,
    float x,
    float y,
    float z,
    float size,
    unsigned int color,
    int sortPush,
    int blendMode,
    unsigned int tpageid,
    int screenSpace);

// Retail 0x00446490 / PDB 0x004477b0
void FXDRAW_DrawScreenPoly(int blendMode, unsigned int color, int sortPush);

// Retail 0x004465d0 / PDB 0x004478f0
void FXDRAW_DrawSnow();

// Retail 0x00446a40 / PDB 0x00447d60
void FXDRAW_WaterFX(bool underwater);

// Retail 0x00446f10 / PDB 0x00448230
void FXDRAW_Get_Rope_Edge_Points(
    DRAWVERTEX* p0,
    DRAWVERTEX* p1,
    DRAWVERTEX* p2,
    DRAWVERTEX* outLeft,
    DRAWVERTEX* outRight,
    float halfWidth,
    float zScale);

// Retail 0x00446fe0 / PDB 0x00448300
void FXDRAW_Add_Rope_Seg(cdc::Vector3* pt, ropeRenderInfo* info, int isLast);

// Retail 0x004472b0 / PDB 0x004485d0
void FXDRAW_ZipLine(
    RopeRenderParameters* introParams,
    RopeRenderParameters* objParams,
    Object* obj,
    cdc::Vector3* startPt,
    cdc::Vector3* endPt,
    cdc::Vector3* midPt);

// Retail 0x004475c0 / PDB 0x004488e0
void FXDRAW_ResetFSFX();

// Retail 0x004475d0 / PDB 0x004488f0
void FXDRAW_DrawFSFX(cdc::RenderFSEffect* effect, float intensity);

// Retail 0x00447600 / PDB 0x00448920
void FXDRAW_RenderFSFX();

// Retail 0x00447850 / PDB 0x00448b70
void FXDRAW_Lightning(
    _FXLightning* lightning,
    cdc::Matrix* wcTransform,
    cdc::Matrix* instMatrix,
    cdc::Vector3* startPos,
    cdc::Vector3* endPos);

// Retail 0x00448c20 / PDB 0x00449f40
void FXDRAW_Draw_Particle_Ribbon(
    cdc::Matrix* wcTransform,
    FXParticleGen* gen,
    _FXTracker* fxTracker);

// Retail 0x00449270 / PDB 0x0044a590
void FXDRAW_DrawRain();

// Retail 0x00449440 / PDB 0x0044a760
void FXDRAW_DrawRingPoints(
    Model* model,
    VertexPool* vpool,
    cdc::Matrix* mat,
    int color,
    int type,
    int maxQuads);

// Retail 0x00449c60 / PDB 0x0044af80
void FXDRAW_DrawMiniParticles(FXMiniParticleSystem* sys);

// Retail 0x00449ed0 / PDB 0x0044b1f0
void FXDRAW_Rope(
    RopeRenderParameters* introParams,
    RopeRenderParameters* objParams,
    Object* obj,
    ParticleString* ps,
    cdc::Vector3* p1,
    cdc::Vector3* p2);

// Retail 0x0044a6c0 / PDB 0x0044b9e0
void FXDRAW_HalvePlaneGetRingPoints(
    Instance* inst,
    cdc::Matrix* wcTransform,
    VertexPool* vpool,
    _FXCutplane* cutplane);

// Retail 0x0044a850 / PDB 0x0044bb70
void FXDRAW_DrawRing2(
    cdc::Matrix* wcTransform,
    const cdc::Vector3& pos,
    cdc::Matrix* ringMat,
    int r1,
    int r2,
    int r3,
    int h1,
    int h2,
    int h3,
    int predX,
    int predY,
    int zCheck,
    int color,
    int tpageid,
    _FXBlastringEffect* effect);

// Retail 0x0044b450 / PDB 0x0044c770
void FXDRAW_Grapple();

// Retail 0x0044bd40 / PDB 0x0044d060
void FXDRAW_DrawRing(
    cdc::Matrix* wcTransform,
    const cdc::Vector3& pos,
    cdc::Matrix* ringMat,
    int r1,
    int r2,
    int r3,
    int h1,
    int h2,
    int h3,
    int zCheck,
    int color,
    _FXBlastringEffect* effect);

#endif // GAME_FXDRAW_H
