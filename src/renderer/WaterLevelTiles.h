#pragma once

#ifndef MASTER
void MarkTilesOfWaterRects(int8 (*aWaterFineBlockList)[MAX_SMALL_SECTORS], const CRect *ms_aWaterRects, int32 ms_nNoOfWaterLevels);
void RemoveTilesUnderLand(int8 (*aWaterFineBlockList)[MAX_SMALL_SECTORS], const float *ms_aWaterZs);
void FindLargeTiles(int8 (*aWaterBlockList)[MAX_LARGE_SECTORS], int8 (*aWaterFineBlockList)[MAX_SMALL_SECTORS]);
#endif
