#include "common.h"
#include "game/asset.h"
#include "game/car.h"
#include "game/showroom_internal.h"
#include "game/asset_internal.h"
#include "game/menu.h"
#include "game/race.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/state.h"
#include "game/track.h"
#include "game/vector.h"
#include "psyq/gte.h"

/* Flips the double-buffered showroom slot and re-registers it. */
void SwapCarModelSlot(void) {
    g_CarModelSlot = g_CarModelSlot < 1;
    InstallCarModelSlot();
}

void DrawCarSlotHighlight(s32 slot) {
    u8 **scratch = &SCRATCH_PRIM_CURSOR_AS(u8);
    u8 *base = g_DrawBuffer;
    u8 *value = *scratch;

    *scratch = GameQueueTileTrans(base + 0xCC, value, 0x24, (slot * 16) + 0x24, 0x50, 0x10, 0, 0, 0xFF);
}

void DrawMenuCarView(void) {
    Matrix rotationMatrix;
    Matrix yawMatrix;
    Vec4 center;
    Vec4 pivot;
    s32 carIndex;
    s32 viewY;
    s32 viewX;
    s32 angle;
    s32 targetAngle;
    s32 offset;
    s32 centerZ;
    s32 modelSlot;
    s32 *position;

    pivot = g_MenuCarPivotOffset;
    SCRATCH_VIEW_Y = -64;
    SCRATCH_VIEW_Z = -256;
    SCRATCH_VIEW_X = 0;
    SCRATCH_VIEW_ANGLE_X = 0x100;
    SCRATCH_VIEW_ANGLE_Y = 0;
    SCRATCH_VIEW_ANGLE_Z = 0;

    SetCameraRotMatrix();
    ScaleMatrix(SCRATCH_VIEW_MATRIX_GTE, &g_MenuViewScale);

    if (g_MenuViewOffsetTarget >= 250000) {
        if (g_MenuViewOffset < 2500) {
            g_MenuViewOffset = 2500;
        }
    }

    targetAngle = g_MenuViewAngleTarget;
    angle = g_MenuViewAngle;
    viewX = targetAngle - angle;
    if (viewX != 0) {
        if (viewX < 0) {
            if (angle <= 299999) {
                if (g_CarSwapToIndex >= 0) {
                    if (g_AssetLoadState != 0) {
                        return;
                    }
                    SwapCarModelSlot();
                    g_CarSwapFromIndex = g_CarSwapToIndex;
                    g_CarSwapToIndex = -1;
                } else {
                    g_MenuViewAngle = (viewX - 24) / 24 + angle;
                }
            } else {
                g_MenuViewAngle = (viewX - 24) / 24 + angle;
            }
        } else {
            if (angle > 900000 && g_CarSwapToIndex >= 0) {
                if (g_AssetLoadState != 0) {
                    return;
                }
                SwapCarModelSlot();
                g_CarSwapFromIndex = g_CarSwapToIndex;
                g_CarSwapToIndex = -1;
            } else {
                g_MenuViewAngle = (viewX + 24) / 24 + angle;
            }
        }
    }

    viewX = ((g_MenuViewAngle + 300000) % 600000 - 300000) / 1000;
    carIndex = g_CarSwapFromIndex;
    viewY = g_MenuViewOffsetTarget - g_MenuViewOffset;
    if (viewY != 0) {
        if (viewY > 0) {
            viewY = (250008 - viewY) / 8;
        } else {
            viewY = (viewY - 12) / 12;
        }
    }

    g_MenuViewOffset = viewY + g_MenuViewOffset;
    viewY = g_MenuViewOffset / 1000;
    g_PlayerCar.runtime.modelIndex = GetCarAssetIndex(carIndex, g_CarTable[carIndex].modelVariant);
    g_PlayerTireCompound = g_CarTable[carIndex].tireCompound;

    if (g_PadHeld & PAD_R2) {
        if (g_PlayerSteerAngle < 6144) {
            g_PlayerSteerAngle += 192;
        }
    }
    if (g_PadHeld & PAD_L2) {
        s32 *steerAngle = &g_PlayerSteerAngle;
        if (*steerAngle >= -6143) {
            *steerAngle -= 192;
        }
    }

    g_PlayerTransmission = g_CarTable[carIndex].transmission;
    g_PlayerCarWheelAngle = (g_PlayerCarWheelAngle + 68) & 0xFFF;

    if (g_PadHeld & PAD_L1) {
        if (g_MenuViewSpin < 64) {
            g_MenuViewSpin++;
        }
    }
    if (g_PadHeld & PAD_R1) {
        if (g_MenuViewSpin >= -63) {
            g_MenuViewSpin--;
        }
    }

    g_PlayerCar.pose.rotation.y += g_MenuViewSpin;
    BuildRotMatrixY(&rotationMatrix, g_PlayerCar.pose.rotation.y);
    pivot.z = (s16)(-((s16)g_CarModelAsset->modelOffsetZ / 2));
    ApplyMatrixLV(&rotationMatrix, &pivot, &center);
    BuildRotMatrixY(&yawMatrix, 0x800 - g_PlayerCar.pose.rotation.y);
    BuildRotMatrixX(&rotationMatrix, g_PlayerCar.pose.rotation.x);
    MulMatrix2(&yawMatrix, &rotationMatrix);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotationMatrix);

    g_PlayerCar.pose.position[0] = center.x - (g_MenuAltLayout != 0 ? (offset = viewX - 23) : (offset = viewX - 52));
    modelSlot = g_CarModelSlot;
    position = &g_PlayerCar.pose.position[1];
    centerZ = center.z;
    *position = viewY + 30;
    g_PlayerCar.pose.position[2] = -centerZ;
    g_PlayerRenderRotation = g_PlayerCar.pose.rotation;
    g_PlayerRenderY = *position;
    SelectModelBank(modelSlot);
    position = &g_PlayerCar.pose.position[0];
    DrawPlayerCarModel(position);

    *position = (g_MenuAltLayout != 0 ? 23 : 52) - viewX;
    g_PlayerCar.pose.position[1] = viewY + 30;
    g_PlayerCar.pose.position[2] = 0;
    SelectModelBank(14);
    g_ScratchOrderingTableBaseWord += 120;
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &g_PlayerCar.pose.position[0], &rotationMatrix);
    SCRATCH_ENV_MODE4 = 0;
    SubmitModel(SCRATCHPAD, (g_ModelBankCount > 5) ? 5 : 1);
    g_ScratchOrderingTableBaseWord -= 120;
}

