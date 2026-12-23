#include "common.h"
#include "game/render.h"
#include "game/render_internal.h"

/* One frame of the scripted camera: eases the eye and the look-at target between
 * the current and next keyframe and installs the resulting view matrix. A key
 * with duration -1 ends the path, which then loops back to key 0. */
void UpdateScriptedCamera(void) {
    CameraLookAt camera;
    s32 blend;
    s32 current = g_CameraPathKey;
    s32 from;
    s32 to;

    blend = BezierEase(g_CameraPathTick * 10000 / g_CameraPath[current].duration,
                       g_CameraPath[current].control);

    from = g_CameraPathKey;
    to = g_CameraPathNextKey;
    camera.fields.eyeX = g_CameraPath[from].eyeX
        + (g_CameraPath[to].eyeX - g_CameraPath[from].eyeX) * blend / 10000;
    camera.fields.eyeY = g_CameraPath[from].eyeY
        + (g_CameraPath[to].eyeY - g_CameraPath[from].eyeY) * blend / 10000;
    camera.fields.eyeZ = g_CameraPath[from].eyeZ
        + (g_CameraPath[to].eyeZ - g_CameraPath[from].eyeZ) * blend / 10000;
    camera.fields.targetX = g_CameraPath[from].atX
        + (g_CameraPath[to].atX - g_CameraPath[from].atX) * blend / 10000;
    camera.fields.targetY = g_CameraPath[from].atY
        + (g_CameraPath[to].atY - g_CameraPath[from].atY) * blend / 10000;
    camera.fields.targetZ = g_CameraPath[from].atZ
        + (g_CameraPath[to].atZ - g_CameraPath[from].atZ) * blend / 10000;
    SetLookAtMatrix(&camera);

    g_CameraPathTick = g_CameraPathTick + 1 < g_CameraPath[g_CameraPathKey].duration ? g_CameraPathTick + 1 : 0;
    if (g_CameraPathTick == 0) {
        g_CameraPathKey = g_CameraPathNextKey;
        g_CameraPathNextKey = g_CameraPath[g_CameraPathNextKey + 1].duration == -1 ? 0 : g_CameraPathNextKey + 1;
    }
}
