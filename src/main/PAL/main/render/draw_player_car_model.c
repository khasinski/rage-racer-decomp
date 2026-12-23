#include "common.h"
#include "game/asset.h"
#include "game/race.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/asset_internal.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "psyq/gte.h"


/*
 * GameRenderObject -> GPU-primitive submitter. Subtracts the active view's
 * horizon from the object's y, builds a stack of rotation matrices from the
 * object's angle sets, loads each transform into the GTE at 0x1F80011C and
 * dispatches the primitive builder SubmitModel on the scratchpad OT
 * (0x1F800000) at increasing depth buckets. The negated lightMatrix and
 * frontWheelRot[1] are the mirrored copies (flip X/Z columns). otDepth is the
 * base OT bucket; zoneLight is the lighting zone from GetTrackZoneBlend, 0 for none.
 */
void DrawPlayerCarModel(GameRenderObject *obj) {
    CarModelAsset *view = g_CarModelAsset;
    Matrix rot;
    Matrix bodyView;
    Matrix bodyRot;
    Matrix modelRot;
    Matrix lightMatrix;
    Matrix frontWheelRot[2];
    Matrix rearWheelRot;
    s16 wheelOffset[4];
    s32 wheelPos[8];
    s32 modelPos[3];
    s32 unused[4]; /* reserved stack slot present in the original */
    s32 zoneLight;
    s32 otDepth;
    s32 i;

    obj->y -= view->horizon;
    obj->modelY -= view->horizon;
    BuildRotMatrixY(&rot, 0x800 - obj->angleY);
    BuildRotMatrixX(&bodyView, obj->bodyPitch);
    MulMatrix2(&rot, &bodyView);
    MulMatrix0(&g_SceneLightMatrix, &bodyView, &lightMatrix);

    if (g_SceneId != 8) {
        zoneLight = GetTrackZoneBlend(obj->trackProgress);
        if (zoneLight != 0) {
            ApplyZoneLighting(zoneLight, &lightMatrix);
        }
    }
    SetLightMatrix(&lightMatrix);

    lightMatrix.m[0][0] = -lightMatrix.m[0][0];
    lightMatrix.m[0][2] = -lightMatrix.m[0][2];
    lightMatrix.m[1][0] = -lightMatrix.m[1][0];
    lightMatrix.m[1][2] = -lightMatrix.m[1][2];
    lightMatrix.m[2][0] = -lightMatrix.m[2][0];
    lightMatrix.m[2][2] = -lightMatrix.m[2][2];

    bodyRot = bodyView;
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &bodyView);

    BuildRotMatrixY(&rot, 0x800 - obj->modelYaw);
    BuildRotMatrixX(&modelRot, obj->modelPitch);
    MulMatrix2(&rot, &modelRot);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &modelRot);
    BuildRotMatrixZ(&rot, obj->modelRoll);
    MulMatrix2(&modelRot, &rot);

    modelPos[0] = obj->x;
    modelPos[2] = obj->z;
    modelPos[1] = obj->modelY;
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, modelPos, &rot);
    g_ScratchRenderMode = 0;
    SubmitModel(SCRATCHPAD, 1);

    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, modelPos, &rot);
    g_ScratchRenderMode = 0;
    SubmitModel(SCRATCHPAD, 1);

    BuildRotMatrixZ(&modelRot, obj->bodyRoll);
    MulMatrix2(&bodyView, &modelRot);
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, obj, &modelRot);
    g_ScratchRenderMode = 0;
    SubmitModel(SCRATCHPAD, g_ModelBankCount < 1);

    otDepth = obj->renderDepth * 2;
    if (obj->wheelRotation & 0x1000) {
        otDepth += 10;
    }
    BuildRotMatrixZ(&rot, obj->bodyRoll - obj->bodyRollVelocity);
    MulMatrix(&bodyRot, &rot);
    MulMatrix(&bodyView, &rot);
    BuildRotMatrixX(&rearWheelRot, obj->wheelRotation);
    MulMatrix2(&bodyView, &rearWheelRot);

    BuildRotMatrixY(&rot, obj->steeringAngle / 12);
    BuildRotMatrixX(&frontWheelRot[0], obj->wheelRotation);
    MulMatrix2(&rot, &frontWheelRot[0]);
    MulMatrix2(&bodyView, &frontWheelRot[0]);

    frontWheelRot[1].m[0][0] = -frontWheelRot[0].m[0][0];
    frontWheelRot[1].m[0][1] = frontWheelRot[0].m[0][1];
    frontWheelRot[1].m[0][2] = -frontWheelRot[0].m[0][2];
    frontWheelRot[1].m[1][0] = -frontWheelRot[0].m[1][0];
    frontWheelRot[1].m[1][1] = frontWheelRot[0].m[1][1];
    frontWheelRot[1].m[1][2] = -frontWheelRot[0].m[1][2];
    frontWheelRot[1].m[2][0] = -frontWheelRot[0].m[2][0];
    frontWheelRot[1].m[2][1] = frontWheelRot[0].m[2][1];
    frontWheelRot[1].m[2][2] = -frontWheelRot[0].m[2][2];
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, obj, &rearWheelRot);
    g_ScratchRenderMode = 0;
    SubmitModel(SCRATCHPAD, (otDepth + 3 < g_ModelBankCount) ? (otDepth + 3) : 1);

    for (i = 0; i < 2; i++) {
        CarModelAsset *v = g_CarModelAsset;
        s32 ax = v->modelOffsetX;
        if (i % 2) {
            ax = -ax;
        }
        wheelOffset[0] = ax;
        wheelOffset[1] = v->modelOffsetY;
        wheelOffset[2] = v->modelOffsetZ;
        ApplyMatrix(&bodyRot, wheelOffset, wheelPos);
        wheelPos[0] += obj->x;
        wheelPos[1] += obj->y;
        wheelPos[2] += obj->z;
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, wheelPos, &frontWheelRot[i]);
        g_ScratchRenderMode = 0;
        SubmitModel(SCRATCHPAD, (otDepth + 2 < g_ModelBankCount) ? (otDepth + 2) : 1);
        SetLightMatrix(&lightMatrix);
    }

    obj->y += g_CarModelAsset->horizon;
    obj->modelY += g_CarModelAsset->horizon;
    if (zoneLight != 0) {
        RestoreColorMatrix();
    }
}