/* The course diorama behind COURSE SELECT and RANKING, with the carousel easing. */
void DrawMenuCourseView(void) {
    Matrix rotationMatrix;
    Matrix yawMatrix;
    s32 viewX;
    s32 viewY;
    s32 course;

    SCRATCH_VIEW_Y = -64;
    SCRATCH_VIEW_Z = -256;
    SCRATCH_VIEW_X = 0;
    SCRATCH_VIEW_ANGLE_X = 0x100;
    SCRATCH_VIEW_ANGLE_Y = 0;
    SCRATCH_VIEW_ANGLE_Z = 0;

    SetCameraRotMatrix();
    ScaleMatrix(SCRATCH_VIEW_MATRIX_GTE, &g_MenuViewScale);

    if (g_MenuViewOffsetTarget >= 250000) {
        if (g_MenuViewOffset < 2500) {
            g_MenuViewOffset = 2500;
        }
    }

    viewX = g_MenuViewAngleTarget - g_MenuViewAngle;
    if (viewX != 0) {
        if (viewX > 0) {
            if (g_MenuViewAngle > 750000 && g_MenuPendingCourseIndex >= 0) {
                if (g_CourseSwapDelay >= 19) {
                    g_CourseSwapDelay = 0;
                    g_MenuCourseModelIndex = g_MenuPendingCourseIndex;
                    g_MenuPendingCourseIndex = -1;
                } else {
                    g_CourseSwapDelay++;
                }
            } else {
                g_MenuViewAngle = (viewX + 18) / 18 + g_MenuViewAngle;
            }
        } else {
            if (g_MenuViewAngle <= 249999 && g_MenuPendingCourseIndex >= 0) {
                if (g_CourseSwapDelay >= 19) {
                    g_CourseSwapDelay = 0;
                    g_MenuCourseModelIndex = g_MenuPendingCourseIndex;
                    g_MenuPendingCourseIndex = -1;
                } else {
                    g_CourseSwapDelay++;
                }
            } else {
                g_MenuViewAngle = (viewX - 18) / 18 + g_MenuViewAngle;
            }
        }
    }

    viewX = ((g_MenuViewAngle + 250000) % 500000 - 250000) / 1000;

    course = g_MenuCourseModelIndex;

    viewY = g_MenuViewOffsetTarget - g_MenuViewOffset;
    if (viewY != 0) {
        if (viewY > 0) {
            viewY = (250008 - viewY) / 8;
        } else {
            viewY = (viewY - 12) / 12;
        }
    }

    g_PlayerCar.courseViewX = 23 - viewX;
    g_MenuViewOffset = viewY + g_MenuViewOffset;
    g_PlayerCar.runtime.z = -20;
    viewY = g_MenuViewOffset / 1000;
    g_PlayerCar.runtime.y = viewY + 15;

    if (g_PadHeld & PAD_L1) {
        if (g_MenuViewSpin < 64) {
            g_MenuViewSpin++;
        }
    }
    if (g_PadHeld & PAD_R1) {
        if (g_MenuViewSpin >= -63) {
            g_MenuViewSpin--;
        }
    }

    g_PlayerCar.runtime.bodyYaw += g_MenuViewSpin;
    BuildRotMatrixY(&yawMatrix, 0x800 - g_PlayerCar.runtime.bodyYaw);
    BuildRotMatrixX(&rotationMatrix, g_PlayerCar.runtime.bodyPitch);
    MulMatrix2(&yawMatrix, &rotationMatrix);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotationMatrix);
    SelectModelBank(14);
    SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, g_PlayerCar.pose.position, &rotationMatrix);
    SCRATCH_ENV_MODE4 = 0;
    {
        s32 model = 1;

        if ((course & 3) < g_ModelBankCount) {
            model = course & 3;
        }
        SubmitModel(SCRATCHPAD, model);
    }
}

