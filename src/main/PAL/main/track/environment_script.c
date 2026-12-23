#include "common.h"
#include "psyq/gpu.h"
#include "game/race.h"
#include "game/render.h"
#include "game/sound.h"
#include "game/track.h"

#include "game/track_internal.h"

/* One 16-colour RGB palette per environment mode. */
#define SKY_PALETTES ((u8 (*)[16][3])g_EnvPaletteTable)

void SeekEnvironmentScript(s32 targetTime) {
    s32 clock;
    s32 i;
    s32 next;
    GameEnvironmentCue *cue;
    s32 fog;

    clock = (targetTime + g_EnvScriptLength) % g_EnvScriptLength;
    g_EnvScriptCursor = g_EnvScriptCues;
    g_EnvScriptClock = clock;
    for (i = 0; g_EnvScriptCues[i].time != -1; i++) {
        if (g_EnvScriptClock < g_EnvScriptCues[i].time) {
            break;
        }
    }
    if (i >= 2) {
        g_EnvScriptCursor += i - 2;
    } else {
        cue = g_EnvScriptCursor;
        for (i = 0; cue[i + 1].time != -1; i++) {
        }
        g_EnvScriptCursor += i;
    }

    g_EnvironmentColors.fields.slots[0].cur = g_EnvScriptCursor->colors[0];
    g_EnvironmentColors.fields.slots[1].cur = g_EnvScriptCursor->colors[1];
    g_EnvironmentColors.fields.slots[2].cur = g_EnvScriptCursor->colors[2];
    g_EnvironmentColors.fields.slots[3].cur = g_EnvScriptCursor->colors[3];
    g_EnvironmentColors.fields.slots[4].cur = g_EnvScriptCursor->colors[4];
    g_EnvironmentColors.fields.slots[5].cur = g_EnvScriptCursor->colors[5];
    g_EnvironmentColors.fields.slots[6].cur = g_EnvScriptCursor->colors[6];
    g_EnvironmentColors.fields.slots[7].cur = g_EnvScriptCursor->colors[7];
    g_EnvironmentColors.fields.slots[8].cur = g_EnvScriptCursor->colors[8];
    g_EnvironmentColors.fields.mode = g_EnvScriptCursor->mode;

    g_EnvScriptCursor++;
    if (g_EnvScriptCursor->time < 0) {
        g_EnvScriptCursor = g_EnvScriptCues;
    }

    g_EnvironmentColors.fields.lerpDuration = g_EnvScriptCursor->duration;
    g_EnvironmentColors.fields.lerpFrame = g_EnvScriptClock - g_EnvScriptCursor->time;
    g_EnvironmentColors.fields.lerpFrame = g_EnvironmentColors.fields.lerpFrame > g_EnvironmentColors.fields.lerpDuration ? g_EnvironmentColors.fields.lerpDuration : g_EnvironmentColors.fields.lerpFrame;
    LoadEnvironmentCue(g_EnvScriptCursor);

    g_EnvScriptCursor++;
    if (g_EnvScriptCursor->time < 0) {
        g_EnvScriptCursor = g_EnvScriptCues;
    }

    g_EnvScriptEnabled = 1;
    g_EnvironmentColors.fields.fogEnabled = 1;
    UpdateEnvironment();
    if (g_GrandPrixClass >= 5) {
        g_EnvScriptEnabled = 0;
    }
    g_EnvironmentColors.fields.fogEnabled = g_EnvironmentColors.fields.slots[0].cur.bytes.r != 0x80 ||
        g_EnvironmentColors.fields.slots[0].cur.bytes.g != 0x80 ||
        g_EnvironmentColors.fields.slots[0].cur.bytes.b != 0x80;
    SetFarColor(g_EnvironmentColors.fields.slots[0].cur.bytes.r,
                g_EnvironmentColors.fields.slots[0].cur.bytes.g,
                g_EnvironmentColors.fields.slots[0].cur.bytes.b);
    if (g_EnvironmentColors.fields.mode == 2) {
        g_FogNear = 0x7FFF;
    } else {
        g_FogNear = 0x1770;
    }
    SetFogNear(g_FogNear, 0x140);
}

