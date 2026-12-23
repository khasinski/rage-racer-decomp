#include "common.h"
#include "game/render.h"
#include "psyq/gte.h"

void BuildAxisRotMatrix(GameRenderAxisMatrix *out, s32 sinTerm, s32 cosTerm, s32 axisMode) {
    switch ((u8)axisMode) {
    case 'X':
    case 'x':
        out->m[0][0] = 0x1000;
        out->m[0][1] = 0;
        out->m[0][2] = 0;
        out->m[1][0] = 0;
        out->m[1][1] = cosTerm;
        out->m[1][2] = -sinTerm;
        out->m[2][0] = 0;
        out->m[2][1] = sinTerm;
        out->m[2][2] = cosTerm;
        break;

    case 'Y':
    case 'y':
        out->m[1][1] = 0x1000;
        out->m[0][0] = cosTerm;
        out->m[0][1] = 0;
        out->m[0][2] = sinTerm;
        out->m[1][0] = 0;
        out->m[1][2] = 0;
        out->m[2][0] = -sinTerm;
        out->m[2][1] = 0;
        out->m[2][2] = cosTerm;
        break;

    case 'Z':
    case 'z':
        out->m[0][1] = -sinTerm;
        out->m[0][0] = cosTerm;
        out->m[0][2] = 0;
        out->m[1][0] = sinTerm;
        out->m[1][1] = cosTerm;
        out->m[1][2] = 0;
        out->m[2][0] = 0;
        out->m[2][1] = 0;
        out->m[2][2] = 0x1000;
        break;
    }
}

/*
 * Builds a billboard / look-at view Matrix from an eye and target point.
 * `len` is the distance (SquareRoot0 sqrt); computes a pitch and a yaw axis
 * rotation (BuildAxisRotMatrix), the translation (MatrixApplyVectorComponents), then per-row
 * fixed-point projection scaling (<<1 / <<2). Returns 1 if eye==target, else 0.
 */
s32 SetLookAtMatrix(const CameraLookAt *camera) {
    Matrix view;
    GameRenderAxisMatrix axis;
    s32 unused[18];
    s32 outX;
    s32 outY;
    s32 outZ;
    s32 len;
    s32 horiz;
    s32 pitch;

    view.m[0][0] = 0x1000;
    view.m[0][1] = 0;
    view.m[0][2] = 0;
    view.m[1][0] = 0;
    view.m[1][1] = 0x1000;
    view.m[1][2] = 0;
    view.m[2][0] = 0;
    view.m[2][1] = 0;
    view.m[2][2] = 0x1000;
    MatrixApplyZRotation(&view, 0);

    len = SquareRoot0((camera->fields.targetX - camera->fields.eyeX) *
                          (camera->fields.targetX - camera->fields.eyeX) +
                      (camera->fields.targetY - camera->fields.eyeY) *
                          (camera->fields.targetY - camera->fields.eyeY) +
                      (camera->fields.targetZ - camera->fields.eyeZ) *
                          (camera->fields.targetZ - camera->fields.eyeZ));
    if (len == 0) {
        return 1;
    }

    horiz = camera->fields.eyeY - camera->fields.targetY;
    pitch = -((horiz << 12) / len);
    horiz = SquareRoot0((camera->fields.targetX - camera->fields.eyeX) *
                            (camera->fields.targetX - camera->fields.eyeX) +
                        (camera->fields.targetZ - camera->fields.eyeZ) *
                            (camera->fields.targetZ - camera->fields.eyeZ));
    BuildAxisRotMatrix(&axis, (s16)pitch, (s16)((horiz << 12) / len), 'x');
    MulMatrix(&view, &axis);

    if (horiz != 0) {
        s32 sinYaw;
        s32 cosYaw;

        len = horiz;
        horiz = camera->fields.targetX - camera->fields.eyeX;
        sinYaw = (horiz << 12) / len;
        horiz = camera->fields.targetZ - camera->fields.eyeZ;
        cosYaw = (horiz << 12) / len;
        BuildAxisRotMatrix(&axis, (s16)-sinYaw, (s16)cosYaw, 'y');
        MulMatrix(&view, &axis);
    }

    MatrixApplyVectorComponents(&view, -camera->fields.eyeX, -camera->fields.eyeY,
                                -camera->fields.eyeZ, &outX, &outY, &outZ);
    view.t[0] = outX;
    view.t[1] = outY;
    view.t[2] = outZ;
    view.m[0][0] <<= 1;
    view.m[0][1] <<= 1;
    view.m[0][2] <<= 1;
    view.m[1][0] <<= 2;
    view.m[1][1] <<= 2;
    view.m[1][2] <<= 2;
    view.m[2][0] <<= 1;
    view.m[2][1] <<= 1;
    view.m[2][2] <<= 1;
    view.t[0] <<= 1;
    view.t[1] <<= 1;
    view.t[2] <<= 1;
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    return 0;
}

/* Fixed-point blend in 0..10000 scale. */
s32 BezierEase(s32 t, s32 control) {
    s32 rest = 10000 - t;
    s32 doubled = t * 2;

    return (rest * doubled / 10000 * control + t * t) / 10000;
}
