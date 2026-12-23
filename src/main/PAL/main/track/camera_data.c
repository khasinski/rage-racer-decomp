#include "common.h"
#include "game/render.h"
#include "game/render_internal.h"
#include "game/track.h"

s32 g_ChaseCameraPreset = 0;

s32 g_OrbitCameraYaw = 0;

s32 g_OrbitCameraDistance = 330;

volatile s32 g_CameraPathKey = 0;

s32 g_CameraPathNextKey = 1;

s32 g_CameraPathTick = 0;

CameraKey g_CameraPath[] = {
    { 0, -240, -1024, 0, -240, 0, 200, 0 },
    { 1024, -752, 1024, 0, -240, -512, 200, 10000 },
    { -1024, -752, 512, 0, -240, -256, 200, 5000 },
    { 0, -1160, 0, 0, -240, -256, 200, 10000 },
    { -580, -368, -24, 0, -240, -140, 200, 5000 },
    { 0, 0, 0, 0, 0, 0, -1, 0 },
};
