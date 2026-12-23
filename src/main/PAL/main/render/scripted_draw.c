#include "common.h"
#include "game/menu.h"
#include "game/render.h"
#include "game/scratchpad.h"
#include "game/state.h"

/* Script velocities pack two signed 16-bit components, in 1/32 pixel per tick. */
#define VELOCITY_X(packed) \
    ((packed) & 0x8000 ? (packed) | 0xFFFF0000 : (packed) & 0x7FFF)
#define VELOCITY_Y(packed) \
    ((packed) < 0 ? ((packed) >> 16) | 0xFFFF0000 : ((packed) >> 16) & 0x7FFF)

void DrawScriptedSprite(s32 elapsed, void *shapeData, void *motionData, s32 type) {
    ScriptedSpriteMotion *motion = motionData;
    ScriptedSpriteShape *shape = shapeData;
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    s32 velocity = motion->packedVelocity;
    s16 x, y;
    s32 layer;
    s32 shadeTex;
    s32 semiTrans;
    s16 flags;

    if (motion->limit < elapsed) {
        elapsed = motion->limit;
    }
    x = motion->x + elapsed * VELOCITY_X(velocity) / 32;
    y = motion->y + elapsed * VELOCITY_Y(velocity) / 32;

    switch (shape->flags & 3) {
    case 0:
        layer = 0;
        break;
    case 1:
        layer = 3;
        break;
    case 2:
        layer = 5;
        break;
    case 3:
        layer = 0x2BE;
        break;
    }

    shadeTex = shape->flags & 8;
    semiTrans = shape->flags & 4;
    flags = type != 0 ? shape->alpha & 0x7F : 0x80;
    DrawSprite(ot + layer, x, y, shape->width, shape->height, shape->u, shape->v,
               motion->r, motion->g, motion->b, motion->clut, shadeTex, semiTrans, flags);
}

void DrawScriptedLine(s32 elapsed, void *shapeData, void *motionData) {
    ScriptedLineMotion *motion = motionData;
    ScriptedLineShape *shape = shapeData;
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    s32 velocity0 = motion->packedVelocity0;
    s32 velocity1 = motion->packedVelocity1;
    s16 x0, y0, x1, y1;
    s32 layer;
    s32 alpha;

    if (motion->limit < elapsed) {
        elapsed = motion->limit;
    }
    x0 = motion->x0 + elapsed * VELOCITY_X(velocity0) / 32;
    y0 = motion->y0 + elapsed * VELOCITY_Y(velocity0) / 32;
    x1 = motion->x1 + elapsed * VELOCITY_X(velocity1) / 32;
    y1 = motion->y1 + elapsed * VELOCITY_Y(velocity1) / 32;

    switch (shape->flags & 3) {
    case 0:
        layer = 0;
        break;
    case 1:
        layer = 3;
        break;
    case 2:
        layer = 5;
        break;
    case 3:
        layer = 0x2BE;
        break;
    }

    alpha = shape->flags & 4 ? shape->flags & 0x60 : 0xFF;
    DrawLine(ot + layer, x0, y0, x1, y1, shape->r, shape->g, shape->b, alpha);
}

void DrawScriptedTriangle(s32 elapsed, void *shapeData, void *motionData) {
    ScriptedTriangleMotion *motion = motionData;
    ScriptedTriangleShape *shape = shapeData;
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    s32 velocity = motion->packedVelocity;
    s16 x, y, x1, y1, x2, y2;
    s32 layer;
    s32 semiTrans;
    s16 flags;

    if (motion->limit < elapsed) {
        elapsed = motion->limit;
    }
    x = motion->x + elapsed * VELOCITY_X(velocity) / 32;
    y = motion->y + elapsed * VELOCITY_Y(velocity) / 32;
    x1 = x + shape->x1;
    y1 = shape->y1 + y;
    x2 = x + shape->x2;
    y2 = shape->y2 + y;

    switch (shape->flags & 3) {
    case 0:
        layer = 0;
        break;
    case 1:
        layer = 3;
        break;
    case 2:
        layer = 5;
        break;
    case 3:
        layer = 0x2BE;
        break;
    }

    semiTrans = shape->flags & 4;
    flags = semiTrans ? shape->flags & 0x60 : 0x80;
    DrawFlatTriangle(ot + layer, x, y, x1, y1, x2, y2,
                     shape->r, shape->g, shape->b, semiTrans, flags);
}

void DrawScriptedQuad(s32 elapsed, void *shapeData, void *motionData) {
    ScriptedQuadMotion *motion = motionData;
    ScriptedQuadShape *shape = shapeData;
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    s32 velocity = motion->packedVelocity;
    s32 sizeVelocity = motion->packedSizeVelocity;
    s16 x, y, width, height;
    s32 layer;
    s32 flags;

    if (motion->limit < elapsed) {
        elapsed = motion->limit;
    }
    x = motion->x + elapsed * VELOCITY_X(velocity) / 32;
    y = motion->y + elapsed * VELOCITY_Y(velocity) / 32;
    width = motion->width + elapsed * VELOCITY_X(sizeVelocity) / 32;
    height = motion->height + elapsed * VELOCITY_Y(sizeVelocity) / 32;

    switch (shape->flags & 3) {
    case 0:
        layer = 0;
        break;
    case 1:
        layer = 3;
        break;
    case 2:
        layer = 5;
        break;
    case 3:
        layer = 0x2BE;
        break;
    }

    flags = shape->flags;
    GameDrawTexturedQuad(ot + layer, x, y, (s16)(x + width), y, x, (s16)(y + height),
                         (s16)(x + width), (s16)(y + height),
                         shape->u0, shape->v0, shape->u1, shape->v1,
                         shape->u2, shape->v2, shape->u3, shape->v3,
                         shape->r, shape->g, shape->b, shape->clut,
                         flags & 8, flags & 4, shape->alpha);
}