void UpdateEnvironment(void) {
    Rect rect;
    s32 color[3];
    u8 out[4];
    s32 i;
    s32 remaining;
    s32 blend;
    GameEnvironmentCue *cue;

    if (g_EnvScriptEnabled == 0) {
        return;
    }

    cue = g_EnvScriptCursor;
    if (cue->time == g_EnvScriptClock) {
        g_EnvLerpFrame = 0;
        g_EnvScriptCursor = cue + 1;
        LoadEnvironmentCue(cue);
        if (g_EnvScriptCursor->time < 0) {
            g_EnvScriptCursor = g_EnvScriptCues;
        }
    }

    g_EnvScriptClock = (g_EnvScriptClock < g_EnvScriptLength) ? g_EnvScriptClock + 1 : 0;

    if (g_EnvironmentColors.fields.fogEnabled == 0) {
        return;
    }

    if (g_EnvScriptEnabled != 0) {
        if (g_EnvLerpFrame < g_EnvLerpDuration) {
            g_EnvLerpFrame = g_EnvLerpFrame + 1;
        }
    }

    remaining = g_EnvLerpDuration - g_EnvLerpFrame;
    blend = (g_EnvLerpFrame << 12) / g_EnvLerpDuration;

    for (i = 0; i < 0x10; i++) {
        color[0] = SKY_PALETTES[g_EnvironmentModePrev][i][0] << 4;
        color[1] = SKY_PALETTES[g_EnvironmentModePrev][i][1] << 4;
        color[2] = SKY_PALETTES[g_EnvironmentModePrev][i][2] << 4;
        SetFarColor(SKY_PALETTES[g_EnvironmentMode][i][0], SKY_PALETTES[g_EnvironmentMode][i][1], SKY_PALETTES[g_EnvironmentMode][i][2]);
        Intpl(color, blend, out);
        g_EnvironmentClut[i] = 0;
        g_EnvironmentClut[i] = out[0];
        g_EnvironmentClut[i] |= out[1] << 5;
        g_EnvironmentClut[i] |= out[2] << 10;
    }

    rect.x = 0xE0;
    rect.y = 0x1E6;
    rect.w = 0x10;
    rect.h = 0x1;
    LoadImage(&rect, g_EnvironmentClut);

    LerpEnvColor(&g_EnvironmentColors.fields.slots[0].from, &g_EnvironmentColors.fields.slots[0].to,
                 &g_EnvironmentColors.fields.slots[0].cur, blend);
    LerpEnvColor(&g_EnvironmentColors.fields.slots[1].from, &g_EnvironmentColors.fields.slots[1].to,
                 &g_EnvironmentColors.fields.slots[1].cur, blend);
    LerpEnvColor(&g_EnvironmentColors.fields.slots[2].from, &g_EnvironmentColors.fields.slots[2].to,
                 &g_EnvironmentColors.fields.slots[2].cur, blend);
    LerpEnvColor(&g_EnvironmentColors.fields.slots[3].from, &g_EnvironmentColors.fields.slots[3].to,
                 &g_EnvironmentColors.fields.slots[3].cur, blend);
    LerpEnvColor(&g_EnvironmentColors.fields.slots[4].from, &g_EnvironmentColors.fields.slots[4].to,
                 &g_EnvironmentColors.fields.slots[4].cur, blend);
    if (g_CourseIndex == 2) {
        LerpEnvColor(&g_EnvironmentColors.fields.slots[5].from, &g_EnvironmentColors.fields.slots[5].to,
                     &g_EnvironmentColors.fields.slots[5].cur, blend);
        LerpEnvColor(&g_EnvironmentColors.fields.slots[6].from, &g_EnvironmentColors.fields.slots[6].to,
                     &g_EnvironmentColors.fields.slots[6].cur, blend);
    } else {
        LerpEnvColor(&g_EnvironmentColors.fields.slots[7].from, &g_EnvironmentColors.fields.slots[7].to,
                     &g_EnvironmentColors.fields.slots[7].cur, blend);
        LerpEnvColor(&g_EnvironmentColors.fields.slots[8].from, &g_EnvironmentColors.fields.slots[8].to,
                     &g_EnvironmentColors.fields.slots[8].cur, blend);
    }

    SetFarColor(g_EnvironmentColors.fields.slots[0].cur.bytes.r,
                g_EnvironmentColors.fields.slots[0].cur.bytes.g,
                g_EnvironmentColors.fields.slots[0].cur.bytes.b);

    if (g_EnvSpareLerp != 0) {
        g_EnvironmentColors.fields.slots[0].cur.bytes.unused = (g_EnvSpareFrom * remaining + g_EnvSpareTo * g_EnvLerpFrame) / g_EnvLerpDuration;
    }

    if (g_EnvLerpFrame == g_EnvLerpDuration) {
        if ((g_EnvironmentColors.fogColorWord & 0xFFFF0000) == 0x80800000 &&
            g_EnvironmentColors.fields.slots[0].cur.bytes.b == 0x80) {
            g_EnvironmentColors.fields.fogEnabled = 0;
        }
    }

    if (g_EnvironmentMode == 2) {
        g_FogNear += 0xFA;
        if (g_FogNear > 0x7FFF) {
            g_FogNear = 0x7FFF;
        }
    } else {
        g_FogNear -= 0xFA;
        if (g_FogNear < 0x1770) {
            g_FogNear = 0x1770;
        }
    }

    SetFogNear(g_FogNear, 0x140);
}
