#include "common.h"
#include "psyq/gte.h"
#include "game/render.h"

/*
 * Applies the 3x3 fixed-point matrix `mtx` to the vector (x,y,z), writing each
 * component to the three output pointers (result >> 12). Each row has an identity
 * fast-path: if the row is (1.0, 0, 0) etc. the matching input component is
 * copied straight through without the multiply-accumulate. Two adjacent elements
 * are tested as one word.
 */
void MatrixApplyVectorComponents(Matrix *mtx, s32 x, s32 y, s32 z, s32 *outX, s32 *outY, s32 *outZ) {
    s16 *m = mtx->m[0];

    if (*(s32 *)&m[0] == 0x1000 && m[2] == 0) {
        *outX = x;
    } else {
        s32 result = m[0] * x;

        result += m[1] * y;
        result += m[2] * z;
        *outX = result >> 12;
    }

    if (m[3] == 0 && *(s32 *)&m[4] == 0x1000) {
        *outY = y;
    } else {
        s32 result = m[3] * x;

        result += m[4] * y;
        result += m[5] * z;
        *outY = result >> 12;
    }

    if (*(s32 *)&m[6] == 0 && m[8] == 0x1000) {
        *outZ = z;
    } else {
        s32 result = m[6] * x;

        result += m[7] * y;
        result += m[8] * z;
        *outZ = result >> 12;
    }
}

/*
 * The same, reading the vector from `vec` and writing the result to `out`.
 */
void MatrixApplyVector(s16 *mtx, s32 *vec, s32 *out) {
    s16 *m = mtx;

    if (*(s32 *)&m[0] == 0x1000 && m[2] == 0) {
        out[0] = vec[0];
    } else {
        out[0] = (m[0] * vec[0] + m[1] * vec[1] + m[2] * vec[2]) >> 12;
    }
    if (m[3] == 0 && *(s32 *)&m[4] == 0x1000) {
        out[1] = vec[1];
    } else {
        out[1] = (m[3] * vec[0] + m[4] * vec[1] + m[5] * vec[2]) >> 12;
    }
    if (*(s32 *)&m[6] == 0 && m[8] == 0x1000) {
        out[2] = vec[2];
    } else {
        out[2] = (m[6] * vec[0] + m[7] * vec[1] + m[8] * vec[2]) >> 12;
    }
}

void MatrixApplyZRotation(Matrix *mtx, s32 degrees) {
    Matrix rotation;
    s32 angle = degrees / 360;
    s16 c = rcos(angle);
    s16 s = rsin(angle);

    if (degrees != 0) {
        rotation.m[0][0] = c;
        rotation.m[0][1] = -s;
        rotation.m[0][2] = 0;
        rotation.m[1][0] = s;
        rotation.m[1][1] = c;
        rotation.m[1][2] = 0;
        rotation.m[2][0] = 0;
        rotation.m[2][1] = 0;
        rotation.m[2][2] = 0x1000;
        rotation.t[0] = 0;
        rotation.t[1] = 0;
        rotation.t[2] = 0;
        MulMatrix(mtx, &rotation);
    }
}
