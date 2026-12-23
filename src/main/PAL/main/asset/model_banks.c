#include "common.h"
#include "game/asset.h"
#include "game/asset_internal.h"
#include "game/car.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/scratchpad.h"
#include "game/track.h"
#include "psyq/gpu.h"

s32 GetCarAssetIndex(s32 model, s32 grade) {
    return g_CarModelBaseIndex[model] + grade;
}

s32 GetCarUnlockLevel(s32 model) {
    return g_CarTable[model].modelVariant + g_CarModelUnlockBase[model];
}

void InitRenderState(s32 otShift) {
    SCRATCH_FACE_OT_SHIFT = 0xA;
    SCRATCH_FT4_B = 0x80;
    SCRATCH_FT4_G = 0x80;
    SCRATCH_FT4_R = 0x80;
    SCRATCH_FT4_CODE = POLY_FT4_CODE;
    SCRATCH_GT4_B = 0xFF;
    SCRATCH_GT4_G = 0xFF;
    SCRATCH_GT4_R = 0xFF;
    SCRATCH_GT4_CODE = POLY_GT4_CODE;
    SCRATCH_CLIP_X1 = SCREEN_WIDTH;
    SCRATCH_CLIP_Y1 = SCREEN_HEIGHT;
    g_VisibleCellMask = g_MainVisibleCellMask;
    SCRATCH_OT_SHIFT = otShift;
    SCRATCH_CLIP_X0 = 0;
    SCRATCH_CLIP_Y0 = 0;
    g_VisibleCellList = g_MainVisibleCellList;
    SCRATCH_MIRROR = g_MirrorMode;
}

void RegisterModelBank(ModelBankHeader *base, s32 index) {
    AssetAddress *ptr;
    u32 i;

    ptr = base->models;
    g_ModelBanks[index] = base;
    base->table.pointer = ResolveAssetAddress(base, base->table.offset);
    base->normals.pointer = ResolveAssetAddress(base, base->normals.offset);
    for (i = 0; i < base->modelCount; i++) {
        ptr->pointer = ResolveAssetAddress(base, ptr->offset);
        ptr++;
    }
}

void UnrelocateModelBank(ModelBankHeader *base, s32 offset) {
    AssetAddress *ptr;
    u32 i;

    ptr = base->models;
    base->table.offset -= offset;
    base->normals.offset -= offset;
    for (i = 0; i < base->modelCount; i++) {
        ptr->offset -= offset;
        ptr++;
    }
}

/* Points the renderer's scratchpad model cursor at one registered bank. */
void SelectModelBank(s32 index) {
    g_ModelBankCount = g_ModelBanks[index]->modelCount;
    SCRATCHPAD->modelTable = g_ModelBanks[index]->table.pointer;
    SCRATCHPAD->modelNormals = g_ModelBanks[index]->normals.pointer;
    SCRATCHPAD->models = g_ModelBanks[index]->models;
}

void RegisterCourseModels(CourseModelAssetHeader *base) {
    CourseModelAssetEntry *entry = base->models;
    s32 count = base->modelCount;
    s32 i;

    SCRATCH_COURSE_BANK = entry;
    g_CourseModelCount = count;
    for (i = 0; i < g_CourseModelCount; i++) {
        entry->geometry.pointer = ResolveAssetAddress(base, entry->geometry.offset);
        entry->model.pointer = ResolveAssetAddress(base, entry->model.offset);
        entry++;
    }
}

void InstallTerrainCellData(void *data) {
    TerrainCellAssetAddress address;
    TerrainCellAssetHeader *header;
    AssetAddress *ptr;
    s32 count;
    s32 i;

    address.data = data;
    g_TerrainCellGrid = address.grid;
    address.bytes += TERRAIN_CELL_GRID_SIZE;
    g_CellVisibilityTable = address.visibilityRows;
    address.bytes += CELL_VISIBILITY_TABLE_SIZE;
    header = address.header;
    ptr = header->cells;
    count = header->cellCount;
    SCRATCH_CELL_TABLE = ptr;
    g_TerrainCellCount = count;
    SCRATCH_CELL_FACES = address.bytes + header->faces.offset;
    for (i = 0; i < count; i++) {
        ptr->pointer = address.bytes + ptr->offset;
        ptr++;
    }
}

void SetCarImageSlot(CarImageData *asset, s32 index) {
    g_CarImageSlots[index] = asset;
}

void UploadCarImage(s32 index) {
    LoadImage(&g_CarImageRect, g_CarImageSlots[index]);
}

void SetCarModelSlot(CarModelAsset *asset, s32 index) {
    g_CarModelSlots[index] = asset;
}

void SelectCarModelSlot(s32 index) {
    g_CarModelAsset = g_CarModelSlots[index];
}

void ModelBankNoOp(void) {
}
