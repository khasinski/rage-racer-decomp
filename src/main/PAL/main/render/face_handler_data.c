#include "common.h"

/*
 * Dispatch tables of the hand-written face loops in terrain_submission.s.
 * Each loop indexes its table with the face mode, jumps to the handler, and
 * steps to the next face by faceSize bytes. The handlers use the engine's
 * private register convention and cannot be called from C.
 */
typedef struct FaceHandler {
    void (*emit)(void);
    s32 faceSize;
} FaceHandler;

void EmitTerrainFaceMode0(void);
void EmitTerrainFaceMode1(void);
void EmitTerrainFaceMode2(void);
void EmitTerrainFaceMode3(void);
void EmitPolyF4(void);
void EmitPolyFT4Raw(void);
void EmitPolyG4(void);
void EmitPolyGT4(void);
void EmitPolyF4Fog(void);
void EmitPolyFT4Fog(void);
void EmitPolyG4Fog(void);
void EmitPolyGT4Fog(void);
void EmitCoursePolyF4(void);
void EmitCoursePolyFT4(void);
void EmitCourseSubdividedFT4(void);
void EmitCourseScrollingFT4(void);
void EmitCoursePolyF4Fog(void);
void BeginCoursePolyFT4Fog(void);
void SubmitCourseSubdividedFaces(void);
void EmitCourseScrollingFT4Fog(void);

FaceHandler g_TerrainFaceHandlers[] = {
    { EmitTerrainFaceMode0, 32 },
    { EmitTerrainFaceMode1, 32 },
    { EmitTerrainFaceMode2, 36 },
    { EmitTerrainFaceMode3, 36 },
};

FaceHandler g_ModelFaceHandlers[] = {
    { EmitPolyF4Fog, 16 },
    { EmitPolyFT4Fog, 24 },
    { EmitPolyG4Fog, 24 },
    { EmitPolyGT4Fog, 32 },
    { EmitPolyF4, 16 },
    { EmitPolyFT4Raw, 24 },
    { EmitPolyG4, 24 },
    { EmitPolyGT4, 32 },
};

void (*g_CourseFaceHandlers[])(void) = {
    EmitCoursePolyF4,
    EmitCoursePolyFT4,
    EmitCourseSubdividedFT4,
    EmitCourseScrollingFT4,
};

void (*g_CourseFogFaceHandlers[])(void) = {
    EmitCoursePolyF4Fog,
    BeginCoursePolyFT4Fog,
    SubmitCourseSubdividedFaces,
    EmitCourseScrollingFT4Fog,
};