/* Draws every command whose start time has passed. The command with a negative
 * time ends the script and holds its total duration; returns 1 once the progress
 * counter reaches it. A negative step rewinds the counter towards zero. */
s32 RunTimedDrawScript(void *script, s32 *progress, s32 step) {
    s32 i = 0;
    s32 elapsed;
    s32 type;
    TimedDrawCommand *cmd;

    if (step < 0) {
        if (*progress + step > 0) {
            *progress += step;
        } else {
            *progress = 0;
        }
    }

    for (; ((TimedDrawCommand *)script)[i].time >= 0; i++) {
        cmd = &((TimedDrawCommand *)script)[i];
        elapsed = *progress - cmd->time;
        if (elapsed >= 0) {
            type = cmd->type;
            switch (type) {
            case 9:
                if (g_MenuAltLayout != 0) {
                    break;
                }
            case 0:
            case 1:
                DrawScriptedSprite(elapsed, cmd->shape.spriteShape, cmd->motion.spriteMotion, type);
                break;
            case 19:
                if (g_MenuAltLayout != 0) {
                    break;
                }
            case 10:
                DrawScriptedLine(elapsed, cmd->shape.lineShape, cmd->motion.lineMotion);
                break;
            case 29:
                if (g_MenuAltLayout != 0) {
                    break;
                }
            case 20:
                DrawScriptedTriangle(elapsed, cmd->shape.triangleShape, cmd->motion.triangleMotion);
                break;
            case 39:
                if (g_MenuAltLayout != 0) {
                    break;
                }
            case 30:
                DrawScriptedQuad(elapsed, cmd->shape.quadShape, cmd->motion.quadMotion);
                break;
            }
        }
    }

    if (step >= 0) {
        if (*progress + step < ((TimedDrawCommand *)script)[i].motion.value) {
            *progress += step;
        } else {
            *progress = ((TimedDrawCommand *)script)[i].motion.value;
            return 1;
        }
    }
    return 0;
}

void DrawFadingMenuSprites(s32 progress, s32 count, s32 slot) {
    ScriptedSpriteShape *shape = g_MenuRowScript[0].shape.spriteShape;
    ScriptedSpriteMotion *motion = g_MenuRowScript[0].motion.spriteMotion;
    u32 *ot = SCRATCH_OT_BASE_AS(u32);
    s32 velocity = motion->packedVelocity;
    s32 elapsed = progress - g_MenuRowScript[0].time;
    s32 dx, dy;
    s32 i = 0;
    u32 brightness;

    if (elapsed < 0) {
        return;
    }
    if (motion->limit < elapsed) {
        elapsed = motion->limit;
    }
    g_MenuRowFlashLevels[slot] = 0x1FC;
    dx = elapsed * VELOCITY_X(velocity) / 32;
    dy = elapsed * VELOCITY_Y(velocity) / 32;

    while (i <= count) {
        brightness = g_MenuRowFlashLevels[i] &= 0x1FF;
        brightness /= 4;
        DrawSprite(ot + 2, (s16)(motion->x + dx), (s16)(motion->y + dy),
                   shape->width, shape->height, shape->u, shape->v,
                   brightness, brightness, brightness, motion->clut, 0, 1, shape->alpha);
        g_MenuRowFlashLevels[i] = g_MenuRowFlashLevels[i] < 60 ? 0 : g_MenuRowFlashLevels[i] - 60;
        i++;
        shape = (g_MenuRowScript + i)->shape.spriteShape;
        motion = (g_MenuRowScript + i)->motion.spriteMotion;
    }
}

void GameDrawMenuButton(x0, y0, x1, y1, r, g, b, flags, textX, textY, caption)
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    u8 r;
    u8 g;
    u8 b;
    s16 flags;
    s32 textX;
    s32 textY;
    u8 *caption;
{
    void *ot = SCRATCH_OT_BASE_AS(void);

    if (flags & 0x10) {
        if (flags & 1) {
            DrawLargeText((s16)(x0 + textX), (s16)(y0 + textY), caption,
                          0x7F, 0x7F, 0x7F, 0x244, flags & 8 ? 0x20 : 0x40);
        } else {
            DrawSmallText((s16)(x0 + textX), (s16)(y0 + textY), caption,
                          0x7F, 0x7F, 0x7F, 0x244, flags & 8 ? 0x20 : 0x40);
        }
    }
    DrawRectOutline(ot, x0, y0, x1, y1, 0xB4, 0xB4, 0xB4, flags & 4 ? flags & 0x60 : 0xFF);
    DrawSolidRect(ot, x0, y0, x1, y1, r, g, b, flags & 2 ? flags & 0x60 : 0xFF);
}

void DrawMenuCursorBox(x0, y0, x1, y1, useFlash)
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s32 useFlash;
{
    void *ot = SCRATCH_OT_BASE_AS(void);
    u8 green;

    if (useFlash != 0) {
        green = g_AnimTimer & 2 ? 0xFF : 0x60;
    } else {
        green = rsin(g_MenuCursorPulsePhase % 4096) / 64 - 0x41;
    }

    DrawRectOutline(ot, (s16)(x0 - 1), (s16)(y0 - 2), (s16)(x1 + 2), (s16)(y1 + 4), 0, green, 0, 0xFF);
    DrawRectOutline(ot, x0, y0, x1, y1, 0, green, 0, 0xFF);
    g_MenuCursorPulsePhase += 0x60;
}