typedef struct MenuModelTransform {
    s32 positionX;
    s32 positionY;
    s32 positionZ;
    s32 reserved0C;
    s32 rotationX;
    s32 rotationY;
    s32 rotationZ;
} MenuModelTransform;


/* The 3D character model under the TEAM NAME grid cursor; skips the BS and ED cells. */
void DrawTeamNameCharModel(void) {
    Matrix rotationMatrix;
    Matrix yawMatrix;
    MenuModelTransform transform;
    Vec4 scale;
    s32 spin;
    s32 viewY;
    s32 baseY;

    scale = g_TeamNameCharScale;

    SCRATCH_VIEW_Y = -64;
    SCRATCH_VIEW_Z = -256;
    SCRATCH_VIEW_X = 0;
    SCRATCH_VIEW_ANGLE_X = 0;
    SCRATCH_VIEW_ANGLE_Y = -104;
    SCRATCH_VIEW_ANGLE_Z = 0;

    SetCameraRotMatrix();
    ScaleMatrix(SCRATCH_VIEW_MATRIX_GTE, &g_MenuViewScale);

    if (g_MenuViewOffsetTarget >= 250000) {
        if (g_MenuViewOffset < 2500) {
            g_MenuViewOffset = 2500;
        }
    }

    spin = g_MenuViewAngleTarget - g_MenuViewAngle;
    if (spin != 0) {
        if (spin > 0) {
            spin = (spin + 16) / 16;
        } else {
            spin = (spin - 16) / 16;
        }
    }

    {
        s32 angle = g_MenuViewAngle + spin;
        g_MenuViewAngle = angle;
        if (angle <= 3071999) {
            s32 nextModel = GameMenuCursorAnim;
            if (nextModel >= 0) {
                g_MenuViewAngle = angle - 2048000;
                g_TeamNameCharModel = nextModel;
                GameMenuCursorAnim = -1;
            }
        }
    }

    spin = g_MenuViewAngle / 1000;

    viewY = g_MenuViewOffsetTarget - g_MenuViewOffset;
    if (viewY != 0) {
        if (viewY > 0) {
            viewY = (250008 - viewY) / 8;
        } else {
            viewY = (viewY - 12) / 12;
        }
    }

    g_MenuViewOffset = viewY + g_MenuViewOffset;
    viewY = g_MenuViewOffset / 1000;

    baseY = (g_MenuAltLayout != 0) ? 64 : 40;

    transform.positionX = 0;
    transform.positionY =
        (viewY - baseY) + rsin((g_AnimTimer * 32) & 0xFE0) * 12 / 4096;
    transform.positionZ = 0;
    transform.rotationX = 0;
    transform.rotationY = spin;
    transform.rotationZ =
        rsin((g_AnimTimer * 20) & 0xFFC) * 72 / 4096;

    BuildRotMatrixY(&yawMatrix, 0x800 - transform.rotationY);
    BuildRotMatrixZ(&rotationMatrix, transform.rotationZ);
    MulMatrix2(&yawMatrix, &rotationMatrix);
    MulMatrix2(SCRATCH_VIEW_MATRIX_GTE, &rotationMatrix);
    ScaleMatrix(&rotationMatrix, &scale);

    if (g_TeamNameCharModel != 10 && g_TeamNameCharModel - 42 >= 2U) {
        SetGteObjectMatrix(SCRATCH_OBJECT_MATRIX_WORK, &transform, &rotationMatrix);
        SCRATCH_ENV_MODE4 = 0;
        SubmitCourseModel(SCRATCHPAD, (g_TeamNameCharModel < g_CourseModelCount) ? g_TeamNameCharModel : 1);
    }
}

void DrawCarSlotLabel(s32 x, s32 y, s32 label) { DrawText8x8(x, y, g_CarManufacturerNames[label]); }