void DrawCar(GameRenderObject *obj) {
    Matrix rot;
    Matrix bodyView;
    Matrix bodyRot;
    Matrix modelRot;
    Matrix lightMatrix;
    Matrix frontWheelRot[2];
    Matrix rearWheelRot;
    s16 wheelOffset[4];
    s32 wheelPos[4];
    s32 cameraDelta[4];
    s32 modelPos[4];
    s32 viewPos[4];
    s32 zoneLight;
    s32 otDepth;
    s32 i;
    s32 model;
    s32 *cam = &SCRATCH_PRIM_CURSOR_WORD;
    s16 *lod;

    model = g_CarModelByCourse[g_CourseIndex][obj->modelIndex];
    lod = g_CarModelBankTable[model];
    obj->y -= g_TrackRenderTable->models[model].horizon;
    obj->modelY -= g_TrackRenderTable->models[model].horizon;

    cameraDelta[0] = obj->x - cam[2];
    cameraDelta[1] = 0;
    cameraDelta[2] = obj->z - cam[4];
    ApplyMatrixLV(SCRATCH_VIEW_MATRIX_GTE, cameraDelta, viewPos);
    if (cameraDelta[0] < 0) {
        cameraDelta[0] = -cameraDelta[0];
    }
    if (cameraDelta[2] < 0) {
        cameraDelta[2] = -cameraDelta[2];
    }
    otDepth = cameraDelta[0] + cameraDelta[2];
    if (viewPos[2] >= 0) {
        if (otDepth < 0xD00) {
            BuildRotMatrixY(&rot, 0x800 - obj->angleY);
            BuildRotMatrixX(&bodyView, obj->bodyPitch);
            MulMatrix2(&rot, &bodyView);
            MulMatrix0(&g_SceneLightMatrix, &bodyView, &lightMatrix);
            zoneLight = GetTrackZoneBlend(obj->trackProgress);
            if (zoneLight != 0) {
                ApplyZoneLighting(zoneLight, &lightMatrix);
            }
            SetLightMatrix(&lightMatrix);

            lightMatrix.m[0][0] = -lightMatrix.m[0][0];
            lightMatrix.m[0][2] = -lightMatrix.m[0][2];
            lightMatrix.m[1][0] = -lightMatrix.m[1][0];
            lightMatrix.m[1][2] = -lightMatrix.m[1][2];
            lightMatrix.m[2][0] = -lightMatrix.m[2][0];
            lightMatrix.m[2][2] = -lightMatrix.m[2][2];

            bodyRot = bodyView;
            MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &bodyView);

            BuildRotMatrixY(&rot, 0x800 - obj->modelYaw);
            BuildRotMatrixX(&modelRot, obj->modelPitch);
            MulMatrix2(&rot, &modelRot);
            MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &modelRot);
            BuildRotMatrixZ(&rot, obj->modelRoll);
            MulMatrix2(&modelRot, &rot);

            modelPos[0] = obj->x;
            modelPos[2] = obj->z;
            modelPos[1] = obj->modelY;
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, modelPos, &rot);
            g_ScratchRenderMode = 0;
            SubmitModel(SCRATCHPAD, (lod[0] + 1 < g_ModelBankCount) ? (lod[0] + 1) : 1);

            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, modelPos, &rot);
            g_ScratchRenderMode = 0;
            SubmitModel(SCRATCHPAD, (lod[0] + 1 < g_ModelBankCount) ? (lod[0] + 1) : 1);

            BuildRotMatrixZ(&modelRot, obj->bodyRoll);
            MulMatrix2(&bodyView, &modelRot);
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, obj, &modelRot);
            g_ScratchRenderMode = lod[1] << 16;
            SubmitModel(SCRATCHPAD, (lod[0] < g_ModelBankCount) ? lod[0] : 1);

            BuildRotMatrixZ(&rot, obj->bodyRoll - obj->bodyRollVelocity);
            MulMatrix(&bodyRot, &rot);
            MulMatrix(&bodyView, &rot);
            BuildRotMatrixX(&rearWheelRot, obj->wheelRotation);
            MulMatrix2(&bodyView, &rearWheelRot);

            BuildRotMatrixY(&rot, obj->steeringAngle * 2);
            BuildRotMatrixX(&frontWheelRot[0], obj->wheelRotation);
            MulMatrix2(&rot, &frontWheelRot[0]);
            MulMatrix2(&bodyView, &frontWheelRot[0]);

            frontWheelRot[1].m[0][0] = -frontWheelRot[0].m[0][0];
            frontWheelRot[1].m[0][1] = frontWheelRot[0].m[0][1];
            frontWheelRot[1].m[0][2] = -frontWheelRot[0].m[0][2];
            frontWheelRot[1].m[1][0] = -frontWheelRot[0].m[1][0];
            frontWheelRot[1].m[1][1] = frontWheelRot[0].m[1][1];
            frontWheelRot[1].m[1][2] = -frontWheelRot[0].m[1][2];
            frontWheelRot[1].m[2][0] = -frontWheelRot[0].m[2][0];
            frontWheelRot[1].m[2][1] = frontWheelRot[0].m[2][1];
            frontWheelRot[1].m[2][2] = -frontWheelRot[0].m[2][2];
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, obj, &rearWheelRot);
            g_ScratchRenderMode = 0;
            SubmitModel(SCRATCHPAD, (lod[0] + 3 < g_ModelBankCount) ? (lod[0] + 3) : 1);

            for (i = 0; i < 2; i++) {
                s32 ax = g_TrackRenderTable->models[model].axis0;
                if (i % 2) {
                    ax = -ax;
                }
                wheelOffset[0] = ax;
                wheelOffset[1] = g_TrackRenderTable->models[model].axis1;
                wheelOffset[2] = g_TrackRenderTable->models[model].axis2;
                ApplyMatrix(&bodyRot, wheelOffset, wheelPos);
                wheelPos[0] += obj->x;
                wheelPos[1] += obj->y;
                wheelPos[2] += obj->z;
                SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, wheelPos, &frontWheelRot[i]);
                g_ScratchRenderMode = 0;
                SubmitModel(SCRATCHPAD, (lod[0] + 2 < g_ModelBankCount) ? (lod[0] + 2) : 1);
                SetLightMatrix(&lightMatrix);
            }
        } else if (otDepth < 0x2500) {
            BuildRotMatrixY(&rot, 0x800 - obj->angleY);
            BuildRotMatrixX(&bodyRot, obj->bodyPitch);
            MulMatrix2(&rot, &bodyRot);
            MulMatrix0(&g_SceneLightMatrix, &bodyRot, &lightMatrix);
            zoneLight = GetTrackZoneBlend(obj->trackProgress);
            if (zoneLight != 0) {
                ApplyZoneLighting(zoneLight, &lightMatrix);
            }
            SetLightMatrix(&lightMatrix);

            BuildRotMatrixZ(&rot, obj->bodyRoll);
            MulMatrix2(&bodyRot, &rot);
            MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rot);
            SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, obj, &rot);
            g_ScratchRenderMode = lod[1] << 16;
            SubmitModel(SCRATCHPAD, (lod[0] + 4 < g_ModelBankCount) ? (lod[0] + 4) : 1);
        }
    }

    obj->y += g_TrackRenderTable->models[model].horizon;
    obj->modelY += g_TrackRenderTable->models[model].horizon;
    if (zoneLight != 0) {
        RestoreColorMatrix();
    }
}
