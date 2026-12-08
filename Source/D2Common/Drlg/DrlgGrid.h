#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2DrlgCoordIndexCtxStrc;
struct D2DrlgCoordStrc;
struct D2DrlgCoordsStrc;
struct D2DrlgGridStrc;
struct D2DrlgMapStrc;
struct D2DrlgVertexStrc;
struct D2PoolManagerStrc;

namespace D2Common::Drlg::DrlgGrid {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
// Recursive 4-directional flood-fill on grid cells.
void __fastcall DRLGGRID_FloodFillGridCoords(struct D2DrlgCoordIndexCtxStrc * pFloodFillContext, int nX, int nY, int nDirection);
void __fastcall OverwriteFlag(int * pFlag, int32_t nFlag);
void __fastcall OrFlag(int * pFlag, int32_t nFlag);
void __fastcall AndFlag(int * pFlag, int32_t nFlag);
void __fastcall XorFlag(int * pFlag, int32_t nFlag);
void __fastcall OverwriteFlagIfZero(int * pFlag, int32_t nFlag);
void __fastcall AndNegatedFlag(int * pFlag, int32_t nFlag);
// Returns 1 if grid pointer is non-null and has data.
BOOL __fastcall DRLGGRID_IsGridValid(struct D2DrlgGridStrc * pDrlgGrid);
BOOL __fastcall IsPointInsideGridArea(struct D2DrlgGridStrc * pDrlgGrid, int32_t nX, int32_t nY);
// Applies a flag operation (set/clear/xor) to a single grid cell (nX,nY).
void __fastcall AlterGridFlag(struct D2DrlgGridStrc * pDrlgGrid, int32_t nX, int32_t nY, int32_t nFlag, int32_t eOperation);
eD2GridCellFlags * __fastcall GetOffset(struct D2DrlgGridStrc * pGrid1, uint32_t nOffsetx, int32_t nOffset);
// Returns the grid flags at the specified (nX, nY) coordinates in the DRLG grid.
int __fastcall GetGridFlags(struct D2DrlgGridStrc * pGrid, int nX, int nY);
// Applies a flag operation (set/clear/xor) across all cells in the grid using the operation table apFlagOperations[eOperation].
void __fastcall AlterAllGridFlags(struct D2DrlgGridStrc * pDrlgGrid, int32_t nFlag, int32_t eOperation);
void __fastcall FlagOperations(struct D2DrlgGridStrc * pGrid, int32_t nOpIndex, int32_t nCount);
// Bresenham-like walk between vertices applying flags to each grid cell.
void __fastcall DRLGGRID_SetEdgeGridFlags(struct D2DrlgGridStrc * pDrlgGrid, struct D2DrlgVertexStrc * pEdge, int nFlag, int eOperation, BOOL bIncludeEndpoints);
// Bresenham line with perpendicular width, bounds-checked.
void __fastcall DRLGGRID_SetLineFlagsWithWidth(struct D2DrlgGridStrc * pDrlgGrid, struct D2DrlgVertexStrc * pEdge, struct D2DrlgCoordsStrc * pDrlgCoords, int nFlag, int eOperation, int nLineWidth);
// @sourcefile .\DRLG\DrlgGrid.cpp
void __fastcall DRLGGRID_InitGridCells(struct D2PoolManagerStrc * pMemory, struct D2DrlgGridStrc * pDrlgGrid, int32_t nWidth, int32_t nHeight);
void __fastcall FillGrid(struct D2DrlgGridStrc * pDrlgGrid, int32_t nWidth, int32_t nHeight, int * pCellPos, int * pCellRowOffsets);
// Initializes a sub-grid view into parent cell flags using the tile data window; allocates row offsets with the parent stride.
// @sourcefile .\DRLG\DrlgGrid.cpp
void __fastcall DRLGGRID_InitGridFromTileData(struct D2PoolManagerStrc * pMemory, struct D2DrlgGridStrc * pGrid, eD2GridCellFlags * pParentCells, struct D2DrlgCoordStrc * pTileData, int nParentRowStride);
// Builds a sub-grid view into an external cell flag array using the provided coordinate window and row stride.
void __fastcall FillExternalCellFlags(struct D2DrlgGridStrc * pDrlgGrid, struct D2DrlgMapStrc * pCellPos, struct D2DrlgCoordStrc * pDrlgCoord, int32_t nWidth, int * pCellFlags);
// @sourcefile .\DRLG\DrlgGrid.cpp
void __fastcall DRLGGRID_FreeGrid(struct D2PoolManagerStrc * pMemory, struct D2DrlgGridStrc * pGrid);
// Clears grid metadata (flags/row offsets) and marks grid as unused.
void __fastcall ResetGrid(struct D2DrlgGridStrc * pDrlgGrid);
#endif // D2_MODULE_D2Common
// 1 internal function (defined in .cpp)

} // namespace D2Common::Drlg::DrlgGrid